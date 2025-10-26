#ifndef THREADMANAGER_H
#define THREADMANAGER_H

#include <QObject>
#include <QThread>
#include <QTimer>
#include <QMutex>
#include <QList>
#include <QMap>
#include <memory>

struct ThreadInfo {
    QThread* thread;
    QString name;
    qint64 startTime;
    QThread::Priority priority;
    bool isActive;
    QString status;
};

class ThreadManager : public QObject
{
    Q_OBJECT

private:
    QList<std::shared_ptr<ThreadInfo>> m_managedThreads;
    QTimer* m_monitoringTimer;
    mutable QMutex m_threadsMutex;
    bool m_monitoringEnabled;

public:
    explicit ThreadManager(QObject* parent = nullptr);
    ~ThreadManager();

    // Thread management
    void registerThread(QThread* thread, const QString& name, QThread::Priority priority = QThread::NormalPriority);
    void unregisterThread(QThread* thread);
    void startThread(const QString& name);
    void stopThread(const QString& name);
    void pauseThread(const QString& name);
    void resumeThread(const QString& name);
    
    // Bulk operations
    void startAllThreads();
    void stopAllThreads();
    void pauseAllThreads();
    void resumeAllThreads();
    
    // Monitoring
    void enableMonitoring(bool enable = true);
    void setMonitoringInterval(int intervalMs = 1000);
    QList<ThreadInfo> getThreadInfo() const;
    int getActiveThreadCount() const;
    int getTotalThreadCount() const;
    
    // Thread priorities
    void setThreadPriority(const QString& name, QThread::Priority priority);
    QThread::Priority getThreadPriority(const QString& name) const;
    
    // Cleanup
    void cleanupFinishedThreads();
    void forceCleanup();

signals:
    void threadStarted(const QString& name);
    void threadFinished(const QString& name);
    void threadError(const QString& name, const QString& error);
    void monitoringUpdate();

private slots:
    void onMonitoringTimer();
    void onThreadFinished();
    void onThreadStarted();

private:
    std::shared_ptr<ThreadInfo> findThreadInfo(const QString& name) const;
    std::shared_ptr<ThreadInfo> findThreadInfo(QThread* thread) const;
    void updateThreadStatus(std::shared_ptr<ThreadInfo> info);
    QString getThreadStatusString(QThread::State state) const;
};

#endif // THREADMANAGER_H
