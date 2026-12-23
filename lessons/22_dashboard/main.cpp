// Lesson 22: Sensor dashboard
//
// A dashboard with four sensor threads, ring buffers, a list model, sparklines and an export in a background task.
// This is the app that the Debian package contains. Soft real time on desktop Linux, no hard guarantees.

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
    engine.loadFromModule("Lesson22", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
