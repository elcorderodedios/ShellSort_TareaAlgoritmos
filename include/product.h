#ifndef PRODUCT_H
#define PRODUCT_H

#include <QString>
#include <QObject>
#include <QJsonObject>
#include <QJsonDocument>
#include <memory>

enum class ProductState {
    RAW_MATERIAL,
    ASSEMBLED,
    TESTED,
    QUALITY_CHECKED,
    PACKAGED,
    FINISHED
};

enum class ProductType {
    REFRIGERATOR,
    WASHING_MACHINE,
    MICROWAVE,
    DISHWASHER,
    AIR_CONDITIONER
};

class Product : public QObject
{
    Q_OBJECT

private:
    QString m_id;
    ProductType m_type;
    ProductState m_currentState;
    qint64 m_creationTime;
    qint64 m_lastProcessedTime;
    QString m_currentStation;

public:
    explicit Product(const QString& id, ProductType type, QObject* parent = nullptr);
    
    // Getters
    QString getId() const { return m_id; }
    ProductType getType() const { return m_type; }
    ProductState getCurrentState() const { return m_currentState; }
    qint64 getCreationTime() const { return m_creationTime; }
    qint64 getLastProcessedTime() const { return m_lastProcessedTime; }
    QString getCurrentStation() const { return m_currentStation; }
    
    // State management
    void advanceState();
    bool isFinished() const;
    QString getStateString() const;
    QString getTypeString() const;
    
    // Utility methods
    void showInfo() const;
    qint64 getProcessingTime() const;
    void setCurrentStation(const QString& station);
    
    // Serialization
    QJsonObject toJson() const;
    static std::shared_ptr<Product> fromJson(const QJsonObject& json);

signals:
    void stateChanged(ProductState newState);
    void stationChanged(const QString& station);

private:
    void updateLastProcessedTime();
};

#endif // PRODUCT_H
