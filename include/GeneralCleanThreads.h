#pragma once

#include <QThread>
#include <QTimer>
#include <QMutex>
#include <memory>

class ThreadManager;
class ProductionController;

class GeneralCleanThreads : public QThread {
    Q_OBJECT

public:
    explicit GeneralCleanThreads(ThreadManager* threadManager, 
                                ProductionController* productionController, 
                                QObject* parent = nullptr);
    ~GeneralCleanThreads();

    void setCleanupInterval(int intervalMs) { m_cleanupInterval = intervalMs; }
    void stopCleaning();

protected:
    void run() override;

signals:
    void cleanupCompleted(int threadsRemoved, int buffersCleared);
    void memoryCleanupCompleted(qint64 bytesFreed);

private slots:
    void performCleanup();
    void performMemoryCleanup();
    void performResourceOptimization();

private:
    ThreadManager* m_threadManager;
    ProductionController* m_productionController;
    
    QTimer* m_cleanupTimer;
    QMutex m_mutex;
    
    int m_cleanupInterval;
    bool m_stopRequested;
    
    // Cleanup statistics
    int m_totalThreadsCleaned;
    qint64 m_totalMemoryFreed;
    
    void cleanupFinishedThreads();
    void clearEmptyBuffers();
    void optimizeMemoryUsage();
    void compactLogFiles();
};
