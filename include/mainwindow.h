#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QLabel>
#include <QProgressBar>
#include <QListWidget>
#include <QTableWidget>
#include <QChartView>
#include <QLineSeries>
#include <QChart>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QSplitter>
#include <memory>

#include "productioncontroller.h"
#include "threadmanager.h"
#include "logger.h"
#include "pipemanager.h"

QT_BEGIN_NAMESPACE
class QAction;
class QMenu;
class QMenuBar;
class QStatusBar;
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    // Core components
    std::unique_ptr<ProductionController> m_productionController;
    std::unique_ptr<ThreadManager> m_threadManager;
    std::unique_ptr<Logger> m_logger;
    std::unique_ptr<PipeManager> m_pipeManager;
    
    // UI Components
    QWidget* m_centralWidget;
    QSplitter* m_mainSplitter;
    
    // Control Panel
    QGroupBox* m_controlGroup;
    QPushButton* m_startButton;
    QPushButton* m_pauseButton;
    QPushButton* m_stopButton;
    QPushButton* m_resetButton;
    QSpinBox* m_productsPerMinuteSpinBox;
    
    // Status Panel
    QGroupBox* m_statusGroup;
    QLabel* m_productionStateLabel;
    QLabel* m_totalProductsLabel;
    QLabel* m_completedProductsLabel;
    QLabel* m_rejectedProductsLabel;
    QLabel* m_throughputLabel;
    QLabel* m_uptimeLabel;
    
    // Stations Panel
    QGroupBox* m_stationsGroup;
    QTableWidget* m_stationsTable;
    
    // Buffers Panel
    QGroupBox* m_buffersGroup;
    QTableWidget* m_buffersTable;
    
    // Threads Panel
    QGroupBox* m_threadsGroup;
    QTableWidget* m_threadsTable;
    
    // Statistics Panel
    QGroupBox* m_statisticsGroup;
    QChartView* m_throughputChart;
    QLineSeries* m_throughputSeries;
    QChart* m_chart;
    
    // Logs Panel
    QGroupBox* m_logsGroup;
    QTextEdit* m_logsTextEdit;
    QPushButton* m_clearLogsButton;
    QPushButton* m_saveLogsButton;
    
    // Timers
    QTimer* m_updateTimer;
    QTimer* m_chartUpdateTimer;
    
    // Menus and Actions
    QMenuBar* m_menuBar;
    QMenu* m_fileMenu;
    QMenu* m_viewMenu;
    QMenu* m_toolsMenu;
    QMenu* m_helpMenu;
    
    QAction* m_newAction;
    QAction* m_openAction;
    QAction* m_saveAction;
    QAction* m_saveAsAction;
    QAction* m_exitAction;
    QAction* m_aboutAction;
    
    // Status bar
    QStatusBar* m_statusBar;
    QLabel* m_statusLabel;
    QProgressBar* m_statusProgressBar;

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    // Control slots
    void onStartProduction();
    void onPauseProduction();
    void onStopProduction();
    void onResetProduction();
    void onProductsPerMinuteChanged(int value);
    
    // Update slots
    void updateUI();
    void updateStationsTable();
    void updateBuffersTable();
    void updateThreadsTable();
    void updateStatusLabels();
    void updateChart();
    
    // Production controller slots
    void onProductionStateChanged(ProductionState state);
    void onProductCreated(const QString& productId);
    void onProductCompleted(const QString& productId);
    void onProductRejected(const QString& productId, const QString& reason);
    void onStatisticsUpdated();
    
    // Thread manager slots
    void onThreadStarted(const QString& name);
    void onThreadFinished(const QString& name);
    void onThreadError(const QString& name, const QString& error);
    
    // Logger slots
    void onLogEntryAdded(LogLevel level, const QString& message);
    
    // UI slots
    void onClearLogs();
    void onSaveLogs();
    
    // Menu slots
    void onNewConfiguration();
    void onOpenConfiguration();
    void onSaveConfiguration();
    void onSaveAsConfiguration();
    void onAbout();

private:
    void setupUI();
    void setupControlPanel();
    void setupStatusPanel();
    void setupStationsPanel();
    void setupBuffersPanel();
    void setupThreadsPanel();
    void setupStatisticsPanel();
    void setupLogsPanel();
    void setupMenuBar();
    void setupStatusBar();
    void setupConnections();
    void setupTimers();
    
    void initializeComponents();
    void connectSignals();
    
    // UI helpers
    void setProductionControlsEnabled(bool enabled);
    void updateButtonStates();
    QString formatDuration(qint64 milliseconds);
    QString formatThroughput(double throughput);
    QColor getStateColor(StationState state);
    QString getStateIcon(StationState state);
    
    // Configuration
    void saveWindowSettings();
    void loadWindowSettings();
    bool saveConfiguration(const QString& fileName);
    bool loadConfiguration(const QString& fileName);
    
    // Chart helpers
    void initializeChart();
    void addDataToChart(double throughput);
    void clearChart();
};

#endif // MAINWINDOW_H
