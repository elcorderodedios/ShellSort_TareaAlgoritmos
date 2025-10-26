#ifndef PACKAGER_H
#define PACKAGER_H

#include "station.h"

enum class PackageType {
    STANDARD_BOX,
    REINFORCED_BOX,
    CUSTOM_BOX,
    FOAM_PROTECTION,
    WOODEN_CRATE
};

struct PackageInfo {
    PackageType type;
    QString dimensions;
    double weight;
    QString materials;
    QString labelInfo;
};

class Packager : public Station
{
    Q_OBJECT

private:
    QStringList m_packagingSteps;
    QMap<ProductType, PackageType> m_packageMapping;
    PackageInfo m_lastPackageInfo;

public:
    explicit Packager(std::shared_ptr<Buffer> inputBuffer,
                     std::shared_ptr<Buffer> outputBuffer,
                     QObject* parent = nullptr);

protected:
    bool processProduct(std::shared_ptr<Product> product) override;
    void handleError(const QString& error) override;

private:
    void initializePackagingSteps();
    void initializePackageMapping();
    PackageInfo createPackageInfo(std::shared_ptr<Product> product);
    bool selectPackaging(std::shared_ptr<Product> product);
    bool addProtection(std::shared_ptr<Product> product);
    bool sealPackage(std::shared_ptr<Product> product);
    bool addLabels(std::shared_ptr<Product> product);
    QString getPackageTypeString(PackageType type) const;

signals:
    void packagingStepCompleted(const QString& step);
    void packageCompleted(const QString& productId, const QString& packageType);
    void labelingCompleted(const QString& productId);
};

#endif // PACKAGER_H
