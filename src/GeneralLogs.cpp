#include "GeneralLogs.h"
#include "ProductionController.h"
#include <QMutexLocker>
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QDebug>

GeneralLogs::GeneralLogs(ProductionController* productionController, QObject* parent)
    : QThread(parent), m_productionController(productionController),
      m_logInterval(5000), m_maxLogEntries(10000), m_realTimeLogging(true),
      m_stopRequested(false), m_maxLogFileSize(10 * 1024 * 1024), // 10MB
      m_logFileRotationCount(5), m_totalLogEntries(0), m_totalLogSize(0) {
    
    m_logger = Logger::instance();
    
    // Create log timer
    m_logTimer = new QTimer();
    m_logTimer->setInterval(m_logInterval);
    m_logTimer->moveToThread(this);
    
    connect(m_logTimer, &QTimer::timeout, this, &GeneralLogs::performLogging);
    
    // Connect to logger for real-time logging
    if (m_realTimeLogging) {
        connect(m_logger, &Logger::logEntryAdded, this, &GeneralLogs::onLogEntryAdded);
    }
    
    // Set up initial log file
    m_currentLogFile = generateLogFileName();
}

GeneralLogs::~GeneralLogs() {
    stopLogging();
    wait(); // Wait for thread to finish
    
    if (m_logTimer) {
        delete m_logTimer;
    }
}

void GeneralLogs::stopLogging() {
    QMutexLocker locker(&m_mutex);
    m_stopRequested = true;
    
    if (m_logTimer) {
        m_logTimer->stop();
    }
    
    quit();
}

void GeneralLogs::run() {
    QMutexLocker locker(&m_mutex);
    
    m_logger->info("LOGGING", "General logging thread started");
    
    if (m_logTimer) {
        m_logTimer->start();
    }
    
    locker.unlock();
    
    // Start the event loop
    exec();
    
    // Final log flush before stopping
    while (!m_pendingLogs.isEmpty()) {
        QString logEntry = m_pendingLogs.dequeue();
        writeLogEntry(logEntry);
    }
    
    m_logger->info("LOGGING", QString("General logging thread stopped. Total entries: %1, Total size: %2 bytes")
                   .arg(m_totalLogEntries).arg(m_totalLogSize));
}

void GeneralLogs::performLogging() {
    if (m_stopRequested) return;
    
    QMutexLocker locker(&m_mutex);
    
    // Log various system metrics
    logProductionStatistics();
    logStationMetrics();
    logBufferStatus();
    logThreadStatus();
    logSystemMetrics();
    logPerformanceData();
    
    // Check if log file needs rotation
    QFileInfo logFileInfo(m_currentLogFile);
    if (logFileInfo.exists() && logFileInfo.size() > m_maxLogFileSize) {
        rotateLogFile();
    }
    
    // Process pending logs
    while (!m_pendingLogs.isEmpty()) {
        QString logEntry = m_pendingLogs.dequeue();
        writeLogEntry(logEntry);
    }
}

