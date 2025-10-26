#pragma once

#include <QString>
#include <QJsonObject>
#include <QDateTime>

enum class ProductState {
    RAW_MATERIAL,
    ASSEMBLED,
    TESTED,
    INSPECTED,
    PACKAGED,
    FINISHED,
    DEFECTIVE
};

enum class ProductType {
    REFRIGERATOR,
    WASHING_MACHINE,
    DISHWASHER,
    MICROWAVE,
    AIR_CONDITIONER
};

class Product {
public:
    Product(int id, ProductType type);
    Product(const QJsonObject& json);
    ~Product() = default;

    // Getters
    int getId() const { return m_id; }
    ProductType getType() const { return m_type; }
    ProductState getCurrentState() const { return m_currentState; }
    QString getTypeString() const;
    QString getStateString() const;
    QDateTime getCreationTime() const { return m_creationTime; }
    QDateTime getLastProcessedTime() const { return m_lastProcessedTime; }
    
    // State management
    void advanceState();
    void setState(ProductState state);
    bool isFinished() const;
    bool isDefective() const;
    
    // Information
    QString showInfo() const;
    QJsonObject toJson() const;
    void fromJson(const QJsonObject& json);
    
    // Processing tracking
    void updateProcessingTime();
    int getProcessingTimeMs() const;

private:
    int m_id;
    ProductType m_type;
    ProductState m_currentState;
    QDateTime m_creationTime;
    QDateTime m_lastProcessedTime;
    
    QString productTypeToString(ProductType type) const;
    QString productStateToString(ProductState state) const;
    ProductType stringToProductType(const QString& typeStr) const;
    ProductState stringToProductState(const QString& stateStr) const;
};
