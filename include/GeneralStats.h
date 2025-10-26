#pragma once

#include <QThread>
#include <QTimer>
#include <QMutex>
#include <QJsonObject>
#include <QJsonArray>
#include <memory>

class ProductionController;

struct ProductionMetrics {
    double averageThroughput;
    double peakThroughput;
    double efficiency;
    double qualityRate;
    int totalProduced;
    int totalDefective;
    qint64 uptimeMs;
    qint64 totalProcessingTime;
};

struct StationMetrics {
    QString name;
    double throughput;
    double utilization;
    double defectRate;
    int processedCount;
    int defectCount;
    int averageProcessingTime;
    qint64 totalUptime;
};

class GeneralStats : public QThread {
    Q_OBJECT

public:
    explicit GeneralStats(ProductionController* productionController, QObject* parent = nullptr);
    ~GeneralStats();

    void setUpdateInterval(int intervalMs) { m_updateInterval = intervalMs; }
    void setHistorySize(int size) { m_historySize = size; }
    void enableGraphGeneration(bool enabled) { m_graphGeneration = enabled; }
    void stopStatistics();
    
    // Data access
    ProductionMetrics getCurrentMetrics() const;
    QList<StationMetrics> getCurrentStationMetrics() const;
    QJsonObject getStatisticsReport() const;
    QJsonArray getHistoricalData(int pointCount = 100) const;

protected:
    void run() override;

signals:
    void statisticsUpdated(const ProductionMetrics& metrics);
    void stationMetricsUpdated(const QList<StationMetrics>& stationMetrics);
    void reportGenerated(const QJsonObject& report);
    void alertTriggered(const QString& alertType, const QString& message);

private slots:
    void updateStatistics();
    void generateReport();
    void checkAlerts();
    void saveStatistics();

private:
    ProductionController* m_productionController;
    
    QTimer* m_updateTimer;
    QTimer* m_reportTimer;
    QMutex m_mutex;
    
    int m_updateInterval;
    int m_reportInterval;
    int m_historySize;
    bool m_graphGeneration;
    bool m_stopRequested;
    
    // Current metrics
    ProductionMetrics m_currentMetrics;
    QList<StationMetrics> m_currentStationMetrics;
    
    // Historical data
    QList<ProductionMetrics> m_metricsHistory;
    QMap<QString, QList<StationMetrics>> m_stationMetricsHistory;
    
    // Alert thresholds
    double m_minThroughputThreshold;
    double m_maxDefectRateThreshold;
    double m_minEfficiencyThreshold;
    int m_maxBufferUtilizationThreshold;
    
    // Statistics calculation
    void calculateProductionMetrics();
    void calculateStationMetrics();
    void updateHistoricalData();
    
    // Alert checking
    void checkThroughputAlert();
    void checkDefectRateAlert();
    void checkEfficiencyAlert();
    void checkBufferUtilizationAlert();
    
    // Data analysis
    double calculateTrend(const QList<double>& values) const;
    double calculateMovingAverage(const QList<double>& values, int windowSize) const;
    double calculateVariance(const QList<double>& values) const;
    
    // Report generation
    QJsonObject generateProductionReport() const;
    QJsonObject generateStationReport() const;
    QJsonObject generateQualityReport() const;
    QJsonObject generateEfficiencyReport() const;
    
    // Graph generation (placeholder for future implementation)
    void generateThroughputGraph();
    void generateQualityGraph();
    void generateEfficiencyGraph();
};
