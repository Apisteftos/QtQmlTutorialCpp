#pragma once

// A list model with one row per sensor. Each row has its own thread (through a
// SensorSource), statistics, an alarm and a short history for a sparkline.
//
// pull() runs on the GUI thread once per frame. It takes the readings that the
// threads have left in their buffers and updates the rows.

#include "core/alarm.hpp"
#include "core/report.hpp"
#include "core/sensor_source.hpp"

#include "common/core/stats.hpp"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

#include <chrono>
#include <memory>
#include <vector>

class SensorModel : public QAbstractListModel {
    Q_OBJECT
    QML_ANONYMOUS

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        UnitRole,
        ReadingRole,
        MinimumRole,
        MaximumRole,
        MeanRole,
        AlarmRole,
        HistoryRole,
        DroppedRole,
    };

    explicit SensorModel(QObject* parent = nullptr);
    ~SensorModel() override;

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool running() const;
    void start(std::chrono::milliseconds period);
    void stop();
    // Takes the new readings. Returns how many there were.
    std::size_t pull();

    int alarmCount() const;
    std::uint64_t droppedTotal() const;
    std::vector<dash::SensorSummary> summaries() const;

private:
    struct Channel {
        explicit Channel(dash::SensorSpec spec);

        dash::SensorSource source;
        dash::Alarm alarm;
        tutorial::RunningStats stats;
        QList<qreal> history;
        double last = 0.0;
    };

    std::vector<std::unique_ptr<Channel>> m_channels;
    std::vector<dash::Reading> m_batch;
    bool m_running = false;
};
