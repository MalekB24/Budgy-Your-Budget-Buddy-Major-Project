// Entry point for the Budgy graphical app (Qt Quick / QML).
// The console version has its own main() in src/console/main.cpp; the two
// are built as separate programs, so there is never more than one main().

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>

#include "BudgyController.h"

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);

    // These names decide where Qt stores app data on each platform.
    QGuiApplication::setOrganizationName("Budgy");
    QGuiApplication::setApplicationName("Budgy");

    // The controller loads saved data as soon as it is created.
    BudgyController controller;

    QQmlApplicationEngine engine;

    // A "context property" makes a C++ object visible to every QML file
    // under a name. In QML, `budgy.balanceText` reads from this controller.
    engine.rootContext()->setContextProperty("budgy", &controller);

    // Main.qml is compiled into the program as a resource (see CMakeLists.txt).
    const QUrl url(QStringLiteral("qrc:/Budgy/qml/Main.qml"));

    // Quit with an error if the QML file fails to load.
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);

    engine.load(url);

    return app.exec();
}
