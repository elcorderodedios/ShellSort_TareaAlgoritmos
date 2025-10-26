#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QQueue>
#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <QJsonObject>
#include <QJsonArray>

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

struct LogEntry {
    qint64 timestamp;
    LogLevel level;
    QString category;
    QString message;
    QJsonObject metadata;
};

class Logger : public QThread
{
    Q_OBJECT

private:
    QQueue<LogEntry> m_logQueue;
    mutable QMutex m_queueMutex;
    QFile m_logFile;
    QTextStream m_logStream;
    QTimer* m_flushTimer;
    bool m_stopRequested;
    bool m_consoleOutput;
    LogLevel m_minimumLevel;
    QString m_logDirectory;
    
    // Statistics
    QMap<LogLevel, int> m_logCounts;
    QMap<QString, int> m_categoryCounts;
    qint64 m_sessionStartTime;

public:
    explicit Logger(const QString& logDirectory = "logs", QObject* parent = nullptr);
    ~Logger();

    // Logging methods
    void debug(const QString& message, const QString& category = "General", const QJsonObject& metadata = QJsonObject());
    void info(const QString& message, const QString& category = "General", const QJsonObject& metadata = QJsonObject());
    void warning(const QString& message, const QString& category = "General", const QJsonObject& metadata = QJsonObject());
    void error(const QString& message, const QString& category = "General", const QJsonObject& metadata = QJsonObject());
    void critical(const QString& message, const QString& category = "General", const QJsonObject& metadata = QJsonObject());
    
    // Generic log method
    void log(LogLevel level, const QString& message, const QString& category = "General", const QJsonObject& metadata = QJsonObject());
    
    // Configuration
    void setMinimumLevel(LogLevel level);
    void setConsoleOutput(bool enabled);
    void setFlushInterval(int milliseconds);
    
    // Statistics and metrics
    QJsonObject getStatistics() const;
    void resetStatistics();
    int getLogCount(LogLevel level) const;
    int getCategoryCount(const QString& category) const;
    
    // File operations
    void rotateLogFile();
    void clearLogFile();
    QString getCurrentLogFile() const;
    
    // Thread control
    void run() override;
    void stopLogging();

signals:
    void logEntryAdded(LogLevel level, const QString& message);
    void statisticsUpdated();
    void logFileRotated(const QString& newFile);

private slots:
    void flushLogs();

private:
    void addLogEntry(const LogEntry& entry);
    void writeLogEntry(const LogEntry& entry);
    void setupLogFile();
    QString levelToString(LogLevel level) const;
    QString formatLogEntry(const LogEntry& entry) const;
    void updateStatistics(const LogEntry& entry);
    QString generateLogFileName() const;
    void ensureLogDirectory();
};

// Convenience macros for logging
#define LOG_DEBUG(message, category) Logger::instance().debug(message, category)
#define LOG_INFO(message, category) Logger::instance().info(message, category)
#define LOG_WARNING(message, category) Logger::instance().warning(message, category)
#define LOG_ERROR(message, category) Logger::instance().error(message, category)
#define LOG_CRITICAL(message, category) Logger::instance().critical(message, category)

#endif // LOGGER_H
