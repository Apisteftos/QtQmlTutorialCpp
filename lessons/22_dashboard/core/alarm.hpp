#pragma once

// An alarm with hysteresis. Plain C++23, no Qt.
//
// It switches on when the value reaches `high`, and switches off only when the
// value falls below `high - margin`. Without the margin, a value that moves
// around the limit would switch the alarm on and off all the time.

namespace dash {

class Alarm {
public:
    Alarm(double high, double margin)
        : m_high{high}
        , m_margin{margin}
    {
    }

    // Feeds a value and returns the state of the alarm after it.
    bool update(double value)
    {
        if (!m_active && value >= m_high) {
            m_active = true;
        } else if (m_active && value < m_high - m_margin) {
            m_active = false;
        }
        return m_active;
    }

    bool active() const { return m_active; }
    double high() const { return m_high; }

private:
    double m_high;
    double m_margin;
    bool m_active = false;
};

}  // namespace dash
