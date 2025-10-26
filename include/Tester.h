#pragma once

#include "Station.h"

class Tester : public Station {
    Q_OBJECT

public:
    explicit Tester(QObject* parent = nullptr);

protected:
    std::shared_ptr<Product> processProduct(std::shared_ptr<Product> product) override;

private:
    bool performQualityTests(std::shared_ptr<Product> product);
    bool testElectricalSystems(std::shared_ptr<Product> product);
    bool testMechanicalSystems(std::shared_ptr<Product> product);
    bool testSafetySystems(std::shared_ptr<Product> product);
};
