#include "MainWindow.h"
#include "ui_MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QListWidget>
#include <QTextEdit>
#include <QGroupBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QTableWidget>
#include <QSplitter>
#include <QTabWidget>
#include <QHeaderView>
#include <QScrollArea>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QElapsedTimer>
#include <QCloseEvent>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), m_autoGenerationEnabled(false) {
    
    // Initialize production controller
    m_productionController = std::make_unique<ProductionController>(this);
    
    // Setup UI
    setupUI();
    setupMenuBar();
    setupToolBar();
    connectSignals();
    
    // Initialize display update timer
    m_updateTimer = new QTimer(this);
    m_updateTimer->setInterval(1000); // Update every second
    connect(m_updateTimer, &QTimer::timeout, this, &MainWindow::updateDisplay);
    m_updateTimer->start();
    
    // Initialize start time
    m_startTime = QDateTime::currentDateTime();
    
    // Set window properties
    setWindowTitle("Production Line Simulator v1.0");
    setMinimumSize(1200, 800);
    resize(1400, 900);
    
    // Update initial display
    updateDisplay();
    
    statusBar()->showMessage("Ready", 2000);
}

MainWindow::~MainWindow() {
    if (m_updateTimer) {
        m_updateTimer->stop();
    }
    
    if (m_productionController) {
        m_productionController->stopProduction();
    }
}

void MainWindow::setupUI() {
    // Central widget setup from UI file
    auto ui = new Ui::MainWindow;
    ui->setupUi(this);
    
    // Get references to UI elements
    m_centralWidget = centralWidget();
    m_mainSplitter = ui->mainSplitter;
    m_tabWidget = ui->mainTabWidget;
    
    // Control panel widgets
    m_startButton = ui->startButton;
    m_stopButton = ui->stopButton;
    m_pauseButton = ui->pauseButton;
    m_resumeButton = ui->resumeButton;
    m_emergencyButton = ui->emergencyButton;
    m_stateLabel = ui->stateLabel;
    
    // Configuration widgets
    m_productionRateSpinBox = ui->productionRateSpinBox;
    m_bufferSizeSpinBox = ui->bufferSizeSpinBox;
    m_configureStationButton = ui->configureStationButton;
    
    // Product management widgets
    m_productTypeCombo = ui->productTypeCombo;
    m_addProductButton = ui->addProductButton;
    m_productCountSpinBox = ui->productCountSpinBox;
    m_addMultipleButton = ui->addMultipleButton;
    m_autoGenerationButton = ui->autoGenerationButton;
    
    // Statistics widgets
    m_totalProducedLabel = ui->totalProducedLabel;
    m_totalDefectiveLabel = ui->totalDefectiveLabel;
    m_throughputLabel = ui->throughputLabel;
    m_uptimeLabel = ui->uptimeLabel;
    m_stationStatsTable = ui->stationStatsTable;
    
    // Log and thread widgets
    m_logTextEdit = ui->logTextEdit;
    m_threadListWidget = ui->threadListWidget;
    m_threadCountLabel = ui->threadCountLabel;
    
    // Setup station display
    setupStationDisplay();
    
    // Setup additional UI configurations
    m_stationStatsTable->horizontalHeader()->setStretchLastSection(true);
    m_stationStatsTable->setAlternatingRowColors(true);
    m_stationStatsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    
    // Initially disable control buttons except start
    m_stopButton->setEnabled(false);
    m_pauseButton->setEnabled(false);
    m_resumeButton->setEnabled(false);
}

