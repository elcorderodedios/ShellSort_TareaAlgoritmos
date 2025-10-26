#include "packager.h"
#include <QDebug>
#include <QRandomGenerator>

Packager::Packager(std::shared_ptr<Buffer> inputBuffer,
                  std::shared_ptr<Buffer> outputBuffer,
                  QObject* parent)
    : Station("Packager", inputBuffer, outputBuffer, 800, parent) // 0.8 seconds processing time
{
    initializePackagingSteps();
    initializePackageMapping();
}

bool Packager::processProduct(std::shared_ptr<Product> product)
{
    if (!product) {
        return false;
    }
    
    qDebug() << QString("Packager: Starting packaging of product %1 (%2)")
                .arg(product->getId())
                .arg(product->getTypeString());
    
    // Create package info for this product
    m_lastPackageInfo = createPackageInfo(product);
    
    // Perform packaging steps in sequence
    for (const QString& step : m_packagingSteps) {
        if (checkStopRequested()) {
            return false;
        }
        
        bool stepSuccess = false;
        
        if (step == "Select packaging") {
            stepSuccess = selectPackaging(product);
        } else if (step == "Add protection") {
            stepSuccess = addProtection(product);
        } else if (step == "Seal package") {
            stepSuccess = sealPackage(product);
        } else if (step == "Add labels") {
            stepSuccess = addLabels(product);
        } else {
            // Generic step
            QThread::msleep(50 + QRandomGenerator::global()->bounded(100));
            stepSuccess = QRandomGenerator::global()->generateDouble() > 0.02; // 2% failure rate
        }
        
        if (!stepSuccess) {
            handleError(QString("Packaging step failed: %1").arg(step));
            return false;
        }
        
        emit packagingStepCompleted(step);
        
        // Check for pause during packaging
        if (checkPauseRequested()) {
            return false;
        }
    }
    
    emit packageCompleted(product->getId(), getPackageTypeString(m_lastPackageInfo.type));
    
    qDebug() << QString("Packager: Completed packaging of product %1 in %2")
                .arg(product->getId())
                .arg(getPackageTypeString(m_lastPackageInfo.type));
    
    return true;
}

void Packager::handleError(const QString& error)
{
    qDebug() << QString("Packager Error: %1").arg(error);
    Station::handleError(error);
}

void Packager::initializePackagingSteps()
{
    m_packagingSteps = {
        "Select packaging",
        "Add protection",
        "Seal package", 
        "Add labels"
    };
}

void Packager::initializePackageMapping()
{
    // Map product types to appropriate packaging types
    m_packageMapping[ProductType::MICROWAVE] = PackageType::STANDARD_BOX;
    m_packageMapping[ProductType::DISHWASHER] = PackageType::REINFORCED_BOX;
    m_packageMapping[ProductType::WASHING_MACHINE] = PackageType::WOODEN_CRATE;
    m_packageMapping[ProductType::REFRIGERATOR] = PackageType::WOODEN_CRATE;
    m_packageMapping[ProductType::AIR_CONDITIONER] = PackageType::CUSTOM_BOX;
}

PackageInfo Packager::createPackageInfo(std::shared_ptr<Product> product)
{
    PackageInfo info;
    info.type = m_packageMapping.value(product->getType(), PackageType::STANDARD_BOX);
    
    // Set dimensions and weight based on product type
    switch (product->getType()) {
    case ProductType::MICROWAVE:
        info.dimensions = "60x45x35 cm";
        info.weight = 15.5;
        info.materials = "Corrugated cardboard, foam inserts";
        break;
    case ProductType::DISHWASHER:
        info.dimensions = "85x60x60 cm";
        info.weight = 50.2;
        info.materials = "Reinforced cardboard, corner protectors, plastic wrap";
        break;
    case ProductType::WASHING_MACHINE:
        info.dimensions = "90x60x85 cm";
        info.weight = 75.8;
        info.materials = "Wooden crate, metal brackets, foam protection";
        break;
    case ProductType::REFRIGERATOR:
        info.dimensions = "180x70x70 cm";
        info.weight = 85.3;
        info.materials = "Wooden crate, metal strapping, protective plastic";
        break;
    case ProductType::AIR_CONDITIONER:
        info.dimensions = "80x30x55 cm";
        info.weight = 35.7;
        info.materials = "Custom foam-lined box, metal brackets";
        break;
    }
    
    info.labelInfo = QString("Product: %1, ID: %2, Weight: %3 kg")
                        .arg(product->getTypeString())
                        .arg(product->getId())
                        .arg(info.weight);
    
    return info;
}

bool Packager::selectPackaging(std::shared_ptr<Product> product)
{
    // Simulate packaging selection time
    QThread::msleep(100 + QRandomGenerator::global()->bounded(100));
    
    // Check if appropriate packaging is available (simulate inventory)
    double availabilityRate = 0.98; // 98% packaging availability
    
    if (QRandomGenerator::global()->generateDouble() > availabilityRate) {
        handleError("Packaging material not available");
        return false;
    }
    
    qDebug() << QString("Packager: Selected %1 packaging for product %2")
                .arg(getPackageTypeString(m_lastPackageInfo.type))
                .arg(product->getId());
    
    return true;
}

bool Packager::addProtection(std::shared_ptr<Product> product)
{
    // Simulate adding protective materials
    QThread::msleep(150 + QRandomGenerator::global()->bounded(150));
    
    // Different products need different protection levels
    double successRate = 0.99; // Base success rate
    
    switch (product->getType()) {
    case ProductType::WASHING_MACHINE:
    case ProductType::REFRIGERATOR:
        successRate = 0.97; // Heavy items need more careful handling
        break;
    case ProductType::AIR_CONDITIONER:
        successRate = 0.98; // Delicate components
        break;
    default:
        successRate = 0.99;
        break;
    }
    
    if (QRandomGenerator::global()->generateDouble() > successRate) {
        return false;
    }
    
    qDebug() << QString("Packager: Added protection materials to product %1")
                .arg(product->getId());
    
    return true;
}

bool Packager::sealPackage(std::shared_ptr<Product> product)
{
    // Simulate sealing process
    QThread::msleep(80 + QRandomGenerator::global()->bounded(120));
    
    // Sealing has high success rate but can occasionally fail
    double successRate = 0.995;
    
    if (QRandomGenerator::global()->generateDouble() > successRate) {
        return false;
    }
    
    qDebug() << QString("Packager: Sealed package for product %1")
                .arg(product->getId());
    
    return true;
}

bool Packager::addLabels(std::shared_ptr<Product> product)
{
    // Simulate labeling process
    QThread::msleep(60 + QRandomGenerator::global()->bounded(80));
    
    // Labeling is usually reliable
    double successRate = 0.997;
    
    if (QRandomGenerator::global()->generateDouble() > successRate) {
        return false;
    }
    
    emit labelingCompleted(product->getId());
    
    qDebug() << QString("Packager: Added labels to product %1: %2")
                .arg(product->getId())
                .arg(m_lastPackageInfo.labelInfo);
    
    return true;
}

QString Packager::getPackageTypeString(PackageType type) const
{
    switch (type) {
    case PackageType::STANDARD_BOX:
        return "Standard Box";
    case PackageType::REINFORCED_BOX:
        return "Reinforced Box";
    case PackageType::CUSTOM_BOX:
        return "Custom Box";
    case PackageType::FOAM_PROTECTION:
        return "Foam Protection";
    case PackageType::WOODEN_CRATE:
        return "Wooden Crate";
    default:
        return "Unknown Package";
    }
}
