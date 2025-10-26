#include "logger.h"
#include <QDebug>
#include <QDir>
#include <QDateTime>
#include <QJsonDocument>

Logger::Logger(const QString& logDirectory, QObject* parent)
    : QThread(parent)
    , m_flushTimer(nullptr)
    , m_stopRequested(false)
    , m_consoleOutput(true)
    , m_minimumLevel(LogLevel::INFO)
    , m_logDirectory(logDirectory)
    , m_sessionStartTime(QDateTime::currentMSecsSinceEpoch())
{
    ensureLogDirectory();
    setupLogFile();
    
    // Initialize flush timer
    m_flushTimer = new QTimer();
    m_flushTimer->setInterval(5000); // Flush every 5 seconds
    connect(m_flushTimer, &QTimer::timeout, this, &Logger::flushLogs);
    
    // Start the logging thread
    start();
}

Logger::~Logger()
{
    stopLogging();
}

void Logger::debug(const QString& message, const QString& category, const QJsonObject& metadata)
{
    log(LogLevel::DEBUG, message, category, metadata);
}

void Logger::info(const QString& message, const QString& category, const QJsonObject& metadata)
{
    log(LogLevel::INFO, message, category, metadata);
}

void Logger::warning(const QString& message, const QString& category, const QJsonObject& metadata)
{
    log(LogLevel::WARNING, message, category, metadata);
}

void Logger::error(const QString& message, const QString& category, const QJsonObject& metadata)
{
    log(LogLevel::ERROR, message, category, metadata);
}

void Logger::critical(const QString& message, const QString& category, const QJsonObject& metadata)
{
    log(LogLevel::CRITICAL, message, category, metadata);
}

void Logger::log(LogLevel level, const QString& message, const QString& category, const QJsonObject& metadata)
{
    if (level < m_minimumLevel) {
        return;
    }
    
    LogEntry entry;
    entry.timestamp = QDateTime::currentMSecsSinceEpoch();
    entry.level = level;
    entry.category = category;
    entry.message = message;
    entry.metadata = metadata;
    
    addLogEntry(entry);
}

void Logger::setMinimumLevel(LogLevel level)
{
    m_minimumLevel = level;
}

void Logger::setConsoleOutput(bool enabled)
{
    m_consoleOutput = enabled;
}

void Logger::setFlushInterval(int milliseconds)
{
    if (m_flushTimer) {
        m_flushTimer->setInterval(milliseconds);
    }
}

QJsonObject Logger::getStatistics() const
{
    QJsonObject stats;
    
    stats["sessionStartTime"] = QDateTime::fromMSecsSinceEpoch(m_sessionStartTime).toString(Qt::ISODate);
    stats["currentLogFile"] = getCurrentLogFile();
    
    QJsonObject levelCounts;
    for (auto it = m_logCounts.begin(); it != m_logCounts.end(); ++it) {
        levelCounts[levelToString(it.key())] = it.value();
    }
    stats["levelCounts"] = levelCounts;
    
    QJsonObject categoryCounts;
    for (auto it = m_categoryCounts.begin(); it != m_categoryCounts.end(); ++it) {
        categoryCounts[it.key()] = it.value();
    }
    stats["categoryCounts"] = categoryCounts;
    
    return stats;
}

void Logger::resetStatistics()
{
    m_logCounts.clear();
    m_categoryCounts.clear();
    m_sessionStartTime = QDateTime::currentMSecsSinceEpoch();
    
    emit statisticsUpdated();
}

int Logger::getLogCount(LogLevel level) const
{
    return m_logCounts.value(level, 0);
}

int Logger::getCategoryCount(const QString& category) const
{
    return m_categoryCounts.value(category, 0);
}

void Logger::rotateLogFile()
{
    if (m_logFile.isOpen()) {
        m_logStream.flush();
        m_logFile.close();
    }
    
    setupLogFile();
    emit logFileRotated(getCurrentLogFile());
}

void Logger::clearLogFile()
{
    if (m_logFile.isOpen()) {
        m_logStream.flush();
        m_logFile.close();
    }
    
    // Remove the current log file
    QString currentFile = getCurrentLogFile();
    QFile::remove(currentFile);
    
    // Create a new log file
    setupLogFile();
}

QString Logger::getCurrentLogFile() const
{
    return m_logFile.fileName();
}

