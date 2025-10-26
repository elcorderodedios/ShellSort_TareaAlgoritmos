#include "station.h"
#include <QMutexLocker>
#include <QDebug>
#include <QThread>

Station::Station(const QString& name, 
                std::shared_ptr<Buffer> inputBuffer,
                std::shared_ptr<Buffer> outputBuffer,
                int processingTimeMs,
                QObject* parent)
    : QThread(parent)
    , m_name(name)
    , m_state(StationState::IDLE)
    , m_inputBuffer(inputBuffer)
    , m_outputBuffer(outputBuffer)
    , m_pauseRequested(false)
    , m_stopRequested(false)
    , m_processedCount(0)
    , m_errorCount(0)
    , m_processingTimeMs(processingTimeMs)
    , m_totalProcessingTime(0)
    , m_heartbeatTimer(nullptr)
{
    initializeTimer();
}

Station::~Station()
{
    stopStation();
    cleanupTimer();
}

void Station::run()
{
    setState(StationState::WORKING);
    
    while (!m_stopRequested) {
        // Check for pause request
        if (checkPauseRequested()) {
            continue;
        }
        
        // Get product from input buffer
        auto product = m_inputBuffer->dequeue(100); // 100ms timeout
        
        if (!product) {
            // Timeout or no product available
            if (m_stopRequested) {
                break;
            }
            continue;
        }
        
        if (m_stopRequested) {
            // Put product back if we're stopping
            m_inputBuffer->tryEnqueue(product);
            break;
        }
        
        // Update product station
        product->setCurrentStation(m_name);
        
        // Process the product
        qint64 startTime = QDateTime::currentMSecsSinceEpoch();
        bool success = false;
        
        try {
            success = processProduct(product);
        } catch (const std::exception& e) {
            handleError(QString("Exception in processing: %1").arg(e.what()));
            success = false;
        }
        
        qint64 processingTime = QDateTime::currentMSecsSinceEpoch() - startTime;
        
        if (success) {
            // Submit product to output buffer
            submitProduct(product);
            m_processedCount++;
            updateStatistics(processingTime);
            emit productProcessed(product->getId());
        } else {
            m_errorCount++;
            handleError(QString("Failed to process product %1").arg(product->getId()));
        }
        
        // Check if we should stop
        if (m_stopRequested) {
            break;
        }
    }
    
    setState(StationState::STOPPED);
}

void Station::startStation()
{
    if (!isRunning()) {
        m_stopRequested = false;
        m_pauseRequested = false;
        start();
    }
}

void Station::pauseStation()
{
    QMutexLocker locker(&m_stateMutex);
    m_pauseRequested = true;
    setState(StationState::PAUSED);
    onPaused();
}

void Station::resumeStation()
{
    QMutexLocker locker(&m_stateMutex);
    m_pauseRequested = false;
    m_pauseCondition.wakeAll();
    setState(StationState::WORKING);
    onResumed();
}

void Station::stopStation()
{
    m_stopRequested = true;
    
    // Wake up any waiting threads
    {
        QMutexLocker locker(&m_stateMutex);
        m_pauseCondition.wakeAll();
    }
    
    // Wait for thread to finish
    if (isRunning()) {
        wait(5000); // Wait up to 5 seconds
        if (isRunning()) {
            terminate(); // Force termination if needed
            wait(1000);
        }
    }
    
    setState(StationState::STOPPED);
}

StationState Station::getState() const
{
    QMutexLocker locker(&m_stateMutex);
    return m_state;
}

int Station::getProcessedCount() const
{
    return m_processedCount;
}

int Station::getErrorCount() const
{
    return m_errorCount;
}

double Station::getEfficiency() const
{
    int total = m_processedCount + m_errorCount;
    if (total == 0) {
        return 0.0;
    }
    return static_cast<double>(m_processedCount) / total * 100.0;
}

qint64 Station::getAverageProcessingTime() const
{
    if (m_processedCount == 0) {
        return 0;
    }
    return m_totalProcessingTime / m_processedCount;
}

void Station::setInputBuffer(std::shared_ptr<Buffer> buffer)
{
    m_inputBuffer = buffer;
}

void Station::setOutputBuffer(std::shared_ptr<Buffer> buffer)
{
    m_outputBuffer = buffer;
}

void Station::submitProduct(std::shared_ptr<Product> product)
{
    if (!product || !m_outputBuffer) {
        return;
    }
    
    // Advance product state
    product->advanceState();
    
    // Submit to output buffer
    m_outputBuffer->enqueue(product);
}

void Station::handleError(const QString& error)
{
    qDebug() << QString("Station [%1] Error: %2").arg(m_name).arg(error);
    setState(StationState::ERROR);
    emit errorOccurred(error);
    
    // Reset to working state after error
    QThread::msleep(100);
    setState(StationState::WORKING);
}

void Station::onPaused()
{
    // Default implementation - can be overridden by subclasses
}

void Station::onResumed()
{
    // Default implementation - can be overridden by subclasses
}

void Station::setState(StationState newState)
{
    QMutexLocker locker(&m_stateMutex);
    if (m_state != newState) {
        m_state = newState;
        emit stateChanged(newState);
    }
}

bool Station::checkPauseRequested()
{
    QMutexLocker locker(&m_stateMutex);
    if (m_pauseRequested) {
        setState(StationState::PAUSED);
        while (m_pauseRequested && !m_stopRequested) {
            m_pauseCondition.wait(&m_stateMutex);
        }
        if (!m_stopRequested) {
            setState(StationState::WORKING);
        }
        return m_stopRequested;
    }
    return false;
}

bool Station::checkStopRequested()
{
    return m_stopRequested;
}

void Station::simulateProcessing()
{
    // Simulate processing time
    if (m_processingTimeMs > 0) {
        QThread::msleep(m_processingTimeMs);
    }
}

void Station::updateStatistics(qint64 processingTime)
{
    m_totalProcessingTime += processingTime;
    emit statisticsUpdated();
}

void Station::onHeartbeat()
{
    emit heartbeat();
}

void Station::initializeTimer()
{
    m_heartbeatTimer = new QTimer();
    m_heartbeatTimer->setInterval(1000); // 1 second
    connect(m_heartbeatTimer, &QTimer::timeout, this, &Station::onHeartbeat);
    m_heartbeatTimer->start();
}

void Station::cleanupTimer()
{
    if (m_heartbeatTimer) {
        m_heartbeatTimer->stop();
        m_heartbeatTimer->deleteLater();
        m_heartbeatTimer = nullptr;
    }
}
