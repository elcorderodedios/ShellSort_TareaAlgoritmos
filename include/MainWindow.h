#pragma once

#include <QMainWindow>
#include <QTimer>
#include <QJsonObject>
#include <memory>

QT_BEGIN_NAMESPACE
class QVBoxLayout;
class QHBoxLayout;
class QGridLayout;
class QPushButton;
class QLabel;
class QProgressBar;
class QListWidget;
class QTextEdit;
class QGroupBox;
class QSpinBox;
class QDoubleSpinBox;
class QComboBox;
class QTableWidget;
class QSplitter;
class QTabWidget;
QT_END_NAMESPACE

#include "ProductionController.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // Production control
    void onStartProduction();
    void onStopProduction();
    void onPauseProduction();
    void onResumeProduction();
    void onEmergencyStop();
    
    // Product management
    void onAddProduct();
    void onAddMultipleProducts();
    void onToggleAutoGeneration();
    
    // Configuration
    void onConfigureProductionRate();
    void onConfigureBufferSizes();
    void onConfigureStation();
    
    // Production controller events
    void onProductionStateChanged(ProductionState state);
    void onProductCompleted(int productId, ProductType type);
    void onDefectiveProductDetected(int productId, ProductType type, const QString& station);
    void onStatisticsUpdated();
    void onProductionError(const QString& error);
    
    // UI updates
    void updateDisplay();
    void updateStationStatus();
    void updateBufferStatus();
    void updateStatistics();
    void updateThreadList();
    void updateLogDisplay();
    
    // File operations
    void saveConfiguration();
    void loadConfiguration();
    void exportData();

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupControlPanel();
    void setupStationDisplay();
    void setupBufferDisplay();
    void setupStatisticsPanel();
    void setupLogPanel();
    void setupThreadPanel();
    void connectSignals();
    
    // UI helper methods
    QGroupBox* createControlGroup();
    QGroupBox* createConfigurationGroup();
    QGroupBox* createProductGroup();
    QWidget* createStationWidget(const QString& stationName);
    QWidget* createBufferWidget(const QString& bufferName);
    
    void updateStationWidget(const QString& stationName);
    void updateBufferWidget(const QString& bufferName);
    QString formatUptime(qint64 uptimeMs) const;
    QString formatThroughput(double throughput) const;
    
    // Core components
    std::unique_ptr<ProductionController> m_productionController;
    
    // UI update timer
    QTimer* m_updateTimer;
    
    // Main layout widgets
    QWidget* m_centralWidget;
    QSplitter* m_mainSplitter;
    QTabWidget* m_tabWidget;
    
    // Control panel widgets
    QGroupBox* m_controlGroup;
    QPushButton* m_startButton;
    QPushButton* m_stopButton;
    QPushButton* m_pauseButton;
    QPushButton* m_resumeButton;
    QPushButton* m_emergencyButton;
    QLabel* m_stateLabel;
    
    // Configuration widgets
    QGroupBox* m_configGroup;
    QSpinBox* m_productionRateSpinBox;
    QSpinBox* m_bufferSizeSpinBox;
    QPushButton* m_configureStationButton;
    
    // Product management widgets
    QGroupBox* m_productGroup;
    QComboBox* m_productTypeCombo;
    QPushButton* m_addProductButton;
    QSpinBox* m_productCountSpinBox;
    QPushButton* m_addMultipleButton;
    QPushButton* m_autoGenerationButton;
    
    // Station display
    QWidget* m_stationPanel;
    QGridLayout* m_stationLayout;
    QMap<QString, QWidget*> m_stationWidgets;
    QMap<QString, QLabel*> m_stationStateLabels;
    QMap<QString, QLabel*> m_stationCountLabels;
    QMap<QString, QProgressBar*> m_stationProgressBars;
    
    // Buffer display
    QWidget* m_bufferPanel;
    QGridLayout* m_bufferLayout;
    QMap<QString, QWidget*> m_bufferWidgets;
    QMap<QString, QLabel*> m_bufferCountLabels;
    QMap<QString, QProgressBar*> m_bufferProgressBars;
    
    // Statistics panel
    QWidget* m_statisticsPanel;
    QLabel* m_totalProducedLabel;
    QLabel* m_totalDefectiveLabel;
    QLabel* m_throughputLabel;
    QLabel* m_uptimeLabel;
    QTableWidget* m_stationStatsTable;
    
    // Log panel
    QWidget* m_logPanel;
    QTextEdit* m_logTextEdit;
    
    // Thread panel
    QWidget* m_threadPanel;
    QListWidget* m_threadListWidget;
    QLabel* m_threadCountLabel;
    
    // Status tracking
    bool m_autoGenerationEnabled;
    QDateTime m_startTime;
};
