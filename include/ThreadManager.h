#pragma once

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QMap>
#include <QTimer>
#include <memory>
#include "Station.h"

struct ThreadInfo {
    QThread* thread;
    QString name;
    QDateTime startTime;
    bool isActive;
    
    ThreadInfo(QThread* t, const QString& n) 
        : thread(t), name(n), startTime(QDateTime::currentDateTime()), isActive(true) {}
};

class ThreadManager : public QObject {
    Q_OBJECT

public:
    explicit ThreadManager(QObject* parent = nullptr);
    ~ThreadManager();

    // Thread management
    void registerThread(QThread* thread, const QString& name);
    void unregisterThread(QThread* thread);
    void startAllThreads();
    void stopAllThreads();
    void pauseAllThreads();
    void resumeAllThreads();
    
    // Individual thread control
    bool startThread(const QString& name);
    bool stopThread(const QString& name);
    bool pauseThread(const QString& name);
    bool resumeThread(const QString& name);
    
    // Monitoring
    QStringList getActiveThreads() const;
    QStringList getAllThreads() const;
    int getThreadCount() const;
    bool isThreadActive(const QString& name) const;
    
    // Statistics
    QMap<QString, QDateTime> getThreadStartTimes() const;
    QMap<QString, qint64> getThreadUptime() const;
    
    // Cleanup and maintenance
    void cleanupFinishedThreads();
    void forceTerminateAll(int timeoutMs = 5000);

signals:
    void threadStarted(const QString& threadName);
    void threadFinished(const QString& threadName);
    void threadCountChanged(int count);
    void allThreadsStopped();

private slots:
    void onThreadFinished();
    void performMaintenance();

private:
    mutable QMutex m_mutex;
    QMap<QThread*, std::unique_ptr<ThreadInfo>> m_threads;
    QMap<QString, QThread*> m_threadsByName;
    QTimer* m_maintenanceTimer;
    
    void updateThreadCount();
};
