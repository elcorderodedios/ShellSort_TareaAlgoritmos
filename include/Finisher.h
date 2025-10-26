#pragma once

#include "Station.h"

class Finisher : public Station {
    Q_OBJECT

public:
    explicit Finisher(QObject* parent = nullptr);

protected:
    std::shared_ptr<Product> processProduct(std::shared_ptr<Product> product) override;

private:
    void performFinalQualityCheck(std::shared_ptr<Product> product);
    void applySerialNumbers(std::shared_ptr<Product> product);
    void generateShippingLabels(std::shared_ptr<Product> product);
    void updateInventorySystem(std::shared_ptr<Product> product);
};
