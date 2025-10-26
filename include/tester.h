#ifndef TESTER_H
#define TESTER_H

#include "station.h"

struct TestResult {
    QString testName;
    bool passed;
    QString details;
    double score;
};

class Tester : public Station
{
    Q_OBJECT

private:
    QStringList m_testSuite;
    QList<TestResult> m_lastTestResults;
    double m_passThreshold;
    int m_maxRetries;

public:
    explicit Tester(std::shared_ptr<Buffer> inputBuffer,
                   std::shared_ptr<Buffer> outputBuffer,
                   QObject* parent = nullptr);

protected:
    bool processProduct(std::shared_ptr<Product> product) override;
    void handleError(const QString& error) override;

private:
    void initializeTestSuite();
    TestResult runTest(const QString& testName, std::shared_ptr<Product> product);
    bool runFunctionalTest(std::shared_ptr<Product> product);
    bool runSafetyTest(std::shared_ptr<Product> product);
    bool runPerformanceTest(std::shared_ptr<Product> product);
    bool runElectricalTest(std::shared_ptr<Product> product);
    double calculateOverallScore() const;

signals:
    void testCompleted(const QString& testName, bool passed);
    void testSuiteFinished(double overallScore);
    void testFailed(const QString& productId, const QString& reason);
};

#endif // TESTER_H
