#include "assembler.h"
#include <QDebug>
#include <QRandomGenerator>

Assembler::Assembler(std::shared_ptr<Buffer> inputBuffer,
                    std::shared_ptr<Buffer> outputBuffer,
                    QObject* parent)
    : Station("Assembler", inputBuffer, outputBuffer, 2000, parent) // 2 seconds processing time
    , m_currentStepIndex(0)
    , m_assemblyQuality(0.0)
{
    initializeAssemblySteps();
}

bool Assembler::processProduct(std::shared_ptr<Product> product)
{
    if (!product) {
        return false;
    }
    
    qDebug() << QString("Assembler: Starting assembly of product %1 (%2)")
                .arg(product->getId())
                .arg(product->getTypeString());
    
    // Reset assembly process
    m_currentStepIndex = 0;
    m_assemblyQuality = 0.0;
    
    // Perform all assembly steps
    for (const QString& step : m_assemblySteps) {
        if (checkStopRequested()) {
            return false;
        }
        
        if (!performAssemblyStep(step, product)) {
            handleError(QString("Assembly step failed: %1").arg(step));
            return false;
        }
        
        emit assemblyStepCompleted(step);
        m_currentStepIndex++;
        
        // Check for pause during assembly
        if (checkPauseRequested()) {
            return false;
        }
    }
    
    // Calculate final quality rating
    m_assemblyQuality = calculateQualityRating();
    emit qualityRatingCalculated(m_assemblyQuality);
    
    qDebug() << QString("Assembler: Completed assembly of product %1 with quality rating %.2f")
                .arg(product->getId())
                .arg(m_assemblyQuality);
    
    return m_assemblyQuality >= 0.7; // Minimum 70% quality required
}

void Assembler::handleError(const QString& error)
{
    qDebug() << QString("Assembler Error: %1").arg(error);
    Station::handleError(error);
}

void Assembler::initializeAssemblySteps()
{
    m_assemblySteps = {
        "Mount main frame",
        "Install electrical components",
        "Connect wiring harness",
        "Mount control panel",
        "Install safety systems",
        "Attach exterior panels",
        "Install insulation",
        "Mount door/lid mechanism",
        "Install internal components",
        "Perform initial calibration"
    };
}

bool Assembler::performAssemblyStep(const QString& step, std::shared_ptr<Product> product)
{
    // Simulate different assembly times for different steps
    int stepTime = 100 + (QRandomGenerator::global()->bounded(200)); // 100-300ms per step
    QThread::msleep(stepTime);
    
    // Simulate occasional assembly issues based on product type
    double failureRate = 0.05; // 5% base failure rate
    
    // Different products have different assembly complexities
    switch (product->getType()) {
    case ProductType::AIR_CONDITIONER:
        failureRate = 0.08; // More complex assembly
        break;
    case ProductType::WASHING_MACHINE:
        failureRate = 0.07;
        break;
    case ProductType::DISHWASHER:
        failureRate = 0.06;
        break;
    case ProductType::REFRIGERATOR:
        failureRate = 0.05;
        break;
    case ProductType::MICROWAVE:
        failureRate = 0.03; // Simpler assembly
        break;
    }
    
    // Check if this step fails
    double randomValue = QRandomGenerator::global()->generateDouble();
    if (randomValue < failureRate) {
        return false; // Assembly step failed
    }
    
    // Step succeeded - contribute to quality
    m_assemblyQuality += (1.0 - randomValue) / m_assemblySteps.size();
    
    qDebug() << QString("Assembler: Completed step '%1' for product %2")
                .arg(step)
                .arg(product->getId());
    
    return true;
}

double Assembler::calculateQualityRating()
{
    // Quality is based on:
    // 1. How many steps completed successfully (already counted in m_assemblyQuality)
    // 2. Random factors affecting overall assembly quality
    
    double baseQuality = m_assemblyQuality;
    double randomFactor = 0.8 + (QRandomGenerator::global()->generateDouble() * 0.2); // 0.8-1.0
    
    double finalQuality = baseQuality * randomFactor;
    
    // Ensure quality is between 0.0 and 1.0
    return qBound(0.0, finalQuality, 1.0);
}
