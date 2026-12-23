// Lesson 16: Threads and stop tokens
//
// Runs a search on a background thread that can be paused and stopped at any time.
// Shows std::jthread, std::stop_token, mutex, condition variable and atomics.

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
    engine.loadFromModule("Lesson16", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
