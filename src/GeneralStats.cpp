#include "GeneralStats.h"
#include "ProductionController.h"
#include "Logger.h"
#include <QMutexLocker>
#include <QJsonDocument>
#include <QDateTime>
#include <QDebug>
#include <QtMath>

GeneralStats::GeneralStats(ProductionController* productionController, QObject* parent)
    : QThread(parent), m_productionController(productionController),
      m_updateInterval(2000), m_reportInterval(60000), m_historySize(1000),
      m_graphGeneration(false), m_stopRequested(false),
      m_minThroughputThreshold(5.0), m_maxDefectRateThreshold(0.1),
      m_minEfficiencyThreshold(0.7), m_maxBufferUtilizationThreshold(90) {
    
    // Create timers
    m_updateTimer = new QTimer();
    m_updateTimer->setInterval(m_updateInterval);
    m_updateTimer->moveToThread(this);
    
    m_reportTimer = new QTimer();
    m_reportTimer->setInterval(m_reportInterval);
    m_reportTimer->moveToThread(this);
    
    connect(m_updateTimer, &QTimer::timeout, this, &GeneralStats::updateStatistics);
    connect(m_reportTimer, &QTimer::timeout, this, &GeneralStats::generateReport);
    
    // Initialize metrics
    m_currentMetrics = {};
}

GeneralStats::~GeneralStats() {
    stopStatistics();
    wait(); // Wait for thread to finish
    
    if (m_updateTimer) {
        delete m_updateTimer;
    }
    if (m_reportTimer) {
        delete m_reportTimer;
    }
}

void GeneralStats::stopStatistics() {
    QMutexLocker locker(&m_mutex);
    m_stopRequested = true;
    
    if (m_updateTimer) {
        m_updateTimer->stop();
    }
    if (m_reportTimer) {
        m_reportTimer->stop();
    }
    
    quit();
}

ProductionMetrics GeneralStats::getCurrentMetrics() const {
    QMutexLocker locker(&m_mutex);
    return m_currentMetrics;
}

QList<StationMetrics> GeneralStats::getCurrentStationMetrics() const {
    QMutexLocker locker(&m_mutex);
    return m_currentStationMetrics;
}

QJsonObject GeneralStats::getStatisticsReport() const {
    QMutexLocker locker(&m_mutex);
    return generateProductionReport();
}

QJsonArray GeneralStats::getHistoricalData(int pointCount) const {
    QMutexLocker locker(&m_mutex);
    
    QJsonArray history;
    int startIndex = qMax(0, m_metricsHistory.size() - pointCount);
    
    for (int i = startIndex; i < m_metricsHistory.size(); ++i) {
        const ProductionMetrics& metrics = m_metricsHistory[i];
        
        QJsonObject point;
        point["timestamp"] = QDateTime::currentDateTime().addMSecs(-((m_metricsHistory.size() - i - 1) * m_updateInterval)).toString(Qt::ISODate);
        point["throughput"] = metrics.averageThroughput;
        point["efficiency"] = metrics.efficiency;
        point["quality_rate"] = metrics.qualityRate;
        point["total_produced"] = metrics.totalProduced;
        
        history.append(point);
    }
    
    return history;
}

void GeneralStats::run() {
    QMutexLocker locker(&m_mutex);
    
    Logger::instance()->info("STATISTICS", "General statistics thread started");
    
    if (m_updateTimer) {
        m_updateTimer->start();
    }
    if (m_reportTimer) {
        m_reportTimer->start();
    }
    
    locker.unlock();
    
    // Start the event loop
    exec();
    
    Logger::instance()->info("STATISTICS", "General statistics thread stopped");
}

void GeneralStats::updateStatistics() {
    if (m_stopRequested || !m_productionController) return;
    
    QMutexLocker locker(&m_mutex);
    
    // Calculate current metrics
    calculateProductionMetrics();
    calculateStationMetrics();
    updateHistoricalData();
    
    // Check for alerts
    checkAlerts();
    
    // Emit updated metrics
    locker.unlock();
    emit statisticsUpdated(m_currentMetrics);
    emit stationMetricsUpdated(m_currentStationMetrics);
    locker.relock();
    
    Logger::instance()->logMetric("STATISTICS", "Throughput", m_currentMetrics.averageThroughput);
    Logger::instance()->logMetric("STATISTICS", "Efficiency", m_currentMetrics.efficiency);
    Logger::instance()->logMetric("STATISTICS", "Quality Rate", m_currentMetrics.qualityRate);
}

void GeneralStats::generateReport() {
    if (m_stopRequested) return;
    
    QMutexLocker locker(&m_mutex);
    
    QJsonObject report = generateProductionReport();
    
    locker.unlock();
    emit reportGenerated(report);
    
    Logger::instance()->info("STATISTICS", "Statistics report generated");
    
    // Save statistics to file
    saveStatistics();
}

