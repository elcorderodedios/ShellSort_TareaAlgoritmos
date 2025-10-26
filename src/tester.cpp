#include "tester.h"
#include <QDebug>
#include <QRandomGenerator>

Tester::Tester(std::shared_ptr<Buffer> inputBuffer,
              std::shared_ptr<Buffer> outputBuffer,
              QObject* parent)
    : Station("Tester", inputBuffer, outputBuffer, 1500, parent) // 1.5 seconds processing time
    , m_passThreshold(0.8) // 80% pass threshold
    , m_maxRetries(2)
{
    initializeTestSuite();
}

bool Tester::processProduct(std::shared_ptr<Product> product)
{
    if (!product) {
        return false;
    }
    
    qDebug() << QString("Tester: Starting tests for product %1 (%2)")
                .arg(product->getId())
                .arg(product->getTypeString());
    
    m_lastTestResults.clear();
    bool overallPassed = true;
    int retryCount = 0;
    
    do {
        overallPassed = true;
        m_lastTestResults.clear();
        
        // Run all tests in the test suite
        for (const QString& testName : m_testSuite) {
            if (checkStopRequested()) {
                return false;
            }
            
            TestResult result = runTest(testName, product);
            m_lastTestResults.append(result);
            
            emit testCompleted(testName, result.passed);
            
            if (!result.passed) {
                overallPassed = false;
                emit testFailed(product->getId(), result.details);
            }
            
            // Check for pause during testing
            if (checkPauseRequested()) {
                return false;
            }
        }
        
        double overallScore = calculateOverallScore();
        emit testSuiteFinished(overallScore);
        
        if (overallPassed && overallScore >= m_passThreshold) {
            qDebug() << QString("Tester: Product %1 passed all tests (Score: %.2f)")
                        .arg(product->getId())
                        .arg(overallScore);
            return true;
        }
        
        retryCount++;
        if (retryCount <= m_maxRetries) {
            qDebug() << QString("Tester: Product %1 failed tests, retrying (%d/%d)")
                        .arg(product->getId())
                        .arg(retryCount)
                        .arg(m_maxRetries);
            // Small delay before retry
            QThread::msleep(200);
        }
        
    } while (retryCount <= m_maxRetries);
    
    qDebug() << QString("Tester: Product %1 failed tests after %2 retries")
                .arg(product->getId())
                .arg(m_maxRetries);
    
    return false;
}

void Tester::handleError(const QString& error)
{
    qDebug() << QString("Tester Error: %1").arg(error);
    Station::handleError(error);
}

void Tester::initializeTestSuite()
{
    m_testSuite = {
        "Functional Test",
        "Safety Test", 
        "Performance Test",
        "Electrical Test"
    };
}

TestResult Tester::runTest(const QString& testName, std::shared_ptr<Product> product)
{
    TestResult result;
    result.testName = testName;
    result.passed = false;
    result.score = 0.0;
    
    // Simulate test execution time
    int testTime = 100 + QRandomGenerator::global()->bounded(300); // 100-400ms
    QThread::msleep(testTime);
    
    if (testName == "Functional Test") {
        result.passed = runFunctionalTest(product);
        result.details = result.passed ? "All functions working correctly" : "Functional issues detected";
        result.score = result.passed ? 0.9 + (QRandomGenerator::global()->generateDouble() * 0.1) : 
                                     QRandomGenerator::global()->generateDouble() * 0.6;
    }
    else if (testName == "Safety Test") {
        result.passed = runSafetyTest(product);
        result.details = result.passed ? "Safety requirements met" : "Safety violations found";
        result.score = result.passed ? 0.85 + (QRandomGenerator::global()->generateDouble() * 0.15) : 
                                     QRandomGenerator::global()->generateDouble() * 0.5;
    }
    else if (testName == "Performance Test") {
        result.passed = runPerformanceTest(product);
        result.details = result.passed ? "Performance within specifications" : "Performance below standards";
        result.score = result.passed ? 0.8 + (QRandomGenerator::global()->generateDouble() * 0.2) : 
                                     QRandomGenerator::global()->generateDouble() * 0.7;
    }
    else if (testName == "Electrical Test") {
        result.passed = runElectricalTest(product);
        result.details = result.passed ? "Electrical systems functioning" : "Electrical faults detected";
        result.score = result.passed ? 0.88 + (QRandomGenerator::global()->generateDouble() * 0.12) : 
                                     QRandomGenerator::global()->generateDouble() * 0.4;
    }
    
    return result;
}

bool Tester::runFunctionalTest(std::shared_ptr<Product> product)
{
    // Different failure rates for different product types
    double failureRate = 0.1; // 10% base failure rate
    
    switch (product->getType()) {
    case ProductType::WASHING_MACHINE:
        failureRate = 0.12; // More moving parts
        break;
    case ProductType::DISHWASHER:
        failureRate = 0.11;
        break;
    case ProductType::AIR_CONDITIONER:
        failureRate = 0.13; // Complex systems
        break;
    case ProductType::REFRIGERATOR:
        failureRate = 0.08;
        break;
    case ProductType::MICROWAVE:
        failureRate = 0.06; // Simpler functionality
        break;
    }
    
    return QRandomGenerator::global()->generateDouble() >= failureRate;
}

bool Tester::runSafetyTest(std::shared_ptr<Product> product)
{
    // Safety tests have lower failure rates but are critical
    double failureRate = 0.05; // 5% base failure rate
    
    // All products have similar safety requirements
    Q_UNUSED(product)
    
    return QRandomGenerator::global()->generateDouble() >= failureRate;
}

bool Tester::runPerformanceTest(std::shared_ptr<Product> product)
{
    // Performance tests vary by product complexity
    double failureRate = 0.15; // 15% base failure rate
    
    switch (product->getType()) {
    case ProductType::AIR_CONDITIONER:
        failureRate = 0.18; // Complex performance requirements
        break;
    case ProductType::WASHING_MACHINE:
        failureRate = 0.16;
        break;
    case ProductType::DISHWASHER:
        failureRate = 0.14;
        break;
    case ProductType::REFRIGERATOR:
        failureRate = 0.12;
        break;
    case ProductType::MICROWAVE:
        failureRate = 0.10; // Simpler performance metrics
        break;
    }
    
    return QRandomGenerator::global()->generateDouble() >= failureRate;
}

bool Tester::runElectricalTest(std::shared_ptr<Product> product)
{
    // Electrical tests have moderate failure rates
    double failureRate = 0.08; // 8% base failure rate
    
    // Similar electrical complexity across products
    Q_UNUSED(product)
    
    return QRandomGenerator::global()->generateDouble() >= failureRate;
}

double Tester::calculateOverallScore() const
{
    if (m_lastTestResults.isEmpty()) {
        return 0.0;
    }
    
    double totalScore = 0.0;
    for (const TestResult& result : m_lastTestResults) {
        totalScore += result.score;
    }
    
    return totalScore / m_lastTestResults.size();
}
