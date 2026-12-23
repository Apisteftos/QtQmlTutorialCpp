#pragma once

// The view model of the dashboard. It starts the sensor threads, takes their
// readings once per frame, and writes a report in a background task.
//
// Threads: every sensor has its own thread and only writes into a buffer.
// The report is written by QtConcurrent on a thread of the global pool. Both
// give their result back to the GUI thread. No QML object is touched from them.

#include "backend/sensor_model.hpp"

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <chrono>
#include <expected>
#include <filesystem>
#include <string>

class DashboardViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(SensorModel* sensors READ sensors CONSTANT)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(int alarmCount READ alarmCount NOTIFY frameReady)
    Q_PROPERTY(qulonglong dropped READ dropped NOTIFY frameReady)
    Q_PROPERTY(double framesPerSecond READ framesPerSecond NOTIFY frameReady)
    Q_PROPERTY(QString reportStatus READ reportStatus NOTIFY reportChanged)
    Q_PROPERTY(bool exporting READ exporting NOTIFY reportChanged)
    Q_PROPERTY(QString reportFolder READ reportFolder WRITE setReportFolder NOTIFY reportChanged)

public:
    explicit DashboardViewModel(QObject* parent = nullptr);
    ~DashboardViewModel() override;

    SensorModel* sensors();
    bool running() const;
    int alarmCount() const;
    qulonglong dropped() const;
    double framesPerSecond() const;
    QString reportStatus() const;
    bool exporting() const;
    QString reportFolder() const;
    void setReportFolder(const QString& folder);

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void exportReport();

signals:
    void stateChanged();
    void frameReady();
    void reportChanged();

private:
    using ReportResult = std::expected<std::filesystem::path, std::string>;

    void onFrame();
    void onReportFinished();

    SensorModel m_sensors;
    QTimer m_timer;
    QFutureWatcher<ReportResult> m_reportWatcher;
    QString m_reportStatus;
    QString m_reportFolder;
    double m_frameMs = 33.0;
    std::chrono::steady_clock::time_point m_lastFrame;
};
