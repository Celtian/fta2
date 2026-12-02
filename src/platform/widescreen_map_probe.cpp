// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/widescreen_probe_internal.h"

namespace Native::Probe {
struct ExplorationCoverage {
    int uncovered = 0, sideUncovered = 0, sidePixels = 0;
};

static ExplorationCoverage sampleExplorationCoverage(const Saga2::WorldMapData& map,
                                                     const Saga2::TilePoint& position, int mode) {
    using namespace Saga2;
    Point16 screen;
    TileToScreenCoords(position, screen);
    const auto layout = displayLayout();
    ExplorationCoverage coverage;
    for (int y = 0; y < layout.mapHeight; ++y)
        for (int x = 0; x < layout.mapWidth; ++x) {
            const auto ground = pickTilePos(Point32(x + screen.x - layout.mapWidth / 2,
                                                    y + screen.y - layout.mapHeight / 2 - 32),
                                            position);
            const auto groundMeta = ground >> metaShift;
            const bool visited =
                groundMeta.u >= 0 && groundMeta.v >= 0 && groundMeta.u < map.mapSize &&
                groundMeta.v < map.mapSize &&
                (map.map->mapData[groundMeta.u * map.mapSize + groundMeta.v] & kMetaTileVisited);
            const bool side = mode && (x < 107 || x >= 547);
            coverage.uncovered += !visited;
            coverage.sideUncovered += side && !visited;
            coverage.sidePixels += side;
        }
    return coverage;
}

static void markExplorationFootprint(std::vector<byte>& expected, size_t mapOffset, int mapSize,
                                     const Saga2::TilePoint& meta) {
    for (int du = -2; du <= 2; ++du)
        for (int dv = -2; dv <= 2; ++dv)
            if (ABS(du) != 2 || ABS(dv) != 2)
                expected[mapOffset + (meta.u + du) * mapSize + meta.v + dv] = 1;
}

std::vector<byte> WidescreenProbe::explored() const {
    std::vector<byte> result;
    for (int world = 0; world < Saga2::worldCount; ++world) {
        const auto& map = Saga2::mapList[world];
        for (int i = 0; i < map.mapSize * map.mapSize; ++i)
            result.push_back(bool(map.map->mapData[i] & Saga2::kMetaTileVisited));
    }
    return result;
}

void WidescreenProbe::checkMapPanning(Saga2::AutoMap* map) {
    using namespace Saga2;
    requireWide(map && ModalWindow::_current == map, "map panning needs the active map");
    const auto actor = getCenterActorID();
    const auto position = centerActorCoords();
    const auto seed = g_vm->_rnd->getSeed();
    const auto visited = explored();
    const auto original = map->_baseCoords;
    const auto box = map->getExtent();
    auto pixels = [&] { return region(box.x, box.y, box.width, 275); };
    const auto originalPixels = pixels();
    // The original summary viewport spans 62 metatiles along each map axis.
    const int limit = mapList[currentWorld->_mapNum].mapSize - 62;
    requireWide(limit >= 8, "map panning needs an interior and map edges");
    TilePoint origin = original;
    origin.u = clamp(4, int(origin.u), limit - 4);
    origin.v = clamp(4, int(origin.v), limit - 4);
    map->_baseCoords = origin;
    map->draw();
    const auto baseline = pixels();
    const auto modifiers = SDL_GetModState();
    SDL_SetModState(SDL_KMOD_NONE);
    auto press = [&](SDL_Keycode code, bool repeat = false) {
        SDL_Event input{};
        input.type = SDL_EVENT_KEY_DOWN;
        input.key.key = code;
        input.key.down = true;
        input.key.repeat = repeat;
        requireWide(SDL_PushEvent(&input), "cannot inject map key");
        Event event;
        int keys = 0;
        while (g_platform->pollEvent(event)) {
            if (event.type == EVENT_KEYDOWN) {
                ++keys;
                g_vm->_toolBase->handleKeyStroke(event);
            }
        }
        requireWide(keys == 1 && ModalWindow::_current == map,
                    "map key was lost or closed the dialog");
        ++mapPanKeys;
        mapPanRepeats += repeat;
    };
    struct Direction {
        SDL_Keycode key, opposite;
        int du, dv;
    };
    const Direction directions[] = {{SDLK_UP, SDLK_DOWN, 2, 2},
                                    {SDLK_DOWN, SDLK_UP, -2, -2},
                                    {SDLK_LEFT, SDLK_RIGHT, -2, 2},
                                    {SDLK_RIGHT, SDLK_LEFT, 2, -2}};
    for (const auto& direction : directions) {
        press(direction.key);
        requireWide(map->_baseCoords.u == origin.u + direction.du &&
                        map->_baseCoords.v == origin.v + direction.dv && pixels() != baseline,
                    "arrow did not pan the rendered map in its screen direction");
        if (direction.key == SDLK_UP)
            g_platform->capture(output /
                                String::format("map-pan-%d-up.ppm", mapPanLayouts).c_str());
        press(direction.key, true);
        requireWide(map->_baseCoords.u == origin.u + 2 * direction.du &&
                        map->_baseCoords.v == origin.v + 2 * direction.dv,
                    "held arrow did not repeat map panning");
        press(direction.opposite);
        press(direction.opposite);
        requireWide(map->_baseCoords == origin && pixels() == baseline,
                    "opposite arrows did not restore the map pixels");
    }
    const Direction legacy[] = {{SDLK_HOME, SDLK_PAGEDOWN, 0, 2},
                                {SDLK_END, SDLK_PAGEUP, -2, 0},
                                {SDLK_PAGEUP, SDLK_END, 2, 0},
                                {SDLK_PAGEDOWN, SDLK_HOME, 0, -2}};
    for (const auto& direction : legacy) {
        press(direction.key);
        requireWide(map->_baseCoords.u == origin.u + direction.du &&
                        map->_baseCoords.v == origin.v + direction.dv,
                    "legacy diagonal map key changed");
        press(direction.opposite);
        requireWide(map->_baseCoords == origin && pixels() == baseline,
                    "legacy map key did not restore its view");
    }
    for (int u : {0, limit})
        for (int v : {0, limit})
            for (const auto& direction : directions) {
                map->_baseCoords.u = u;
                map->_baseCoords.v = v;
                map->draw();
                press(direction.key);
                requireWide(map->_baseCoords.u == clamp(0, u + direction.du, limit) &&
                                map->_baseCoords.v == clamp(0, v + direction.dv, limit),
                            "arrow crossed a map boundary");
                ++mapPanBounds;
            }
    map->_baseCoords = original;
    map->draw();
    SDL_SetModState(modifiers);
    requireWide(pixels() == originalPixels && getCenterActorID() == actor &&
                    centerActorCoords() == position && g_vm->_rnd->getSeed() == seed &&
                    explored() == visited && !map->getCheatFlag(),
                "map panning changed the party, exploration or original view");
    g_platform->capture(output / String::format("map-pan-%d-restored.ppm", mapPanLayouts).c_str());
    ++mapPanLayouts;
}

void WidescreenProbe::mapPanning() {
    const bool wide = ConfMan.getBool("widescreen");
    const bool sidebar = ConfMan.getBool("alternate_sidebar");
    inspectingMapPanning = true;
    for (bool aspect : {false, true})
        for (bool layout : {false, true}) {
            ConfMan.setBool("widescreen", aspect);
            ConfMan.setBool("alternate_sidebar", layout);
            Saga2::requestDisplayModeChange();
            Saga2::applyPendingDisplayMode();
            inspect([] { Saga2::openAutoMap(); });
        }
    inspectingMapPanning = false;
    ConfMan.setBool("widescreen", wide);
    ConfMan.setBool("alternate_sidebar", sidebar);
    Saga2::requestDisplayModeChange();
    Saga2::applyPendingDisplayMode();
    std::ofstream(output / "map-pan.json")
        << "{\"status\":\"passed\",\"layouts\":" << mapPanLayouts << ",\"keys\":" << mapPanKeys
        << ",\"boundary_checks\":" << mapPanBounds << ",\"repeat_checks\":" << mapPanRepeats
        << ",\"captures\":8,\"fixture_restored\":true}\n";
}

void WidescreenProbe::exploration() {
    using namespace Saga2;
    auto vm = g_vm;
    const auto originalMode = activeDisplayMode;
    const auto originalVisited = explored();
    const auto originalActor = getCenterActorID();
    const auto originalPosition = centerActorCoords();
    const auto originalSeed = vm->_rnd->getSeed();
    std::array<TilePoint, 3> originalPositions;
    std::array<ObjectID, 3> originalParents;
    for (int brother = 0; brother < 3; ++brother) {
        auto actor = vm->_playerList[brother]->getActor();
        originalPositions[brother] = actor->getLocation();
        originalParents[brother] = actor->IDParent();
    }
    requireWide(vm->saveGameState(3, "Exploration fixture checkpoint", false) == kNoError,
                "cannot save exploration checkpoint");
    std::vector<std::vector<byte>> classicFootprints;
    std::ofstream report(output / "exploration.json");
    report << "{\"samples\":[";
    bool first = true;
    for (int mode = 0; mode < 2; ++mode) {
        ConfMan.setBool("widescreen", bool(mode));
        requestDisplayModeChange();
        applyPendingDisplayMode();
        requireWide(vm->loadGameState(3) == kNoError, "cannot reset exploration fixture");
        initAutoMap();
        auto expected = explored();
        const int world = getCenterActor()->world()->_mapNum;
        const auto& map = mapList[world];
        requireWide(map.mapSize > 32, "exploration fixture needs a larger map");
        size_t mapOffset = 0;
        for (int i = 0; i < world; ++i)
            mapOffset += mapList[i].mapSize * mapList[i].mapSize;
        int footprint = 0;
        for (int brother = 0; brother < 3; ++brother) {
            setCenterActor(PlayerActorID(brother));
            const auto actor = getCenterActor();
            requireWide(actor->world()->_mapNum == world, "unexpected fixture world");
            const int unit = 1 << metaShift;
            const int base = (6 + brother * 8) * unit;
            const Point phases[] = {
                {0, 0}, {unit - 1, 0}, {0, unit - 1}, {unit - 1, unit - 1}, {unit, unit}};
            for (int step = 0; step < 5; ++step) {
                const TilePoint position(base + phases[step].x, base + phases[step].y,
                                         actor->getLocation().z);
                actor->setLocation(position);
                updateMainDisplay();
                requireWide(currentWorld == actor->world() && vm->_currentMapNum == world,
                            "camera selected the wrong world");
                const auto meta = position >> metaShift;
                markExplorationFootprint(expected, mapOffset, map.mapSize, meta);
                const auto actual = explored();
                requireWide(actual == expected, "exploration radius or shared areas changed");
                if (!mode)
                    classicFootprints.push_back(actual);
                else
                    requireWide(actual == classicFootprints.at(footprint),
                                "aspect ratio changed the exploration footprint");
                ++footprint;

                // Sample the centered viewport on the actor's ground plane.
                // Normalize camera smoothing without moving the actor or advancing time.
                const auto [uncovered, sideUncovered, sidePixels] =
                    sampleExplorationCoverage(map, position, mode);
                if (!first)
                    report << ',';
                first = false;
                report << "{\"mode\":\"" << (mode ? "wide" : "classic")
                       << "\",\"brother\":" << brother << ",\"step\":" << step
                       << ",\"world\":" << world << ",\"u\":" << position.u
                       << ",\"v\":" << position.v << ",\"uncovered_pixels\":" << uncovered
                       << ",\"side_pixels\":" << sidePixels
                       << ",\"uncovered_side_pixels\":" << sideUncovered << '}';
                if (step == 0 || step == 4) {
                    inspectingExploration = true;
                    explorationMap = world;
                    explorationBrother = brother;
                    explorationStep = step;
                    inspect([] { openAutoMap(); });
                    inspectingExploration = false;
                    requireWide(explored() == actual,
                                "opening a brother's map changed exploration");
                }
            }
        }
        // Verify that a selected brother's map switches worlds and retains
        // the previous world's shared exploration rather than copying it.
        const int otherWorld = (world + 1) % worldCount;
        const auto& other = mapList[otherWorld];
        requireWide(worldCount > 1 && other.mapSize >= 8, "missing second-world fixture");
        const int unit = 1 << metaShift;
        const int center = other.mapSize / 2;
        getCenterActor()->setLocation(
            Location(TilePoint(center * unit, center * unit, 0), other.worldID));
        updateMainDisplay();
        size_t otherOffset = 0;
        for (int i = 0; i < otherWorld; ++i)
            otherOffset += mapList[i].mapSize * mapList[i].mapSize;
        markExplorationFootprint(expected, otherOffset, other.mapSize,
                                 TilePoint(center, center, 0));
        requireWide(explored() == expected, "exploration leaked between worlds");
        if (!mode)
            classicFootprints.push_back(expected);
        else
            requireWide(explored() == classicFootprints.at(15),
                        "world-switch exploration differs between aspect ratios");
        inspectingExploration = true;
        explorationMap = otherWorld;
        explorationBrother = 2;
        explorationStep = 5;
        inspect([] { openAutoMap(); });
        inspectingExploration = false;
        requireWide(explored() == expected, "second-world map changed exploration");
    }
    ConfMan.setBool("widescreen", originalMode == DisplayMode::Widescreen);
    requestDisplayModeChange();
    applyPendingDisplayMode();
    requireWide(vm->loadGameState(3) == kNoError, "cannot restore exploration checkpoint");
    requireWide(explored() == originalVisited && getCenterActorID() == originalActor &&
                    centerActorCoords() == originalPosition && vm->_rnd->getSeed() == originalSeed,
                "exploration fixture leaked into gameplay");
    for (int brother = 0; brother < 3; ++brother) {
        auto actor = vm->_playerList[brother]->getActor();
        requireWide(actor->getLocation() == originalPositions[brother] &&
                        actor->IDParent() == originalParents[brother],
                    "brother's fixture position or world was not restored");
    }
    requireWide(vm->saveGameState(4, "Exploration fixture checkpoint", false) == kNoError,
                "cannot save restored exploration checkpoint");
    report << "],\"status\":\"passed\",\"footprints_compared\":16,"
              "\"brother_maps_checked\":14,\"shared_world_exploration\":true,\"world_switches_"
              "checked\":2,"
              "\"radius_metatiles\":2,\"corners_excluded\":true,\"fixture_restored\":true}\n";
}

} // namespace Native::Probe
