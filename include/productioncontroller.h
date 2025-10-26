#ifndef PRODUCTIONCONTROLLER_H
#define PRODUCTIONCONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QMutex>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <memory>
#include <vector>

#include "product.h"
#include "buffer.h"
#include "station.h"
#include "assembler.h"
#include "tester.h"
#include "qualityinspector.h"
#include "packager.h"
#include "finalizer.h"

enum class ProductionState {
    STOPPED,
    STARTING,
    RUNNING,
    PAUSING,
    PAUSED,
    STOPPING,
    ERROR
};

class ProductionController : public QObject
{
    Q_OBJECT

private:
    ProductionState m_state;
    mutable QMutex m_stateMutex;
    
    // Stations and buffers
    std::vector<std::shared_ptr<Station>> m_stations;
    std::vector<std::shared_ptr<Buffer>> m_buffers;
    
    // Specific stations
    std::shared_ptr<Assembler> m_assembler;
    std::shared_ptr<Tester> m_tester;
    std::shared_ptr<QualityInspector> m_qualityInspector;
    std::shared_ptr<Packager> m_packager;
    std::shared_ptr<Finalizer> m_finalizer;
    
    // Product generation
    QTimer* m_productGenerationTimer;
    int m_productCounter;
    int m_productsPerMinute;
    
    // Statistics
    int m_totalProductsCreated;
    int m_totalProductsCompleted;
    int m_totalProductsRejected;
    qint64 m_productionStartTime;
    
    // Configuration
    QString m_configFilePath;

public:
    explicit ProductionController(QObject* parent = nullptr);
    ~ProductionController();

    // Production control
    void startProduction();
    void pauseProduction();
    void resumeProduction();
    void stopProduction();
    
    // Getters
    ProductionState getState() const;
    QString getStateString() const;
    int getTotalProductsCreated() const { return m_totalProductsCreated; }
    int getTotalProductsCompleted() const { return m_totalProductsCompleted; }
    int getTotalProductsRejected() const { return m_totalProductsRejected; }
    double getThroughput() const;
    
    // Station management
    std::vector<std::shared_ptr<Station>> getStations() const { return m_stations; }
    std::vector<std::shared_ptr<Buffer>> getBuffers() const { return m_buffers; }
    
    // Configuration
    void setProductsPerMinute(int ppm);
    int getProductsPerMinute() const { return m_productsPerMinute; }
    
    // Persistence
    bool saveConfiguration(const QString& filePath = "");
    bool loadConfiguration(const QString& filePath = "");
    
    // Statistics
    QJsonObject getStatistics() const;
    void resetStatistics();

signals:
    void stateChanged(ProductionState newState);
    void productCreated(const QString& productId);
    void productCompleted(const QString& productId);
    void productRejected(const QString& productId, const QString& reason);
    void statisticsUpdated();
    void errorOccurred(const QString& error);

private slots:
    void generateProduct();
    void onStationStateChanged(StationState state);
    void onProductProcessed(const QString& productId);
    void onProductFinalized(const QString& productId);

private:
    void initializeStations();
    void initializeBuffers();
    void connectStations();
    void setupSignalsAndSlots();
    void setState(ProductionState newState);
    std::shared_ptr<Product> createRandomProduct();
    ProductType getRandomProductType();
    void startProductGeneration();
    void stopProductGeneration();
    void pauseAllStations();
    void resumeAllStations();
    void stopAllStations();
    QString generateProductId();
    
    // Configuration helpers
    QJsonObject stationToJson(std::shared_ptr<Station> station) const;
    QJsonObject bufferToJson(std::shared_ptr<Buffer> buffer) const;
    void stationFromJson(const QJsonObject& json);
    void bufferFromJson(const QJsonObject& json);
};

#endif // PRODUCTIONCONTROLLER_H
