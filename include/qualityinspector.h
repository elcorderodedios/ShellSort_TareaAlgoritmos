#ifndef QUALITYINSPECTOR_H
#define QUALITYINSPECTOR_H

#include "station.h"

enum class QualityLevel {
    EXCELLENT,
    GOOD,
    ACCEPTABLE,
    POOR,
    REJECTED
};

struct QualityReport {
    QualityLevel level;
    double score;
    QStringList issues;
    QStringList recommendations;
    bool approved;
};

class QualityInspector : public Station
{
    Q_OBJECT

private:
    QStringList m_inspectionCriteria;
    double m_qualityThreshold;
    QualityReport m_lastReport;

public:
    explicit QualityInspector(std::shared_ptr<Buffer> inputBuffer,
                             std::shared_ptr<Buffer> outputBuffer,
                             QObject* parent = nullptr);

protected:
    bool processProduct(std::shared_ptr<Product> product) override;
    void handleError(const QString& error) override;

private:
    void initializeInspectionCriteria();
    QualityReport performInspection(std::shared_ptr<Product> product);
    double inspectVisualQuality(std::shared_ptr<Product> product);
    double inspectStructuralIntegrity(std::shared_ptr<Product> product);
    double inspectFinishing(std::shared_ptr<Product> product);
    QualityLevel determineQualityLevel(double score);
    QStringList generateRecommendations(const QStringList& issues);

signals:
    void inspectionCompleted(const QString& productId, QualityLevel level);
    void qualityIssueFound(const QString& productId, const QString& issue);
    void productApproved(const QString& productId);
    void productRejected(const QString& productId, const QString& reason);
};

#endif // QUALITYINSPECTOR_H