void MainWindow::setupMenuBar() {
    // File menu actions
    connect(findChild<QAction*>("actionSave_Configuration"), &QAction::triggered,
            this, &MainWindow::saveConfiguration);
    connect(findChild<QAction*>("actionLoad_Configuration"), &QAction::triggered,
            this, &MainWindow::loadConfiguration);
    connect(findChild<QAction*>("actionExport_Data"), &QAction::triggered,
            this, &MainWindow::exportData);
    connect(findChild<QAction*>("actionExit"), &QAction::triggered,
            this, &QWidget::close);
    
    // Production menu actions
    connect(findChild<QAction*>("actionStart_Production"), &QAction::triggered,
            this, &MainWindow::onStartProduction);
    connect(findChild<QAction*>("actionStop_Production"), &QAction::triggered,
            this, &MainWindow::onStopProduction);
    connect(findChild<QAction*>("actionPause_Production"), &QAction::triggered,
            this, &MainWindow::onPauseProduction);
    connect(findChild<QAction*>("actionResume_Production"), &QAction::triggered,
            this, &MainWindow::onResumeProduction);
    connect(findChild<QAction*>("actionEmergency_Stop"), &QAction::triggered,
            this, &MainWindow::onEmergencyStop);
    
    // Help menu actions
    connect(findChild<QAction*>("actionAbout"), &QAction::triggered, [this]() {
        QMessageBox::about(this, "About Production Line Simulator",
                          "<h2>Production Line Simulator v1.0</h2>"
                          "<p>A comprehensive simulation of an automated appliance production line.</p>"
                          "<p>Features:</p>"
                          "<ul>"
                          "<li>Multi-threaded station processing</li>"
                          "<li>Thread synchronization with mutexes and semaphores</li>"
                          "<li>Real-time monitoring and statistics</li>"
                          "<li>Quality control and defect tracking</li>"
                          "<li>Configurable production parameters</li>"
                          "</ul>"
                          "<p>&copy; 2024 Production Simulator Corp</p>");
    });
    
    connect(findChild<QAction*>("actionAbout_Qt"), &QAction::triggered,
            qApp, &QApplication::aboutQt);
}

void MainWindow::setupToolBar() {
    // Toolbar is already setup in UI file
    // Additional customization can be added here if needed
    QToolBar* toolbar = findChild<QToolBar*>("toolBar");
    if (toolbar) {
        toolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    }
}

void MainWindow::setupStationDisplay() {
    // Get the station tab's scroll area
    QScrollArea* stationScrollArea = findChild<QScrollArea*>("stationScrollArea");
    if (!stationScrollArea) return;
    
    // Create station panel
    m_stationPanel = new QWidget();
    m_stationLayout = new QGridLayout(m_stationPanel);
    
    // Create station widgets
    QStringList stationNames = m_productionController->getStationNames();
    int row = 0;
    
    for (const QString& stationName : stationNames) {
        QWidget* stationWidget = createStationWidget(stationName);
        m_stationWidgets[stationName] = stationWidget;
        m_stationLayout->addWidget(stationWidget, row / 2, row % 2);
        row++;
    }
    
    // Add buffer displays
    setupBufferDisplay();
    
    stationScrollArea->setWidget(m_stationPanel);
}

void MainWindow::setupBufferDisplay() {
    // Add buffer widgets after stations
    QMap<QString, int> bufferSizes = m_productionController->getBufferSizes();
    int bufferRow = (m_stationWidgets.size() + 1) / 2;
    
    for (auto it = bufferSizes.begin(); it != bufferSizes.end(); ++it) {
        QWidget* bufferWidget = createBufferWidget(it.key());
        m_bufferWidgets[it.key()] = bufferWidget;
        m_stationLayout->addWidget(bufferWidget, bufferRow + (bufferRow % 2), 
                                  bufferRow % 2);
        bufferRow++;
    }
}

QWidget* MainWindow::createStationWidget(const QString& stationName) {
    QGroupBox* groupBox = new QGroupBox(stationName);
    QVBoxLayout* layout = new QVBoxLayout(groupBox);
    
    // State label
    QLabel* stateLabel = new QLabel("State: Idle");
    stateLabel->setStyleSheet("font-weight: bold; color: #4CAF50;");
    m_stationStateLabels[stationName] = stateLabel;
    layout->addWidget(stateLabel);
    
    // Processed count label
    QLabel* countLabel = new QLabel("Processed: 0");
    m_stationCountLabels[stationName] = countLabel;
    layout->addWidget(countLabel);
    
    // Progress bar
    QProgressBar* progressBar = new QProgressBar();
    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->setTextVisible(true);
    progressBar->setFormat("Throughput: 0.0 prod/min");
    m_stationProgressBars[stationName] = progressBar;
    layout->addWidget(progressBar);
    
    // Configuration button
    QPushButton* configButton = new QPushButton("Configure");
    connect(configButton, &QPushButton::clicked, [this, stationName]() {
        // Station configuration dialog would be implemented here
        bool ok;
        int processingTime = QInputDialog::getInt(this, "Configure Station",
                                                 QString("Processing time for %1 (ms):").arg(stationName),
                                                 2000, 500, 10000, 100, &ok);
        if (ok) {
            double defectRate = QInputDialog::getDouble(this, "Configure Station",
                                                      "Defect rate (0.0 - 1.0):",
                                                      0.05, 0.0, 1.0, 3, &ok);
            if (ok) {
                m_productionController->configurateStation(stationName, processingTime, defectRate);
                statusBar()->showMessage(QString("Station %1 configured").arg(stationName), 2000);
            }
        }
    });
    layout->addWidget(configButton);
    
    return groupBox;
}

