#include "Packager.h"
#include <QDebug>

Packager::Packager(QObject* parent) 
    : Station("Packaging Station", 2200, parent) {
    setDefectRate(0.01); // 1% packaging defect rate
}

std::shared_ptr<Product> Packager::processProduct(std::shared_ptr<Product> product) {
    if (!product) return nullptr;
    
    qDebug() << "Packaging product ID:" << product->getId();
    
    // Step-by-step packaging process
    selectPackagingMaterials(product);
    packageProduct(product);
    addLabelsAndDocumentation(product);
    performFinalPackagingCheck(product);
    
    qDebug() << "Packaging completed for product" << product->getId();
    
    // Call parent implementation for state advancement and defect simulation
    return Station::processProduct(product);
}

void Packager::selectPackagingMaterials(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Selecting packaging materials for" << product->getTypeString();
    
    // Different packaging requirements for different products
    int selectionTime = 300; // Base time
    
    switch (product->getType()) {
        case ProductType::REFRIGERATOR:
        case ProductType::AIR_CONDITIONER:
            selectionTime = 500; // Larger products need more robust packaging
            break;
        case ProductType::WASHING_MACHINE:
            selectionTime = 450;
            break;
        case ProductType::DISHWASHER:
            selectionTime = 400;
            break;
        case ProductType::MICROWAVE:
            selectionTime = 300; // Smaller, simpler packaging
            break;
    }
    
    msleep(selectionTime);
}

void Packager::packageProduct(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Packaging product" << product->getId();
    
    // Simulate packaging time based on product complexity
    int packagingTime = 800; // Base packaging time
    
    switch (product->getType()) {
        case ProductType::REFRIGERATOR:
            packagingTime = 1200; // Complex packaging for large appliance
            break;
        case ProductType::AIR_CONDITIONER:
            packagingTime = 1000;
            break;
        case ProductType::WASHING_MACHINE:
            packagingTime = 900;
            break;
        case ProductType::DISHWASHER:
            packagingTime = 850;
            break;
        case ProductType::MICROWAVE:
            packagingTime = 600;
            break;
    }
    
    msleep(packagingTime);
}

void Packager::addLabelsAndDocumentation(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Adding labels and documentation for product" << product->getId();
    
    // Simulate labeling and documentation process
    msleep(400);
    
    // Each product type has specific documentation requirements
    switch (product->getType()) {
        case ProductType::REFRIGERATOR:
        case ProductType::AIR_CONDITIONER:
            msleep(200); // Additional time for energy efficiency labels
            break;
        case ProductType::WASHING_MACHINE:
        case ProductType::DISHWASHER:
            msleep(150); // Water efficiency information
            break;
        default:
            break;
    }
}

void Packager::performFinalPackagingCheck(std::shared_ptr<Product> product) {
    if (!product) return;
    
    qDebug() << "Performing final packaging check for product" << product->getId();
    
    // Quick final inspection of packaging quality
    msleep(300);
    
    // Check packaging integrity, label placement, etc.
    // This is handled by the parent class's defect simulation
}

#include "Packager.moc"
