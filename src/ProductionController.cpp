#include "ProductionController.h"
#include "Assembler.h"
#include "Tester.h"
#include "Inspector.h"
#include "Packager.h"
#include "Finisher.h"
#include <QMutexLocker>
#include <QJsonDocument>
#include <QJsonArray>
#include <QFile>
#include <QRandomGenerator>
#include <QDebug>

ProductionController::ProductionController(QObject* parent)
    : QObject(parent), m_state(ProductionState::STOPPED), m_productionRate(10),
      m_nextProductId(1), m_autoGeneration(false), m_totalProduced(0), m_totalDefective(0) {
    
    // Initialize components
    initializeComponents();
    
    // Setup production line
    setupBuffers();
    setupStations();
    connectStations();
    
    qDebug() << "Production Controller initialized";
}

ProductionController::~ProductionController() {
    stopProduction();
    cleanupResources();
}

void ProductionController::startProduction() {
    QMutexLocker locker(&m_stateMutex);
    
    if (m_state != ProductionState::STOPPED && m_state != ProductionState::PAUSED) {
        qWarning() << "Cannot start production - invalid state:" << getStateString();
        return;
    }
    
    setState(ProductionState::STARTING);
    
    // Reset statistics if starting from stopped state
    if (m_state == ProductionState::STOPPED) {
        m_totalProduced = 0;
        m_totalDefective = 0;
        m_stationProcessedCounts.clear();
        m_stationDefectCounts.clear();
        m_productionStartTime = QDateTime::currentDateTime();
    }
    
    // Start all threads
    m_threadManager->startAllThreads();
    
    // Start timers
    if (m_autoGeneration && !m_productGenerationTimer->isActive()) {
        m_productGenerationTimer->start();
    }
    
    if (!m_statisticsTimer->isActive()) {
        m_statisticsTimer->start();
    }
    
    if (!m_maintenanceTimer->isActive()) {
        m_maintenanceTimer->start();
    }
    
    setState(ProductionState::RUNNING);
    
    m_logger->info("PRODUCTION", "Production line started");
    emit productionStarted();
}

void ProductionController::stopProduction() {
    QMutexLocker locker(&m_stateMutex);
    
    if (m_state == ProductionState::STOPPED) {
        return;
    }
    
    setState(ProductionState::STOPPING);
    
    // Stop timers
    m_productGenerationTimer->stop();
    m_statisticsTimer->stop();
    m_maintenanceTimer->stop();
    
    // Stop all threads
    m_threadManager->stopAllThreads();
    
    setState(ProductionState::STOPPED);
    
    m_logger->info("PRODUCTION", "Production line stopped");
    emit productionStopped();
}

void ProductionController::pauseProduction() {
    QMutexLocker locker(&m_stateMutex);
    
    if (m_state != ProductionState::RUNNING) {
        qWarning() << "Cannot pause production - not running";
        return;
    }
    
    setState(ProductionState::PAUSING);
    
    // Pause all station threads
    m_threadManager->pauseAllThreads();
    
    // Pause product generation
    m_productGenerationTimer->stop();
    
    setState(ProductionState::PAUSED);
    
    m_logger->info("PRODUCTION", "Production line paused");
    emit productionPaused();
}

void ProductionController::resumeProduction() {
    QMutexLocker locker(&m_stateMutex);
    
    if (m_state != ProductionState::PAUSED) {
        qWarning() << "Cannot resume production - not paused";
        return;
    }
    
    // Resume all station threads
    m_threadManager->resumeAllThreads();
    
    // Resume product generation if enabled
    if (m_autoGeneration) {
        m_productGenerationTimer->start();
    }
    
    setState(ProductionState::RUNNING);
    
    m_logger->info("PRODUCTION", "Production line resumed");
    emit productionResumed();
}