QWidget* MainWindow::createBufferWidget(const QString& bufferName) {
    QGroupBox* groupBox = new QGroupBox(QString("Buffer: %1").arg(bufferName));
    QVBoxLayout* layout = new QVBoxLayout(groupBox);
    
    // Count label
    QLabel* countLabel = new QLabel("Items: 0 / 10");
    m_bufferCountLabels[bufferName] = countLabel;
    layout->addWidget(countLabel);
    
    // Progress bar showing buffer fill level
    QProgressBar* progressBar = new QProgressBar();
    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->setTextVisible(true);
    progressBar->setFormat("%p%");
    m_bufferProgressBars[bufferName] = progressBar;
    layout->addWidget(progressBar);
    
    return groupBox;
}

void MainWindow::connectSignals() {
    // Control button connections
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::onStartProduction);
    connect(m_stopButton, &QPushButton::clicked, this, &MainWindow::onStopProduction);
    connect(m_pauseButton, &QPushButton::clicked, this, &MainWindow::onPauseProduction);
    connect(m_resumeButton, &QPushButton::clicked, this, &MainWindow::onResumeProduction);
    connect(m_emergencyButton, &QPushButton::clicked, this, &MainWindow::onEmergencyStop);
    
    // Configuration connections
    connect(m_productionRateSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onConfigureProductionRate);
    connect(m_bufferSizeSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onConfigureBufferSizes);
    connect(m_configureStationButton, &QPushButton::clicked,
            this, &MainWindow::onConfigureStation);
    
    // Product management connections
    connect(m_addProductButton, &QPushButton::clicked, this, &MainWindow::onAddProduct);
    connect(m_addMultipleButton, &QPushButton::clicked, this, &MainWindow::onAddMultipleProducts);
    connect(m_autoGenerationButton, &QPushButton::toggled, this, &MainWindow::onToggleAutoGeneration);
    
    // Production controller connections
    connect(m_productionController.get(), &ProductionController::stateChanged,
            this, &MainWindow::onProductionStateChanged);
    connect(m_productionController.get(), &ProductionController::productCompleted,
            this, &MainWindow::onProductCompleted);
    connect(m_productionController.get(), &ProductionController::defectiveProductDetected,
            this, &MainWindow::onDefectiveProductDetected);
    connect(m_productionController.get(), &ProductionController::statisticsUpdated,
            this, &MainWindow::onStatisticsUpdated);
    connect(m_productionController.get(), &ProductionController::errorOccurred,
            this, &MainWindow::onProductionError);
}

void MainWindow::onStartProduction() {
    m_productionController->startProduction();
    m_startTime = QDateTime::currentDateTime();
    statusBar()->showMessage("Production started", 2000);
}

void MainWindow::onStopProduction() {
    m_productionController->stopProduction();
    statusBar()->showMessage("Production stopped", 2000);
}

void MainWindow::onPauseProduction() {
    m_productionController->pauseProduction();
    statusBar()->showMessage("Production paused", 2000);
}

void MainWindow::onResumeProduction() {
    m_productionController->resumeProduction();
    statusBar()->showMessage("Production resumed", 2000);
}

