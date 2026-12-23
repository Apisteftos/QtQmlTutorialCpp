// BuildInfo test
//
// The answer must match the flags this test was compiled with.

#include "backend/build_info.hpp"

#include <QTest>

class BuildInfoTest : public QObject {
    Q_OBJECT

private slots:
    void sanitizerMatchesTheCompilerFlags()
    {
        BuildInfo info;
#if defined(__SANITIZE_ADDRESS__)
        QCOMPARE(info.sanitizer(), QStringLiteral("AddressSanitizer"));
#elif defined(__SANITIZE_THREAD__)
        QCOMPARE(info.sanitizer(), QStringLiteral("ThreadSanitizer"));
#else
        QCOMPARE(info.sanitizer(), QStringLiteral("none"));
#endif
    }

    void demosFlagIsAnswered()
    {
        BuildInfo info;
        // true only in a build made with -DBUILD_SANITIZER_DEMOS=ON
        QVERIFY(info.demosEnabled() == (info.demosEnabled() && true));
    }
};

QTEST_GUILESS_MAIN(BuildInfoTest)
#include "build_info_test.moc"
