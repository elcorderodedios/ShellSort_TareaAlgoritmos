#include "productioncontroller.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QRandomGenerator>

ProductionController::ProductionController(QObject* parent)
    : QObject(parent)
    , m_state(ProductionState::STOPPED)
    , m_productGenerationTimer(nullptr)
    , m_productCounter(0)
    , m_productsPerMinute(10)
    , m_totalProductsCreated(0)
    , m_totalProductsCompleted(0)
    , m_totalProductsRejected(0)
    , m_productionStartTime(0)
    , m_configFilePath("data/production_config.json")
{
    initializeBuffers();
    initializeStations();
    connectStations();
    setupSignalsAndSlots();
    
    // Initialize product generation timer
    m_productGenerationTimer = new QTimer(this);
    connect(m_productGenerationTimer, &QTimer::timeout, this, &ProductionController::generateProduct);
}

ProductionController::~ProductionController()
{
    stopProduction();
}

void ProductionController::startProduction()
{
    if (m_state != ProductionState::STOPPED && m_state != ProductionState::PAUSED) {
        return;
    }
    
    setState(ProductionState::STARTING);
    
    // Start all stations
    for (auto& station : m_stations) {
        station->startStation();
    }
    
    // Start product generation
    startProductGeneration();
    
    m_productionStartTime = QDateTime::currentMSecsSinceEpoch();
    setState(ProductionState::RUNNING);
    
    qDebug() << "ProductionController: Production started";
}

void ProductionController::pauseProduction()
{
    if (m_state != ProductionState::RUNNING) {
        return;
    }
    
    setState(ProductionState::PAUSING);
    
    // Pause all stations
    pauseAllStations();
    
    // Stop product generation
    stopProductGeneration();
    
    setState(ProductionState::PAUSED);
    
    qDebug() << "ProductionController: Production paused";
}

void ProductionController::resumeProduction()
{
    if (m_state != ProductionState::PAUSED) {
        return;
    }
    
    // Resume all stations
    resumeAllStations();
    
    // Restart product generation
    startProductGeneration();
    
    setState(ProductionState::RUNNING);
    
    qDebug() << "ProductionController: Production resumed";
}

void ProductionController::stopProduction()
{
    if (m_state == ProductionState::STOPPED) {
        return;
    }
    
    setState(ProductionState::STOPPING);
    
    // Stop product generation
    stopProductGeneration();
    
    // Stop all stations
    stopAllStations();
    
    // Clear all buffers
    for (auto& buffer : m_buffers) {
        buffer->setActive(false);
        buffer->clear();
    }
    
    setState(ProductionState::STOPPED);
    
    qDebug() << "ProductionController: Production stopped";
}

ProductionState ProductionController::getState() const
{
    QMutexLocker locker(&m_stateMutex);
    return m_state;
}

QString ProductionController::getStateString() const
{
    switch (getState()) {
    case ProductionState::STOPPED:
        return "Stopped";
    case ProductionState::STARTING:
        return "Starting";
    case ProductionState::RUNNING:
        return "Running";
    case ProductionState::PAUSING:
        return "Pausing";
    case ProductionState::PAUSED:
        return "Paused";
    case ProductionState::STOPPING:
        return "Stopping";
    case ProductionState::ERROR:
        return "Error";
    default:
        return "Unknown";
    }
}

double ProductionController::getThroughput() const
{
    if (m_productionStartTime == 0) {
        return 0.0;
    }
    
    qint64 elapsedMs = QDateTime::currentMSecsSinceEpoch() - m_productionStartTime;
    if (elapsedMs <= 0) {
        return 0.0;
    }
    
    double elapsedMinutes = static_cast<double>(elapsedMs) / (1000.0 * 60.0);
    return static_cast<double>(m_totalProductsCompleted) / elapsedMinutes;
}

void ProductionController::setProductsPerMinute(int ppm)
{
    if (ppm < 1 || ppm > 100) {
        return; // Reasonable limits
    }
    
    m_productsPerMinute = ppm;
    
    // Update timer interval if running
    if (m_productGenerationTimer && m_productGenerationTimer->isActive()) {
        int intervalMs = 60000 / m_productsPerMinute; // Convert to milliseconds
        m_productGenerationTimer->setInterval(intervalMs);
    }
}

