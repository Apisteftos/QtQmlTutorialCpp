// Lesson 10: Models and views
//
// Shows a list of books with a ListView. The model is a C++ QAbstractListModel
// over a plain C++ class, and a proxy model filters it.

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
    engine.loadFromModule("Lesson10", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
