#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("AnyConvert"));
    app.setOrganizationName(QStringLiteral("AnyConvert"));

    qRegisterMetaType<hc::ScanResult>();

    MainWindow window;
    window.show();
    return app.exec();
}
