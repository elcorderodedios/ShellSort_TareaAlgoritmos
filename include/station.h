#ifndef STATION_H
#define STATION_H

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QTimer>
#include <memory>
#include "product.h"
#include "buffer.h"

enum class StationState {
    IDLE,
    WORKING,
    PAUSED,
    ERROR,
    STOPPED
};

class Station : public QThread
{
    Q_OBJECT

protected:
    QString m_name;
    StationState m_state;
    std::shared_ptr<Buffer> m_inputBuffer;
    std::shared_ptr<Buffer> m_outputBuffer;
    mutable QMutex m_stateMutex;
    QWaitCondition m_pauseCondition;
    bool m_pauseRequested;
    bool m_stopRequested;
    int m_processedCount;
    int m_errorCount;
    int m_processingTimeMs;
    qint64 m_totalProcessingTime;
    QTimer* m_heartbeatTimer;

public:
    explicit Station(const QString& name, 
                    std::shared_ptr<Buffer> inputBuffer,
                    std::shared_ptr<Buffer> outputBuffer,
                    int processingTimeMs = 1000,
                    QObject* parent = nullptr);
    
    virtual ~Station();

    // Thread control
    void run() override;
    virtual void startStation();
    virtual void pauseStation();
    virtual void resumeStation();
    virtual void stopStation();

    // Getters
    QString getName() const { return m_name; }
    StationState getState() const;
    int getProcessedCount() const;
    int getErrorCount() const;
    double getEfficiency() const;
    qint64 getAverageProcessingTime() const;

    // Buffer management
    void setInputBuffer(std::shared_ptr<Buffer> buffer);
    void setOutputBuffer(std::shared_ptr<Buffer> buffer);
    std::shared_ptr<Buffer> getInputBuffer() const { return m_inputBuffer; }
    std::shared_ptr<Buffer> getOutputBuffer() const { return m_outputBuffer; }

signals:
    void stateChanged(StationState newState);
    void productProcessed(const QString& productId);
    void errorOccurred(const QString& error);
    void statisticsUpdated();
    void heartbeat();

protected:
    // Virtual methods for specialization
    virtual bool processProduct(std::shared_ptr<Product> product) = 0;
    virtual void submitProduct(std::shared_ptr<Product> product);
    virtual void handleError(const QString& error);
    virtual void onPaused();
    virtual void onResumed();

    // Utility methods
    void setState(StationState newState);
    bool checkPauseRequested();
    bool checkStopRequested();
    void simulateProcessing();
    void updateStatistics(qint64 processingTime);

private slots:
    void onHeartbeat();

private:
    void initializeTimer();
    void cleanupTimer();
};

#endif // STATION_H