void GeneralStats::checkAlerts() {
    checkThroughputAlert();
    checkDefectRateAlert();
    checkEfficiencyAlert();
    checkBufferUtilizationAlert();
}

void GeneralStats::saveStatistics() {
    // Save current statistics to persistent storage
    QJsonObject data;
    data["current_metrics"] = QJsonObject{
        {"average_throughput", m_currentMetrics.averageThroughput},
        {"peak_throughput", m_currentMetrics.peakThroughput},
        {"efficiency", m_currentMetrics.efficiency},
        {"quality_rate", m_currentMetrics.qualityRate},
        {"total_produced", m_currentMetrics.totalProduced},
        {"total_defective", m_currentMetrics.totalDefective}
    };
    
    QJsonArray stationData;
    for (const StationMetrics& station : m_currentStationMetrics) {
        QJsonObject stationObj;
        stationObj["name"] = station.name;
        stationObj["throughput"] = station.throughput;
        stationObj["utilization"] = station.utilization;
        stationObj["defect_rate"] = station.defectRate;
        stationObj["processed_count"] = station.processedCount;
        stationObj["defect_count"] = station.defectCount;
        
        stationData.append(stationObj);
    }
    data["station_metrics"] = stationData;
    
    data["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    Logger::instance()->logPerformanceData("STATISTICS", 
                                          QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact)));
}

void GeneralStats::calculateProductionMetrics() {
    if (!m_productionController) return;
    
    m_currentMetrics.totalProduced = m_productionController->getTotalProductsProduced();
    m_currentMetrics.totalDefective = m_productionController->getTotalDefectiveProducts();
    m_currentMetrics.averageThroughput = m_productionController->getOverallThroughput();
    
    // Calculate quality rate
    if (m_currentMetrics.totalProduced > 0) {
        m_currentMetrics.qualityRate = 1.0 - (double(m_currentMetrics.totalDefective) / m_currentMetrics.totalProduced);
    } else {
        m_currentMetrics.qualityRate = 1.0;
    }
    
    // Calculate efficiency (simplified metric)
    // In a real implementation, this would consider ideal vs actual throughput
    if (m_currentMetrics.averageThroughput > 0) {
        double idealThroughput = 15.0; // Assume ideal throughput is 15 products/minute
        m_currentMetrics.efficiency = qMin(1.0, m_currentMetrics.averageThroughput / idealThroughput);
    } else {
        m_currentMetrics.efficiency = 0.0;
    }
    
    // Update peak throughput
    if (m_currentMetrics.averageThroughput > m_currentMetrics.peakThroughput) {
        m_currentMetrics.peakThroughput = m_currentMetrics.averageThroughput;
    }
    
    // Calculate total processing time (simplified)
    m_currentMetrics.totalProcessingTime = m_currentMetrics.totalProduced * 2500; // Assume 2.5s average per product
    
    // Uptime calculation would be implemented based on production controller state
    m_currentMetrics.uptimeMs = 0; // Placeholder
}

void GeneralStats::calculateStationMetrics() {
    if (!m_productionController) return;
    
    m_currentStationMetrics.clear();
    QStringList stationNames = m_productionController->getStationNames();
    
    for (const QString& stationName : stationNames) {
        Station* station = m_productionController->getStation(stationName);
        if (!station) continue;
        
        StationMetrics metrics;
        metrics.name = stationName;
        metrics.throughput = station->getThroughput();
        metrics.processedCount = station->getProcessedCount();
        metrics.defectCount = station->getDefectCount();
        metrics.averageProcessingTime = station->getAverageProcessingTime();
        
        // Calculate defect rate
        if (metrics.processedCount > 0) {
            metrics.defectRate = double(metrics.defectCount) / metrics.processedCount;
        } else {
            metrics.defectRate = 0.0;
        }
        
        // Calculate utilization (simplified)
        // In a real implementation, this would be based on actual vs available processing time
        if (station->getState() == StationState::PROCESSING) {
            metrics.utilization = 0.8 + (QRandomGenerator::global()->generateDouble() * 0.2); // 80-100%
        } else {
            metrics.utilization = 0.0;
        }
        
        metrics.totalUptime = 0; // Placeholder - would track actual uptime
        
        m_currentStationMetrics.append(metrics);
    }
}

void GeneralStats::updateHistoricalData() {
    // Add current metrics to history
    m_metricsHistory.append(m_currentMetrics);
    
    // Limit history size
    while (m_metricsHistory.size() > m_historySize) {
        m_metricsHistory.removeFirst();
    }
    
    // Update station metrics history
    for (const StationMetrics& stationMetric : m_currentStationMetrics) {
        m_stationMetricsHistory[stationMetric.name].append(stationMetric);
        
        // Limit station history size
        QList<StationMetrics>& stationHistory = m_stationMetricsHistory[stationMetric.name];
        while (stationHistory.size() > m_historySize) {
            stationHistory.removeFirst();
        }
    }
}

