#pragma once

#include <QObject>
#include <QTextStream>
#include <QFile>
#include <QMutex>
#include <QDateTime>
#include <QQueue>

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

struct LogEntry {
    QDateTime timestamp;
    LogLevel level;
    QString category;
    QString message;
    
    LogEntry(LogLevel lvl, const QString& cat, const QString& msg)
        : timestamp(QDateTime::currentDateTime()), level(lvl), category(cat), message(msg) {}
};

class Logger : public QObject {
    Q_OBJECT

public:
    static Logger* instance();
    
    void setLogFile(const QString& filename);
    void setMaxEntries(int maxEntries) { m_maxEntries = maxEntries; }
    void setLogLevel(LogLevel minLevel) { m_minLogLevel = minLevel; }
    
    // Logging methods
    void debug(const QString& category, const QString& message);
    void info(const QString& category, const QString& message);
    void warning(const QString& category, const QString& message);
    void error(const QString& category, const QString& message);
    void critical(const QString& category, const QString& message);
    
    // General log method
    void log(LogLevel level, const QString& category, const QString& message);
    
    // Metrics and statistics logging
    void logMetric(const QString& stationName, const QString& metric, double value);
    void logProductionEvent(const QString& event, int productId, const QString& details = "");
    void logPerformanceData(const QString& component, const QString& data);
    
    // Retrieve logs
    QList<LogEntry> getRecentLogs(int count = 100) const;
    QList<LogEntry> getLogsByCategory(const QString& category, int count = 100) const;
    QList<LogEntry> getLogsByLevel(LogLevel level, int count = 100) const;
    
    // Clear logs
    void clearLogs();
    
    // Save/Load logs
    void saveLogs();
    void loadLogs();

signals:
    void logEntryAdded(const LogEntry& entry);

private:
    Logger(QObject* parent = nullptr);
    ~Logger();
    
    static Logger* s_instance;
    
    void writeToFile(const LogEntry& entry);
    QString formatLogEntry(const LogEntry& entry) const;
    QString logLevelToString(LogLevel level) const;
    
    mutable QMutex m_mutex;
    QQueue<LogEntry> m_logEntries;
    QString m_logFileName;
    QFile m_logFile;
    QTextStream m_logStream;
    
    int m_maxEntries;
    LogLevel m_minLogLevel;
};