bool ProductionController::saveConfiguration(const QString& filePath)
{
    QString path = filePath.isEmpty() ? m_configFilePath : filePath;
    
    QJsonObject config;
    config["version"] = "1.0";
    config["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    config["productsPerMinute"] = m_productsPerMinute;
    
    // Save station configurations
    QJsonArray stationsArray;
    for (const auto& station : m_stations) {
        stationsArray.append(stationToJson(station));
    }
    config["stations"] = stationsArray;
    
    // Save buffer configurations
    QJsonArray buffersArray;
    for (const auto& buffer : m_buffers) {
        buffersArray.append(bufferToJson(buffer));
    }
    config["buffers"] = buffersArray;
    
    // Save statistics
    QJsonObject stats = getStatistics();
    config["statistics"] = stats;
    
    // Write to file
    QJsonDocument doc(config);
    
    // Ensure directory exists
    QFileInfo fileInfo(path);
    QDir().mkpath(fileInfo.absolutePath());
    
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "ProductionController: Failed to open config file for writing:" << path;
        return false;
    }
    
    file.write(doc.toJson());
    file.close();
    
    qDebug() << "ProductionController: Configuration saved to" << path;
    return true;
}

bool ProductionController::loadConfiguration(const QString& filePath)
{
    QString path = filePath.isEmpty() ? m_configFilePath : filePath;
    
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "ProductionController: Failed to open config file for reading:" << path;
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        qDebug() << "ProductionController: Invalid JSON in config file";
        return false;
    }
    
    QJsonObject config = doc.object();
    
    // Load basic settings
    m_productsPerMinute = config["productsPerMinute"].toInt(10);
    
    // TODO: Load station and buffer configurations
    // For now, we just log that the config was loaded
    
    qDebug() << "ProductionController: Configuration loaded from" << path;
    return true;
}

QJsonObject ProductionController::getStatistics() const
{
    QJsonObject stats;
    stats["totalProductsCreated"] = m_totalProductsCreated;
    stats["totalProductsCompleted"] = m_totalProductsCompleted;
    stats["totalProductsRejected"] = m_totalProductsRejected;
    stats["throughput"] = getThroughput();
    stats["uptime"] = m_productionStartTime > 0 ? QDateTime::currentMSecsSinceEpoch() - m_productionStartTime : 0;
    stats["state"] = getStateString();
    
    return stats;
}

void ProductionController::resetStatistics()
{
    m_totalProductsCreated = 0;
    m_totalProductsCompleted = 0;
    m_totalProductsRejected = 0;
    m_productionStartTime = QDateTime::currentMSecsSinceEpoch();
    
    emit statisticsUpdated();
}

void ProductionController::generateProduct()
{
    if (m_state != ProductionState::RUNNING) {
        return;
    }
    
    auto product = createRandomProduct();
    if (!product) {
        return;
    }
    
    // Try to add product to first buffer (input to assembler)
    if (m_buffers.size() > 0 && m_buffers[0]->tryEnqueue(product)) {
        m_totalProductsCreated++;
        emit productCreated(product->getId());
        emit statisticsUpdated();
        
        qDebug() << QString("ProductionController: Generated product %1 (%2)")
                    .arg(product->getId())
                    .arg(product->getTypeString());
    }
}

void ProductionController::onStationStateChanged(StationState state)
{
    Q_UNUSED(state)
    // Handle station state changes if needed
}

void ProductionController::onProductProcessed(const QString& productId)
{
    Q_UNUSED(productId)
    // Product processed by a station
}

void ProductionController::onProductFinalized(const QString& productId)
{
    m_totalProductsCompleted++;
    emit productCompleted(productId);
    emit statisticsUpdated();
    
    qDebug() << QString("ProductionController: Product %1 completed").arg(productId);
}

void ProductionController::initializeStations()
{
    // Create specialized stations
    m_assembler = std::make_shared<Assembler>(m_buffers[0], m_buffers[1]);
    m_tester = std::make_shared<Tester>(m_buffers[1], m_buffers[2]);
    m_qualityInspector = std::make_shared<QualityInspector>(m_buffers[2], m_buffers[3]);
    m_packager = std::make_shared<Packager>(m_buffers[3], m_buffers[4]);
    m_finalizer = std::make_shared<Finalizer>(m_buffers[4], nullptr); // No output buffer for finalizer
    
    // Add to stations vector
    m_stations.push_back(m_assembler);
    m_stations.push_back(m_tester);
    m_stations.push_back(m_qualityInspector);
    m_stations.push_back(m_packager);
    m_stations.push_back(m_finalizer);
}

