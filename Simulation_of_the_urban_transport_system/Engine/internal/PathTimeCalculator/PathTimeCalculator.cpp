#include "PathTimeCalculator.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
template <typename T>
const T& byId(const std::vector<T>& items, uint32_t id) {
    if (id < items.size() && items[id].id == id) return items[id];
    auto it = std::find_if(items.begin(), items.end(), [id](const T& item) { return item.id == id; });
    if (it == items.end()) throw std::invalid_argument("Неизвестный ID в транспортном маршруте");
    return *it;
}

// Концы сжатого участка — районы. Между ними линия может проходить через другие остановки.
double lineDistance(const TransportLine& line, const TransportNetwork& network,
                    const Agglomeration& agg, uint32_t from, uint32_t to) {
    double travelled = 0;
    double best = std::numeric_limits<double>::infinity();
    bool onSegment = false;
    uint32_t previous = from;
    for (uint32_t stopId : line.route) {
        const auto& stop = byId(network.getNodes(), stopId);
        const uint32_t region = agg.getRegionId(stop.x, stop.y);
        if (onSegment) {
            travelled += agg.getDistance(previous, region);
            if (region == to) {
                best = std::min(best, travelled);
                onSegment = false;
            }
        }
        if (region == from) {
            travelled = 0;
            onSegment = true;
        }
        previous = region;
    }
    if (!std::isfinite(best)) throw std::invalid_argument("Участок пути отсутствует на линии");
    return best;
}
}

uint32_t PathTimeCalculator::calculatePathTime(const TransportPath& path, const TransportNetwork& network) const {
    double minutes = 0;
    for (size_t i = 0; i + 1 < path.nodes.size(); ++i) {
        const int32_t lineId = path.lineIds.at(i);
        uint32_t from = path.nodes[i];
        uint32_t to = path.nodes[i + 1];
        TransportType type = TransportType::Walk;
        double distance;
        if (lineId == -1) {
            distance = agg.getDistance(from, to);
        } else {
            const auto& line = byId(network.getLines(), lineId);
            type = line.type;
            if (!path.directions.at(i)) std::swap(from, to);
            distance = lineDistance(line, network, agg, from, to);
        }
        minutes += distance * 60.0 / TransportConfig::transportSpeed[static_cast<size_t>(type)];
    }
    return static_cast<uint32_t>(std::ceil(minutes));
}
