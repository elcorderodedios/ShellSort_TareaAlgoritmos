#ifndef FINALIZER_H
#define FINALIZER_H

#include "station.h"

struct ShippingInfo {
    QString trackingNumber;
    QString destination;
    QString carrier;
    QString estimatedDelivery;
    double shippingCost;
};

class Finalizer : public Station
{
    Q_OBJECT

private:
    QStringList m_finalizationSteps;
    ShippingInfo m_lastShippingInfo;
    int m_finishedProductCount;

public:
    explicit Finalizer(std::shared_ptr<Buffer> inputBuffer,
                      std::shared_ptr<Buffer> outputBuffer,
                      QObject* parent = nullptr);

    int getFinishedProductCount() const { return m_finishedProductCount; }

protected:
    bool processProduct(std::shared_ptr<Product> product) override;
    void handleError(const QString& error) override;

private:
    void initializeFinalizationSteps();
    ShippingInfo generateShippingInfo(std::shared_ptr<Product> product);
    bool performFinalInspection(std::shared_ptr<Product> product);
    bool generateDocumentation(std::shared_ptr<Product> product);
    bool scheduleShipping(std::shared_ptr<Product> product);
    QString generateTrackingNumber();
    QString selectCarrier(std::shared_ptr<Product> product);
    double calculateShippingCost(std::shared_ptr<Product> product);

signals:
    void productFinalized(const QString& productId);
    void shippingScheduled(const QString& productId, const QString& trackingNumber);
    void documentationGenerated(const QString& productId);
    void finalInspectionCompleted(const QString& productId, bool passed);
};

#endif // FINALIZER_H
