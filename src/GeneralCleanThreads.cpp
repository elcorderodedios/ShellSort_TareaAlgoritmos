#include "GeneralCleanThreads.h"
#include "ThreadManager.h"
#include "ProductionController.h"
#include "Logger.h"
#include <QMutexLocker>
#include <QDebug>

GeneralCleanThreads::GeneralCleanThreads(ThreadManager* threadManager, 
                                        ProductionController* productionController,
                                        QObject* parent)
    : QThread(parent), m_threadManager(threadManager), 
      m_productionController(productionController),
      m_cleanupInterval(30000), m_stopRequested(false),
      m_totalThreadsCleaned(0), m_totalMemoryFreed(0) {
    
    // Create cleanup timer
    m_cleanupTimer = new QTimer();
    m_cleanupTimer->setInterval(m_cleanupInterval);
    m_cleanupTimer->moveToThread(this);
    
    connect(m_cleanupTimer, &QTimer::timeout, this, &GeneralCleanThreads::performCleanup);
}

GeneralCleanThreads::~GeneralCleanThreads() {
    stopCleaning();
    wait(); // Wait for thread to finish
    
    if (m_cleanupTimer) {
        delete m_cleanupTimer;
    }
}

void GeneralCleanThreads::stopCleaning() {
    QMutexLocker locker(&m_mutex);
    m_stopRequested = true;
    
    if (m_cleanupTimer) {
        m_cleanupTimer->stop();
    }
    
    quit();
}

void GeneralCleanThreads::run() {
    QMutexLocker locker(&m_mutex);
    
    Logger::instance()->info("CLEANUP", "General cleanup thread started");
    
    if (m_cleanupTimer) {
        m_cleanupTimer->start();
    }
    
    locker.unlock();
    
    // Start the event loop
    exec();
    
    Logger::instance()->info("CLEANUP", "General cleanup thread stopped");
}

void GeneralCleanThreads::performCleanup() {
    if (m_stopRequested) return;
    
    QMutexLocker locker(&m_mutex);
    
    Logger::instance()->debug("CLEANUP", "Starting general cleanup cycle");
    
    int initialThreads = 0;
    int finalThreads = 0;
    
    if (m_threadManager) {
        initialThreads = m_threadManager->getThreadCount();
        cleanupFinishedThreads();
        finalThreads = m_threadManager->getThreadCount();
    }
    
    clearEmptyBuffers();
    performMemoryCleanup();
    performResourceOptimization();
    
    int threadsRemoved = initialThreads - finalThreads;
    m_totalThreadsCleaned += threadsRemoved;
    
    emit cleanupCompleted(threadsRemoved, 0); // Buffer count would be implemented
    
    Logger::instance()->debug("CLEANUP", 
                            QString("Cleanup completed: %1 threads removed, total cleaned: %2")
                            .arg(threadsRemoved).arg(m_totalThreadsCleaned));
}

void GeneralCleanThreads::performMemoryCleanup() {
    if (!m_productionController) return;
    
    // Estimate memory before cleanup
    qint64 memoryBefore = 0; // Would implement actual memory measurement
    
    // Perform memory optimization
    optimizeMemoryUsage();
    compactLogFiles();
    
    // Estimate memory after cleanup
    qint64 memoryAfter = 0; // Would implement actual memory measurement
    qint64 memoryFreed = memoryBefore - memoryAfter;
    
    if (memoryFreed > 0) {
        m_totalMemoryFreed += memoryFreed;
        emit memoryCleanupCompleted(memoryFreed);
        
        Logger::instance()->debug("CLEANUP", 
                                QString("Memory cleanup: %1 bytes freed, total: %2 bytes")
                                .arg(memoryFreed).arg(m_totalMemoryFreed));
    }
}

void GeneralCleanThreads::performResourceOptimization() {
    // Optimize various resources
    
    // 1. Garbage collection hint for Qt
    // This would trigger Qt's internal cleanup mechanisms
    
    // 2. Optimize buffer sizes based on current usage
    if (m_productionController) {
        QMap<QString, int> bufferCounts = m_productionController->getBufferCounts();
        QMap<QString, int> bufferSizes = m_productionController->getBufferSizes();
        
        // Check if buffers are consistently under-utilized
        for (auto it = bufferCounts.begin(); it != bufferCounts.end(); ++it) {
            const QString& bufferName = it.key();
            int currentCount = it.value();
            int maxSize = bufferSizes.value(bufferName, 10);
            
            // If buffer is consistently less than 25% full, consider optimizing
            if (currentCount < maxSize * 0.25) {
                Logger::instance()->debug("CLEANUP", 
                                        QString("Buffer %1 is underutilized: %2/%3")
                                        .arg(bufferName).arg(currentCount).arg(maxSize));
            }
        }
    }
    
    // 3. Clean up temporary files or cache
    // Implementation would go here
    
    Logger::instance()->debug("CLEANUP", "Resource optimization completed");
}

void GeneralCleanThreads::cleanupFinishedThreads() {
    if (!m_threadManager) return;
    
    // Delegate to ThreadManager's cleanup functionality
    m_threadManager->cleanupFinishedThreads();
}

void GeneralCleanThreads::clearEmptyBuffers() {
    // This would clear buffers that are empty and haven't been used recently
    // Implementation depends on Buffer class having usage tracking
    
    Logger::instance()->debug("CLEANUP", "Checking for empty buffers to clear");
    
    // For now, just log that we checked
    // In a full implementation, we would:
    // 1. Check each buffer's usage statistics
    // 2. Clear buffers that haven't been used recently
    // 3. Optimize buffer memory allocation
}

void GeneralCleanThreads::optimizeMemoryUsage() {
    // Perform memory optimization tasks
    
    // 1. Clear cached data that's no longer needed
    // 2. Compact data structures
    // 3. Force garbage collection where applicable
    
    Logger::instance()->debug("CLEANUP", "Optimizing memory usage");
    
    // Example: Clear log entries older than a certain threshold
    Logger* logger = Logger::instance();
    // logger->clearOldLogs(QDateTime::currentDateTime().addDays(-7));
    
    // Example: Compact station statistics
    // This would involve removing old statistical data points
}

void GeneralCleanThreads::compactLogFiles() {
    // Compact log files to prevent them from growing too large
    
    Logger::instance()->debug("CLEANUP", "Compacting log files");
    
    // Implementation would:
    // 1. Check log file sizes
    // 2. Archive old logs
    // 3. Compress archived logs
    // 4. Remove very old archived logs
    
    // For now, just save current logs (which might trigger internal cleanup)
    Logger::instance()->saveLogs();
}

#include "GeneralCleanThreads.moc"
