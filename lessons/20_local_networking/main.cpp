// Lesson 20: Local networking
//
// A TCP server and a client for lines of text, both on 127.0.0.1.
// Shows QTcpServer, QTcpSocket, a framer for the byte stream, timeouts and limits.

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
    engine.loadFromModule("Lesson20", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
