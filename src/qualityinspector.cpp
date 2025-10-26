#include "qualityinspector.h"
#include <QDebug>
#include <QRandomGenerator>

QualityInspector::QualityInspector(std::shared_ptr<Buffer> inputBuffer,
                                 std::shared_ptr<Buffer> outputBuffer,
                                 QObject* parent)
    : Station("Quality Inspector", inputBuffer, outputBuffer, 1000, parent) // 1 second processing time
    , m_qualityThreshold(0.75) // 75% quality threshold
{
    initializeInspectionCriteria();
}

bool QualityInspector::processProduct(std::shared_ptr<Product> product)
{
    if (!product) {
        return false;
    }
    
    qDebug() << QString("Quality Inspector: Inspecting product %1 (%2)")
                .arg(product->getId())
                .arg(product->getTypeString());
    
    // Perform comprehensive quality inspection
    m_lastReport = performInspection(product);
    
    emit inspectionCompleted(product->getId(), m_lastReport.level);
    
    if (!m_lastReport.issues.isEmpty()) {
        for (const QString& issue : m_lastReport.issues) {
            emit qualityIssueFound(product->getId(), issue);
        }
    }
    
    if (m_lastReport.approved) {
        emit productApproved(product->getId());
        qDebug() << QString("Quality Inspector: Product %1 approved (Score: %.2f, Level: %2)")
                    .arg(product->getId())
                    .arg(m_lastReport.score)
                    .arg(static_cast<int>(m_lastReport.level));
        return true;
    } else {
        QString reason = m_lastReport.issues.isEmpty() ? "Quality below threshold" : m_lastReport.issues.first();
        emit productRejected(product->getId(), reason);
        qDebug() << QString("Quality Inspector: Product %1 rejected (Score: %.2f, Reason: %3)")
                    .arg(product->getId())
                    .arg(m_lastReport.score)
                    .arg(reason);
        return false;
    }
}

void QualityInspector::handleError(const QString& error)
{
    qDebug() << QString("Quality Inspector Error: %1").arg(error);
    Station::handleError(error);
}

void QualityInspector::initializeInspectionCriteria()
{
    m_inspectionCriteria = {
        "Visual appearance",
        "Structural integrity",
        "Surface finishing",
        "Component alignment",
        "Color consistency",
        "Build quality",
        "Dimensional accuracy",
        "Material defects"
    };
}

QualityReport QualityInspector::performInspection(std::shared_ptr<Product> product)
{
    QualityReport report;
    report.issues.clear();
    report.recommendations.clear();
    
    // Perform different types of inspections
    double visualScore = inspectVisualQuality(product);
    double structuralScore = inspectStructuralIntegrity(product);
    double finishingScore = inspectFinishing(product);
    
    // Calculate overall quality score (weighted average)
    report.score = (visualScore * 0.4 + structuralScore * 0.4 + finishingScore * 0.2);
    
    // Determine quality level
    report.level = determineQualityLevel(report.score);
    
    // Check if product meets quality threshold
    report.approved = (report.score >= m_qualityThreshold && report.level != QualityLevel::REJECTED);
    
    // Generate recommendations based on issues found
    report.recommendations = generateRecommendations(report.issues);
    
    return report;
}

double QualityInspector::inspectVisualQuality(std::shared_ptr<Product> product)
{
    // Simulate visual inspection time
    QThread::msleep(200);
    
    double baseScore = 0.85; // Base visual quality
    double randomFactor = QRandomGenerator::global()->generateDouble() * 0.3 - 0.15; // ±15%
    
    // Different products have different visual quality challenges
    switch (product->getType()) {
    case ProductType::REFRIGERATOR:
        baseScore = 0.88; // Generally good visual quality
        break;
    case ProductType::WASHING_MACHINE:
        baseScore = 0.82; // More exposed mechanical parts
        break;
    case ProductType::MICROWAVE:
        baseScore = 0.90; // Simple, clean design
        break;
    case ProductType::DISHWASHER:
        baseScore = 0.85; // Moderate visual complexity
        break;
    case ProductType::AIR_CONDITIONER:
        baseScore = 0.80; // Complex external design
        break;
    }
    
    double finalScore = baseScore + randomFactor;
    
    // Add issues if quality is low
    if (finalScore < 0.7) {
        m_lastReport.issues.append("Visual defects detected");
    }
    if (finalScore < 0.6) {
        m_lastReport.issues.append("Surface scratches or dents");
    }
    if (finalScore < 0.5) {
        m_lastReport.issues.append("Color inconsistency");
    }
    
    return qBound(0.0, finalScore, 1.0);
}

