// Lesson 01: First window
//
// Starts a Qt Quick application and shows one window written in QML.
// main() only creates the application and the QML engine. Everything the
// user sees is defined in qml/Main.qml.

#include "common/ui/app_support.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <print>

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};
    tutorial::useBasicStyle();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] {
            std::println(stderr, "The QML file could not be loaded");
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("Lesson01", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
