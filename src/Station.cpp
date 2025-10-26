#include "Station.h"
#include <QMutexLocker>
#include <QRandomGenerator>
#include <QDebug>

Station::Station(const QString& name, int processingTimeMs, QObject* parent)
    : QThread(parent), m_name(name), m_state(StationState::IDLE),
      m_processingTimeMs(processingTimeMs), m_defectRate(0.05),
      m_processedCount(0), m_defectCount(0) {
    
    m_startTime = QDateTime::currentDateTime();
}

Station::~Station() {
    stopStation();
    wait(); // Wait for thread to finish
}

void Station::startStation() {
    QMutexLocker locker(&m_stateMutex);
    if (m_state == StationState::IDLE || m_state == StationState::STOPPED) {
        setState(StationState::PROCESSING);
        if (!isRunning()) {
            start();
        }
    }
}

void Station::pauseStation() {
    QMutexLocker locker(&m_stateMutex);
    if (m_state == StationState::PROCESSING) {
        setState(StationState::PAUSED);
    }
}

void Station::resumeStation() {
    QMutexLocker locker(&m_stateMutex);
    if (m_state == StationState::PAUSED) {
        setState(StationState::PROCESSING);
        m_pauseCondition.wakeAll();
    }
}

void Station::stopStation() {
    QMutexLocker locker(&m_stateMutex);
    setState(StationState::STOPPED);
    m_pauseCondition.wakeAll();
}

void Station::setInputBuffer(std::shared_ptr<Buffer> inputBuffer) {
    m_inputBuffer = inputBuffer;
}

void Station::setOutputBuffer(std::shared_ptr<Buffer> outputBuffer) {
    m_outputBuffer = outputBuffer;
}

QString Station::getStateString() const {
    switch (m_state) {
        case StationState::IDLE: return "Idle";
        case StationState::PROCESSING: return "Processing";
        case StationState::PAUSED: return "Paused";
        case StationState::ERROR: return "Error";
        case StationState::STOPPED: return "Stopped";
        default: return "Unknown";
    }
}

double Station::getThroughput() const {
    QMutexLocker locker(&m_stateMutex);
    
    if (m_processedCount == 0) return 0.0;
    
    qint64 elapsedMs = m_startTime.msecsTo(QDateTime::currentDateTime());
    if (elapsedMs <= 0) return 0.0;
    
    // Products per minute
    return (m_processedCount * 60000.0) / elapsedMs;
}

int Station::getAverageProcessingTime() const {
    QMutexLocker locker(&m_stateMutex);
    
    if (m_processingTimes.isEmpty()) return 0;
    
    int total = 0;
    for (int time : m_processingTimes) {
        total += time;
    }
    return total / m_processingTimes.size();
}

void Station::run() {
    while (shouldContinueRunning()) {
        try {
            // Wait if paused
            waitForResume();
            
            if (!shouldContinueRunning()) break;
            
            // Get product from input buffer
            if (!m_inputBuffer) {
                msleep(100);
                continue;
            }
            
            auto product = m_inputBuffer->tryDequeue(500);
            if (!product) {
                continue; // No product available, try again
            }
            
            // Process the product
            QDateTime startTime = QDateTime::currentDateTime();
            auto processedProduct = processProduct(product);
            int processingTime = startTime.msecsTo(QDateTime::currentDateTime());
            
            // Update statistics
            {
                QMutexLocker locker(&m_stateMutex);
                m_processedCount++;
                m_processingTimes.append(processingTime);
                
                // Keep only last 100 processing times for average calculation
                if (m_processingTimes.size() > 100) {
                    m_processingTimes.removeFirst();
                }
                
                if (processedProduct && processedProduct->isDefective()) {
                    m_defectCount++;
                }
            }
            
            // Submit product to output
            submitProduct(processedProduct);
            
            // Emit signals
            emit productProcessed(m_name, processedProduct ? processedProduct->getId() : -1);
            updateStatistics();
            
        } catch (const std::exception& e) {
            setState(StationState::ERROR);
            emit errorOccurred(m_name, QString::fromStdString(e.what()));
            msleep(1000); // Wait before retrying
        }
    }
}

std::shared_ptr<Product> Station::processProduct(std::shared_ptr<Product> product) {
    if (!product) return nullptr;
    
    // Simulate processing time
    msleep(m_processingTimeMs);
    
    // Check for defects
    if (simulateDefect()) {
        product->setState(ProductState::DEFECTIVE);
    } else {
        product->advanceState();
    }
    
    return product;
}

void Station::submitProduct(std::shared_ptr<Product> product) {
    if (!product || !m_outputBuffer) return;
    
    m_outputBuffer->enqueue(product);
}

void Station::setState(StationState newState) {
    if (m_state != newState) {
        m_state = newState;
        emit stateChanged(m_name, getStateString());
    }
}

bool Station::shouldContinueRunning() const {
    QMutexLocker locker(&m_stateMutex);
    return m_state != StationState::STOPPED;
}

void Station::waitForResume() {
    QMutexLocker locker(&m_stateMutex);
    while (m_state == StationState::PAUSED) {
        m_pauseCondition.wait(&m_stateMutex);
    }
}

bool Station::simulateDefect() const {
    if (m_defectRate <= 0.0) return false;
    
    double random = QRandomGenerator::global()->generateDouble();
    return random < m_defectRate;
}

void Station::updateStatistics() {
    emit statisticsUpdated(m_name, m_processedCount, m_defectCount, getThroughput());
}

#include "Station.moc"