void GeneralStats::checkThroughputAlert() {
    if (m_currentMetrics.averageThroughput < m_minThroughputThreshold) {
        emit alertTriggered("LOW_THROUGHPUT", 
                           QString("Throughput below threshold: %1 < %2 products/min")
                           .arg(m_currentMetrics.averageThroughput, 0, 'f', 1)
                           .arg(m_minThroughputThreshold));
        
        Logger::instance()->warning("ALERTS", "Low throughput detected");
    }
}

void GeneralStats::checkDefectRateAlert() {
    double overallDefectRate = 1.0 - m_currentMetrics.qualityRate;
    
    if (overallDefectRate > m_maxDefectRateThreshold) {
        emit alertTriggered("HIGH_DEFECT_RATE",
                           QString("Defect rate above threshold: %1% > %2%")
                           .arg(overallDefectRate * 100, 0, 'f', 1)
                           .arg(m_maxDefectRateThreshold * 100));
        
        Logger::instance()->warning("ALERTS", "High defect rate detected");
    }
}

void GeneralStats::checkEfficiencyAlert() {
    if (m_currentMetrics.efficiency < m_minEfficiencyThreshold) {
        emit alertTriggered("LOW_EFFICIENCY",
                           QString("Efficiency below threshold: %1% < %2%")
                           .arg(m_currentMetrics.efficiency * 100, 0, 'f', 1)
                           .arg(m_minEfficiencyThreshold * 100));
        
        Logger::instance()->warning("ALERTS", "Low efficiency detected");
    }
}

void GeneralStats::checkBufferUtilizationAlert() {
    if (!m_productionController) return;
    
    QMap<QString, int> bufferCounts = m_productionController->getBufferCounts();
    QMap<QString, int> bufferSizes = m_productionController->getBufferSizes();
    
    for (auto it = bufferCounts.begin(); it != bufferCounts.end(); ++it) {
        const QString& bufferName = it.key();
        int count = it.value();
        int maxSize = bufferSizes.value(bufferName, 10);
        
        double utilization = maxSize > 0 ? (double(count) / maxSize * 100) : 0.0;
        
        if (utilization > m_maxBufferUtilizationThreshold) {
            emit alertTriggered("HIGH_BUFFER_UTILIZATION",
                               QString("Buffer %1 utilization: %2% > %3%")
                               .arg(bufferName)
                               .arg(utilization, 0, 'f', 1)
                               .arg(m_maxBufferUtilizationThreshold));
            
            Logger::instance()->warning("ALERTS", QString("High buffer utilization: %1").arg(bufferName));
        }
    }
}

double GeneralStats::calculateTrend(const QList<double>& values) const {
    if (values.size() < 2) return 0.0;
    
    // Simple linear trend calculation
    double sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
    int n = values.size();
    
    for (int i = 0; i < n; ++i) {
        sumX += i;
        sumY += values[i];
        sumXY += i * values[i];
        sumXX += i * i;
    }
    
    double slope = (n * sumXY - sumX * sumY) / (n * sumXX - sumX * sumX);
    return slope;
}

double GeneralStats::calculateMovingAverage(const QList<double>& values, int windowSize) const {
    if (values.isEmpty()) return 0.0;
    
    int actualWindowSize = qMin(windowSize, values.size());
    double sum = 0.0;
    
    for (int i = values.size() - actualWindowSize; i < values.size(); ++i) {
        sum += values[i];
    }
    
    return sum / actualWindowSize;
}

double GeneralStats::calculateVariance(const QList<double>& values) const {
    if (values.size() < 2) return 0.0;
    
    double mean = 0.0;
    for (double value : values) {
        mean += value;
    }
    mean /= values.size();
    
    double variance = 0.0;
    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }
    
    return variance / (values.size() - 1);
}