void MainWindow::onEmergencyStop() {
    int ret = QMessageBox::warning(this, "Emergency Stop",
                                  "Are you sure you want to perform an emergency stop?\n"
                                  "This will immediately terminate all processes and may result in data loss.",
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        m_productionController->emergencyStop();
        statusBar()->showMessage("EMERGENCY STOP EXECUTED", 5000);
    }
}

void MainWindow::onAddProduct() {
    int typeIndex = m_productTypeCombo->currentIndex();
    ProductType type = static_cast<ProductType>(typeIndex);
    m_productionController->addProduct(type);
    
    statusBar()->showMessage(QString("Added %1 to production line")
                           .arg(m_productTypeCombo->currentText()), 1500);
}

void MainWindow::onAddMultipleProducts() {
    int count = m_productCountSpinBox->value();
    int typeIndex = m_productTypeCombo->currentIndex();
    ProductType type = static_cast<ProductType>(typeIndex);
    
    m_productionController->addProducts(type, count);
    
    statusBar()->showMessage(QString("Added %1 %2s to production line")
                           .arg(count).arg(m_productTypeCombo->currentText()), 2000);
}

void MainWindow::onToggleAutoGeneration() {
    m_autoGenerationEnabled = m_autoGenerationButton->isChecked();
    m_productionController->setAutoProductGeneration(m_autoGenerationEnabled);
    
    m_autoGenerationButton->setText(m_autoGenerationEnabled ? 
                                   "Disable Auto Generation" : "Enable Auto Generation");
    
    statusBar()->showMessage(QString("Auto generation %1")
                           .arg(m_autoGenerationEnabled ? "enabled" : "disabled"), 2000);
}

void MainWindow::onConfigureProductionRate() {
    int rate = m_productionRateSpinBox->value();
    m_productionController->setProductionRate(rate);
    
    statusBar()->showMessage(QString("Production rate set to %1 products/minute").arg(rate), 2000);
}

void MainWindow::onConfigureBufferSizes() {
    int size = m_bufferSizeSpinBox->value();
    m_productionController->setBufferSizes(size);
    
    statusBar()->showMessage(QString("Buffer sizes set to %1").arg(size), 2000);
}

void MainWindow::onConfigureStation() {
    QStringList stationNames = m_productionController->getStationNames();
    
    bool ok;
    QString stationName = QInputDialog::getItem(this, "Configure Station",
                                               "Select station to configure:",
                                               stationNames, 0, false, &ok);
    
    if (!ok || stationName.isEmpty()) return;
    
    Station* station = m_productionController->getStation(stationName);
    if (!station) return;
    
    int processingTime = QInputDialog::getInt(this, "Configure Station",
                                            QString("Processing time for %1 (ms):").arg(stationName),
                                            station->getProcessingTime(), 500, 10000, 100, &ok);
    if (!ok) return;
    
    double defectRate = QInputDialog::getDouble(this, "Configure Station",
                                              "Defect rate (0.0 - 1.0):",
                                              station->getDefectRate(), 0.0, 1.0, 3, &ok);
    if (!ok) return;
    
    m_productionController->configurateStation(stationName, processingTime, defectRate);
    statusBar()->showMessage(QString("Station %1 configured").arg(stationName), 2000);
}

