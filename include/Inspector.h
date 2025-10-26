#pragma once

#include "Station.h"

class Inspector : public Station {
    Q_OBJECT

public:
    explicit Inspector(QObject* parent = nullptr);

protected:
    std::shared_ptr<Product> processProduct(std::shared_ptr<Product> product) override;

private:
    bool performVisualInspection(std::shared_ptr<Product> product);
    bool performFunctionalInspection(std::shared_ptr<Product> product);
    bool checkDocumentation(std::shared_ptr<Product> product);
};
