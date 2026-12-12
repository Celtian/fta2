// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/inventory_probe_internal.h"
namespace Native {
using namespace Probe;
void drainInventoryEvents() {
    using namespace Saga2;
    auto vm = g_vm;
    if (GameMode::_newmodeFlag)
        GameMode::update();
    Event event;
    while (g_platform->pollEvent(event)) {
        if (event.type == EVENT_KEYDOWN)
            vm->_toolBase->handleKeyStroke(event);
        else if (event.type == EVENT_MOUSEMOVE || event.type == EVENT_LBUTTONDOWN ||
                 event.type == EVENT_LBUTTONUP || event.type == EVENT_MOUSEWHEEL)
            vm->_toolBase->handleMouse(event, g_platform->getMillis());
    }
}
void inventoryWheel(int x, int y, float delta) {
    int count = 0;
    auto windows = SDL_GetWindows(&count);
    requireWide(count == 1, "wheel fixture needs one SDL window");
    auto window = windows[0];
    SDL_free(windows);
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_WHEEL;
    event.wheel.windowID = SDL_GetWindowID(window);
    requireWide(SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window), x + 0.5f, y + 0.5f,
                                              &event.wheel.mouse_x, &event.wheel.mouse_y),
                "cannot map inventory wheel");
    event.wheel.y = delta;
    requireWide(SDL_PushEvent(&event), "cannot inject inventory wheel");
    drainInventoryEvents();
}
namespace InventoryTest {
void InventoryProbe::checkScrollPosition(const ContainerView& view, int expected) {
    requireWide(view._scrollPosition == expected, "inventory wheel position mismatch");
    ++wheelChecks;
}

void InventoryProbe::verifyWheelGuards(ContainerWindow* window, ContainerView& view,
                                       const WheelPosition& position) {
    const auto [gx, gy, x, y] = position;
    const auto grid = view.getExtent();
    vm->_mouseInfo->copyObject(item);
    inventoryWheel(x, y, -1);
    checkScrollPosition(view, 1);
    vm->_mouseInfo->replaceObject();
    inventoryWheel(x, y, 100);
    checkScrollPosition(view, 0);
    inventoryWheel(x, y, -0.5f);
    mouse(10, 10, SDL_EVENT_MOUSE_MOTION);
    drainInventoryEvents();
    mouse(x, y, SDL_EVENT_MOUSE_MOTION);
    drainInventoryEvents();
    inventoryWheel(x, y, -0.5f);
    checkScrollPosition(view, 0);
    inventoryWheel(x, y, -0.5f);
    checkScrollPosition(view, 1);
    inventoryWheel(gx - 1, gy, -1);
    checkScrollPosition(view, 1);
    inventoryWheel(gx, gy - 1, -1);
    checkScrollPosition(view, 1);
    inventoryWheel(gx, gy, -1);
    checkScrollPosition(view, 2);
    inventoryWheel(gx, gy + grid.height - 1, -1);
    checkScrollPosition(view, 3);
    inventoryWheel(gx, gy + grid.height, -1);
    checkScrollPosition(view, 3);
    const int right = 30 + window->getExtent().width - 1;
    inventoryWheel(right, gy, -1);
    checkScrollPosition(view, 4);
    inventoryWheel(right + 1, gy, 1);
    checkScrollPosition(view, 4);
    inventoryWheel(gx + grid.width, gy, 1);
    checkScrollPosition(view, 4);
    inventoryWheel(x, y, 100);
    checkScrollPosition(view, 0);
    vm->_cnm->_objToGet = item;
    inventoryWheel(x, y, -1);
    checkScrollPosition(view, 0);
    vm->_cnm->_objToGet = nullptr;
    mouse(x, y, SDL_EVENT_MOUSE_BUTTON_DOWN);
    drainInventoryEvents();
    inventoryWheel(x, y, -1);
    checkScrollPosition(view, 0);
    mouse(x, y, SDL_EVENT_MOUSE_BUTTON_UP);
    drainInventoryEvents();

}

void InventoryProbe::verifyCoveredWheel(ContainerWindow* window, ContainerView& view,
                                        const WheelPosition& position) {
    // A second physical window owns the same screen pixels; only it scrolls.
    auto cover = new ContainerNode(*vm->_cnm, bags[1]->thisID(), ContainerNode::kPhysicalType);
    bags[1]->setFlags(kObjectOpen, kObjectOpen);
    cover->show();
    cover->getWindow()->setExtent(window->getExtent());
    inventoryWheel(position.iconX, position.iconY, -1);
    checkScrollPosition(view, 0);
    requireWide(cover->getView()->_scrollPosition == 1, "covered inventory received wheel input");
    ++wheelChecks;
    delete cover;
    bags[1]->setFlags(0, kObjectOpen);
}

void InventoryProbe::closeDecoration(ContainerWindow* window, int wide, int sidebar, int decoration) {
    key(SDLK_ESCAPE);
    drainInventoryEvents();
    updateContainerWindows();
    requireWide(
        !vm->_cnm->find(bags[0]->thisID()),
        String::format("Escape inventory %d/%d/%d: top=%p expected=%p held=%p modal=%p lock=%d",
                       wide, sidebar, decoration, vm->_toolBase->topWindow(), window,
                       vm->_mouseInfo->getObject(), ModalWindow::_current, lockUINest)
            .c_str());
}

void InventoryProbe::verifyDecoration(int wide, int sidebar, int decoration) {
    bags[0]->proto()->appearanceType = decoration;
    auto node = new ContainerNode(*vm->_cnm, bags[0]->thisID(), ContainerNode::kPhysicalType);
    bags[0]->setFlags(kObjectOpen, kObjectOpen);
    node->show();
    auto window = node->getWindow();
    window->setExtent(Rect16(30, 65, window->getExtent().width, window->getExtent().height));
    reDrawScreen();
    auto& view = window->getView();
    const auto grid = view.getExtent();
    const int gx = 30 + grid.x, gy = 65 + grid.y;
    const int x = gx + view._iconOrigin.x + 16, y = gy + view._iconOrigin.y + 16;
    auto parity = [&] {
        const auto before = region(gx, gy, 230, grid.height);
        reDrawScreen();
        requireWide(before == region(gx, gy, 230, grid.height),
                    "inventory partial redraw differs from full redraw");
        ++redraws;
    };
    auto slot = [&](int row, int col) {
        return region(gx + view._iconOrigin.x + col * (32 + view._iconSpacing.x),
                      gy + view._iconOrigin.y + row * (32 + view._iconSpacing.y), 32, 32);
    };
    const auto first = slot(0, 0);
    const auto number = region(x - 6, y - 6, 12, 12);
    requireWide(std::count(number.begin(), number.end(), byte(37)) > 0 &&
                    std::count(number.begin(), number.end(), byte(24)) > 0,
                "empty physical slot lacks a readable outlined number");
    ++placeholders;
    mouse(x, y, SDL_EVENT_MOUSE_MOTION);
    drainInventoryEvents();
    inventoryWheel(x, y, -0.25f);
    checkScrollPosition(view, 0);
    inventoryWheel(x, y, -0.75f);
    checkScrollPosition(view, 1);
    parity();
    const auto secondRow = slot(0, 0);
    requireWide(first != secondRow, "slot number did not change after scrolling");
    ++placeholders;
    inventoryWheel(x, y, -100);
    checkScrollPosition(view, view._totalRows - view._visibleRows);
    parity();
    inventoryWheel(x, y, 1);
    checkScrollPosition(view, view._totalRows - view._visibleRows - 1);
    inventoryWheel(x, y, 100);
    checkScrollPosition(view, 0);
    parity();
    verifyWheelGuards(window, view, {gx, gy, x, y});

    verifyCoveredWheel(window, view, {gx, gy, x, y});

    // Occupied slots never retain their placeholder, even after a transfer back out.
    item->move(Location(TilePoint(0, 0, 1), bags[0]->thisID()));
    window->update(grid);
    const auto occupied = slot(0, 0);
    requireWide(occupied != first, "inventory item did not replace its placeholder");
    parity();
    mouse(10, 10, SDL_EVENT_MOUSE_MOTION);
    drainInventoryEvents();
    mouse(x, y, SDL_EVENT_MOUSE_MOTION);
    drainInventoryEvents();
    requireWide(vm->_cnm->_lastPickedObjectID == item->thisID() && vm->_cnm->_mouseText[0] != 0,
                "inventory hover fixture did not select its item");
    inventoryWheel(x, y, -1);
    requireWide(vm->_cnm->_lastPickedObjectID == Nothing && vm->_cnm->_mouseText[0] == 0,
                "stationary inventory hover retained scrolled-away object");
    ++wheelChecks;
    inventoryWheel(x, y, 100);
    item->move(Location(TilePoint(0, 0, 0), getCenterActorID()));
    window->update(grid);
    requireWide(slot(0, 0) == first, "placeholder did not return after removing item");
    ++placeholders;
    parity();
    g_platform->capture(
        output / String::format("inventory-%d-%d-%d.ppm", wide, sidebar, decoration).c_str());
    closeDecoration(window, wide, sidebar, decoration);
}
void InventoryProbe::verifyClock(int wide, int sidebar, int sample) {
    struct TimeSample {
        int day, hour, frame;
    };
    constexpr TimeSample times[] = {{0, 5, CalendarTime::kFramesPerHour / 2},
                                    {0, 23, CalendarTime::kFramesPerHour - 1},
                                    {1, 0, 0}};
    const auto [day, hour, frameInHour] = times[sample];
    vm->_calendar->_days = day;
    vm->_calendar->_hour = hour;
    vm->_calendar->_frameInHour = frameInHour;
    drawMainDisplay();
    const auto clock = region(28, 28, 112, 12);
    requireWide(std::count(clock.begin(), clock.end(), byte(34)) > 0, "game clock not visible");
    updateWindowSection(Rect16(28, 28, 112, 12));
    requireWide(clock == region(28, 28, 112, 12), "partial redraw damaged game clock");
    reDrawScreen();
    requireWide(clock == region(28, 28, 112, 12), "normal clock differs from full redraw");
    auto cover = new ContainerNode(*vm->_cnm, bags[2]->thisID(), ContainerNode::kPhysicalType);
    bags[2]->setFlags(kObjectOpen, kObjectOpen);
    cover->show();
    cover->getWindow()->setExtent(Rect16(20, 20, 268, 320));
    drawMainDisplay();
    delete cover;
    bags[2]->setFlags(0, kObjectOpen);
    requireWide(clock == region(28, 28, 112, 12),
                "closing window did not restore clock background");
    // Capture the next normal world frame after the immediate clock-region check.
    drawMainDisplay();
    vm->_calendar->_calendarPaused = true;
    const auto frame = vm->_calendar->frameInDay();
    updateCalendar();
    requireWide(vm->_calendar->frameInDay() == frame, "clock advanced a paused calendar");
    if (sample == 1) {
        vm->_calendar->_calendarPaused = false;
        updateCalendar();
        requireWide(vm->_calendar->_days == 1 && vm->_calendar->_hour == 0 &&
                        vm->_calendar->_frameInHour == 0,
                    "clock did not follow calendar midnight rollover");
    }
    g_platform->capture(output /
                        String::format("clock-%d-%d-%d.ppm", wide, sidebar, sample).c_str());
    ++clocks;
}
void InventoryProbe::verifySaveAndLoad(int wide, int sidebar) {
    using namespace Saga2;
    auto saved =
        new ContainerNode(*vm->_cnm, bags[0]->thisID(), ContainerNode::kPhysicalType);
    bags[0]->setFlags(kObjectOpen, kObjectOpen);
    saved->show();
    saved->getWindow()->setExtent(Rect16(30, 65, 268, 320));
    inventoryWheel(80, 176, -2);
    requireWide(saved->getView()->_scrollPosition == 2, "save fixture did not scroll");
    requireWide(vm->saveGameState(14, "Inventory UI checkpoint", false) == kNoError,
                "cannot save clock fixture");
    vm->_calendar->_hour = 12;
    requireWide(vm->loadGameState(14) == kNoError && vm->_calendar->_hour == 0,
                "loading did not restore game clock");
    // Loading rebuilds the object pool; retain IDs across that ownership boundary.
    for (size_t i = 0; i < bags.size(); ++i)
        bags[i] = GameObject::objectAddress(bagIDs[i]);
    item = GameObject::objectAddress(itemID);
    updateContainerWindows();
    saved = vm->_cnm->find(bags[0]->thisID(), ContainerNode::kPhysicalType);
    requireWide(
        saved && saved->getWindow() && saved->getView()->_scrollPosition == 0,
        String::format("loaded physical window %d/%d: node=%p window=%p row=%d owner=%d "
                       "actor=%u parent=%u",
                       wide, sidebar, saved, saved ? saved->getWindow() : nullptr,
                       saved && saved->getView() ? saved->getView()->_scrollPosition : -1,
                       saved ? saved->getOwnerIndex() : -1, getCenterActorID(),
                       bags[0]->IDParent())
            .c_str());
    delete saved;
    bags[0]->setFlags(0, kObjectOpen);
}

static bool availablePhysicalContainer(GameObject* object, ObjectID id) {
    if (!dynamic_cast<PhysicalContainerProto*>(object->proto()))
        return false;
    return !object->isOpen() && !g_vm->_cnm->find(id);
}

static GameObject* findInventoryItem() {
    for (int id = 0; id < objectCount; ++id) {
        auto* object = GameObject::objectAddress(id);
        auto* prototype = object->proto();
        if (dynamic_cast<InventoryProto*>(prototype) &&
            !dynamic_cast<PhysicalContainerProto*>(prototype))
            return object;
    }
    return nullptr;
}

void InventoryProbe::findFixtureObjects() {
    size_t found = 0;
    for (int id = 0; id < objectCount && found < bags.size(); ++id) {
        auto* object = GameObject::objectAddress(id);
        if (availablePhysicalContainer(object, id))
            bags[found++] = object;
    }
    requireWide(found == bags.size(), "inventory fixture needs three physical containers");

    if (!item)
        item = findInventoryItem();
    requireWide(item != nullptr, "inventory fixture needs an inventory item");
}

void InventoryProbe::prepareFixture() {
    findFixtureObjects();
    bagIDs = {bags[0]->thisID(), bags[1]->thisID(), bags[2]->thisID()};
    itemID = item->thisID();
    for (auto bag : bags) {
        while (auto child = bag->child())
            child->move(Location(TilePoint(0, 0, 0), getCenterActorID()));
        bag->move(Location(TilePoint(0, 0, 0), getCenterActorID()));
    }
}

void InventoryProbe::verifyLayout(int wide, int sidebar) {
    ConfMan.setBool("widescreen", bool(wide));
    ConfMan.setBool("alternate_sidebar", bool(sidebar));
    ConfMan.setBool("show_game_time", false);
    requestDisplayModeChange();
    applyPendingDisplayMode();
    for (int decoration = 0; decoration < 4; ++decoration) {
        verifyDecoration(wide, sidebar, decoration);
    }
    for (int pregame = 0; pregame < 2; ++pregame) {
        verifyOptions(wide, sidebar, pregame);
    }
    ConfMan.setBool("show_game_time", true);
    requestDisplayModeChange();
    applyPendingDisplayMode();
    for (int sample = 0; sample < 3; ++sample) {
        verifyClock(wide, sidebar, sample);
    }
    verifySaveAndLoad(wide, sidebar);
}

void InventoryProbe::run() {
    using namespace Saga2;
    const bool originalClock = ConfMan.getBool("show_game_time");
    const auto originalCalendar = *vm->_calendar;
    prepareFixture();

    const auto appearance = bags[0]->proto()->appearanceType;
    for (int wide = 0; wide < 2; ++wide) {
        for (int sidebar = 0; sidebar < 2; ++sidebar) {
            verifyLayout(wide, sidebar);
            *vm->_calendar = originalCalendar;
        }
    }
    bags[0]->proto()->appearanceType = appearance;
    ConfMan.setBool("show_game_time", originalClock);
    requestDisplayModeChange();
    applyPendingDisplayMode();
    std::ofstream(output / "inventory-ui.json")
        << "{\"status\":\"passed\",\"layouts\":4,\"decorations\":4,\"wheel_checks\":" << wheelChecks
        << ",\"placeholder_checks\":" << placeholders << ",\"redraw_checks\":" << redraws
        << ",\"options_checks\":" << options << ",\"clock_checks\":" << clocks
        << ",\"save_load_checks\":4,\"fixture_restored\":true}\n";
}
} // namespace InventoryTest
void verifyInventoryUI(const Path& output) { InventoryTest::InventoryProbe(output).run(); }

} // namespace Native
