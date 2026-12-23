// Lesson 21: REST client
//
// A REST client with QNetworkAccessManager, tested against a stub server on 127.0.0.1.
// Shows GET and POST, JSON, timeouts, errors and cancel.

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
    engine.loadFromModule("Lesson21", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
