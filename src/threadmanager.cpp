#include "threadmanager.h"
#include <QDebug>
#include <QDateTime>

ThreadManager::ThreadManager(QObject* parent)
    : QObject(parent)
    , m_monitoringTimer(nullptr)
    , m_monitoringEnabled(false)
{
    // Initialize monitoring timer
    m_monitoringTimer = new QTimer(this);
    connect(m_monitoringTimer, &QTimer::timeout, this, &ThreadManager::onMonitoringTimer);
}

ThreadManager::~ThreadManager()
{
    stopAllThreads();
    forceCleanup();
}

void ThreadManager::registerThread(QThread* thread, const QString& name, QThread::Priority priority)
{
    if (!thread) {
        return;
    }
    
    QMutexLocker locker(&m_threadsMutex);
    
    // Check if thread is already registered
    if (findThreadInfo(thread)) {
        qDebug() << "ThreadManager: Thread already registered:" << name;
        return;
    }
    
    auto info = std::make_shared<ThreadInfo>();
    info->thread = thread;
    info->name = name;
    info->startTime = QDateTime::currentMSecsSinceEpoch();
    info->priority = priority;
    info->isActive = false;
    info->status = "Registered";
    
    m_managedThreads.append(info);
    
    // Set thread priority
    thread->setPriority(priority);
    
    // Connect thread signals
    connect(thread, &QThread::started, this, &ThreadManager::onThreadStarted);
    connect(thread, &QThread::finished, this, &ThreadManager::onThreadFinished);
    
    qDebug() << QString("ThreadManager: Registered thread '%1' (Total: %2)")
                .arg(name).arg(m_managedThreads.size());
}

void ThreadManager::unregisterThread(QThread* thread)
{
    if (!thread) {
        return;
    }
    
    QMutexLocker locker(&m_threadsMutex);
    
    auto info = findThreadInfo(thread);
    if (!info) {
        return;
    }
    
    // Stop thread if it's running
    if (thread->isRunning()) {
        thread->quit();
        if (!thread->wait(3000)) {
            thread->terminate();
            thread->wait(1000);
        }
    }
    
    // Remove from list
    m_managedThreads.removeAll(info);
    
    qDebug() << QString("ThreadManager: Unregistered thread '%1'").arg(info->name);
}

void ThreadManager::startThread(const QString& name)
{
    QMutexLocker locker(&m_threadsMutex);
    
    auto info = findThreadInfo(name);
    if (!info || !info->thread) {
        qDebug() << "ThreadManager: Thread not found:" << name;
        return;
    }
    
    if (info->thread->isRunning()) {
        qDebug() << "ThreadManager: Thread already running:" << name;
        return;
    }
    
    info->thread->start();
    info->startTime = QDateTime::currentMSecsSinceEpoch();
    info->isActive = true;
    
    qDebug() << "ThreadManager: Started thread:" << name;
}

void ThreadManager::stopThread(const QString& name)
{
    QMutexLocker locker(&m_threadsMutex);
    
    auto info = findThreadInfo(name);
    if (!info || !info->thread) {
        return;
    }
    
    if (!info->thread->isRunning()) {
        return;
    }
    
    info->thread->quit();
    if (!info->thread->wait(5000)) {
        qDebug() << "ThreadManager: Force terminating thread:" << name;
        info->thread->terminate();
        info->thread->wait(2000);
    }
    
    info->isActive = false;
    
    qDebug() << "ThreadManager: Stopped thread:" << name;
}

void ThreadManager::pauseThread(const QString& name)
{
    // Note: Qt doesn't have a built-in pause mechanism for threads
    // This would need to be implemented in the thread's run() method
    // using condition variables or similar synchronization primitives
    
    qDebug() << "ThreadManager: Pause requested for thread:" << name;
    // Threads need to implement pause/resume logic internally
}

void ThreadManager::resumeThread(const QString& name)
{
    // Note: Resume would work with the thread's internal pause/resume logic
    qDebug() << "ThreadManager: Resume requested for thread:" << name;
}

void ThreadManager::startAllThreads()
{
    QMutexLocker locker(&m_threadsMutex);
    
    for (auto& info : m_managedThreads) {
        if (info->thread && !info->thread->isRunning()) {
            info->thread->start();
            info->startTime = QDateTime::currentMSecsSinceEpoch();
            info->isActive = true;
        }
    }
    
    qDebug() << "ThreadManager: Started all threads";
}

void ThreadManager::stopAllThreads()
{
    QMutexLocker locker(&m_threadsMutex);
    
    // First, request all threads to quit
    for (auto& info : m_managedThreads) {
        if (info->thread && info->thread->isRunning()) {
            info->thread->quit();
        }
    }
    
    // Then wait for threads to finish
    for (auto& info : m_managedThreads) {
        if (info->thread && info->thread->isRunning()) {
            if (!info->thread->wait(3000)) {
                qDebug() << "ThreadManager: Force terminating thread:" << info->name;
                info->thread->terminate();
                info->thread->wait(1000);
            }
        }
        info->isActive = false;
    }
    
    qDebug() << "ThreadManager: Stopped all threads";
}

