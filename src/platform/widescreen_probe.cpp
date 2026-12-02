// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/widescreen_probe_internal.h"
namespace Native {
namespace Probe {
void requireWide(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(std::string("Widescreen probe: ") + message);
}
void key(SDL_Keycode value) {
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.key = value;
    event.key.down = true;
    requireWide(SDL_PushEvent(&event), "cannot inject key");
}
void mouse(int x, int y, SDL_EventType type) {
    int count = 0;
    auto windows = SDL_GetWindows(&count);
    requireWide(count == 1, "expected one window");
    auto window = windows[0];
    SDL_free(windows);
    float wx, wy;
    // Aim at pixel centers so round-trip floating-point error cannot cross an edge.
    requireWide(
        SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window), x + 0.5f, y + 0.5f, &wx, &wy),
        "cannot map input");
    SDL_Event event{};
    event.type = type;
    if (type == SDL_EVENT_MOUSE_MOTION) {
        event.motion.windowID = SDL_GetWindowID(window);
        event.motion.x = wx;
        event.motion.y = wy;
    } else {
        event.button.windowID = SDL_GetWindowID(window);
        event.button.x = wx;
        event.button.y = wy;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;
    }
    requireWide(SDL_PushEvent(&event), "cannot inject mouse");
}
void click(Saga2::gWindow* window, int x, int y) {
    auto r = window->getExtent();
    for (auto type :
         {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP})
        mouse(r.x + x, r.y + y, type);
}
std::vector<byte> region(int x, int y, int width, int height) {
    auto surface = g_platform->lockScreen();
    std::vector<byte> pixels;
    for (int row = y; row < y + height; ++row) {
        auto first = static_cast<byte*>(surface->getBasePtr(x, row));
        pixels.insert(pixels.end(), first, first + width);
    }
    g_platform->unlockScreen();
    return pixels;
}

// Normal parity captures exclude the separately presented cursor. Include its actual
// indexed bitmap here so tooltip evidence also shows the text and its placement.
void captureWithCursor(const Path& output) {
    const int width = g_platform->getWidth(), height = g_platform->getHeight();
    auto pixels = region(0, 0, width, height);
    Saga2::Point16 position;
    auto cursor = Saga2::g_vm->_pointer->getImageCurPos(position);
    for (int y = 0; y < cursor->_size.y; ++y)
        for (int x = 0; x < cursor->_size.x; ++x) {
            const int sx = position.x + x, sy = position.y + y;
            const byte color = cursor->_data[y * cursor->_size.x + x];
            if (color && sx >= 0 && sx < width && sy >= 0 && sy < height)
                pixels[sy * width + sx] = color;
        }
    std::ofstream file(output.c_str(), std::ios::binary);
    file << "P6\n" << width << ' ' << height << "\n255\n";
    const auto& colors = g_platform->getPaletteManager()->colors;
    for (auto pixel : pixels)
        file.write(reinterpret_cast<const char*>(colors.data() + pixel * 3), 3);
    requireWide(bool(file), "cannot capture gold tooltip");
}

