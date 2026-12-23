// Lesson 19: Real-time chart
//
// A producer thread, a bounded ring buffer and a chart that is drawn at a fixed frame rate.
// Shows dropped samples and measured latency. Soft real time on desktop Linux, no hard guarantees.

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
    engine.loadFromModule("Lesson19", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
