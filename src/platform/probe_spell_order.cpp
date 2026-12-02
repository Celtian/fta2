// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/widescreen_probe_internal.h"
namespace Native {
using namespace Probe;
void verifySpellOrdering(const Path& output) {
    using namespace Saga2;
    auto vm = g_vm;
    requireWide(vm->saveGameState(17, "Spell order checkpoint", false) == kNoError,
                "cannot save spell order checkpoint");
    const auto seed = vm->_rnd->getSeed();
    uint32 timestamp = g_platform->getMillis();
    bool quickClick = false;
    int moves = 0, swaps = 0, cancels = 0, wheels = 0, redraws = 0, loads = 0;
    int clicks = 0, captures = 0;
    auto drain = [&] {
        if (GameMode::_newmodeFlag)
            GameMode::update();
        Event event;
        while (g_platform->pollEvent(event)) {
            if (event.type == EVENT_KEYDOWN)
                vm->_toolBase->handleKeyStroke(event);
            else if (event.type == EVENT_MOUSEMOVE || event.type == EVENT_LBUTTONDOWN ||
                     event.type == EVENT_LBUTTONUP || event.type == EVENT_MOUSEWHEEL ||
                     event.type == EVENT_FOCUSLOST) {
                // Independent clicks must not accidentally exercise the double-click path.
                if (event.type == EVENT_LBUTTONDOWN)
                    timestamp += quickClick ? 100 : 400;
                vm->_toolBase->handleMouse(event, timestamp);
            }
        }
    };
    auto wheel = [&](int x, int y, float delta) {
        int count = 0;
        auto windows = SDL_GetWindows(&count);
        requireWide(count == 1, "spell fixture needs one window");
        auto window = windows[0];
        SDL_free(windows);
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_WHEEL;
        event.wheel.windowID = SDL_GetWindowID(window);
        requireWide(SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window), x + 0.5f, y + 0.5f,
                                                  &event.wheel.mouse_x, &event.wheel.mouse_y),
                    "cannot map spell wheel");
        event.wheel.y = delta;
        requireWide(SDL_PushEvent(&event), "cannot inject spell wheel");
        drain();
        ++wheels;
    };
    for (int wide = 0; wide < 2; ++wide)
        for (int sidebar = 0; sidebar < 2; ++sidebar)
            for (int group = 0; group < 2; ++group)
                for (int brother = 0; brother < 3; ++brother) {
                    requireWide(vm->loadGameState(17) == kNoError, "cannot reset spell fixture");
                    ConfMan.setBool("widescreen", bool(wide));
                    ConfMan.setBool("alternate_sidebar", bool(sidebar));
                    requestDisplayModeChange();
                    applyPendingDisplayMode();
                    setCenterBrother(brother);
                    updateContainerWindows();
                    if (group)
                        setControlPanelsToTrioMode();
                    else
                        setControlPanelsToIndividualMode(brother);
                    auto node = OpenMindContainer(brother, 1, 1);
                    requireWide(node && node->getWindow(), "cannot open spells");
                    auto window = node->getWindow();
                    const Rect16 box(40, 60, 158, 215);
                    window->setExtent(box);
                    node->getPosition() = box;
                    auto& view = window->getView();
                    const auto containerID = view._containerObject->thisID();
                    // Reuse original spell objects; the checkpoint restores every fixture change.
                    std::vector<ObjectID> spellIDs;
                    for (int id = 0; id < objectCount && spellIDs.size() < 2; ++id) {
                        auto object = GameObject::objectAddress(id);
                        if (dynamic_cast<SkillProto*>(object->proto()) && !object->isTrueSkill() &&
                            isObject(object->IDParent()))
                            spellIDs.push_back(id);
                    }
                    requireWide(spellIDs.size() == 2, "fixture needs two original spells");
                    ContainerIterator iter(view._containerObject);
                    GameObject* child;
                    while (iter.next(&child) != Nothing)
                        child->setLocation(TilePoint(0, 0, 0));
                    auto first = GameObject::objectAddress(spellIDs[0]);
                    auto second = GameObject::objectAddress(spellIDs[1]);
                    first->move(Location(TilePoint(0, 0, 1), containerID));
                    second->move(Location(TilePoint(0, 1, 1), containerID));
                    const auto grid = view.getExtent();
                    const int gx = box.x + grid.x, gy = box.y + grid.y;
                    const int x = gx + view._iconOrigin.x + 16;
                    const int y = gy + view._iconOrigin.y + 16;
                    reDrawScreen();
                    const auto fixtureSeed = vm->_rnd->getSeed();
                    auto identities = [&] {
                        std::vector<ObjectID> ids;
                        ContainerIterator children(GameObject::objectAddress(containerID));
                        GameObject* object;
                        ObjectID id;
                        while ((id = children.next(&object)) != Nothing)
                            ids.push_back(id);
                        std::sort(ids.begin(), ids.end());
                        return ids;
                    };
                    const auto originalIDs = identities();
                    std::array<std::array<int16, kNumManas>, 3> mana{};
                    for (int b = 0; b < 3; ++b)
                        for (int m = 0; m < kNumManas; ++m)
                            mana[b][m] = getPlayerActorAddress(b)->getActor()->getStats()->mana(m);
                    auto parity = [&] {
                        const auto before = region(gx, gy, grid.width, grid.height);
                        reDrawScreen();
                        requireWide(before == region(gx, gy, grid.width, grid.height),
                                    "spell partial redraw differs from full redraw");
                        ++redraws;
                    };
                    auto start = [&](int sx, int sy) {
                        mouse(sx, sy, SDL_EVENT_MOUSE_MOTION);
                        mouse(sx, sy, SDL_EVENT_MOUSE_BUTTON_DOWN);
                        drain();
                        requireWide(!view.isSpellDragging(), "press started drag without motion");
                        mouse(sx + 3, sy + 3, SDL_EVENT_MOUSE_MOTION);
                        drain();
                        requireWide(!view.isSpellDragging(), "sub-threshold motion started drag");
                        mouse(sx + 4, sy, SDL_EVENT_MOUSE_MOTION);
                        drain();
                        requireWide(view.isSpellDragging() && first->IDParent() == containerID,
                                    "spell drag did not begin at four logical pixels");
                    };
                    auto release = [&](int dx, int dy) {
                        mouse(dx, dy, SDL_EVENT_MOUSE_MOTION);
                        mouse(dx, dy, SDL_EVENT_MOUSE_BUTTON_UP);
                        drain();
                        requireWide(!view.isSpellDragging() && !vm->_mouseInfo->getObject(),
                                    "spell release retained drag or cursor");
                        parity();
                    };
                    auto location = [&](GameObject* object, int row, int col) {
                        requireWide(object->IDParent() == containerID &&
                                        object->getLocation() == TilePoint(row, col, 1),
                                    "spell location or owner changed unexpectedly");
                    };
                    // Ordinary click and slight motion keep the original click-to-use cursor.
                    mouse(x, y, SDL_EVENT_MOUSE_MOTION);
                    mouse(x, y, SDL_EVENT_MOUSE_BUTTON_DOWN);
                    mouse(x + 3, y + 3, SDL_EVENT_MOUSE_MOTION);
                    mouse(x + 3, y + 3, SDL_EVENT_MOUSE_BUTTON_UP);
                    drain();
                    requireWide(vm->_mouseInfo->getObject() == first && !view.isSpellDragging(),
                                "spell ordering broke ordinary selection");
                    vm->_mouseInfo->replaceObject();
                    ++clicks;
                    start(x, y);
                    release(x + 72, y);
                    location(first, 0, 2);
                    location(second, 0, 1);
                    ++moves;
                    start(x + 72, y);
                    release(x + 36, y);
                    location(first, 0, 1);
                    location(second, 0, 2);
                    ++swaps;
                    start(x + 36, y);
                    release(x + 36, y);
                    location(first, 0, 1);
                    ++cancels;
                    start(x + 36, y);
                    release(10, 10);
                    location(first, 0, 1);
                    ++cancels;
                    // Wheel remains blocked on a mere press and on covered grids.
                    mouse(x + 36, y, SDL_EVENT_MOUSE_MOTION);
                    mouse(x + 36, y, SDL_EVENT_MOUSE_BUTTON_DOWN);
                    drain();
                    wheel(x + 36, y, -1);
                    requireWide(view._scrollPosition == 0, "press allowed wheel before drag");
                    mouse(x + 40, y, SDL_EVENT_MOUSE_MOTION);
                    drain();
                    wheel(x + 40, y, -0.25f);
                    requireWide(view._scrollPosition == 0, "fractional drag wheel moved early");
                    wheel(x + 40, y, -0.75f);
                    requireWide(view._scrollPosition == 1,
                                "fractional drag wheel did not accumulate");
                    wheel(gx - 1, gy, -1);
                    requireWide(view._scrollPosition == 1, "wheel outside spell grid moved it");
                    wheel(x, y, -100);
                    requireWide(view._scrollPosition == 16, "drag did not reach last four rows");
                    release(x + 108, y + 108);
                    location(first, 19, 3);
                    ++moves;
                    start(x + 108, y + 108);
                    wheel(x, y, 100);
                    requireWide(view._scrollPosition == 0, "drag did not return to first row");
                    release(gx, gy);
                    location(first, 0, 0);
                    ++moves;
                    // Last included pixel of the grid resolves the last visible slot.
                    start(x, y);
                    release(gx + grid.width - 1, gy + grid.height - 1);
                    location(first, 3, 3);
                    ++moves;
                    start(x + 108, y + 108);
                    release(gx + grid.width, gy + grid.height - 1);
                    location(first, 3, 3);
                    ++cancels;
                    start(x + 108, y + 108);
                    release(gx + grid.width - 1, gy + grid.height);
                    location(first, 3, 3);
                    ++cancels;
                    start(x + 108, y + 108);
                    auto cover = new ContainerNode(*vm->_cnm, ActorBaseID + (brother + 1) % 3,
                                                   ContainerNode::kMentalType);
                    cover->show();
                    cover->getWindow()->setExtent(box);
                    reDrawScreen();
                    const auto row = view._scrollPosition;
                    wheel(x, y, -1);
                    requireWide(view._scrollPosition == row &&
                                    cover->getView()->_scrollPosition == 0,
                                "drag wheel reached a covered or foreign grid");
                    release(x, y);
                    location(first, 3, 3);
                    delete cover;
                    reDrawScreen();
                    ++cancels;
                    start(x + 108, y + 108);
                    OpenMindContainer(brother, 1, 0);
                    requireWide(!view.isSpellDragging() && !vm->_mouseInfo->getObject(),
                                "category switch retained a spell drag");
                    mouse(x, y, SDL_EVENT_MOUSE_BUTTON_UP);
                    drain();
                    OpenMindContainer(brother, 1, 1);
                    location(first, 3, 3);
                    window->update(grid);
                    parity();
                    ++cancels;
                    start(x + 108, y + 108);
                    SDL_Event lost{};
                    lost.type = SDL_EVENT_WINDOW_FOCUS_LOST;
                    requireWide(SDL_PushEvent(&lost), "cannot inject focus loss");
                    drain();
                    requireWide(!view.isSpellDragging() && !vm->_mouseInfo->getObject(),
                                "focus loss retained spell drag");
                    mouse(x, y, SDL_EVENT_MOUSE_BUTTON_UP);
                    drain();
                    location(first, 3, 3);
                    ++cancels;
                    start(x + 108, y + 108);
                    requireWide(vm->saveGameState(18, "Ordered spells fixture", false) == kNoError,
                                "cannot save reordered spells");
                    requireWide(!view.isSpellDragging() && !vm->_mouseInfo->getObject(),
                                "saving retained a spell drag");
                    mouse(x, y, SDL_EVENT_MOUSE_BUTTON_UP);
                    drain();
                    ++cancels;
                    requireWide(vm->_rnd->getSeed() == fixtureSeed,
                                "reordering or cancelling consumed RNG");
                    requireWide(identities() == originalIDs,
                                "spell drag created, removed or transferred an object");
                    for (int b = 0; b < 3; ++b)
                        for (int m = 0; m < kNumManas; ++m)
                            requireWide(
                                mana[b][m] ==
                                    getPlayerActorAddress(b)->getActor()->getStats()->mana(m),
                                "spell drag consumed mana");
                    requireWide(vm->loadGameState(18) == kNoError, "cannot load ordered spells");
                    updateContainerWindows();
                    first = GameObject::objectAddress(spellIDs[0]);
                    second = GameObject::objectAddress(spellIDs[1]);
                    location(first, 3, 3);
                    location(second, 0, 2);
                    node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
                    requireWide(node && node->_mindType == 1 && node->getWindow(),
                                "ordered spell window did not reload");
                    auto beginCurrent = [&] {
                        node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
                        requireWide(node && node->getWindow(), "spell cancellation lost window");
                        mouse(x + 108, y + 108, SDL_EVENT_MOUSE_MOTION);
                        mouse(x + 108, y + 108, SDL_EVENT_MOUSE_BUTTON_DOWN);
                        mouse(x + 112, y + 108, SDL_EVENT_MOUSE_MOTION);
                        drain();
                        requireWide(node->getView()->isSpellDragging(),
                                    "cannot restart spell drag");
                    };
                    auto cancelled = [&] {
                        requireWide(!vm->_mouseInfo->getObject(), "cancel retained spell cursor");
                        location(first, 3, 3);
                        location(second, 0, 2);
                        mouse(x, y, SDL_EVENT_MOUSE_BUTTON_UP);
                        drain();
                        ++cancels;
                    };
                    beginCurrent();
                    ConfMan.setBool("widescreen", !bool(wide));
                    requestDisplayModeChange();
                    applyPendingDisplayMode();
                    cancelled();
                    ConfMan.setBool("widescreen", bool(wide));
                    requestDisplayModeChange();
                    applyPendingDisplayMode();
                    beginCurrent();
                    setCenterBrother((brother + 1) % 3);
                    updateContainerWindows();
                    cancelled();
                    setCenterBrother(brother);
                    updateContainerWindows();
                    if (group)
                        setControlPanelsToTrioMode();
                    else
                        setControlPanelsToIndividualMode(brother);
                    beginCurrent();
                    requireWide(vm->loadGameState(18) == kNoError, "cannot load during spell drag");
                    updateContainerWindows();
                    first = GameObject::objectAddress(spellIDs[0]);
                    second = GameObject::objectAddress(spellIDs[1]);
                    cancelled();
                    node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
                    // Original map clicking must consume the selected spell via the world handler.
                    click(node->getWindow(), grid.x + 3 + 108 + 16, grid.y + 108 + 16);
                    drain();
                    requireWide(vm->_mouseInfo->getObject() == first,
                                "cannot select reordered spell for map use");
                    mouse(220, 240, SDL_EVENT_MOUSE_MOTION);
                    mouse(220, 240, SDL_EVENT_MOUSE_BUTTON_DOWN);
                    mouse(220, 240, SDL_EVENT_MOUSE_BUTTON_UP);
                    drain();
                    requireWide(!vm->_mouseInfo->getObject(),
                                "map click did not consume spell cursor");
                    location(first, 3, 3);
                    ++clicks;
                    // Reload retires the queued world action without advancing the simulation.
                    requireWide(vm->loadGameState(18) == kNoError, "cannot reset map spell action");
                    updateContainerWindows();
                    first = GameObject::objectAddress(spellIDs[0]);
                    second = GameObject::objectAddress(spellIDs[1]);
                    node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
                    click(node->getWindow(), grid.x + 3 + 108 + 16, grid.y + 108 + 16);
                    drain();
                    requireWide(vm->_mouseInfo->getObject() == first, "double-click setup failed");
                    quickClick = true;
                    click(node->getWindow(), grid.x + 3 + 108 + 16, grid.y + 108 + 16);
                    drain();
                    quickClick = false;
                    requireWide(!vm->_mouseInfo->getObject() &&
                                    getPlayerActorAddress(brother)->getActor()->_moveTask,
                                "spell double-click did not queue the original use action");
                    location(first, 3, 3);
                    ++clicks;
                    requireWide(vm->loadGameState(18) == kNoError,
                                "cannot reset double-click action");
                    updateContainerWindows();
                    first = GameObject::objectAddress(spellIDs[0]);
                    second = GameObject::objectAddress(spellIDs[1]);
                    node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
                    reDrawScreen();
                    g_platform->capture(output / String::format("spell-order-%d-%d-%d-%d.ppm", wide,
                                                                sidebar, group, brother)
                                                     .c_str());
                    ++captures;
                    ++loads;
                    beginCurrent();
                    key(SDLK_ESCAPE);
                    drain();
                    updateContainerWindows();
                    requireWide(
                        !vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType) &&
                            vm->_cnm->_mouseText[0] == 0,
                        "Escape retained reordered spell window or tooltip");
                    cancelled();
                }
    requireWide(vm->loadGameState(17) == kNoError, "cannot restore spell order fixture");
    vm->_rnd->setSeed(seed);
    std::ofstream(output / "spell-order.json")
        << "{\"status\":\"passed\",\"layouts\":4,\"panels\":2,\"brothers\":3,\"moves\":" << moves
        << ",\"swaps\":" << swaps << ",\"cancels\":" << cancels << ",\"wheel_checks\":" << wheels
        << ",\"redraw_checks\":" << redraws << ",\"click_checks\":" << clicks
        << ",\"save_load_checks\":" << loads << ",\"captures\":" << captures
        << ",\"fixture_restored\":true}\n";
}

} // namespace Native
