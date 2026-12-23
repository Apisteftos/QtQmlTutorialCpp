#include "app_support.hpp"

#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

#include <print>

namespace tutorial {

void useBasicStyle()
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
}

void installAutomation(QGuiApplication& app, QQmlApplicationEngine& engine)
{
    const QString screenshotPath = qEnvironmentVariable("TUTORIAL_SCREENSHOT");
    if (!screenshotPath.isEmpty()) {
        QTimer::singleShot(1500, &app, [&app, &engine, screenshotPath] {
            const auto windows = engine.rootObjects();
            auto* window = windows.isEmpty() ? nullptr : qobject_cast<QQuickWindow*>(windows.first());
            if (window == nullptr || !window->grabWindow().save(screenshotPath)) {
                std::println(stderr, "Could not save the screenshot");
                app.exit(2);
                return;
            }
            app.quit();
        });
        return;
    }

    bool ok = false;
    const int quitAfter = qEnvironmentVariableIntValue("TUTORIAL_QUIT_AFTER_MS", &ok);
    if (ok) {
        QTimer::singleShot(quitAfter, &app, &QCoreApplication::quit);
    }
}

}  // namespace tutorial
