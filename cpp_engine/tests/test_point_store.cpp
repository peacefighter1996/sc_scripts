#include <iostream>
#include <cmath>
#include "point_store_sqlite.h"
#include "scout_core.h"

int main() {
    SqliteStore store(":memory:", "testnode");
    if (!store.init()) {
        std::cerr << "store.init() failed\n";
        return 1;
    }

    DataPoint p{};
    p.id = 1;
    p.server = "unittest";
    p.coord.x = 1.234;
    p.coord.y = 5.678;
    p.coord.z = 9.1011;
    p.planet = "TestPlanet";
    p.material = "Iron";
    p.location = true;
    p.quality_min = 10;
    p.quality_max = 50;
    p.note = "unit test";
    p.poi_type = PoiType::Mineral;
    p.subtype = PoiSubType::None;
    p.qt_persistent = false;

    uuid change_id;
    if (!store.append_point(p, &change_id)) {
        std::cerr << "append_point failed\n";
        return 2;
    }

    auto points = store.load_points();
    if (points.size() != 1u) {
        std::cerr << "expected 1 point, got " << points.size() << "\n";
        return 3;
    }
    if (points[0].id != p.id) { std::cerr << "id mismatch\n"; return 4; }
    if (points[0].server != p.server) { std::cerr << "server mismatch\n"; return 5; }
    if (std::fabs(points[0].coord.x - p.coord.x) > 1e-9) { std::cerr << "x mismatch\n"; return 6; }
    if (std::fabs(points[0].coord.y - p.coord.y) > 1e-9) { std::cerr << "y mismatch\n"; return 7; }
    if (std::fabs(points[0].coord.z - p.coord.z) > 1e-9) { std::cerr << "z mismatch\n"; return 8; }
    if (points[0].uuid == nil_uuid) { std::cerr << "uuid not set\n"; return 7; }

    std::cout << "OK\n";
    return 0;
}