void GeneralLogs::onLogEntryAdded(const LogEntry& entry) {
    if (!m_realTimeLogging || m_stopRequested) return;
    
    QMutexLocker locker(&m_mutex);
    
    // Format the log entry for our detailed logging
    QString formattedEntry = QString("[%1] [%2] %3: %4")
                           .arg(entry.timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz"))
                           .arg(entry.level == LogLevel::DEBUG ? "DEBUG" :
                                entry.level == LogLevel::INFO ? "INFO" :
                                entry.level == LogLevel::WARNING ? "WARN" :
                                entry.level == LogLevel::ERROR ? "ERROR" : "CRIT")
                           .arg(entry.category)
                           .arg(entry.message);
    
    m_pendingLogs.enqueue(formattedEntry);
    
    // Limit pending log queue size
    while (m_pendingLogs.size() > m_maxLogEntries) {
        m_pendingLogs.dequeue();
    }
    
    emit logEntryGenerated(formattedEntry);
}

void GeneralLogs::logProductionStatistics() {
    if (!m_productionController) return;
    
    QJsonObject stats;
    stats["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    stats["state"] = m_productionController->getStateString();
    stats["total_produced"] = m_productionController->getTotalProductsProduced();
    stats["total_defective"] = m_productionController->getTotalDefectiveProducts();
    stats["overall_throughput"] = m_productionController->getOverallThroughput();
    
    QString logEntry = QString("PRODUCTION_STATS: %1")
                      .arg(QString::fromUtf8(QJsonDocument(stats).toJson(QJsonDocument::Compact)));
    
    m_pendingLogs.enqueue(logEntry);
}

void GeneralLogs::logStationMetrics() {
    if (!m_productionController) return;
    
    QStringList stationNames = m_productionController->getStationNames();
    
    for (const QString& stationName : stationNames) {
        Station* station = m_productionController->getStation(stationName);
        if (!station) continue;
        
        QJsonObject metrics;
        metrics["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
        metrics["station"] = stationName;
        metrics["state"] = station->getStateString();
        metrics["processed_count"] = station->getProcessedCount();
        metrics["defect_count"] = station->getDefectCount();
        metrics["throughput"] = station->getThroughput();
        metrics["processing_time"] = station->getProcessingTime();
        metrics["defect_rate"] = station->getDefectRate();
        metrics["average_processing_time"] = station->getAverageProcessingTime();
        
        QString logEntry = QString("STATION_METRICS: %1")
                          .arg(QString::fromUtf8(QJsonDocument(metrics).toJson(QJsonDocument::Compact)));
        
        m_pendingLogs.enqueue(logEntry);
    }
}

void GeneralLogs::logBufferStatus() {
    if (!m_productionController) return;
    
    QMap<QString, int> bufferCounts = m_productionController->getBufferCounts();
    QMap<QString, int> bufferSizes = m_productionController->getBufferSizes();
    
    QJsonObject bufferStatus;
    bufferStatus["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    QJsonObject buffers;
    for (auto it = bufferCounts.begin(); it != bufferCounts.end(); ++it) {
        const QString& bufferName = it.key();
        QJsonObject bufferInfo;
        bufferInfo["current_count"] = it.value();
        bufferInfo["max_size"] = bufferSizes.value(bufferName, 0);
        bufferInfo["utilization"] = bufferSizes.value(bufferName, 0) > 0 ? 
                                   (double(it.value()) / bufferSizes.value(bufferName, 1) * 100) : 0.0;
        
        buffers[bufferName] = bufferInfo;
    }
    
    bufferStatus["buffers"] = buffers;
    
    QString logEntry = QString("BUFFER_STATUS: %1")
                      .arg(QString::fromUtf8(QJsonDocument(bufferStatus).toJson(QJsonDocument::Compact)));
    
    m_pendingLogs.enqueue(logEntry);
}

void GeneralLogs::logThreadStatus() {
    if (!m_productionController) return;
    
    QJsonObject threadStatus;
    threadStatus["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    QStringList stationNames = m_productionController->getStationNames();
    QJsonArray threads;
    
    for (const QString& stationName : stationNames) {
        Station* station = m_productionController->getStation(stationName);
        if (!station) continue;
        
        QJsonObject threadInfo;
        threadInfo["name"] = stationName;
        threadInfo["is_running"] = station->isRunning();
        threadInfo["state"] = station->getStateString();
        
        threads.append(threadInfo);
    }
    
    threadStatus["threads"] = threads;
    threadStatus["total_threads"] = threads.size();
    
    QString logEntry = QString("THREAD_STATUS: %1")
                      .arg(QString::fromUtf8(QJsonDocument(threadStatus).toJson(QJsonDocument::Compact)));
    
    m_pendingLogs.enqueue(logEntry);
}

void GeneralLogs::logSystemMetrics() {
    QJsonObject systemMetrics;
    systemMetrics["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    systemMetrics["log_entries_generated"] = m_totalLogEntries;
    systemMetrics["total_log_size"] = m_totalLogSize;
    systemMetrics["current_log_file"] = m_currentLogFile;
    
    // Additional system metrics could be added here:
    // - Memory usage
    // - CPU usage
    // - Disk space
    // - Network activity
    
    QString logEntry = QString("SYSTEM_METRICS: %1")
                      .arg(QString::fromUtf8(QJsonDocument(systemMetrics).toJson(QJsonDocument::Compact)));
    
    m_pendingLogs.enqueue(logEntry);
}

void GeneralLogs::logPerformanceData() {
    // Log performance-related data
    QJsonObject perfData;
    perfData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    perfData["log_queue_size"] = m_pendingLogs.size();
    perfData["logging_interval"] = m_logInterval;
    
    // Calculate logging performance metrics
    static qint64 lastLogTime = 0;
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    if (lastLogTime > 0) {
        perfData["actual_logging_interval"] = currentTime - lastLogTime;
    }
    lastLogTime = currentTime;
    
    QString logEntry = QString("PERFORMANCE_DATA: %1")
                      .arg(QString::fromUtf8(QJsonDocument(perfData).toJson(QJsonDocument::Compact)));
    
    m_pendingLogs.enqueue(logEntry);
}

void GeneralLogs::rotateLogFile() {
    QString oldLogFile = m_currentLogFile;
    QString newLogFile = generateLogFileName();
    
    m_currentLogFile = newLogFile;
    
    emit logFileRotated(oldLogFile, newLogFile);
    
    m_logger->info("LOGGING", QString("Log file rotated: %1 -> %2").arg(oldLogFile).arg(newLogFile));
    
    // Archive old logs
    archiveOldLogs();
}

void GeneralLogs::writeLogEntry(const QString& entry) {
    QFile logFile(m_currentLogFile);
    if (logFile.open(QIODevice::WriteOnly | QIODevice::Append)) {
        QTextStream stream(&logFile);
        stream << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz")
               << " - " << entry << Qt::endl;
        
        m_totalLogEntries++;
        m_totalLogSize += entry.length();
        
        logFile.close();
    }
}

QString GeneralLogs::generateLogFileName() const {
    QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(logDir);
    
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    return QString("%1/production_detailed_%2.log").arg(logDir).arg(timestamp);
}

void GeneralLogs::archiveOldLogs() {
    QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(logDir);
    
    // Get all log files
    QStringList filters;
    filters << "production_detailed_*.log";
    QFileInfoList logFiles = dir.entryInfoList(filters, QDir::Files, QDir::Time);
    
    // Remove excess log files (keep only the most recent ones)
    while (logFiles.size() > m_logFileRotationCount) {
        QFileInfo oldestFile = logFiles.takeLast();
        if (oldestFile.fileName() != QFileInfo(m_currentLogFile).fileName()) {
            QFile::remove(oldestFile.absoluteFilePath());
            m_logger->debug("LOGGING", QString("Archived old log file: %1").arg(oldestFile.fileName()));
        }
    }
}

#include "GeneralLogs.moc"
