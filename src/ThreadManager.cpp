#include "ThreadManager.h"
#include <QMutexLocker>
#include <QDebug>
#include <QApplication>

ThreadManager::ThreadManager(QObject* parent)
    : QObject(parent), m_maintenanceTimer(new QTimer(this)) {
    
    // Set up maintenance timer to clean up finished threads periodically
    m_maintenanceTimer->setInterval(5000); // 5 seconds
    connect(m_maintenanceTimer, &QTimer::timeout, this, &ThreadManager::performMaintenance);
    m_maintenanceTimer->start();
}

ThreadManager::~ThreadManager() {
    forceTerminateAll();
}

void ThreadManager::registerThread(QThread* thread, const QString& name) {
    if (!thread) return;
    
    QMutexLocker locker(&m_mutex);
    
    // Check if thread is already registered
    if (m_threads.contains(thread)) {
        qWarning() << "Thread already registered:" << name;
        return;
    }
    
    // Check if name is already used
    if (m_threadsByName.contains(name)) {
        qWarning() << "Thread name already used:" << name;
        return;
    }
    
    auto threadInfo = std::make_unique<ThreadInfo>(thread, name);
    m_threads[thread] = std::move(threadInfo);
    m_threadsByName[name] = thread;
    
    // Connect signals
    connect(thread, &QThread::finished, this, &ThreadManager::onThreadFinished);
    
    qDebug() << "Thread registered:" << name;
    updateThreadCount();
}

void ThreadManager::unregisterThread(QThread* thread) {
    if (!thread) return;
    
    QMutexLocker locker(&m_mutex);
    
    auto it = m_threads.find(thread);
    if (it == m_threads.end()) return;
    
    QString name = it->second->name;
    m_threadsByName.remove(name);
    m_threads.erase(it);
    
    thread->disconnect(this);
    
    qDebug() << "Thread unregistered:" << name;
    updateThreadCount();
}

void ThreadManager::startAllThreads() {
    QMutexLocker locker(&m_mutex);
    
    qDebug() << "Starting all threads...";
    
    for (auto& [thread, info] : m_threads) {
        if (!thread->isRunning()) {
            thread->start();
            info->startTime = QDateTime::currentDateTime();
            info->isActive = true;
            emit threadStarted(info->name);
        }
    }
}

void ThreadManager::stopAllThreads() {
    QMutexLocker locker(&m_mutex);
    
    qDebug() << "Stopping all threads...";
    
    // Request all threads to quit
    for (auto& [thread, info] : m_threads) {
        if (thread->isRunning()) {
            thread->quit();
            info->isActive = false;
        }
    }
    
    locker.unlock();
    
    // Wait for all threads to finish
    locker.relock();
    for (auto& [thread, info] : m_threads) {
        locker.unlock();
        if (thread->isRunning()) {
            if (!thread->wait(3000)) { // 3 second timeout
                qWarning() << "Thread" << info->name << "did not stop gracefully, terminating...";
                thread->terminate();
                thread->wait(1000);
            }
        }
        locker.relock();
    }
    
    emit allThreadsStopped();
}

void ThreadManager::pauseAllThreads() {
    QMutexLocker locker(&m_mutex);
    
    qDebug() << "Pausing all station threads...";
    
    for (auto& [thread, info] : m_threads) {
        Station* station = qobject_cast<Station*>(thread);
        if (station && station->isRunning()) {
            station->pauseStation();
        }
    }
}

void ThreadManager::resumeAllThreads() {
    QMutexLocker locker(&m_mutex);
    
    qDebug() << "Resuming all station threads...";
    
    for (auto& [thread, info] : m_threads) {
        Station* station = qobject_cast<Station*>(thread);
        if (station && station->isRunning()) {
            station->resumeStation();
        }
    }
}

bool ThreadManager::startThread(const QString& name) {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_threadsByName.find(name);
    if (it == m_threadsByName.end()) return false;
    
    QThread* thread = it.value();
    if (!thread->isRunning()) {
        thread->start();
        m_threads[thread]->startTime = QDateTime::currentDateTime();
        m_threads[thread]->isActive = true;
        emit threadStarted(name);
        return true;
    }
    
    return false;
}

bool ThreadManager::stopThread(const QString& name) {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_threadsByName.find(name);
    if (it == m_threadsByName.end()) return false;
    
    QThread* thread = it.value();
    if (thread->isRunning()) {
        thread->quit();
        m_threads[thread]->isActive = false;
        
        locker.unlock();
        if (!thread->wait(3000)) {
            thread->terminate();
            thread->wait(1000);
        }
        return true;
    }
    
    return false;
}

