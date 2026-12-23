#pragma once

// The view model of the live chart. A producer thread fills a bounded ring
// buffer. A timer on the GUI thread empties it once per frame, so the UI
// runs at a fixed rate, whatever the rate of the producer is.
//
// The numbers it shows: how many samples arrived, how many were dropped
// because the UI was too slow, and how long a sample waited in the buffer.

#include "core/history.hpp"
#include "core/sample_producer.hpp"

#include "common/core/stats.hpp"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <chrono>
#include <vector>

class SignalViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(int rate READ rate WRITE setRate NOTIFY stateChanged)
    Q_PROPERTY(int bufferCapacity READ bufferCapacity CONSTANT)
    Q_PROPERTY(qulonglong received READ received NOTIFY statisticsChanged)
    Q_PROPERTY(qulonglong dropped READ dropped NOTIFY statisticsChanged)
    Q_PROPERTY(double latencyMean READ latencyMean NOTIFY statisticsChanged)
    Q_PROPERTY(double latencyMax READ latencyMax NOTIFY statisticsChanged)
    Q_PROPERTY(double framesPerSecond READ framesPerSecond NOTIFY statisticsChanged)

public:
    explicit SignalViewModel(QObject* parent = nullptr);
    ~SignalViewModel() override;

    bool running() const;
    int rate() const;
    void setRate(int hertz);
    int bufferCapacity() const;
    qulonglong received() const;
    qulonglong dropped() const;
    double latencyMean() const;  // milliseconds
    double latencyMax() const;   // milliseconds
    double framesPerSecond() const;

    // The chart reads this while the GUI thread waits for the render thread.
    const live::History& history() const { return m_history; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    // Blocks the GUI thread on purpose, to show what the buffer does then.
    Q_INVOKABLE void stall(int milliseconds);

signals:
    void stateChanged();
    void statisticsChanged();
    void frameReady();

private:
    void onFrame();

    // The producer works on the buffer, so the buffer is declared first and
    // destroyed last.
    live::SampleBuffer m_buffer;
    live::SampleProducer m_producer;
    live::History m_history;
    tutorial::RunningStats m_latency;
    std::vector<live::Sample> m_batch;
    QTimer m_timer;
    int m_rate = 200;
    qulonglong m_received = 0;
    std::uint64_t m_droppedBefore = 0;
    double m_frameMs = 16.0;
    std::chrono::steady_clock::time_point m_lastFrame;
};
