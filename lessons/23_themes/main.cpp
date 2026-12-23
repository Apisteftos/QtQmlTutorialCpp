// Lesson 23: Themes
//
// Fifteen color themes that the user can switch at run time.
// Shows themes as data, a contrast test, a QML singleton, the palette of a window and Behavior on color.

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
    engine.loadFromModule("Lesson23", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