void Logger::run()
{
    if (m_flushTimer) {
        m_flushTimer->start();
    }
    
    while (!m_stopRequested) {
        LogEntry entry;
        bool hasEntry = false;
        
        // Get log entry from queue
        {
            QMutexLocker locker(&m_queueMutex);
            if (!m_logQueue.isEmpty()) {
                entry = m_logQueue.dequeue();
                hasEntry = true;
            }
        }
        
        if (hasEntry) {
            writeLogEntry(entry);
            updateStatistics(entry);
        } else {
            // No entries, sleep briefly
            msleep(10);
        }
    }
    
    // Flush remaining entries
    flushLogs();
    
    if (m_flushTimer) {
        m_flushTimer->stop();
    }
    
    if (m_logFile.isOpen()) {
        m_logStream.flush();
        m_logFile.close();
    }
}

void Logger::stopLogging()
{
    m_stopRequested = true;
    
    if (isRunning()) {
        wait(3000); // Wait up to 3 seconds
        if (isRunning()) {
            terminate();
            wait(1000);
        }
    }
}

void Logger::flushLogs()
{
    if (m_logStream.device()) {
        m_logStream.flush();
    }
}

void Logger::addLogEntry(const LogEntry& entry)
{
    QMutexLocker locker(&m_queueMutex);
    m_logQueue.enqueue(entry);
    
    emit logEntryAdded(entry.level, entry.message);
}

void Logger::writeLogEntry(const LogEntry& entry)
{
    QString formattedEntry = formatLogEntry(entry);
    
    // Write to file
    if (m_logStream.device()) {
        m_logStream << formattedEntry << Qt::endl;
    }
    
    // Write to console if enabled
    if (m_consoleOutput) {
        qDebug().noquote() << formattedEntry;
    }
}

void Logger::setupLogFile()
{
    QString fileName = generateLogFileName();
    QString filePath = QDir(m_logDirectory).absoluteFilePath(fileName);
    
    m_logFile.setFileName(filePath);
    if (m_logFile.open(QIODevice::WriteOnly | QIODevice::Append)) {
        m_logStream.setDevice(&m_logFile);
        
        // Write session start marker
        LogEntry sessionStart;
        sessionStart.timestamp = QDateTime::currentMSecsSinceEpoch();
        sessionStart.level = LogLevel::INFO;
        sessionStart.category = "System";
        sessionStart.message = "=== Logging session started ===";
        
        writeLogEntry(sessionStart);
    } else {
        qDebug() << "Logger: Failed to open log file:" << filePath;
    }
}

QString Logger::levelToString(LogLevel level) const
{
    switch (level) {
    case LogLevel::DEBUG:
        return "DEBUG";
    case LogLevel::INFO:
        return "INFO";
    case LogLevel::WARNING:
        return "WARNING";
    case LogLevel::ERROR:
        return "ERROR";
    case LogLevel::CRITICAL:
        return "CRITICAL";
    default:
        return "UNKNOWN";
    }
}

QString Logger::formatLogEntry(const LogEntry& entry) const
{
    QDateTime dateTime = QDateTime::fromMSecsSinceEpoch(entry.timestamp);
    QString timestamp = dateTime.toString("yyyy-MM-dd hh:mm:ss.zzz");
    
    QString formatted = QString("[%1] [%2] [%3] %4")
                           .arg(timestamp)
                           .arg(levelToString(entry.level), -8) // Left-aligned, 8 chars
                           .arg(entry.category, -12) // Left-aligned, 12 chars
                           .arg(entry.message);
    
    // Add metadata if present
    if (!entry.metadata.isEmpty()) {
        QJsonDocument metaDoc(entry.metadata);
        formatted += " | " + metaDoc.toJson(QJsonDocument::Compact);
    }
    
    return formatted;
}

void Logger::updateStatistics(const LogEntry& entry)
{
    m_logCounts[entry.level]++;
    m_categoryCounts[entry.category]++;
    
    emit statisticsUpdated();
}

QString Logger::generateLogFileName() const
{
    QDateTime now = QDateTime::currentDateTime();
    return QString("production_log_%1.txt").arg(now.toString("yyyyMMdd_hhmmss"));
}

void Logger::ensureLogDirectory()
{
    QDir dir(m_logDirectory);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
}
