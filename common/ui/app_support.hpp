#pragma once

// Small helpers shared by the lesson apps.
//
//   useBasicStyle()      selects the Qt Quick Controls "Basic" style, which
//                        the shared components are designed for.
//   installAutomation()  reads two environment variables, used by the tests
//                        and the screenshot script:
//                          TUTORIAL_QUIT_AFTER_MS  quit after this many ms
//                          TUTORIAL_SCREENSHOT     save the first window as a
//                                                  PNG file, then quit

class QGuiApplication;
class QQmlApplicationEngine;

namespace tutorial {

void useBasicStyle();
void installAutomation(QGuiApplication& app, QQmlApplicationEngine& engine);

}  // namespace tutorial
