#include "Finisher.h"
#include <QDebug>

Finisher::Finisher(QObject* parent) 
    : Station("Finishing Station", 1500, parent) {
    setDefectRate(0.005); // Very low 0.5% defect rate for final station
}

std::shared_ptr<Product> Finisher::processProduct(std::shared_ptr<Product> product) {
    if (!product) return nullptr;
    
    qDebug() << "Finishing product ID:" << product->getId();
    
    // Final finishing steps
    performFinalQualityCheck(product);
    applySerialNumbers(product);
    generateShippingLabels(product);
    updateInventorySystem(product);
    
    qDebug() << "Product" << product->getId() << "ready for shipment";
    
    // Call parent implementation for final state advancement
    return Station::processProduct(product);
}

void Finisher::performFinalQualityCheck(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Performing final quality check for product" << product->getId();
    
    // Last chance to catch any issues before shipping
    msleep(400);
    
    // This is a quick visual and completeness check
    // Major defects should have been caught in earlier stations
}

void Finisher::applySerialNumbers(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Applying serial number to product" << product->getId();
    
    // Simulate serial number application process
    msleep(200);
    
    // Generate unique serial number based on product ID and type
    QString serialNumber = QString("%1-%2-%3")
                          .arg(product->getTypeString().left(3).toUpper())
                          .arg(product->getId(), 6, 10, QChar('0'))
                          .arg(QDateTime::currentDateTime().toString("yyyyMMdd"));
    
    qDebug() << "Serial number assigned:" << serialNumber;
}

void Finisher::generateShippingLabels(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Generating shipping labels for product" << product->getId();
    
    // Simulate shipping label generation
    msleep(300);
    
    // Different shipping requirements for different product types
    switch (product->getType()) {
        case ProductType::REFRIGERATOR:
        case ProductType::AIR_CONDITIONER:
            qDebug() << "Generated freight shipping label (large appliance)";
            msleep(100); // Additional time for freight labels
            break;
        case ProductType::WASHING_MACHINE:
        case ProductType::DISHWASHER:
            qDebug() << "Generated standard heavy item shipping label";
            msleep(50);
            break;
        case ProductType::MICROWAVE:
            qDebug() << "Generated standard shipping label";
            break;
    }
}

void Finisher::updateInventorySystem(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Updating inventory system for product" << product->getId();
    
    // Simulate inventory system update
    msleep(250);
    
    // Update production database, inventory levels, etc.
    qDebug() << "Inventory updated: Product" << product->getId() 
             << "(" << product->getTypeString() << ") ready for shipment";
}

#include "Finisher.moc"