void MainWindow::onProductionStateChanged(ProductionState state) {
    QString stateText;
    QString stateColor;
    
    switch (state) {
        case ProductionState::STOPPED:
            stateText = "Stopped";
            stateColor = "#F44336"; // Red
            m_startButton->setEnabled(true);
            m_stopButton->setEnabled(false);
            m_pauseButton->setEnabled(false);
            m_resumeButton->setEnabled(false);
            break;
        case ProductionState::STARTING:
            stateText = "Starting...";
            stateColor = "#FF9800"; // Orange
            m_startButton->setEnabled(false);
            m_stopButton->setEnabled(false);
            m_pauseButton->setEnabled(false);
            m_resumeButton->setEnabled(false);
            break;
        case ProductionState::RUNNING:
            stateText = "Running";
            stateColor = "#4CAF50"; // Green
            m_startButton->setEnabled(false);
            m_stopButton->setEnabled(true);
            m_pauseButton->setEnabled(true);
            m_resumeButton->setEnabled(false);
            break;
        case ProductionState::PAUSING:
            stateText = "Pausing...";
            stateColor = "#FF9800"; // Orange
            m_startButton->setEnabled(false);
            m_stopButton->setEnabled(false);
            m_pauseButton->setEnabled(false);
            m_resumeButton->setEnabled(false);
            break;
        case ProductionState::PAUSED:
            stateText = "Paused";
            stateColor = "#2196F3"; // Blue
            m_startButton->setEnabled(false);
            m_stopButton->setEnabled(true);
            m_pauseButton->setEnabled(false);
            m_resumeButton->setEnabled(true);
            break;
        case ProductionState::STOPPING:
            stateText = "Stopping...";
            stateColor = "#FF9800"; // Orange
            m_startButton->setEnabled(false);
            m_stopButton->setEnabled(false);
            m_pauseButton->setEnabled(false);
            m_resumeButton->setEnabled(false);
            break;
        case ProductionState::ERROR:
            stateText = "ERROR";
            stateColor = "#F44336"; // Red
            m_startButton->setEnabled(true);
            m_stopButton->setEnabled(false);
            m_pauseButton->setEnabled(false);
            m_resumeButton->setEnabled(false);
            break;
    }
    
    m_stateLabel->setText(QString("State: %1").arg(stateText));
    m_stateLabel->setStyleSheet(QString("font-weight: bold; color: %1;").arg(stateColor));
}

void MainWindow::onProductCompleted(int productId, ProductType type) {
    QString productTypeStr;
    switch (type) {
        case ProductType::REFRIGERATOR: productTypeStr = "Refrigerator"; break;
        case ProductType::WASHING_MACHINE: productTypeStr = "Washing Machine"; break;
        case ProductType::DISHWASHER: productTypeStr = "Dishwasher"; break;
        case ProductType::MICROWAVE: productTypeStr = "Microwave"; break;
        case ProductType::AIR_CONDITIONER: productTypeStr = "Air Conditioner"; break;
    }
    
    QString logMessage = QString("[%1] Product completed: ID %2 (%3)")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                        .arg(productId)
                        .arg(productTypeStr);
    
    m_logTextEdit->append(logMessage);
    
    // Auto-scroll to bottom
    QTextCursor cursor = m_logTextEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    m_logTextEdit->setTextCursor(cursor);
}

void MainWindow::onDefectiveProductDetected(int productId, ProductType type, const QString& station) {
    QString productTypeStr;
    switch (type) {
        case ProductType::REFRIGERATOR: productTypeStr = "Refrigerator"; break;
        case ProductType::WASHING_MACHINE: productTypeStr = "Washing Machine"; break;
        case ProductType::DISHWASHER: productTypeStr = "Dishwasher"; break;
        case ProductType::MICROWAVE: productTypeStr = "Microwave"; break;
        case ProductType::AIR_CONDITIONER: productTypeStr = "Air Conditioner"; break;
    }
    
    QString logMessage = QString("<span style='color: #F44336;'>[%1] DEFECTIVE: ID %2 (%3) at %4</span>")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                        .arg(productId)
                        .arg(productTypeStr)
                        .arg(station);
    
    m_logTextEdit->append(logMessage);
    
    // Auto-scroll to bottom
    QTextCursor cursor = m_logTextEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    m_logTextEdit->setTextCursor(cursor);
}

void MainWindow::onStatisticsUpdated() {
    updateStatistics();
}

void MainWindow::onProductionError(const QString& error) {
    QString logMessage = QString("<span style='color: #F44336; font-weight: bold;'>[%1] ERROR: %2</span>")
                        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                        .arg(error);
    
    m_logTextEdit->append(logMessage);
    
    QMessageBox::critical(this, "Production Error", error);
}

void MainWindow::updateDisplay() {
    updateStationStatus();
    updateBufferStatus();
    updateStatistics();
    updateThreadList();
}

