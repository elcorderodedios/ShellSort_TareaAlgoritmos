#pragma once

#include <QThread>
#include <QTimer>
#include <QMutex>
#include <QQueue>
#include <QTextStream>
#include <QFile>
#include "Logger.h"

class ProductionController;

class GeneralLogs : public QThread {
    Q_OBJECT

public:
    explicit GeneralLogs(ProductionController* productionController, QObject* parent = nullptr);
    ~GeneralLogs();

    void setLogInterval(int intervalMs) { m_logInterval = intervalMs; }
    void setMaxLogEntries(int maxEntries) { m_maxLogEntries = maxEntries; }
    void enableRealTimeLogging(bool enabled) { m_realTimeLogging = enabled; }
    void stopLogging();

protected:
    void run() override;

signals:
    void logEntryGenerated(const QString& entry);
    void logFileRotated(const QString& oldFile, const QString& newFile);

private slots:
    void performLogging();
    void onLogEntryAdded(const LogEntry& entry);

private:
    ProductionController* m_productionController;
    Logger* m_logger;
    
    QTimer* m_logTimer;
    QMutex m_mutex;
    
    int m_logInterval;
    int m_maxLogEntries;
    bool m_realTimeLogging;
    bool m_stopRequested;
    
    // Log management
    QString m_currentLogFile;
    QQueue<QString> m_pendingLogs;
    qint64 m_maxLogFileSize;
    int m_logFileRotationCount;
    
    // Statistics
    int m_totalLogEntries;
    qint64 m_totalLogSize;
    
    void logProductionStatistics();
    void logStationMetrics();
    void logBufferStatus();
    void logThreadStatus();
    void logSystemMetrics();
    void logPerformanceData();
    
    void rotateLogFile();
    void writeLogEntry(const QString& entry);
    QString generateLogFileName() const;
    void archiveOldLogs();
};
