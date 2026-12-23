// Lesson 14: Saving data
//
// Saves notes three ways: preferences with QSettings, an export file in JSON and
// a database with SQLite through Qt SQL. All errors are returned, not hidden.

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
    engine.loadFromModule("Lesson14", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
