#include "Product.h"
#include <QJsonObject>
#include <QStringList>

Product::Product(int id, ProductType type) 
    : m_id(id), m_type(type), m_currentState(ProductState::RAW_MATERIAL),
      m_creationTime(QDateTime::currentDateTime()), 
      m_lastProcessedTime(QDateTime::currentDateTime()) {
}

Product::Product(const QJsonObject& json) {
    fromJson(json);
}

QString Product::getTypeString() const {
    return productTypeToString(m_type);
}

QString Product::getStateString() const {
    return productStateToString(m_currentState);
}

void Product::advanceState() {
    switch (m_currentState) {
        case ProductState::RAW_MATERIAL:
            m_currentState = ProductState::ASSEMBLED;
            break;
        case ProductState::ASSEMBLED:
            m_currentState = ProductState::TESTED;
            break;
        case ProductState::TESTED:
            m_currentState = ProductState::INSPECTED;
            break;
        case ProductState::INSPECTED:
            m_currentState = ProductState::PACKAGED;
            break;
        case ProductState::PACKAGED:
            m_currentState = ProductState::FINISHED;
            break;
        case ProductState::FINISHED:
        case ProductState::DEFECTIVE:
            // No further advancement
            break;
    }
    updateProcessingTime();
}

void Product::setState(ProductState state) {
    m_currentState = state;
    updateProcessingTime();
}

bool Product::isFinished() const {
    return m_currentState == ProductState::FINISHED;
}

bool Product::isDefective() const {
    return m_currentState == ProductState::DEFECTIVE;
}

QString Product::showInfo() const {
    return QString("Product ID: %1, Type: %2, State: %3, Created: %4")
           .arg(m_id)
           .arg(getTypeString())
           .arg(getStateString())
           .arg(m_creationTime.toString("hh:mm:ss"));
}

void Product::updateProcessingTime() {
    m_lastProcessedTime = QDateTime::currentDateTime();
}

int Product::getProcessingTimeMs() const {
    return m_creationTime.msecsTo(m_lastProcessedTime);
}

QJsonObject Product::toJson() const {
    QJsonObject obj;
    obj["id"] = m_id;
    obj["type"] = getTypeString();
    obj["state"] = getStateString();
    obj["creationTime"] = m_creationTime.toString(Qt::ISODate);
    obj["lastProcessedTime"] = m_lastProcessedTime.toString(Qt::ISODate);
    return obj;
}

void Product::fromJson(const QJsonObject& json) {
    m_id = json["id"].toInt();
    m_type = stringToProductType(json["type"].toString());
    m_currentState = stringToProductState(json["state"].toString());
    m_creationTime = QDateTime::fromString(json["creationTime"].toString(), Qt::ISODate);
    m_lastProcessedTime = QDateTime::fromString(json["lastProcessedTime"].toString(), Qt::ISODate);
}

QString Product::productTypeToString(ProductType type) const {
    switch (type) {
        case ProductType::REFRIGERATOR: return "Refrigerator";
        case ProductType::WASHING_MACHINE: return "Washing Machine";
        case ProductType::DISHWASHER: return "Dishwasher";
        case ProductType::MICROWAVE: return "Microwave";
        case ProductType::AIR_CONDITIONER: return "Air Conditioner";
        default: return "Unknown";
    }
}

QString Product::productStateToString(ProductState state) const {
    switch (state) {
        case ProductState::RAW_MATERIAL: return "Raw Material";
        case ProductState::ASSEMBLED: return "Assembled";
        case ProductState::TESTED: return "Tested";
        case ProductState::INSPECTED: return "Inspected";
        case ProductState::PACKAGED: return "Packaged";
        case ProductState::FINISHED: return "Finished";
        case ProductState::DEFECTIVE: return "Defective";
        default: return "Unknown";
    }
}

ProductType Product::stringToProductType(const QString& typeStr) const {
    if (typeStr == "Refrigerator") return ProductType::REFRIGERATOR;
    if (typeStr == "Washing Machine") return ProductType::WASHING_MACHINE;
    if (typeStr == "Dishwasher") return ProductType::DISHWASHER;
    if (typeStr == "Microwave") return ProductType::MICROWAVE;
    if (typeStr == "Air Conditioner") return ProductType::AIR_CONDITIONER;
    return ProductType::REFRIGERATOR; // Default
}

ProductState Product::stringToProductState(const QString& stateStr) const {
    if (stateStr == "Raw Material") return ProductState::RAW_MATERIAL;
    if (stateStr == "Assembled") return ProductState::ASSEMBLED;
    if (stateStr == "Tested") return ProductState::TESTED;
    if (stateStr == "Inspected") return ProductState::INSPECTED;
    if (stateStr == "Packaged") return ProductState::PACKAGED;
    if (stateStr == "Finished") return ProductState::FINISHED;
    if (stateStr == "Defective") return ProductState::DEFECTIVE;
    return ProductState::RAW_MATERIAL; // Default
}
