#include <QApplication>
#include <QStyleFactory>
#include <QDir>
#include <QStandardPaths>
#include <QDebug>

#include "MainWindow.h"
#include "Logger.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Set application properties
    app.setApplicationName("Production Line Simulator");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Production Simulator Corp");
    app.setOrganizationDomain("productionsimulator.com");
    
    // Set application style
    app.setStyle(QStyleFactory::create("Fusion"));
    
    // Apply dark theme
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::WindowText, Qt::white);
    darkPalette.setColor(QPalette::Base, QColor(25, 25, 25));
    darkPalette.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
    darkPalette.setColor(QPalette::ToolTipText, Qt::white);
    darkPalette.setColor(QPalette::Text, Qt::white);
    darkPalette.setColor(QPalette::Button, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ButtonText, Qt::white);
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, Qt::black);
    app.setPalette(darkPalette);
    
    // Ensure application data directory exists
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    
    // Initialize logger
    Logger* logger = Logger::instance();
    logger->setLogFile(dataDir + "/production_line.log");
    logger->info("APPLICATION", "Production Line Simulator starting...");
    
    // Create and show main window
    try {
        MainWindow mainWindow;
        mainWindow.show();
        
        logger->info("APPLICATION", "Main window created and displayed");
        
        // Start event loop
        int result = app.exec();
        
        logger->info("APPLICATION", QString("Application shutting down with code: %1").arg(result));
        return result;
        
    } catch (const std::exception& e) {
        qCritical() << "Fatal error:" << e.what();
        logger->critical("APPLICATION", QString("Fatal error: %1").arg(e.what()));
        return -1;
    } catch (...) {
        qCritical() << "Unknown fatal error occurred";
        logger->critical("APPLICATION", "Unknown fatal error occurred");
        return -1;
    }
}
