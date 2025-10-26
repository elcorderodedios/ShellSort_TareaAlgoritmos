#include "Tester.h"
#include <QRandomGenerator>
#include <QDebug>

Tester::Tester(QObject* parent) 
    : Station("Testing Station", 2500, parent) {
    setDefectRate(0.08); // 8% defect detection rate
}

std::shared_ptr<Product> Tester::processProduct(std::shared_ptr<Product> product) {
    if (!product) return nullptr;
    
    qDebug() << "Testing product ID:" << product->getId();
    
    // Perform comprehensive quality tests
    bool testsPassed = performQualityTests(product);
    
    if (!testsPassed) {
        qDebug() << "Product" << product->getId() << "failed quality tests";
        product->setState(ProductState::DEFECTIVE);
        return product;
    }
    
    qDebug() << "Product" << product->getId() << "passed all tests";
    
    // Advance state if tests passed
    product->advanceState();
    
    return product;
}

bool Tester::performQualityTests(std::shared_ptr<Product> product) {
    if (!product) return false;
    
    // Run all test sequences
    bool electricalOk = testElectricalSystems(product);
    msleep(200); // Brief pause between tests
    
    bool mechanicalOk = testMechanicalSystems(product);
    msleep(200);
    
    bool safetyOk = testSafetySystems(product);
    msleep(200);
    
    // Product passes only if all tests pass
    return electricalOk && mechanicalOk && safetyOk;
}

bool Tester::testElectricalSystems(std::shared_ptr<Product> product) {
    if (!product) return false;
    
    qDebug() << "Testing electrical systems for product" << product->getId();
    
    // Simulate electrical testing time
    msleep(800);
    
    // Higher chance of electrical issues in complex products
    double failureRate = 0.03; // Base 3% failure rate
    
    switch (product->getType()) {
        case ProductType::AIR_CONDITIONER:
        case ProductType::REFRIGERATOR:
            failureRate = 0.05; // 5% for complex appliances
            break;
        case ProductType::WASHING_MACHINE:
            failureRate = 0.04; // 4% for medium complexity
            break;
        default:
            break;
    }
    
    return QRandomGenerator::global()->generateDouble() > failureRate;
}

bool Tester::testMechanicalSystems(std::shared_ptr<Product> product) {
    if (!product) return false;
    
    qDebug() << "Testing mechanical systems for product" << product->getId();
    
    // Simulate mechanical testing time
    msleep(600);
    
    // Mechanical failure rates vary by product type
    double failureRate = 0.02; // Base 2% failure rate
    
    switch (product->getType()) {
        case ProductType::WASHING_MACHINE:
            failureRate = 0.06; // 6% for washing machines (moving parts)
            break;
        case ProductType::DISHWASHER:
            failureRate = 0.04; // 4% for dishwashers (pumps, motors)
            break;
        case ProductType::AIR_CONDITIONER:
            failureRate = 0.03; // 3% for AC units (fans, compressors)
            break;
        default:
            break;
    }
    
    return QRandomGenerator::global()->generateDouble() > failureRate;
}

bool Tester::testSafetySystems(std::shared_ptr<Product> product) {
    if (!product) return false;
    
    qDebug() << "Testing safety systems for product" << product->getId();
    
    // Simulate safety testing time
    msleep(500);
    
    // Safety tests have very low failure rate but are critical
    double failureRate = 0.01; // 1% failure rate
    
    return QRandomGenerator::global()->generateDouble() > failureRate;
}

#include "Tester.moc"