void WidescreenProbe::run() {
    auto vm = Saga2::g_vm;
    std::ofstream(output / "startup.json")
        << "{\"widescreen\":" << (ConfMan.getBool("widescreen") ? "true" : "false")
        << ",\"width\":" << g_platform->getWidth() << "}\n";
    std::ofstream(output / "sidebar-startup.json")
        << "{\"alternate_sidebar\":" << (ConfMan.getBool("alternate_sidebar") ? "true" : "false")
        << "}\n";
    std::ofstream(output / "clock-startup.json")
        << "{\"show_game_time\":" << (vm->_showGameTime ? "true" : "false") << "}\n";
    verifyContainerOwners(output);
    ConfMan.setBool("alternate_sidebar", false);
    ConfMan.setBool("show_game_time", false); // Compare the original unobstructed map below.
    Saga2::requestDisplayModeChange();
    Saga2::applyPendingDisplayMode();
    if (activeDisplayMode == DisplayMode::Widescreen) {
        ConfMan.setBool("widescreen", false);
        Saga2::requestDisplayModeChange();
        requireWide(Saga2::applyPendingDisplayMode(), "cannot normalize startup mode");
    }
    for (int panel = 0; panel < 2; ++panel) {
        if (panel)
            Saga2::setControlPanelsToIndividualMode(0);
        else
            Saga2::setControlPanelsToTrioMode();
        for (int cycle = 0; cycle < 3; ++cycle) {
            Saga2::updateIndicators();
            Saga2::reDrawScreen();
            const auto sidebar = region(460, 20, 180, 420);
            const auto map = region(20, 20, 440, 420);
            menu(Toggle, cycle == 2);
            requireWide(sidebar == region(674, 20, 180, 420),
                        "sidebar pixels changed in widescreen");
            requireWide(map == region(127, 20, 440, 420), "map zoom or camera center changed");
            auto hit = Saga2::mainWindow->hitTest(Saga2::Point16(660, 300));
            requireWide(hit && hit->getExtent().width == 654,
                        "expanded map does not receive mouse input");
            auto pick = Saga2::pickTilePos(Saga2::Point32(620, 300), Saga2::centerActorCoords());
            Saga2::Point16 screen;
            Saga2::TileToScreenCoords(pick, screen);
            requireWide(ABS(screen.x - 620) <= 4 && ABS(screen.y - 300) <= 4,
                        "expanded map coordinates do not round-trip");
            g_platform->capture(output / (panel ? "wide-individual.ppm" : "wide-group.ppm"));
            menu(Toggle, cycle == 2);
            requireWide(sidebar == region(460, 20, 180, 420),
                        "sidebar did not return to its original position");
        }
    }
    // Options must finish its original deferred save/load before resizing.
    menu(Save);
    menu(Load);
    menu(NewGame, true);
    requireWide(activeDisplayMode == DisplayMode::Widescreen,
                "New Game discarded the requested display mode");
    requireWide(vm->loadGameState(2) == kNoError && g_platform->getWidth() == 854,
                "original-save import changed display mode or failed");
    exploration();
    mapPanning();
    buttonStates();
    inspect([] { Saga2::openAutoMap(); });
    inspect([] { Saga2::openBook(Saga2::resImports->reserved[0]); });

    Saga2::GameObject* bag = nullptr;
    int distance = 32767;
    for (int id = 0; id < Saga2::objectCount; ++id) {
        auto object = Saga2::GameObject::objectAddress(id);
        if (dynamic_cast<Saga2::PhysicalContainerProto*>(object->proto()) && !object->isOpen() &&
            !object->isLocked() && object->world() == Saga2::getCenterActor()->world()) {
            const int d =
                (object->getWorldLocation() - Saga2::centerActorCoords()).quickHDistance();
            if (d < distance) {
                bag = object;
                distance = d;
            }
        }
    }
    requireWide(bag && bag->open(Saga2::getCenterActorID()), "cannot open inventory fixture");
    Saga2::updateContainerWindows();
    auto node = vm->_cnm->find(bag->thisID(), Saga2::ContainerNode::kPhysicalType);
    requireWide(node && node->getWindow(), "missing inventory window");
    auto window = node->getWindow();
    auto extent = window->getExtent();
    const int dx = 854 - extent.width - 5 - extent.x;
    extent.x += dx;
    window->setExtent(extent);
    auto decorated = dynamic_cast<Saga2::DecoratedWindow*>(window);
    requireWide(decorated != nullptr, "inventory has no decorations");
    const int decorationX = decorated->_decorations[0].extent.x;
    menu(Toggle);
    requireWide(bag->isOpen() && node->getWindow() == window &&
                    window->getExtent().x + extent.width <= 640 &&
                    decorated->_decorations[0].extent.x == decorationX,
                "shrinking closed or stranded the inventory window");
    // Repeated live toggles include a classic pass, which clamps offscreen windows.
    auto classicPosition = window->getExtent();
    classicPosition.x = -5;
    window->setExtent(classicPosition);
    menu(Toggle);
    requireWide(bag->isOpen() && window->getExtent().x == 0,
                "repeated live switching stranded the existing inventory window");
    requireWide(bag->close(Saga2::getCenterActorID()), "cannot close inventory fixture");
    node->markForDelete();
    Saga2::updateContainerWindows();
    sidebarLayout();
    ConfMan.setBool("show_game_time", true);
    ConfMan.flushToDisk();
    g_platform->capture(output / "wide-final.ppm");
    walkingStart = Saga2::centerActorCoords();
    mouse(60, 330, SDL_EVENT_MOUSE_MOTION);
    mouse(60, 330, SDL_EVENT_MOUSE_BUTTON_DOWN);
}

void WidescreenProbe::tick() {
    if (busy) {
        if (Saga2::ModalWindow::_current)
            modalTick();
        return;
    }
    busy = true;
    if (frame == 0)
        run();
    else if (frame == 60)
        mouse(60, 330, SDL_EVENT_MOUSE_BUTTON_UP);
    else if (frame == 80) {
        requireWide(optionsLayouts == 15, "not all Options layouts were checked");
        requireWide(optionsCaptures == 165, "not all live checkbox states were captured");
        requireWide(Saga2::centerActorCoords() != walkingStart,
                    "clicking the new map area did not move the actor");
        std::ofstream(output / "widescreen.json")
            << "{\"status\":\"passed\",\"toggle_count\":17,"
               "\"sidebar_pixel_parity\":true,\"map_overlap_parity\":true,"
               "\"movement_in_expanded_area\":true,\"original_save_loaded\":true,"
               "\"checkbox_redraw_parity\":true,\"checkbox_edge_clicks\":true,"
               "\"options_layouts_checked\":4}\n";
        g_platform->quitting = true;
    }
    ++frame;
    busy = false;
}

} // namespace Probe
using namespace Probe;

void configureWidescreenProbe(const Path& output) {
    std::filesystem::create_directories(output);
    auto state = std::make_shared<WidescreenProbe>();
    state->output = output;
    gameFrameHook = [state] { state->tick(); };
}
} // namespace Native
