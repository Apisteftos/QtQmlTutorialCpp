// PaintedGauge test
//
// Checks the value limits and that paint() really draws something.

#include "backend/painted_gauge.hpp"

#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QTest>

class PaintedGaugeTest : public QObject {
    Q_OBJECT

private slots:
    void valueIsLimited()
    {
        PaintedGauge gauge;
        gauge.setValue(150.0);
        QCOMPARE(gauge.value(), 100.0);
        gauge.setValue(-5.0);
        QCOMPARE(gauge.value(), 0.0);
    }

    void signalOnlyOnChange()
    {
        PaintedGauge gauge;
        QSignalSpy spy{&gauge, &PaintedGauge::valueChanged};
        gauge.setValue(30.0);
        gauge.setValue(30.0);
        QCOMPARE(spy.count(), 1);
    }

    void paintDrawsPixels()
    {
        PaintedGauge gauge;
        gauge.setSize(QSizeF{200, 200});
        gauge.setValue(80.0);

        QImage image{200, 200, QImage::Format_ARGB32_Premultiplied};
        image.fill(Qt::transparent);
        QPainter painter{&image};
        gauge.paint(&painter);
        painter.end();

        int drawn = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                drawn += qAlpha(image.pixel(x, y)) > 0 ? 1 : 0;
            }
        }
        QVERIFY(drawn > 1000);
        // The middle of the arc ring is at the top, so the top center is drawn.
        QVERIFY(qAlpha(image.pixel(100, 8)) > 0);
    }
};

QTEST_MAIN(PaintedGaugeTest)
#include "painted_gauge_test.moc"
