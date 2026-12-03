#pragma once

#include <QString>
#include <algorithm>
#include <cmath>

inline double niceStep(double range, int targetTicks)
{
    if (!(range > 0.0))
        return 1.0;
    const double raw = range / std::max(1, targetTicks);
    const double mag = std::pow(10.0, std::floor(std::log10(raw)));
    const double norm = raw / mag;
    double nice;
    if (norm <= 1.0)
        nice = 1.0;
    else if (norm <= 2.0)
        nice = 2.0;
    else if (norm <= 5.0)
        nice = 5.0;
    else
        nice = 10.0;
    return nice * mag;
}

inline QString formatTick(double v, double step)
{
    if (std::fabs(v) < step * 1e-9)
        v = 0.0;
    if (step >= 1.0)
        return QString::number(v, 'f', 0);
    const int decimals = std::min(6, std::max(0, int(std::ceil(-std::log10(step)))));
    return QString::number(v, 'f', decimals);
}
