// Lesson 09: The C++ / QML bridge
//
// Shows how a C++ class becomes a QML type. SensorViewModel is declared with
// QML_ELEMENT, so qt_add_qml_module registers it and QML can create it like
// any other item. No context properties are used.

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
    engine.loadFromModule("Lesson09", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