void ProductionController::emergencyStop() {
    QMutexLocker locker(&m_stateMutex);
    
    setState(ProductionState::ERROR);
    
    // Force stop all components immediately
    m_productGenerationTimer->stop();
    m_statisticsTimer->stop();
    m_maintenanceTimer->stop();
    
    // Force terminate all threads
    m_threadManager->forceTerminateAll();
    
    // Clear all buffers
    for (auto& buffer : m_buffers) {
        buffer->clear();
    }
    
    setState(ProductionState::STOPPED);
    
    m_logger->critical("PRODUCTION", "Emergency stop executed");
    emit errorOccurred("Emergency stop executed");
}

void ProductionController::setProductionRate(int productsPerMinute) {
    if (productsPerMinute <= 0 || productsPerMinute > 100) {
        qWarning() << "Invalid production rate:" << productsPerMinute;
        return;
    }
    
    m_productionRate = productsPerMinute;
    
    // Update product generation timer interval
    int intervalMs = 60000 / productsPerMinute; // Convert to milliseconds
    m_productGenerationTimer->setInterval(intervalMs);
    
    m_logger->info("PRODUCTION", QString("Production rate set to %1 products/minute").arg(productsPerMinute));
}

void ProductionController::setBufferSizes(int bufferSize) {
    if (bufferSize <= 0 || bufferSize > 100) {
        qWarning() << "Invalid buffer size:" << bufferSize;
        return;
    }
    
    for (auto& buffer : m_buffers) {
        buffer->setMaxSize(bufferSize);
    }
    
    m_logger->info("PRODUCTION", QString("Buffer sizes set to %1").arg(bufferSize));
}

void ProductionController::configurateStation(const QString& stationName, int processingTime, double defectRate) {
    auto it = m_stations.find(stationName);
    if (it == m_stations.end()) {
        qWarning() << "Station not found:" << stationName;
        return;
    }
    
    Station* station = it.value();
    station->setProcessingTime(processingTime);
    station->setDefectRate(defectRate);
    
    m_logger->info("PRODUCTION", QString("Station %1 configured: %2ms processing, %3% defect rate")
                   .arg(stationName).arg(processingTime).arg(defectRate * 100));
}

void ProductionController::addProduct(ProductType type) {
    auto product = std::make_shared<Product>(m_nextProductId++, type);
    m_rawMaterialBuffer->enqueue(product);
    
    m_logger->logProductionEvent("Product added", product->getId(), product->getTypeString());
}

void ProductionController::addProducts(ProductType type, int count) {
    for (int i = 0; i < count; ++i) {
        addProduct(type);
    }
}

void ProductionController::setAutoProductGeneration(bool enabled, int intervalMs) {
    m_autoGeneration = enabled;
    
    if (enabled) {
        m_productGenerationTimer->setInterval(intervalMs);
        if (m_state == ProductionState::RUNNING) {
            m_productGenerationTimer->start();
        }
    } else {
        m_productGenerationTimer->stop();
    }
    
    m_logger->info("PRODUCTION", QString("Auto product generation %1").arg(enabled ? "enabled" : "disabled"));
}

QString ProductionController::getStateString() const {
    switch (m_state) {
        case ProductionState::STOPPED: return "Stopped";
        case ProductionState::STARTING: return "Starting";
        case ProductionState::RUNNING: return "Running";
        case ProductionState::PAUSING: return "Pausing";
        case ProductionState::PAUSED: return "Paused";
        case ProductionState::STOPPING: return "Stopping";
        case ProductionState::ERROR: return "Error";
        default: return "Unknown";
    }
}

int ProductionController::getTotalProductsProduced() const {
    return m_totalProduced;
}

int ProductionController::getTotalDefectiveProducts() const {
    return m_totalDefective;
}

double ProductionController::getOverallThroughput() const {
    if (m_totalProduced == 0) return 0.0;
    
    qint64 elapsedMs = m_productionStartTime.msecsTo(QDateTime::currentDateTime());
    if (elapsedMs <= 0) return 0.0;
    
    return (m_totalProduced * 60000.0) / elapsedMs; // Products per minute
}

QStringList ProductionController::getStationNames() const {
    return m_stations.keys();
}

Station* ProductionController::getStation(const QString& name) const {
    auto it = m_stations.find(name);
    return (it != m_stations.end()) ? it.value() : nullptr;
}