void ThreadManager::pauseAllThreads()
{
    qDebug() << "ThreadManager: Pause requested for all threads";
    // Individual threads need to implement pause logic
}

void ThreadManager::resumeAllThreads()
{
    qDebug() << "ThreadManager: Resume requested for all threads";
    // Individual threads need to implement resume logic
}

void ThreadManager::enableMonitoring(bool enable)
{
    m_monitoringEnabled = enable;
    
    if (enable) {
        m_monitoringTimer->start(1000); // Default 1 second interval
        qDebug() << "ThreadManager: Monitoring enabled";
    } else {
        m_monitoringTimer->stop();
        qDebug() << "ThreadManager: Monitoring disabled";
    }
}

void ThreadManager::setMonitoringInterval(int intervalMs)
{
    if (m_monitoringTimer) {
        m_monitoringTimer->setInterval(intervalMs);
    }
}

QList<ThreadInfo> ThreadManager::getThreadInfo() const
{
    QMutexLocker locker(&m_threadsMutex);
    
    QList<ThreadInfo> infoList;
    for (const auto& info : m_managedThreads) {
        ThreadInfo copy = *info; // Copy the data
        infoList.append(copy);
    }
    
    return infoList;
}

int ThreadManager::getActiveThreadCount() const
{
    QMutexLocker locker(&m_threadsMutex);
    
    int count = 0;
    for (const auto& info : m_managedThreads) {
        if (info->thread && info->thread->isRunning()) {
            count++;
        }
    }
    
    return count;
}

int ThreadManager::getTotalThreadCount() const
{
    QMutexLocker locker(&m_threadsMutex);
    return m_managedThreads.size();
}

void ThreadManager::setThreadPriority(const QString& name, QThread::Priority priority)
{
    QMutexLocker locker(&m_threadsMutex);
    
    auto info = findThreadInfo(name);
    if (info && info->thread) {
        info->thread->setPriority(priority);
        info->priority = priority;
    }
}

QThread::Priority ThreadManager::getThreadPriority(const QString& name) const
{
    QMutexLocker locker(&m_threadsMutex);
    
    auto info = findThreadInfo(name);
    if (info) {
        return info->priority;
    }
    
    return QThread::NormalPriority;
}

void ThreadManager::cleanupFinishedThreads()
{
    QMutexLocker locker(&m_threadsMutex);
    
    auto it = m_managedThreads.begin();
    while (it != m_managedThreads.end()) {
        if ((*it)->thread && (*it)->thread->isFinished()) {
            qDebug() << "ThreadManager: Cleaning up finished thread:" << (*it)->name;
            it = m_managedThreads.erase(it);
        } else {
            ++it;
        }
    }
}

void ThreadManager::forceCleanup()
{
    stopAllThreads();
    
    QMutexLocker locker(&m_threadsMutex);
    m_managedThreads.clear();
    
    qDebug() << "ThreadManager: Force cleanup completed";
}

void ThreadManager::onMonitoringTimer()
{
    if (!m_monitoringEnabled) {
        return;
    }
    
    // Update thread status information
    QMutexLocker locker(&m_threadsMutex);
    
    for (auto& info : m_managedThreads) {
        if (info->thread) {
            updateThreadStatus(info);
        }
    }
    
    emit monitoringUpdate();
}

void ThreadManager::onThreadFinished()
{
    QThread* thread = qobject_cast<QThread*>(sender());
    if (!thread) {
        return;
    }
    
    QMutexLocker locker(&m_threadsMutex);
    
    auto info = findThreadInfo(thread);
    if (info) {
        info->isActive = false;
        info->status = "Finished";
        emit threadFinished(info->name);
    }
}

void ThreadManager::onThreadStarted()
{
    QThread* thread = qobject_cast<QThread*>(sender());
    if (!thread) {
        return;
    }
    
    QMutexLocker locker(&m_threadsMutex);
    
    auto info = findThreadInfo(thread);
    if (info) {
        info->isActive = true;
        info->startTime = QDateTime::currentMSecsSinceEpoch();
        info->status = "Running";
        emit threadStarted(info->name);
    }
}

std::shared_ptr<ThreadInfo> ThreadManager::findThreadInfo(const QString& name) const
{
    for (const auto& info : m_managedThreads) {
        if (info->name == name) {
            return info;
        }
    }
    return nullptr;
}

std::shared_ptr<ThreadInfo> ThreadManager::findThreadInfo(QThread* thread) const
{
    for (const auto& info : m_managedThreads) {
        if (info->thread == thread) {
            return info;
        }
    }
    return nullptr;
}

void ThreadManager::updateThreadStatus(std::shared_ptr<ThreadInfo> info)
{
    if (!info || !info->thread) {
        return;
    }
    
    info->status = getThreadStatusString(info->thread->state());
    info->isActive = info->thread->isRunning();
}

QString ThreadManager::getThreadStatusString(QThread::State state) const
{
    switch (state) {
    case QThread::NotRunning:
        return "Not Running";
    case QThread::Running:
        return "Running";
    case QThread::Terminating:
        return "Terminating";
    default:
        return "Unknown";
    }
}
