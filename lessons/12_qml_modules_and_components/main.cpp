// Lesson 12: QML modules and components
//
// Builds reusable QML components with a clear interface and puts them in their
// own QML module. Also shows a singleton, Component and Loader.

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
    engine.loadFromModule("Lesson12", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
