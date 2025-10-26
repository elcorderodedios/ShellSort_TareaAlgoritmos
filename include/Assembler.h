#pragma once

#include "Station.h"

class Assembler : public Station {
    Q_OBJECT

public:
    explicit Assembler(QObject* parent = nullptr);

protected:
    std::shared_ptr<Product> processProduct(std::shared_ptr<Product> product) override;

private:
    void performAssemblyTasks(std::shared_ptr<Product> product);
};