double QualityInspector::inspectStructuralIntegrity(std::shared_ptr<Product> product)
{
    // Simulate structural inspection time
    QThread::msleep(300);
    
    double baseScore = 0.90; // Base structural integrity
    double randomFactor = QRandomGenerator::global()->generateDouble() * 0.2 - 0.1; // ±10%
    
    // Structural integrity varies by product complexity
    switch (product->getType()) {
    case ProductType::WASHING_MACHINE:
        baseScore = 0.85; // High mechanical stress
        break;
    case ProductType::DISHWASHER:
        baseScore = 0.87; // Water pressure and vibration
        break;
    case ProductType::AIR_CONDITIONER:
        baseScore = 0.88; // Vibration and thermal stress
        break;
    case ProductType::REFRIGERATOR:
        baseScore = 0.92; // Generally stable structure
        break;
    case ProductType::MICROWAVE:
        baseScore = 0.94; // Simple, robust structure
        break;
    }
    
    double finalScore = baseScore + randomFactor;
    
    // Add issues if structural integrity is compromised
    if (finalScore < 0.8) {
        m_lastReport.issues.append("Structural weakness detected");
    }
    if (finalScore < 0.7) {
        m_lastReport.issues.append("Joint or connection issues");
    }
    if (finalScore < 0.6) {
        m_lastReport.issues.append("Critical structural defects");
    }
    
    return qBound(0.0, finalScore, 1.0);
}

double QualityInspector::inspectFinishing(std::shared_ptr<Product> product)
{
    // Simulate finishing inspection time
    QThread::msleep(150);
    
    double baseScore = 0.83; // Base finishing quality
    double randomFactor = QRandomGenerator::global()->generateDouble() * 0.25 - 0.125; // ±12.5%
    
    // Finishing quality depends on product type
    switch (product->getType()) {
    case ProductType::MICROWAVE:
        baseScore = 0.88; // Clean, simple finishing
        break;
    case ProductType::REFRIGERATOR:
        baseScore = 0.85; // Good surface finishing
        break;
    case ProductType::DISHWASHER:
        baseScore = 0.82; // Water resistance requirements
        break;
    case ProductType::WASHING_MACHINE:
        baseScore = 0.80; // Utilitarian finishing
        break;
    case ProductType::AIR_CONDITIONER:
        baseScore = 0.78; // Complex surface treatments
        break;
    }
    
    double finalScore = baseScore + randomFactor;
    
    // Add issues if finishing quality is poor
    if (finalScore < 0.75) {
        m_lastReport.issues.append("Finishing quality issues");
    }
    if (finalScore < 0.65) {
        m_lastReport.issues.append("Surface treatment defects");
    }
    if (finalScore < 0.55) {
        m_lastReport.issues.append("Poor finishing quality");
    }
    
    return qBound(0.0, finalScore, 1.0);
}

QualityLevel QualityInspector::determineQualityLevel(double score)
{
    if (score >= 0.95) {
        return QualityLevel::EXCELLENT;
    } else if (score >= 0.85) {
        return QualityLevel::GOOD;
    } else if (score >= 0.75) {
        return QualityLevel::ACCEPTABLE;
    } else if (score >= 0.60) {
        return QualityLevel::POOR;
    } else {
        return QualityLevel::REJECTED;
    }
}

QStringList QualityInspector::generateRecommendations(const QStringList& issues)
{
    QStringList recommendations;
    
    for (const QString& issue : issues) {
        if (issue.contains("Visual defects")) {
            recommendations.append("Review assembly process for visual quality control");
        }
        if (issue.contains("Structural")) {
            recommendations.append("Inspect fasteners and joint integrity");
        }
        if (issue.contains("Finishing")) {
            recommendations.append("Check surface treatment process parameters");
        }
        if (issue.contains("scratches")) {
            recommendations.append("Improve handling procedures during assembly");
        }
        if (issue.contains("Color")) {
            recommendations.append("Calibrate painting/coating equipment");
        }
    }
    
    if (recommendations.isEmpty() && !issues.isEmpty()) {
        recommendations.append("Perform detailed inspection to identify root cause");
    }
    
    return recommendations;
}
