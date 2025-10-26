#include "Assembler.h"
#include <QDebug>

Assembler::Assembler(QObject* parent) 
    : Station("Assembly Station", 3000, parent) {
    setDefectRate(0.02); // 2% defect rate for assembly
}

std::shared_ptr<Product> Assembler::processProduct(std::shared_ptr<Product> product) {
    if (!product) return nullptr;
    
    qDebug() << "Assembling product ID:" << product->getId() << "Type:" << product->getTypeString();
    
    // Perform assembly-specific tasks
    performAssemblyTasks(product);
    
    // Call parent implementation for common processing
    return Station::processProduct(product);
}

void Assembler::performAssemblyTasks(std::shared_ptr<Product> product) {
    if (!product) return;
    
    // Simulate different assembly times based on product type
    int baseTime = getProcessingTime();
    int actualTime = baseTime;
    
    switch (product->getType()) {
        case ProductType::REFRIGERATOR:
            actualTime = baseTime + 1000; // More complex assembly
            break;
        case ProductType::AIR_CONDITIONER:
            actualTime = baseTime + 800;
            break;
        case ProductType::WASHING_MACHINE:
            actualTime = baseTime + 600;
            break;
        case ProductType::DISHWASHER:
            actualTime = baseTime + 400;
            break;
        case ProductType::MICROWAVE:
            actualTime = baseTime; // Standard time
            break;
    }
    
    // Simulate assembly process
    msleep(actualTime - baseTime); // Additional time beyond base processing
    
    qDebug() << "Assembly completed for product" << product->getId() << "in" << actualTime << "ms";
}

#include "Assembler.moc"
