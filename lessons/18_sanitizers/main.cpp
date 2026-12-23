// Lesson 18: Sanitizers
//
// Finds memory and thread bugs with AddressSanitizer and ThreadSanitizer. The demo
// programs with the bugs are in asan/ and tsan/. This app only lists them.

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
    engine.loadFromModule("Lesson18", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