void MainWindow::updateStationStatus() {
    QStringList stationNames = m_productionController->getStationNames();
    
    for (const QString& stationName : stationNames) {
        Station* station = m_productionController->getStation(stationName);
        if (!station) continue;
        
        // Update state label
        if (m_stationStateLabels.contains(stationName)) {
            QString state = station->getStateString();
            QString color;
            
            if (state == "Processing") color = "#4CAF50";
            else if (state == "Paused") color = "#2196F3";
            else if (state == "Error") color = "#F44336";
            else color = "#FFC107";
            
            m_stationStateLabels[stationName]->setText(QString("State: %1").arg(state));
            m_stationStateLabels[stationName]->setStyleSheet(QString("font-weight: bold; color: %1;").arg(color));
        }
        
        // Update count label
        if (m_stationCountLabels.contains(stationName)) {
            m_stationCountLabels[stationName]->setText(
                QString("Processed: %1 | Defects: %2")
                .arg(station->getProcessedCount())
                .arg(station->getDefectCount())
            );
        }
        
        // Update progress bar (throughput)
        if (m_stationProgressBars.contains(stationName)) {
            double throughput = station->getThroughput();
            int progressValue = qMin(100, static_cast<int>(throughput * 2)); // Scale for display
            
            m_stationProgressBars[stationName]->setValue(progressValue);
            m_stationProgressBars[stationName]->setFormat(
                QString("Throughput: %1 prod/min").arg(throughput, 0, 'f', 1)
            );
        }
    }
}

void MainWindow::updateBufferStatus() {
    QMap<QString, int> bufferCounts = m_productionController->getBufferCounts();
    QMap<QString, int> bufferSizes = m_productionController->getBufferSizes();
    
    for (auto it = bufferCounts.begin(); it != bufferCounts.end(); ++it) {
        const QString& bufferName = it.key();
        int count = it.value();
        int maxSize = bufferSizes.value(bufferName, 10);
        
        if (m_bufferCountLabels.contains(bufferName)) {
            m_bufferCountLabels[bufferName]->setText(
                QString("Items: %1 / %2").arg(count).arg(maxSize)
            );
        }
        
        if (m_bufferProgressBars.contains(bufferName)) {
            int percentage = maxSize > 0 ? (count * 100 / maxSize) : 0;
            m_bufferProgressBars[bufferName]->setValue(percentage);
            
            // Color code based on fill level
            QString color;
            if (percentage < 30) color = "#4CAF50";      // Green - low
            else if (percentage < 70) color = "#FFC107"; // Yellow - medium
            else color = "#F44336";                      // Red - high
            
            m_bufferProgressBars[bufferName]->setStyleSheet(
                QString("QProgressBar::chunk { background-color: %1; }").arg(color)
            );
        }
    }
}

void MainWindow::updateStatistics() {
    // Update overall statistics
    m_totalProducedLabel->setText(QString("Total Produced: %1")
                                .arg(m_productionController->getTotalProductsProduced()));
    
    m_totalDefectiveLabel->setText(QString("Total Defective: %1")
                                 .arg(m_productionController->getTotalDefectiveProducts()));
    
    m_throughputLabel->setText(QString("Throughput: %1 prod/min")
                             .arg(m_productionController->getOverallThroughput(), 0, 'f', 2));
    
    // Update uptime
    qint64 uptimeMs = m_startTime.msecsTo(QDateTime::currentDateTime());
    m_uptimeLabel->setText(QString("Uptime: %1").arg(formatUptime(uptimeMs)));
    
    // Update station statistics table
    QStringList stationNames = m_productionController->getStationNames();
    m_stationStatsTable->setRowCount(stationNames.size());
    
    for (int i = 0; i < stationNames.size(); ++i) {
        const QString& stationName = stationNames[i];
        Station* station = m_productionController->getStation(stationName);
        if (!station) continue;
        
        m_stationStatsTable->setItem(i, 0, new QTableWidgetItem(stationName));
        m_stationStatsTable->setItem(i, 1, new QTableWidgetItem(station->getStateString()));
        m_stationStatsTable->setItem(i, 2, new QTableWidgetItem(QString::number(station->getProcessedCount())));
        m_stationStatsTable->setItem(i, 3, new QTableWidgetItem(QString::number(station->getDefectCount())));
        m_stationStatsTable->setItem(i, 4, new QTableWidgetItem(QString("%1").arg(station->getThroughput(), 0, 'f', 1)));
        
        double defectRate = station->getProcessedCount() > 0 ? 
                           (double(station->getDefectCount()) / station->getProcessedCount() * 100) : 0.0;
        m_stationStatsTable->setItem(i, 5, new QTableWidgetItem(QString("%1%").arg(defectRate, 0, 'f', 1)));
    }
}

