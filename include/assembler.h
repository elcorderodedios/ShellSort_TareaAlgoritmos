#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include "station.h"

class Assembler : public Station
{
    Q_OBJECT

private:
    QStringList m_assemblySteps;
    int m_currentStepIndex;
    double m_assemblyQuality;

public:
    explicit Assembler(std::shared_ptr<Buffer> inputBuffer,
                      std::shared_ptr<Buffer> outputBuffer,
                      QObject* parent = nullptr);

protected:
    bool processProduct(std::shared_ptr<Product> product) override;
    void handleError(const QString& error) override;

private:
    void initializeAssemblySteps();
    bool performAssemblyStep(const QString& step, std::shared_ptr<Product> product);
    double calculateQualityRating();

signals:
    void assemblyStepCompleted(const QString& step);
    void qualityRatingCalculated(double quality);
};

#endif // ASSEMBLER_H
