#include "backend/sensor_model.hpp"

#include <algorithm>

namespace {

constexpr qsizetype historySize = 120;  // 6 seconds at 20 readings per second

std::vector<dash::SensorSpec> defaultSensors()
{
    return {
        {"Room temperature", "°C", 21.0, 3.0, 6.0, 23.5},
        {"Air pressure", "hPa", 1013.0, 6.0, 10.0, 1017.0},
        {"Humidity", "%", 45.0, 10.0, 8.0, 52.0},
        {"Light", "lux", 400.0, 150.0, 5.0, 520.0},
    };
}

}  // namespace

SensorModel::Channel::Channel(dash::SensorSpec spec)
    : source{spec}
    , alarm{spec.alarmHigh, std::abs(spec.alarmHigh) * 0.02}
{
}

SensorModel::SensorModel(QObject* parent)
    : QAbstractListModel{parent}
{
    for (dash::SensorSpec& spec : defaultSensors()) {
        m_channels.push_back(std::make_unique<Channel>(std::move(spec)));
    }
}

SensorModel::~SensorModel()
{
    stop();
}

int SensorModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_channels.size());
}

QVariant SensorModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Channel& channel = *m_channels[static_cast<std::size_t>(index.row())];
    switch (role) {
    case Qt::DisplayRole:
    case NameRole: return QString::fromStdString(channel.source.spec().name);
    case UnitRole: return QString::fromStdString(channel.source.spec().unit);
    case ReadingRole: return channel.last;
    case MinimumRole: return channel.stats.min();
    case MaximumRole: return channel.stats.max();
    case MeanRole: return channel.stats.mean();
    case AlarmRole: return channel.alarm.active();
    case HistoryRole: return QVariant::fromValue(channel.history);
    case DroppedRole: return static_cast<qulonglong>(channel.source.dropped());
    default: return {};
    }
}

QHash<int, QByteArray> SensorModel::roleNames() const
{
    return {
        {NameRole, "sensorName"}, {UnitRole, "unit"},       {ReadingRole, "reading"},
        {MinimumRole, "minimum"}, {MaximumRole, "maximum"}, {MeanRole, "mean"},
        {AlarmRole, "alarm"},     {HistoryRole, "history"}, {DroppedRole, "dropped"},
    };
}

bool SensorModel::running() const
{
    return m_running;
}

void SensorModel::start(std::chrono::milliseconds period)
{
    stop();
    for (auto& channel : m_channels) {
        channel->stats.reset();
        channel->history.clear();
        channel->alarm = dash::Alarm{channel->source.spec().alarmHigh, std::abs(channel->source.spec().alarmHigh) * 0.02};
        channel->last = 0.0;
    }
    emit dataChanged(index(0), index(rowCount() - 1));
    for (auto& channel : m_channels) {
        channel->source.start(period);
    }
    m_running = true;
}

void SensorModel::stop()
{
    for (auto& channel : m_channels) {
        channel->source.stop();
    }
    m_running = false;
}

std::size_t SensorModel::pull()
{
    std::size_t total = 0;
    for (std::size_t row = 0; row < m_channels.size(); ++row) {
        Channel& channel = *m_channels[row];
        m_batch.clear();
        if (channel.source.drain(m_batch) == 0) {
            continue;
        }
        for (const dash::Reading& reading : m_batch) {
            channel.stats.add(reading.value);
            channel.alarm.update(reading.value);
            channel.history.append(reading.value);
            channel.last = reading.value;
        }
        if (channel.history.size() > historySize) {
            channel.history.remove(0, channel.history.size() - historySize);
        }
        total += m_batch.size();
        const QModelIndex changed = index(static_cast<int>(row));
        emit dataChanged(changed, changed);
    }
    return total;
}

int SensorModel::alarmCount() const
{
    return static_cast<int>(std::ranges::count_if(m_channels, [](const auto& c) { return c->alarm.active(); }));
}

std::uint64_t SensorModel::droppedTotal() const
{
    std::uint64_t total = 0;
    for (const auto& channel : m_channels) {
        total += channel->source.dropped();
    }
    return total;
}

std::vector<dash::SensorSummary> SensorModel::summaries() const
{
    std::vector<dash::SensorSummary> result;
    for (const auto& channel : m_channels) {
        result.push_back({channel->source.spec().name, channel->source.spec().unit, channel->stats.count(),
                          channel->stats.mean(), channel->stats.min(), channel->stats.max(), channel->alarm.active(),
                          channel->source.dropped()});
    }
    return result;
}
