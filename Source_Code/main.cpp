#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QString>
#include <filesystem>
#include <iostream>

#include "core/InventorySystem.h"
#include "../GUI/MainWindow.h"
#include "../GUI/Theme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("ISLAMABADINTERIOR IMS");
    app.setOrganizationName("ISLAMABADINTERIOR");
    app.setFont(QFont("Segoe UI", 10));
    app.setStyleSheet(i2::Theme::appStylesheet());

    // Locate Data directory relative to executable or project root
    QString appDir = QCoreApplication::applicationDirPath();
    std::string dataDir = (appDir + "/Data").toStdString();
    if (!std::filesystem::exists(dataDir)) {
        const QStringList candidates = {
            appDir + "/../Data",
            appDir + "/../../Data",
            QDir::currentPath() + "/Data"
        };
        for (const QString& candidate : candidates) {
            if (std::filesystem::exists(candidate.toStdString())) {
                dataDir = candidate.toStdString();
                break;
            }
        }
    }

    i2::InventorySystem system(dataDir);
    std::string loadMsg;
    system.loadOrSeedData(loadMsg);

    i2::MainWindow window(&system);

    // Optional CLI mode to capture real GUI screenshots for documentation
    for (int i = 1; i < argc; ++i) {
        QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == "--capture-screenshots" && i + 1 < argc) {
            QString outDir = QString::fromLocal8Bit(argv[i + 1]);
            window.captureAllScreenshots(outDir);
            return 0;
        }
    }

    window.show();
    return app.exec();
}
