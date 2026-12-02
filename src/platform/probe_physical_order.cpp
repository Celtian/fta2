// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/widescreen_probe_internal.h"
namespace Native {
using namespace Probe;
void verifyPhysicalOrdering(const Path& output) {
    using namespace Saga2;
    auto vm = g_vm;
    requireWide(vm->saveGameState(19, "Physical order checkpoint", false) == kNoError,
                "cannot checkpoint physical ordering");
    const auto seed = vm->_rnd->getSeed();
    int bagProto = -1;
    for (size_t i = 0; i < vm->_objectProtos.size(); ++i)
        if (dynamic_cast<PhysicalContainerProto*>(vm->_objectProtos[i])) {
            bagProto = int(i);
            break;
        }
    requireWide(bagProto >= 0, "physical ordering needs a bag prototype");
    const auto appearance = vm->_objectProtos[bagProto]->appearanceType;
    uint32 timestamp = g_platform->getMillis();
    int cases = 0, swaps = 0, priorities = 0, guards = 0, redraws = 0, loads = 0;
    auto drain = [&] {
        if (GameMode::_newmodeFlag)
            GameMode::update();
        Event event;
        while (g_platform->pollEvent(event)) {
            if (event.type == EVENT_KEYDOWN)
                vm->_toolBase->handleKeyStroke(event);
            else if (event.type == EVENT_MOUSEMOVE || event.type == EVENT_LBUTTONDOWN ||
                     event.type == EVENT_LBUTTONUP || event.type == EVENT_MOUSEWHEEL) {
                if (event.type == EVENT_LBUTTONDOWN)
                    timestamp += 400;
                vm->_toolBase->handleMouse(event, timestamp);
            }
        }
    };
    for (int wide = 0; wide < 2; ++wide)
        for (int sidebar = 0; sidebar < 2; ++sidebar)
            for (int brother = 0; brother < 3; ++brother) {
                requireWide(vm->loadGameState(19) == kNoError, "cannot reset physical ordering");
                ConfMan.setBool("widescreen", bool(wide));
                ConfMan.setBool("alternate_sidebar", bool(sidebar));
                requestDisplayModeChange();
                applyPendingDisplayMode();
                setCenterBrother(brother);
                updateContainerWindows();
                auto actor = getCenterActor();
                auto cancelTask = [&] {
                    actor->setInterruptablity(true);
                    actor->stopMoving();
                    vm->_mTaskList->collectRetired();
                };
                cancelTask();
                auto create = [&](int prototype, ObjectID parent, int row, int col, int amount) {
                    auto object = GameObject::newObject();
                    requireWide(object != nullptr, "no spare object for physical ordering");
                    object->setProtoNum(prototype);
                    object->setExtra(amount);
                    object->move(Location(row, col, 1, parent));
                    return object;
                };
                auto bag = create(bagProto, actor->thisID(), 0, 0, 0);
                auto outer = create(bagProto, actor->thisID(), 0, 1, 0);
                auto nested = create(bagProto, bag->thisID(), 0, 3, 0);
                auto first = create(352, bag->thisID(), 0, 0, 1);
                auto second = create(354, bag->thisID(), 0, 1, 30);
                auto hidden = create(352, outer->thisID(), 0, 0, 1);
                auto coins = create(354, outer->thisID(), 0, 1, 20);
                requireWide(!first->isMergeable() && second->isMergeable(),
                            "physical ordering fixture prototype mismatch");
                bag->proto()->appearanceType = cases % 4;
                auto node =
                    new ContainerNode(*vm->_cnm, bag->thisID(), ContainerNode::kPhysicalType);
                bag->setFlags(kObjectOpen, kObjectOpen);
                node->show();
                auto window = node->getWindow();
                // Exercise a moved window and the original absolute-slot mapping.
                const Rect16 box(30 + brother * 3, 60, window->getExtent().width,
                                 window->getExtent().height);
                window->setExtent(box);
                auto& view = window->getView();
                const auto grid = view.getExtent();
                const int gx = box.x + grid.x, gy = box.y + grid.y;
                const int x = gx + view._iconOrigin.x + 16;
                const int y = gy + view._iconOrigin.y + 16;
                const int dx = 32 + view._iconSpacing.x;
                auto clickAt = [&](int px, int py) {
                    for (auto type : {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN,
                                      SDL_EVENT_MOUSE_BUTTON_UP})
                        mouse(px, py, type);
                    drain();
                };
                auto pick = [&](int col) {
                    clickAt(x + col * dx, y);
                    requireWide(vm->_mouseInfo->getObject() != nullptr,
                                "physical click did not pick up an item");
                };
                auto at = [&](GameObject* object, int row, int col, int z = 1) {
                    requireWide(object->IDParent() == bag->thisID() &&
                                    object->getLocation() == TilePoint(row, col, z),
                                "physical ordering changed identity, owner or stack coordinates");
                };
                auto parity = [&] {
                    const auto before = region(gx, gy, grid.width, grid.height);
                    reDrawScreen();
                    requireWide(before == region(gx, gy, grid.width, grid.height),
                                "physical ordering partial redraw differs from full redraw");
                    ++redraws;
                };
                auto reset = [&] {
                    vm->_mouseInfo->replaceObject();
                    cancelTask();
                    first->move(Location(0, 0, 1, bag->thisID()));
                    second->move(Location(0, 1, 1, bag->thisID()));
                    hidden->move(Location(0, 0, 1, outer->thisID()));
                    coins->move(Location(0, 1, 1, outer->thisID()));
                    view._scrollPosition = 0;
                    view._wheelRemainder = 0;
                    reDrawScreen();
                };
                reset();
                const auto fixtureSeed = vm->_rnd->getSeed();
                const auto mass = bag->totalContainedMass(), bulk = bag->totalContainedBulk();
                pick(0);
                clickAt(x + dx, y);
                at(first, 0, 1);
                at(second, 0, 0);
                requireWide(!actor->_moveTask && !vm->_mouseInfo->getObject() &&
                                second->getExtra() == 30 && vm->_rnd->getSeed() == fixtureSeed &&
                                mass == bag->totalContainedMass() &&
                                bulk == bag->totalContainedBulk(),
                            "pure physical swap changed actions, quantity, weight, volume or RNG");
                parity();
                ++swaps;
                pick(1);
                clickAt(x, y);
                at(first, 0, 0);
                at(second, 0, 1);
                parity();
                ++swaps;
                pick(0);
                clickAt(x, y);
                at(first, 0, 0);
                requireWide(!actor->_moveTask, "same-slot drop queued an action");
                ++guards;
                // Every hidden member of an incompatible destination stack travels with its base.
                reset();
                first->setLocation(TilePoint(0, 1, 2));
                hidden->move(Location(0, 1, 0, bag->thisID()));
                second->setLocation(TilePoint(0, 0, 1));
                reDrawScreen();
                pick(0);
                clickAt(x + dx, y);
                at(second, 0, 1);
                at(first, 0, 0, 2);
                at(hidden, 0, 0, 0);
                parity();
                ++swaps;
                // A source stack or partially selected merged pile cannot vacate its entire slot.
                pick(0);
                clickAt(x + dx, y);
                at(first, 0, 0, 2);
                at(hidden, 0, 0, 0);
                at(second, 0, 1);
                requireWide(actor->_moveTask, "source-stack drop bypassed original handling");
                ++guards;
                reset();
                pick(1);
                vm->_mouseInfo->setMoveCount(5);
                clickAt(x, y);
                at(first, 0, 0);
                at(second, 0, 1);
                requireWide(actor->_moveTask && second->getExtra() == 30,
                            "partial pile was exchanged or split by reordering");
                ++guards;
                // Original merging, stacking, empty-slot drops and nested insertion still queue
                // actions. Ground fixtures avoid the carrier's capacity limit from the three large
                // chests.
                bag->move(Location(actor->getLocation(), actor->IDParent()));
                outer->move(Location(actor->getLocation(), actor->IDParent()));
                reset();
                coins->move(Location(0, 2, 1, bag->thisID()));
                reDrawScreen();
                pick(2);
                vm->_mouseInfo->setMoveCount(5);
                clickAt(x + dx, y);
                requireWide(actor->_moveTask && coins->getExtra() == 20 && second->getExtra() == 30,
                            "merge drop was replaced by a swap");
                cancelTask();
                const bool merged = coins->dropOn(actor->thisID(), second->thisID(), 5);
                // Original partial merging can replace the source with an extracted remainder.
                coins = view.getObject(TilePoint(0, 2, 1));
                requireWide(merged && coins && coins->getExtra() == 15 && second->getExtra() == 35,
                            String::format("original coin merge: result=%d source=%p remaining=%d "
                                           "target=%d capacity=%d bulk=%d mass=%d",
                                           merged, static_cast<void*>(coins),
                                           coins ? coins->getExtra() : -1, second->getExtra(),
                                           bag->bulkCapacity(), bag->totalContainedBulk(),
                                           bag->totalContainedMass())
                                .c_str());
                second->setExtra(30);
                coins->setExtra(20);
                ++priorities;
                reset();
                hidden->move(Location(0, 2, 1, bag->thisID()));
                reDrawScreen();
                pick(2);
                clickAt(x, y);
                requireWide(actor->_moveTask, "stack drop was replaced by a swap");
                cancelTask();
                requireWide(hidden->dropOn(actor->thisID(), first->thisID()),
                            "original stack action failed");
                requireWide(first->getLocation().u == hidden->getLocation().u &&
                                first->getLocation().v == hidden->getLocation().v,
                            "original stacking did not combine slots");
                ++priorities;
                reset();
                pick(0);
                clickAt(x + 2 * dx, y);
                requireWide(actor->_moveTask, "empty-slot drop bypassed original handling");
                ++priorities;
                reset();
                pick(0);
                clickAt(x + 3 * dx, y);
                requireWide(actor->_moveTask && nested->getLocation() == TilePoint(0, 3, 1),
                            "nested-container drop was replaced by a swap");
                cancelTask();
                requireWide(first->dropOn(actor->thisID(), nested->thisID()) &&
                                first->IDParent() == nested->thisID(),
                            "original nested insertion failed");
                ++priorities;
                reset();
                nested->setFlags(kObjectLocked, kObjectLocked);
                pick(0);
                clickAt(x + 3 * dx, y);
                requireWide(actor->_moveTask && nested->getLocation() == TilePoint(0, 3, 1),
                            "locked nested container triggered a swap");
                cancelTask();
                first->dropOn(actor->thisID(), nested->thisID());
                requireWide(nested->getLocation() == TilePoint(0, 3, 1) &&
                                first->IDParent() != nested->thisID(),
                            "failed insertion exchanged or entered a locked bag");
                nested->setFlags(0, kObjectLocked);
                ++priorities;
                reset();
                pick(0);
                vm->_mouseInfo->setIntent(GrabInfo::kIntUse);
                clickAt(x + dx, y);
                requireWide(actor->_moveTask && first->getLocation() == TilePoint(0, 0, 1) &&
                                second->getLocation() == TilePoint(0, 1, 1),
                            "use cursor invoked a physical swap");
                ++priorities;
                // Only the front window receives a click; a foreign source never swaps.
                reset();
                auto cover =
                    new ContainerNode(*vm->_cnm, outer->thisID(), ContainerNode::kPhysicalType);
                outer->setFlags(kObjectOpen, kObjectOpen);
                cover->show();
                cover->getWindow()->setExtent(box);
                clickAt(x + dx, y);
                requireWide(vm->_mouseInfo->getObject() == coins, "covered window received pickup");
                delete cover;
                outer->setFlags(0, kObjectOpen);
                clickAt(x, y);
                at(first, 0, 0);
                requireWide(coins->IDParent() == outer->thisID() && actor->_moveTask,
                            "cross-container drop exchanged items");
                ++guards;
                reset();
                {
                    ModalWindow modal(Rect16(0, 0, 100, 100), 0, nullptr);
                    modal.open();
                    clickAt(x, y);
                    requireWide(!vm->_mouseInfo->getObject(), "modal allowed container pickup");
                    modal.close();
                }
                ++guards;
                reset();
                second->setLocation(TilePoint(view._visibleRows - 1, view._visibleCols - 1, 1));
                reDrawScreen();
                clickAt(gx, gy);
                requireWide(vm->_mouseInfo->getObject() == first, "first grid pixel missed pickup");
                clickAt(std::min(gx + grid.width, int(box.x + box.width)) - 1,
                        gy + grid.height - 1);
                at(first, view._visibleRows - 1, view._visibleCols - 1);
                at(second, 0, 0);
                parity();
                ++swaps;
                // Wheel scrolling with a held object preserves its absolute source slot.
                reset();
                second->setLocation(TilePoint(view._totalRows - 1, 1, 1));
                reDrawScreen();
                pick(0);
                Event wheel;
                wheel.type = EVENT_MOUSEWHEEL;
                wheel.mouse = Point{static_cast<int16>(x), static_cast<int16>(y)};
                wheel.wheelY = -100;
                vm->_toolBase->handleMouse(wheel, timestamp);
                requireWide(view._scrollPosition == view._totalRows - view._visibleRows,
                            "held physical object blocked wheel scrolling");
                const int bottom = y + (view._visibleRows - 1) * (32 + view._iconSpacing.y);
                clickAt(x + dx, bottom);
                at(first, view._totalRows - 1, 1);
                at(second, 0, 0);
                parity();
                ++swaps;
                const auto bagID = bag->thisID(), firstID = first->thisID(),
                           secondID = second->thisID();
                const int lastRow = view._totalRows - 1;
                g_platform->capture(
                    output /
                    String::format("physical-order-%d-%d-%d.ppm", wide, sidebar, brother).c_str());
                requireWide(vm->saveGameState(20, "Physical order fixture", false) == kNoError &&
                                vm->loadGameState(20) == kNoError,
                            "cannot reload physical ordering");
                requireWide(GameObject::objectAddress(firstID)->IDParent() == bagID &&
                                GameObject::objectAddress(firstID)->getLocation().u == lastRow &&
                                GameObject::objectAddress(secondID)->IDParent() == bagID &&
                                GameObject::objectAddress(secondID)->getLocation() ==
                                    TilePoint(0, 0, 1),
                            "save/load changed physical ordering");
                ++loads;
                updateContainerWindows();
                key(SDLK_ESCAPE);
                drain();
                updateContainerWindows();
                requireWide(!vm->_cnm->find(bagID) && !vm->_mouseInfo->getObject() &&
                                vm->_cnm->_mouseText[0] == 0,
                            "Escape retained physical ordering window or tooltip");
                ++cases;
            }
    vm->_objectProtos[bagProto]->appearanceType = appearance;
    requireWide(vm->loadGameState(19) == kNoError, "cannot restore physical order fixture");
    vm->_rnd->setSeed(seed);
    std::ofstream(output / "physical-order.json")
        << "{\"status\":\"passed\",\"cases\":" << cases << ",\"swaps\":" << swaps
        << ",\"priority_checks\":" << priorities << ",\"guard_checks\":" << guards
        << ",\"redraw_checks\":" << redraws << ",\"save_load_checks\":" << loads
        << ",\"fixture_restored\":true}\n";
}

} // namespace Native
