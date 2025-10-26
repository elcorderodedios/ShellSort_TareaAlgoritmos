#include "Inspector.h"
#include <QRandomGenerator>
#include <QDebug>

Inspector::Inspector(QObject* parent) 
    : Station("Quality Inspection", 1800, parent) {
    setDefectRate(0.05); // 5% detection rate for final inspection
}

std::shared_ptr<Product> Inspector::processProduct(std::shared_ptr<Product> product) {
    if (!product) return nullptr;
    
    qDebug() << "Inspecting product ID:" << product->getId();
    
    // Perform comprehensive inspection
    bool visualOk = performVisualInspection(product);
    bool functionalOk = performFunctionalInspection(product);
    bool documentationOk = checkDocumentation(product);
    
    if (!visualOk || !functionalOk || !documentationOk) {
        qDebug() << "Product" << product->getId() << "failed quality inspection";
        product->setState(ProductState::DEFECTIVE);
        return product;
    }
    
    qDebug() << "Product" << product->getId() << "passed quality inspection";
    
    // Advance state if inspection passed
    product->advanceState();
    
    return product;
}

bool Inspector::performVisualInspection(std::shared_ptr<Product> product) {
    if (!product) return false;
    
    qDebug() << "Performing visual inspection for product" << product->getId();
    
    // Simulate visual inspection time
    msleep(600);
    
    // Check for cosmetic defects
    double defectRate = 0.03; // 3% visual defect rate
    return QRandomGenerator::global()->generateDouble() > defectRate;
}

bool Inspector::performFunctionalInspection(std::shared_ptr<Product> product) {
    if (!product) return false;
    
    qDebug() << "Performing functional inspection for product" << product->getId();
    
    // Simulate functional inspection time
    msleep(800);
    
    // Check for functional issues that might have been missed
    double defectRate = 0.02; // 2% functional defect detection rate
    
    // Some products have specific functional requirements
    switch (product->getType()) {
        case ProductType::WASHING_MACHINE:
            defectRate = 0.025; // Slightly higher due to complexity
            break;
        case ProductType::DISHWASHER:
            defectRate = 0.02;
            break;
        case ProductType::AIR_CONDITIONER:
            defectRate = 0.03; // More complex systems
            break;
        default:
            break;
    }
    
    return QRandomGenerator::global()->generateDouble() > defectRate;
}

bool Inspector::checkDocumentation(std::shared_ptr<Product> product) {
    if (!product) return false;
    
    qDebug() << "Checking documentation for product" << product->getId();
    
    // Simulate documentation check time
    msleep(400);
    
    // Documentation issues are rare but can happen
    double defectRate = 0.01; // 1% documentation issues
    return QRandomGenerator::global()->generateDouble() > defectRate;
}

#include "Inspector.moc"