QMap<QString, int> ProductionController::getBufferSizes() const {
    QMap<QString, int> sizes;
    for (auto it = m_buffers.begin(); it != m_buffers.end(); ++it) {
        sizes[it.key()] = it.value()->maxSize();
    }
    return sizes;
}

QMap<QString, int> ProductionController::getBufferCounts() const {
    QMap<QString, int> counts;
    for (auto it = m_buffers.begin(); it != m_buffers.end(); ++it) {
        counts[it.key()] = it.value()->size();
    }
    return counts;
}

void ProductionController::initializeComponents() {
    // Initialize logger
    m_logger = Logger::instance();
    
    // Initialize managers
    m_threadManager = std::make_unique<ThreadManager>(this);
    m_pipeManager = std::make_unique<PipeManager>(this);
    
    // Initialize timers
    m_productGenerationTimer = new QTimer(this);
    connect(m_productGenerationTimer, &QTimer::timeout, this, &ProductionController::generateProduct);
    
    m_statisticsTimer = new QTimer(this);
    m_statisticsTimer->setInterval(1000); // Update statistics every second
    connect(m_statisticsTimer, &QTimer::timeout, this, &ProductionController::updateStatistics);
    
    m_maintenanceTimer = new QTimer(this);
    m_maintenanceTimer->setInterval(10000); // Maintenance every 10 seconds
    connect(m_maintenanceTimer, &QTimer::timeout, this, &ProductionController::performMaintenance);
}

void ProductionController::setupBuffers() {
    const int defaultBufferSize = 10;
    
    m_rawMaterialBuffer = std::make_shared<Buffer>(defaultBufferSize);
    m_assemblyBuffer = std::make_shared<Buffer>(defaultBufferSize);
    m_testingBuffer = std::make_shared<Buffer>(defaultBufferSize);
    m_inspectionBuffer = std::make_shared<Buffer>(defaultBufferSize);
    m_packagingBuffer = std::make_shared<Buffer>(defaultBufferSize);
    m_finishedBuffer = std::make_shared<Buffer>(defaultBufferSize * 2);
    m_defectiveBuffer = std::make_shared<Buffer>(defaultBufferSize);
    
    // Store in map for easy access
    m_buffers["Raw Material"] = m_rawMaterialBuffer;
    m_buffers["Assembly"] = m_assemblyBuffer;
    m_buffers["Testing"] = m_testingBuffer;
    m_buffers["Inspection"] = m_inspectionBuffer;
    m_buffers["Packaging"] = m_packagingBuffer;
    m_buffers["Finished"] = m_finishedBuffer;
    m_buffers["Defective"] = m_defectiveBuffer;
}

void ProductionController::setupStations() {
    // Create stations
    m_assembler = std::make_unique<Assembler>(this);
    m_tester = std::make_unique<Tester>(this);
    m_inspector = std::make_unique<Inspector>(this);
    m_packager = std::make_unique<Packager>(this);
    m_finisher = std::make_unique<Finisher>(this);
    
    // Store in map for easy access
    m_stations["Assembly Station"] = m_assembler.get();
    m_stations["Testing Station"] = m_tester.get();
    m_stations["Quality Inspection"] = m_inspector.get();
    m_stations["Packaging Station"] = m_packager.get();
    m_stations["Finishing Station"] = m_finisher.get();
    
    // Connect signals
    for (auto it = m_stations.begin(); it != m_stations.end(); ++it) {
        Station* station = it.value();
        
        connect(station, &Station::stateChanged, this, &ProductionController::onStationStateChanged);
        connect(station, &Station::productProcessed, this, &ProductionController::onProductProcessed);
        connect(station, &Station::errorOccurred, this, &ProductionController::onStationError);
        connect(station, &Station::statisticsUpdated, this, &ProductionController::onStationStatisticsUpdated);
    }
}