QJsonObject GeneralStats::generateProductionReport() const {
    QJsonObject report;
    
    report["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    report["report_type"] = "production_statistics";
    
    // Production metrics
    QJsonObject production;
    production["total_produced"] = m_currentMetrics.totalProduced;
    production["total_defective"] = m_currentMetrics.totalDefective;
    production["quality_rate"] = m_currentMetrics.qualityRate;
    production["average_throughput"] = m_currentMetrics.averageThroughput;
    production["peak_throughput"] = m_currentMetrics.peakThroughput;
    production["efficiency"] = m_currentMetrics.efficiency;
    
    report["production"] = production;
    
    // Station metrics
    QJsonArray stations;
    for (const StationMetrics& station : m_currentStationMetrics) {
        QJsonObject stationObj;
        stationObj["name"] = station.name;
        stationObj["throughput"] = station.throughput;
        stationObj["utilization"] = station.utilization;
        stationObj["defect_rate"] = station.defectRate;
        stationObj["processed_count"] = station.processedCount;
        stationObj["defect_count"] = station.defectCount;
        stationObj["average_processing_time"] = station.averageProcessingTime;
        
        stations.append(stationObj);
    }
    report["stations"] = stations;
    
    // Historical trends
    if (m_metricsHistory.size() > 1) {
        QList<double> throughputValues;
        QList<double> qualityValues;
        QList<double> efficiencyValues;
        
        for (const ProductionMetrics& metrics : m_metricsHistory) {
            throughputValues.append(metrics.averageThroughput);
            qualityValues.append(metrics.qualityRate);
            efficiencyValues.append(metrics.efficiency);
        }
        
        QJsonObject trends;
        trends["throughput_trend"] = calculateTrend(throughputValues);
        trends["quality_trend"] = calculateTrend(qualityValues);
        trends["efficiency_trend"] = calculateTrend(efficiencyValues);
        
        report["trends"] = trends;
    }
    
    return report;
}

QJsonObject GeneralStats::generateStationReport() const {
    QJsonObject report;
    report["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    report["report_type"] = "station_analysis";
    
    QJsonArray stationAnalysis;
    for (const StationMetrics& station : m_currentStationMetrics) {
        QJsonObject analysis;
        analysis["name"] = station.name;
        analysis["performance_score"] = (station.utilization + (1.0 - station.defectRate)) / 2.0;
        analysis["throughput"] = station.throughput;
        analysis["reliability"] = 1.0 - station.defectRate;
        
        // Add historical data if available
        if (m_stationMetricsHistory.contains(station.name)) {
            const QList<StationMetrics>& history = m_stationMetricsHistory[station.name];
            if (history.size() > 1) {
                QList<double> throughputHistory;
                for (const StationMetrics& histMetrics : history) {
                    throughputHistory.append(histMetrics.throughput);
                }
                analysis["throughput_trend"] = calculateTrend(throughputHistory);
                analysis["throughput_variance"] = calculateVariance(throughputHistory);
            }
        }
        
        stationAnalysis.append(analysis);
    }
    
    report["station_analysis"] = stationAnalysis;
    return report;
}

QJsonObject GeneralStats::generateQualityReport() const {
    QJsonObject report;
    report["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    report["report_type"] = "quality_analysis";
    
    report["overall_quality_rate"] = m_currentMetrics.qualityRate;
    report["total_defective"] = m_currentMetrics.totalDefective;
    report["total_produced"] = m_currentMetrics.totalProduced;
    
    // Quality by station
    QJsonArray stationQuality;
    for (const StationMetrics& station : m_currentStationMetrics) {
        QJsonObject qualityInfo;
        qualityInfo["station"] = station.name;
        qualityInfo["defect_rate"] = station.defectRate;
        qualityInfo["defect_count"] = station.defectCount;
        qualityInfo["processed_count"] = station.processedCount;
        
        stationQuality.append(qualityInfo);
    }
    report["station_quality"] = stationQuality;
    
    return report;
}

QJsonObject GeneralStats::generateEfficiencyReport() const {
    QJsonObject report;
    report["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    report["report_type"] = "efficiency_analysis";
    
    report["overall_efficiency"] = m_currentMetrics.efficiency;
    report["average_throughput"] = m_currentMetrics.averageThroughput;
    report["peak_throughput"] = m_currentMetrics.peakThroughput;
    
    // Efficiency by station
    QJsonArray stationEfficiency;
    for (const StationMetrics& station : m_currentStationMetrics) {
        QJsonObject efficiencyInfo;
        efficiencyInfo["station"] = station.name;
        efficiencyInfo["utilization"] = station.utilization;
        efficiencyInfo["throughput"] = station.throughput;
        efficiencyInfo["average_processing_time"] = station.averageProcessingTime;
        
        stationEfficiency.append(efficiencyInfo);
    }
    report["station_efficiency"] = stationEfficiency;
    
    return report;
}

void GeneralStats::generateThroughputGraph() {
    // Placeholder for graph generation
    // In a full implementation, this would create visual graphs
    Logger::instance()->debug("STATISTICS", "Throughput graph generation requested");
}

void GeneralStats::generateQualityGraph() {
    // Placeholder for graph generation
    Logger::instance()->debug("STATISTICS", "Quality graph generation requested");
}

void GeneralStats::generateEfficiencyGraph() {
    // Placeholder for graph generation
    Logger::instance()->debug("STATISTICS", "Efficiency graph generation requested");
}

#include "GeneralStats.moc"
