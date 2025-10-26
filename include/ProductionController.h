#pragma once

#include <QObject>
#include <QTimer>
#include <QMutex>
#include <QMap>
#include <QJsonObject>
#include <memory>

#include "Product.h"
#include "Buffer.h"
#include "Station.h"
#include "ThreadManager.h"
#include "PipeManager.h"
#include "Logger.h"

class Assembler;
class Tester;
class Inspector;
class Packager;
class Finisher;

enum class ProductionState {
    STOPPED,
    STARTING,
    RUNNING,
    PAUSING,
    PAUSED,
    STOPPING,
    ERROR
};

class ProductionController : public QObject {
    Q_OBJECT

public:
    explicit ProductionController(QObject* parent = nullptr);
    ~ProductionController();

    // Production control
    void startProduction();
    void stopProduction();
    void pauseProduction();
    void resumeProduction();
    void emergencyStop();
    
    // Configuration
    void setProductionRate(int productsPerMinute);
    void setBufferSizes(int bufferSize);
    void configurateStation(const QString& stationName, int processingTime, double defectRate);
    
    // Product injection
    void addProduct(ProductType type);
    void addProducts(ProductType type, int count);
    void setAutoProductGeneration(bool enabled, int intervalMs = 5000);
    
    // Status getters
    ProductionState getState() const { return m_state; }
    QString getStateString() const;
    int getTotalProductsProduced() const;
    int getTotalDefectiveProducts() const;
    double getOverallThroughput() const;
    
    // Station access
    QStringList getStationNames() const;
    Station* getStation(const QString& name) const;
    
    // Buffer information
    QMap<QString, int> getBufferSizes() const;
    QMap<QString, int> getBufferCounts() const;
    
    // Statistics
    QJsonObject getProductionStatistics() const;
    QJsonObject getStationStatistics(const QString& stationName) const;
    
    // Persistence
    void saveState(const QString& filename) const;
    bool loadState(const QString& filename);
    QJsonObject exportConfiguration() const;
    bool importConfiguration(const QJsonObject& config);

signals:
    void stateChanged(ProductionState newState);
    void productionStarted();
    void productionStopped();
    void productionPaused();
    void productionResumed();
    void productCompleted(int productId, ProductType type);
    void defectiveProductDetected(int productId, ProductType type, const QString& station);
    void statisticsUpdated();
    void errorOccurred(const QString& error);

private slots:
    void onStationStateChanged(const QString& stationName, const QString& state);
    void onProductProcessed(const QString& stationName, int productId);
    void onStationError(const QString& stationName, const QString& error);
    void onStationStatisticsUpdated(const QString& stationName, int processed, int defects, double throughput);
    void generateProduct();
    void updateStatistics();
    void performMaintenance();

private:
    void setState(ProductionState newState);
    void setupStations();
    void setupBuffers();
    void connectStations();
    void initializeComponents();
    void cleanupResources();
    
    // Product flow management
    void checkCompletedProducts();
    void handleFinishedProduct(std::shared_ptr<Product> product);
    
    // State management
    mutable QMutex m_stateMutex;
    ProductionState m_state;
    
    // Core components
    std::unique_ptr<ThreadManager> m_threadManager;
    std::unique_ptr<PipeManager> m_pipeManager;
    Logger* m_logger;
    
    // Stations
    std::unique_ptr<Assembler> m_assembler;
    std::unique_ptr<Tester> m_tester;
    std::unique_ptr<Inspector> m_inspector;
    std::unique_ptr<Packager> m_packager;
    std::unique_ptr<Finisher> m_finisher;
    
    QMap<QString, Station*> m_stations;
    
    // Buffers between stations
    std::shared_ptr<Buffer> m_rawMaterialBuffer;
    std::shared_ptr<Buffer> m_assemblyBuffer;
    std::shared_ptr<Buffer> m_testingBuffer;
    std::shared_ptr<Buffer> m_inspectionBuffer;
    std::shared_ptr<Buffer> m_packagingBuffer;
    std::shared_ptr<Buffer> m_finishedBuffer;
    std::shared_ptr<Buffer> m_defectiveBuffer;
    
    QMap<QString, std::shared_ptr<Buffer>> m_buffers;
    
    // Production parameters
    int m_productionRate; // Products per minute
    int m_nextProductId;
    QTimer* m_productGenerationTimer;
    QTimer* m_statisticsTimer;
    QTimer* m_maintenanceTimer;
    bool m_autoGeneration;
    
    // Statistics
    int m_totalProduced;
    int m_totalDefective;
    QDateTime m_productionStartTime;
    QMap<QString, int> m_stationProcessedCounts;
    QMap<QString, int> m_stationDefectCounts;
};