void ProductionController::initializeBuffers()
{
    // Create buffers for each station transition
    int bufferCapacity = 5; // Adjust as needed
    
    m_buffers.push_back(std::make_shared<Buffer>("Assembly Input", bufferCapacity));
    m_buffers.push_back(std::make_shared<Buffer>("Testing Input", bufferCapacity));
    m_buffers.push_back(std::make_shared<Buffer>("Quality Input", bufferCapacity));
    m_buffers.push_back(std::make_shared<Buffer>("Packaging Input", bufferCapacity));
    m_buffers.push_back(std::make_shared<Buffer>("Finalizing Input", bufferCapacity));
}

void ProductionController::connectStations()
{
    // Stations are already connected through buffers in initializeStations()
    // This method could be used for additional connections if needed
}

void ProductionController::setupSignalsAndSlots()
{
    // Connect station signals
    for (auto& station : m_stations) {
        connect(station.get(), &Station::stateChanged, 
                this, &ProductionController::onStationStateChanged);
        connect(station.get(), &Station::productProcessed,
                this, &ProductionController::onProductProcessed);
    }
    
    // Connect finalizer specific signal
    if (m_finalizer) {
        connect(m_finalizer.get(), &Finalizer::productFinalized,
                this, &ProductionController::onProductFinalized);
    }
}

void ProductionController::setState(ProductionState newState)
{
    QMutexLocker locker(&m_stateMutex);
    if (m_state != newState) {
        m_state = newState;
        emit stateChanged(newState);
    }
}

std::shared_ptr<Product> ProductionController::createRandomProduct()
{
    ProductType type = getRandomProductType();
    QString id = generateProductId();
    
    return std::make_shared<Product>(id, type, this);
}

ProductType ProductionController::getRandomProductType()
{
    QVector<ProductType> types = {
        ProductType::REFRIGERATOR,
        ProductType::WASHING_MACHINE,
        ProductType::MICROWAVE,
        ProductType::DISHWASHER,
        ProductType::AIR_CONDITIONER
    };
    
    int index = QRandomGenerator::global()->bounded(types.size());
    return types[index];
}

void ProductionController::startProductGeneration()
{
    if (m_productGenerationTimer) {
        int intervalMs = 60000 / m_productsPerMinute; // Convert products per minute to milliseconds
        m_productGenerationTimer->setInterval(intervalMs);
        m_productGenerationTimer->start();
    }
}

void ProductionController::stopProductGeneration()
{
    if (m_productGenerationTimer) {
        m_productGenerationTimer->stop();
    }
}

void ProductionController::pauseAllStations()
{
    for (auto& station : m_stations) {
        station->pauseStation();
    }
}

void ProductionController::resumeAllStations()
{
    for (auto& station : m_stations) {
        station->resumeStation();
    }
}

void ProductionController::stopAllStations()
{
    for (auto& station : m_stations) {
        station->stopStation();
    }
}

QString ProductionController::generateProductId()
{
    m_productCounter++;
    return QString("PROD_%1_%2")
            .arg(QDateTime::currentDateTime().toString("yyyyMMdd"))
            .arg(m_productCounter, 4, 10, QChar('0'));
}

QJsonObject ProductionController::stationToJson(std::shared_ptr<Station> station) const
{
    QJsonObject json;
    json["name"] = station->getName();
    json["processedCount"] = station->getProcessedCount();
    json["errorCount"] = station->getErrorCount();
    json["efficiency"] = station->getEfficiency();
    return json;
}

QJsonObject ProductionController::bufferToJson(std::shared_ptr<Buffer> buffer) const
{
    QJsonObject json;
    json["name"] = buffer->getName();
    json["capacity"] = buffer->capacity();
    json["size"] = buffer->size();
    json["utilizationRate"] = buffer->getUtilizationRate();
    return json;
}

void ProductionController::stationFromJson(const QJsonObject& json)
{
    // TODO: Implement station configuration loading
    Q_UNUSED(json)
}

void ProductionController::bufferFromJson(const QJsonObject& json)
{
    // TODO: Implement buffer configuration loading
    Q_UNUSED(json)
}