bool ThreadManager::pauseThread(const QString& name) {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_threadsByName.find(name);
    if (it == m_threadsByName.end()) return false;
    
    Station* station = qobject_cast<Station*>(it.value());
    if (station && station->isRunning()) {
        station->pauseStation();
        return true;
    }
    
    return false;
}

bool ThreadManager::resumeThread(const QString& name) {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_threadsByName.find(name);
    if (it == m_threadsByName.end()) return false;
    
    Station* station = qobject_cast<Station*>(it.value());
    if (station && station->isRunning()) {
        station->resumeStation();
        return true;
    }
    
    return false;
}

QStringList ThreadManager::getActiveThreads() const {
    QMutexLocker locker(&m_mutex);
    
    QStringList activeThreads;
    for (const auto& [thread, info] : m_threads) {
        if (thread->isRunning()) {
            activeThreads.append(info->name);
        }
    }
    
    return activeThreads;
}

QStringList ThreadManager::getAllThreads() const {
    QMutexLocker locker(&m_mutex);
    
    QStringList allThreads;
    for (const auto& [thread, info] : m_threads) {
        allThreads.append(info->name);
    }
    
    return allThreads;
}

int ThreadManager::getThreadCount() const {
    QMutexLocker locker(&m_mutex);
    return m_threads.size();
}

bool ThreadManager::isThreadActive(const QString& name) const {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_threadsByName.find(name);
    if (it == m_threadsByName.end()) return false;
    
    return it.value()->isRunning();
}

QMap<QString, QDateTime> ThreadManager::getThreadStartTimes() const {
    QMutexLocker locker(&m_mutex);
    
    QMap<QString, QDateTime> startTimes;
    for (const auto& [thread, info] : m_threads) {
        startTimes[info->name] = info->startTime;
    }
    
    return startTimes;
}

QMap<QString, qint64> ThreadManager::getThreadUptime() const {
    QMutexLocker locker(&m_mutex);
    
    QMap<QString, qint64> uptimes;
    QDateTime now = QDateTime::currentDateTime();
    
    for (const auto& [thread, info] : m_threads) {
        if (thread->isRunning()) {
            uptimes[info->name] = info->startTime.msecsTo(now);
        } else {
            uptimes[info->name] = 0;
        }
    }
    
    return uptimes;
}

void ThreadManager::cleanupFinishedThreads() {
    QMutexLocker locker(&m_mutex);
    
    QList<QThread*> toRemove;
    
    for (auto& [thread, info] : m_threads) {
        if (!thread->isRunning() && thread->isFinished()) {
            toRemove.append(thread);
        }
    }
    
    for (QThread* thread : toRemove) {
        QString name = m_threads[thread]->name;
        m_threadsByName.remove(name);
        m_threads.erase(m_threads.find(thread));
        qDebug() << "Cleaned up finished thread:" << name;
    }
    
    if (!toRemove.isEmpty()) {
        updateThreadCount();
    }
}

void ThreadManager::forceTerminateAll(int timeoutMs) {
    QMutexLocker locker(&m_mutex);
    
    qDebug() << "Force terminating all threads...";
    
    // First, try to quit gracefully
    for (auto& [thread, info] : m_threads) {
        if (thread->isRunning()) {
            thread->quit();
        }
    }
    
    locker.unlock();
    
    // Wait for graceful shutdown
    QElapsedTimer timer;
    timer.start();
    
    locker.relock();
    while (timer.elapsed() < timeoutMs) {
        bool anyRunning = false;
        for (auto& [thread, info] : m_threads) {
            if (thread->isRunning()) {
                anyRunning = true;
                break;
            }
        }
        
        if (!anyRunning) break;
        
        locker.unlock();
        QThread::msleep(100);
        locker.relock();
    }
    
    // Force terminate remaining threads
    for (auto& [thread, info] : m_threads) {
        if (thread->isRunning()) {
            qWarning() << "Force terminating thread:" << info->name;
            thread->terminate();
            locker.unlock();
            thread->wait(1000);
            locker.relock();
        }
    }
}

void ThreadManager::onThreadFinished() {
    QThread* thread = qobject_cast<QThread*>(sender());
    if (!thread) return;
    
    QMutexLocker locker(&m_mutex);
    
    auto it = m_threads.find(thread);
    if (it != m_threads.end()) {
        emit threadFinished(it->second->name);
    }
}

void ThreadManager::performMaintenance() {
    cleanupFinishedThreads();
}

void ThreadManager::updateThreadCount() {
    emit threadCountChanged(m_threads.size());
}

#include "ThreadManager.moc"
