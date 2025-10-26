#pragma once

#include "Station.h"

class Packager : public Station {
    Q_OBJECT

public:
    explicit Packager(QObject* parent = nullptr);

protected:
    std::shared_ptr<Product> processProduct(std::shared_ptr<Product> product) override;

private:
    void selectPackagingMaterials(std::shared_ptr<Product> product);
    void packageProduct(std::shared_ptr<Product> product);
    void addLabelsAndDocumentation(std::shared_ptr<Product> product);
    void performFinalPackagingCheck(std::shared_ptr<Product> product);
};