void MainWindow::updateThreadList() {
    // This would be implemented to show active threads
    // For now, we'll show a simple count
    QStringList stationNames = m_productionController->getStationNames();
    m_threadCountLabel->setText(QString("Active Threads: %1").arg(stationNames.size()));
    
    m_threadListWidget->clear();
    for (const QString& stationName : stationNames) {
        Station* station = m_productionController->getStation(stationName);
        if (station && station->isRunning()) {
            QString itemText = QString("%1 - %2").arg(stationName).arg(station->getStateString());
            m_threadListWidget->addItem(itemText);
        }
    }
}

QString MainWindow::formatUptime(qint64 uptimeMs) const {
    qint64 seconds = uptimeMs / 1000;
    qint64 minutes = seconds / 60;
    qint64 hours = minutes / 60;
    
    return QString("%1:%2:%3")
           .arg(hours, 2, 10, QChar('0'))
           .arg(minutes % 60, 2, 10, QChar('0'))
           .arg(seconds % 60, 2, 10, QChar('0'));
}

void MainWindow::saveConfiguration() {
    QString filename = QFileDialog::getSaveFileName(this, "Save Configuration",
                                                   "production_config.json",
                                                   "JSON Files (*.json)");
    if (filename.isEmpty()) return;
    
    try {
        QJsonObject config = m_productionController->exportConfiguration();
        QJsonDocument doc(config);
        
        QFile file(filename);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(doc.toJson());
            file.close();
            statusBar()->showMessage("Configuration saved", 2000);
        } else {
            QMessageBox::warning(this, "Save Error", "Could not save configuration file");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Save Error", QString("Error saving configuration: %1").arg(e.what()));
    }
}

void MainWindow::loadConfiguration() {
    QString filename = QFileDialog::getOpenFileName(this, "Load Configuration",
                                                   "", "JSON Files (*.json)");
    if (filename.isEmpty()) return;
    
    try {
        QFile file(filename);
        if (file.open(QIODevice::ReadOnly)) {
            QByteArray data = file.readAll();
            file.close();
            
            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonObject config = doc.object();
            
            if (m_productionController->importConfiguration(config)) {
                statusBar()->showMessage("Configuration loaded", 2000);
                updateDisplay();
            } else {
                QMessageBox::warning(this, "Load Error", "Invalid configuration file");
            }
        } else {
            QMessageBox::warning(this, "Load Error", "Could not open configuration file");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Load Error", QString("Error loading configuration: %1").arg(e.what()));
    }
}

void MainWindow::exportData() {
    QString filename = QFileDialog::getSaveFileName(this, "Export Production Data",
                                                   QString("production_data_%1.json")
                                                   .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")),
                                                   "JSON Files (*.json)");
    if (filename.isEmpty()) return;
    
    try {
        QJsonObject data = m_productionController->getProductionStatistics();
        QJsonDocument doc(data);
        
        QFile file(filename);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(doc.toJson());
            file.close();
            statusBar()->showMessage("Data exported", 2000);
        } else {
            QMessageBox::warning(this, "Export Error", "Could not export data file");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Export Error", QString("Error exporting data: %1").arg(e.what()));
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (m_productionController->getState() == ProductionState::RUNNING) {
        int ret = QMessageBox::question(this, "Confirm Exit",
                                       "Production is currently running. Stop production and exit?",
                                       QMessageBox::Yes | QMessageBox::No,
                                       QMessageBox::No);
        
        if (ret == QMessageBox::Yes) {
            m_productionController->stopProduction();
            // Give some time for clean shutdown
            QTimer::singleShot(1000, [this, event]() {
                event->accept();
            });
            event->ignore();
            return;
        } else {
            event->ignore();
            return;
        }
    }
    
    event->accept();
}

#include "MainWindow.moc"
