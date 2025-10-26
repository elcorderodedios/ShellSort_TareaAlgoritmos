#pragma once

#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QTimer>
#include <memory>
#include "Product.h"
#include "Buffer.h"

enum class StationState {
    IDLE,
    PROCESSING,
    PAUSED,
    ERROR,
    STOPPED
};

class Station : public QThread {
    Q_OBJECT

public:
    Station(const QString& name, int processingTimeMs = 2000, QObject* parent = nullptr);
    virtual ~Station();

    // Station control
    void startStation();
    void pauseStation();
    void resumeStation();
    void stopStation();
    
    // Setters
    void setInputBuffer(std::shared_ptr<Buffer> inputBuffer);
    void setOutputBuffer(std::shared_ptr<Buffer> outputBuffer);
    void setProcessingTime(int timeMs) { m_processingTimeMs = timeMs; }
    void setDefectRate(double rate) { m_defectRate = qBound(0.0, rate, 1.0); }
    
    // Getters
    QString getName() const { return m_name; }
    StationState getState() const { return m_state; }
    QString getStateString() const;
    int getProcessedCount() const { return m_processedCount; }
    int getDefectCount() const { return m_defectCount; }
    int getProcessingTime() const { return m_processingTimeMs; }
    double getDefectRate() const { return m_defectRate; }
    
    // Statistics
    double getThroughput() const; // Products per minute
    int getAverageProcessingTime() const;

protected:
    virtual void run() override;
    virtual std::shared_ptr<Product> processProduct(std::shared_ptr<Product> product);
    virtual void submitProduct(std::shared_ptr<Product> product);
    
    // State management
    void setState(StationState newState);
    bool shouldContinueRunning() const;
    
    // Utility methods
    void waitForResume();
    bool simulateDefect() const;

signals:
    void stateChanged(const QString& stationName, const QString& state);
    void productProcessed(const QString& stationName, int productId);
    void errorOccurred(const QString& stationName, const QString& error);
    void statisticsUpdated(const QString& stationName, int processed, int defects, double throughput);

private:
    QString m_name;
    StationState m_state;
    int m_processingTimeMs;
    double m_defectRate;
    
    std::shared_ptr<Buffer> m_inputBuffer;
    std::shared_ptr<Buffer> m_outputBuffer;
    
    // Thread synchronization
    mutable QMutex m_stateMutex;
    QWaitCondition m_pauseCondition;
    
    // Statistics
    int m_processedCount;
    int m_defectCount;
    QDateTime m_startTime;
    QList<int> m_processingTimes;
    
    void updateStatistics();
};
