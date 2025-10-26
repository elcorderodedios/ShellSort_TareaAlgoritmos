#include "Logger.h"
#include <QMutexLocker>
#include <QStandardPaths>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

Logger* Logger::s_instance = nullptr;

Logger::Logger(QObject* parent)
    : QObject(parent), m_maxEntries(1000), m_minLogLevel(LogLevel::DEBUG) {
    
    // Set default log file location
    QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(logDir);
    setLogFile(logDir + "/production_line.log");
}

Logger::~Logger() {
    if (m_logFile.isOpen()) {
        m_logFile.close();
    }
}

Logger* Logger::instance() {
    if (!s_instance) {
        s_instance = new Logger();
    }
    return s_instance;
}

void Logger::setLogFile(const QString& filename) {
    QMutexLocker locker(&m_mutex);
    
    if (m_logFile.isOpen()) {
        m_logFile.close();
    }
    
    m_logFileName = filename;
    m_logFile.setFileName(filename);
    
    if (m_logFile.open(QIODevice::WriteOnly | QIODevice::Append)) {
        m_logStream.setDevice(&m_logFile);
    }
}

void Logger::debug(const QString& category, const QString& message) {
    log(LogLevel::DEBUG, category, message);
}

void Logger::info(const QString& category, const QString& message) {
    log(LogLevel::INFO, category, message);
}

void Logger::warning(const QString& category, const QString& message) {
    log(LogLevel::WARNING, category, message);
}

void Logger::error(const QString& category, const QString& message) {
    log(LogLevel::ERROR, category, message);
}

void Logger::critical(const QString& category, const QString& message) {
    log(LogLevel::CRITICAL, category, message);
}

void Logger::log(LogLevel level, const QString& category, const QString& message) {
    if (level < m_minLogLevel) return;
    
    LogEntry entry(level, category, message);
    
    {
        QMutexLocker locker(&m_mutex);
        
        m_logEntries.enqueue(entry);
        
        // Limit the number of entries in memory
        while (m_logEntries.size() > m_maxEntries) {
            m_logEntries.dequeue();
        }
        
        // Write to file
        writeToFile(entry);
    }
    
    emit logEntryAdded(entry);
}

void Logger::logMetric(const QString& stationName, const QString& metric, double value) {
    QString message = QString("%1: %2").arg(metric).arg(value);
    log(LogLevel::INFO, QString("METRICS:%1").arg(stationName), message);
}

void Logger::logProductionEvent(const QString& event, int productId, const QString& details) {
    QString message = QString("Product %1: %2").arg(productId).arg(event);
    if (!details.isEmpty()) {
        message += QString(" - %1").arg(details);
    }
    log(LogLevel::INFO, "PRODUCTION", message);
}

void Logger::logPerformanceData(const QString& component, const QString& data) {
    log(LogLevel::DEBUG, QString("PERFORMANCE:%1").arg(component), data);
}

QList<LogEntry> Logger::getRecentLogs(int count) const {
    QMutexLocker locker(&m_mutex);
    
    QList<LogEntry> result;
    QQueue<LogEntry> tempQueue = m_logEntries;
    
    int actualCount = qMin(count, tempQueue.size());
    int startIndex = tempQueue.size() - actualCount;
    
    for (int i = 0; i < actualCount; ++i) {
        if (i >= startIndex) {
            result.append(tempQueue.at(i));
        }
    }
    
    return result;
}

QList<LogEntry> Logger::getLogsByCategory(const QString& category, int count) const {
    QMutexLocker locker(&m_mutex);
    
    QList<LogEntry> result;
    
    // Search backwards through the queue
    for (int i = m_logEntries.size() - 1; i >= 0 && result.size() < count; --i) {
        const LogEntry& entry = m_logEntries.at(i);
        if (entry.category == category) {
            result.prepend(entry);
        }
    }
    
    return result;
}

QList<LogEntry> Logger::getLogsByLevel(LogLevel level, int count) const {
    QMutexLocker locker(&m_mutex);
    
    QList<LogEntry> result;
    
    // Search backwards through the queue
    for (int i = m_logEntries.size() - 1; i >= 0 && result.size() < count; --i) {
        const LogEntry& entry = m_logEntries.at(i);
        if (entry.level == level) {
            result.prepend(entry);
        }
    }
    
    return result;
}

void Logger::clearLogs() {
    QMutexLocker locker(&m_mutex);
    m_logEntries.clear();
}

void Logger::saveLogs() {
    // Already saved to file in real-time, but could implement
    // additional backup or structured data saving here
}

void Logger::loadLogs() {
    // Could implement loading of previous logs from file
    // This would be useful for restoring application state
}

void Logger::writeToFile(const LogEntry& entry) {
    if (!m_logFile.isOpen()) return;
    
    QString formattedEntry = formatLogEntry(entry);
    m_logStream << formattedEntry << Qt::endl;
    m_logStream.flush();
}

QString Logger::formatLogEntry(const LogEntry& entry) const {
    return QString("[%1] [%2] %3: %4")
           .arg(entry.timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz"))
           .arg(logLevelToString(entry.level))
           .arg(entry.category)
           .arg(entry.message);
}

QString Logger::logLevelToString(LogLevel level) const {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO ";
        case LogLevel::WARNING: return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::CRITICAL: return "CRIT ";
        default: return "UNKN ";
    }
}

#include "Logger.moc"
