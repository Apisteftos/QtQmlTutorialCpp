// Lesson 07: Keyboard and accessibility
//
// Makes a window usable without a mouse: focus, tab order, key handling,
// shortcuts and the Accessible properties for assistive technology.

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
    engine.loadFromModule("Lesson07", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