void ProductionController::connectStations() {
    // Set up the production line flow
    m_assembler->setInputBuffer(m_rawMaterialBuffer);
    m_assembler->setOutputBuffer(m_assemblyBuffer);
    
    m_tester->setInputBuffer(m_assemblyBuffer);
    m_tester->setOutputBuffer(m_testingBuffer);
    
    m_inspector->setInputBuffer(m_testingBuffer);
    m_inspector->setOutputBuffer(m_inspectionBuffer);
    
    m_packager->setInputBuffer(m_inspectionBuffer);
    m_packager->setOutputBuffer(m_packagingBuffer);
    
    m_finisher->setInputBuffer(m_packagingBuffer);
    m_finisher->setOutputBuffer(m_finishedBuffer);
    
    // Register threads with thread manager
    m_threadManager->registerThread(m_assembler.get(), "Assembly Station");
    m_threadManager->registerThread(m_tester.get(), "Testing Station");
    m_threadManager->registerThread(m_inspector.get(), "Quality Inspection");
    m_threadManager->registerThread(m_packager.get(), "Packaging Station");
    m_threadManager->registerThread(m_finisher.get(), "Finishing Station");
}

void ProductionController::cleanupResources() {
    // Stop all timers
    if (m_productGenerationTimer) m_productGenerationTimer->stop();
    if (m_statisticsTimer) m_statisticsTimer->stop();
    if (m_maintenanceTimer) m_maintenanceTimer->stop();
    
    // Clear all buffers
    for (auto& buffer : m_buffers) {
        buffer->clear();
    }
}

void ProductionController::setState(ProductionState newState) {
    if (m_state != newState) {
        m_state = newState;
        emit stateChanged(newState);
    }
}

void ProductionController::onStationStateChanged(const QString& stationName, const QString& state) {
    m_logger->info("STATION", QString("%1: %2").arg(stationName).arg(state));
}

void ProductionController::onProductProcessed(const QString& stationName, int productId) {
    m_stationProcessedCounts[stationName]++;
    m_logger->logProductionEvent(QString("Processed at %1").arg(stationName), productId);
}

void ProductionController::onStationError(const QString& stationName, const QString& error) {
    m_logger->error("STATION", QString("%1: %2").arg(stationName).arg(error));
    emit errorOccurred(QString("Station %1: %2").arg(stationName).arg(error));
}

void ProductionController::onStationStatisticsUpdated(const QString& stationName, int processed, int defects, double throughput) {
    m_stationProcessedCounts[stationName] = processed;
    m_stationDefectCounts[stationName] = defects;
    
    m_logger->logMetric(stationName, "Processed", processed);
    m_logger->logMetric(stationName, "Defects", defects);
    m_logger->logMetric(stationName, "Throughput", throughput);
}

void ProductionController::generateProduct() {
    if (m_state != ProductionState::RUNNING) return;
    
    // Generate random product type
    int typeIndex = QRandomGenerator::global()->bounded(5);
    ProductType type = static_cast<ProductType>(typeIndex);
    
    addProduct(type);
}

void ProductionController::updateStatistics() {
    checkCompletedProducts();
    emit statisticsUpdated();
}

void ProductionController::performMaintenance() {
    // Clean up finished threads
    m_threadManager->cleanupFinishedThreads();
    
    // Check for completed products
    checkCompletedProducts();
}

void ProductionController::checkCompletedProducts() {
    // Check finished products
    while (!m_finishedBuffer->isEmpty()) {
        auto product = m_finishedBuffer->tryDequeue(100);
        if (product) {
            handleFinishedProduct(product);
        }
    }
    
    // Check defective products
    while (!m_defectiveBuffer->isEmpty()) {
        auto product = m_defectiveBuffer->tryDequeue(100);
        if (product) {
            m_totalDefective++;
            emit defectiveProductDetected(product->getId(), product->getType(), "Unknown");
            m_logger->logProductionEvent("Defective product detected", product->getId(), product->getTypeString());
        }
    }
}

void ProductionController::handleFinishedProduct(std::shared_ptr<Product> product) {
    m_totalProduced++;
    emit productCompleted(product->getId(), product->getType());
    m_logger->logProductionEvent("Product completed", product->getId(), 
                                QString("Total time: %1ms").arg(product->getProcessingTimeMs()));
}

#include "ProductionController.moc"
