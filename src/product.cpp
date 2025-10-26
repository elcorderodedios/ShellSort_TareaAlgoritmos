#include "product.h"
#include <QDateTime>
#include <QDebug>
#include <QJsonObject>

Product::Product(const QString& id, ProductType type, QObject* parent)
    : QObject(parent)
    , m_id(id)
    , m_type(type)
    , m_currentState(ProductState::RAW_MATERIAL)
    , m_creationTime(QDateTime::currentMSecsSinceEpoch())
    , m_lastProcessedTime(m_creationTime)
    , m_currentStation("Input")
{
}

void Product::advanceState()
{
    ProductState newState = m_currentState;
    
    switch (m_currentState) {
    case ProductState::RAW_MATERIAL:
        newState = ProductState::ASSEMBLED;
        break;
    case ProductState::ASSEMBLED:
        newState = ProductState::TESTED;
        break;
    case ProductState::TESTED:
        newState = ProductState::QUALITY_CHECKED;
        break;
    case ProductState::QUALITY_CHECKED:
        newState = ProductState::PACKAGED;
        break;
    case ProductState::PACKAGED:
        newState = ProductState::FINISHED;
        break;
    case ProductState::FINISHED:
        // Already finished, no change
        return;
    }
    
    m_currentState = newState;
    updateLastProcessedTime();
    emit stateChanged(newState);
}

bool Product::isFinished() const
{
    return m_currentState == ProductState::FINISHED;
}

QString Product::getStateString() const
{
    switch (m_currentState) {
    case ProductState::RAW_MATERIAL:
        return "Raw Material";
    case ProductState::ASSEMBLED:
        return "Assembled";
    case ProductState::TESTED:
        return "Tested";
    case ProductState::QUALITY_CHECKED:
        return "Quality Checked";
    case ProductState::PACKAGED:
        return "Packaged";
    case ProductState::FINISHED:
        return "Finished";
    default:
        return "Unknown";
    }
}

QString Product::getTypeString() const
{
    switch (m_type) {
    case ProductType::REFRIGERATOR:
        return "Refrigerator";
    case ProductType::WASHING_MACHINE:
        return "Washing Machine";
    case ProductType::MICROWAVE:
        return "Microwave";
    case ProductType::DISHWASHER:
        return "Dishwasher";
    case ProductType::AIR_CONDITIONER:
        return "Air Conditioner";
    default:
        return "Unknown";
    }
}

void Product::showInfo() const
{
    qDebug() << QString("Product [%1] - Type: %2, State: %3, Station: %4")
                .arg(m_id)
                .arg(getTypeString())
                .arg(getStateString())
                .arg(m_currentStation);
}

qint64 Product::getProcessingTime() const
{
    return QDateTime::currentMSecsSinceEpoch() - m_creationTime;
}

void Product::setCurrentStation(const QString& station)
{
    if (m_currentStation != station) {
        m_currentStation = station;
        emit stationChanged(station);
    }
}

QJsonObject Product::toJson() const
{
    QJsonObject json;
    json["id"] = m_id;
    json["type"] = static_cast<int>(m_type);
    json["currentState"] = static_cast<int>(m_currentState);
    json["creationTime"] = m_creationTime;
    json["lastProcessedTime"] = m_lastProcessedTime;
    json["currentStation"] = m_currentStation;
    return json;
}

std::shared_ptr<Product> Product::fromJson(const QJsonObject& json)
{
    QString id = json["id"].toString();
    ProductType type = static_cast<ProductType>(json["type"].toInt());
    
    auto product = std::make_shared<Product>(id, type);
    product->m_currentState = static_cast<ProductState>(json["currentState"].toInt());
    product->m_creationTime = json["creationTime"].toVariant().toLongLong();
    product->m_lastProcessedTime = json["lastProcessedTime"].toVariant().toLongLong();
    product->m_currentStation = json["currentStation"].toString();
    
    return product;
}

void Product::updateLastProcessedTime()
{
    m_lastProcessedTime = QDateTime::currentMSecsSinceEpoch();
}
