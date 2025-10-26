#include "finalizer.h"
#include <QDebug>
#include <QRandomGenerator>
#include <QDateTime>

Finalizer::Finalizer(std::shared_ptr<Buffer> inputBuffer,
                    std::shared_ptr<Buffer> outputBuffer,
                    QObject* parent)
    : Station("Finalizer", inputBuffer, outputBuffer, 600, parent) // 0.6 seconds processing time
    , m_finishedProductCount(0)
{
    initializeFinalizationSteps();
}

bool Finalizer::processProduct(std::shared_ptr<Product> product)
{
    if (!product) {
        return false;
    }
    
    qDebug() << QString("Finalizer: Starting finalization of product %1 (%2)")
                .arg(product->getId())
                .arg(product->getTypeString());
    
    // Generate shipping information
    m_lastShippingInfo = generateShippingInfo(product);
    
    // Perform finalization steps
    for (const QString& step : m_finalizationSteps) {
        if (checkStopRequested()) {
            return false;
        }
        
        bool stepSuccess = false;
        
        if (step == "Final inspection") {
            stepSuccess = performFinalInspection(product);
        } else if (step == "Generate documentation") {
            stepSuccess = generateDocumentation(product);
        } else if (step == "Schedule shipping") {
            stepSuccess = scheduleShipping(product);
        } else {
            // Generic step
            QThread::msleep(30 + QRandomGenerator::global()->bounded(70));
            stepSuccess = QRandomGenerator::global()->generateDouble() > 0.01; // 1% failure rate
        }
        
        if (!stepSuccess) {
            handleError(QString("Finalization step failed: %1").arg(step));
            return false;
        }
        
        // Check for pause during finalization
        if (checkPauseRequested()) {
            return false;
        }
    }
    
    // Successfully finalized
    m_finishedProductCount++;
    emit productFinalized(product->getId());
    
    qDebug() << QString("Finalizer: Product %1 finalized successfully (Total finished: %2)")
                .arg(product->getId())
                .arg(m_finishedProductCount);
    
    return true;
}

void Finalizer::handleError(const QString& error)
{
    qDebug() << QString("Finalizer Error: %1").arg(error);
    Station::handleError(error);
}

void Finalizer::initializeFinalizationSteps()
{
    m_finalizationSteps = {
        "Final inspection",
        "Generate documentation",
        "Schedule shipping"
    };
}

ShippingInfo Finalizer::generateShippingInfo(std::shared_ptr<Product> product)
{
    ShippingInfo info;
    
    info.trackingNumber = generateTrackingNumber();
    info.destination = "Distribution Center"; // Simplified for simulation
    info.carrier = selectCarrier(product);
    info.shippingCost = calculateShippingCost(product);
    
    // Generate estimated delivery time (3-7 days from now)
    int deliveryDays = 3 + QRandomGenerator::global()->bounded(5);
    QDateTime estimatedDate = QDateTime::currentDateTime().addDays(deliveryDays);
    info.estimatedDelivery = estimatedDate.toString("yyyy-MM-dd");
    
    return info;
}

bool Finalizer::performFinalInspection(std::shared_ptr<Product> product)
{
    // Simulate final inspection time
    QThread::msleep(100 + QRandomGenerator::global()->bounded(100));
    
    // Final inspection has very high pass rate as product has already been through quality control
    double passRate = 0.995; // 99.5% pass rate
    
    bool passed = QRandomGenerator::global()->generateDouble() < passRate;
    
    emit finalInspectionCompleted(product->getId(), passed);
    
    if (passed) {
        qDebug() << QString("Finalizer: Final inspection passed for product %1")
                    .arg(product->getId());
    } else {
        qDebug() << QString("Finalizer: Final inspection failed for product %1")
                    .arg(product->getId());
    }
    
    return passed;
}

bool Finalizer::generateDocumentation(std::shared_ptr<Product> product)
{
    // Simulate documentation generation time
    QThread::msleep(80 + QRandomGenerator::global()->bounded(120));
    
    // Documentation generation is very reliable
    double successRate = 0.999; // 99.9% success rate
    
    bool success = QRandomGenerator::global()->generateDouble() < successRate;
    
    if (success) {
        emit documentationGenerated(product->getId());
        qDebug() << QString("Finalizer: Documentation generated for product %1")
                    .arg(product->getId());
    }
    
    return success;
}

bool Finalizer::scheduleShipping(std::shared_ptr<Product> product)
{
    // Simulate shipping scheduling time
    QThread::msleep(60 + QRandomGenerator::global()->bounded(90));
    
    // Shipping scheduling is usually successful
    double successRate = 0.998; // 99.8% success rate
    
    bool success = QRandomGenerator::global()->generateDouble() < successRate;
    
    if (success) {
        emit shippingScheduled(product->getId(), m_lastShippingInfo.trackingNumber);
        qDebug() << QString("Finalizer: Shipping scheduled for product %1 (Tracking: %2, Carrier: %3)")
                    .arg(product->getId())
                    .arg(m_lastShippingInfo.trackingNumber)
                    .arg(m_lastShippingInfo.carrier);
    }
    
    return success;
}

QString Finalizer::generateTrackingNumber()
{
    // Generate a realistic-looking tracking number
    QString prefix = QString("TRK%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd"));
    QString suffix = QString("%1").arg(QRandomGenerator::global()->bounded(1000000), 6, 10, QChar('0'));
    return prefix + suffix;
}

QString Finalizer::selectCarrier(std::shared_ptr<Product> product)
{
    QStringList carriers = {"FastShip Express", "ReliableCargo", "QuickDelivery", "GlobalTransport"};
    
    // Select carrier based on product type and weight
    switch (product->getType()) {
    case ProductType::MICROWAVE:
        // Smaller items can use standard carriers
        return carriers[QRandomGenerator::global()->bounded(4)];
    case ProductType::WASHING_MACHINE:
    case ProductType::REFRIGERATOR:
        // Heavy items prefer specialized carriers
        return QRandomGenerator::global()->bounded(2) == 0 ? "ReliableCargo" : "GlobalTransport";
    case ProductType::DISHWASHER:
    case ProductType::AIR_CONDITIONER:
        // Medium weight items
        return QRandomGenerator::global()->bounded(2) == 0 ? "FastShip Express" : "ReliableCargo";
    default:
        return carriers[0];
    }
}

double Finalizer::calculateShippingCost(std::shared_ptr<Product> product)
{
    double baseCost = 25.0; // Base shipping cost
    double weightMultiplier = 1.0;
    double distanceMultiplier = 1.2; // Assume standard distance
    
    // Cost varies by product weight and size
    switch (product->getType()) {
    case ProductType::MICROWAVE:
        weightMultiplier = 0.8; // Lighter, cheaper to ship
        break;
    case ProductType::DISHWASHER:
        weightMultiplier = 1.5;
        break;
    case ProductType::WASHING_MACHINE:
        weightMultiplier = 2.2; // Heavy, expensive to ship
        break;
    case ProductType::REFRIGERATOR:
        weightMultiplier = 2.5; // Heaviest, most expensive
        break;
    case ProductType::AIR_CONDITIONER:
        weightMultiplier = 1.3;
        break;
    }
    
    double finalCost = baseCost * weightMultiplier * distanceMultiplier;
    
    // Add some randomness (±10%)
    double randomFactor = 0.9 + (QRandomGenerator::global()->generateDouble() * 0.2);
    finalCost *= randomFactor;
    
    return qRound(finalCost * 100) / 100.0; // Round to 2 decimal places
}
