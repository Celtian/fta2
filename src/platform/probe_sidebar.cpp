// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/sidebar_probe_internal.h"
namespace Native::Probe {
void SidebarProbe::drainSidebarEvents() {
    using namespace Saga2;
    auto vm = g_vm;
    if (GameMode::_newmodeFlag)
        GameMode::update();
    Event event;
    while (g_platform->pollEvent(event)) {
        if (event.type == EVENT_KEYDOWN)
            vm->_toolBase->handleKeyStroke(event);
        else if (event.type == EVENT_MOUSEMOVE || event.type == EVENT_LBUTTONDOWN ||
                 event.type == EVENT_LBUTTONUP)
            vm->_toolBase->handleMouse(event, g_platform->getMillis());
    }
}

void SidebarProbe::verifyGoldText(const char* expected, int& goldTooltipChecks) {
    using namespace Saga2;
    auto vm = g_vm;
    Point16 actualOffset, expectedOffset;
    auto cursor = vm->_pointer->getImage(actualOffset);
    const auto size = cursor->_size;
    const std::vector<byte> pixels(cursor->_data, cursor->_data + size.x * size.y);
    vm->_mouseInfo->setText(expected);
    cursor = vm->_pointer->getImage(expectedOffset);
    requireWide(size == cursor->_size && actualOffset == expectedOffset &&
                    pixels == std::vector<byte>(cursor->_data, cursor->_data + size.x * size.y),
                "gold tooltip is missing, stale or not cleared");
    ++goldTooltipChecks;
}

void SidebarProbe::hoverGold() {
    using namespace Saga2;
    auto vm = g_vm;
    const auto main = mainWindow->getExtent();
    mouse(main.x + 507 + displayLayout().sidebarOffset, main.y + 286, SDL_EVENT_MOUSE_MOTION);
    drainSidebarEvents();
}

void SidebarProbe::verifyGold(int& goldTooltipChecks, int& footerChecks) {
    using namespace Saga2;
    auto vm = g_vm;
    const int x = displayLayout().sidebarOffset;
    updateIndicators();
    const auto text = String::format(
        "%s %llu", GOLD_HINT,
        static_cast<unsigned long long>(getCarriedGold(vm->_playerList[indivBrother]->getActor())));
    const auto main = mainWindow->getExtent();
    auto control = indivControls->hitTest(Point16(486 + x, 265));
    requireWide(control && control != menConBtn, "missing gold hover control");
    if (vm->_toolBase->isMousePanel(control))
        verifyGoldText(text.c_str(),
                       goldTooltipChecks); // Inventory updates must refresh a stationary tooltip.
    for (const auto point : {Point16(486 + x, 265), Point16(530 + x, 265), Point16(486 + x, 307),
                             Point16(530 + x, 307)}) {
        requireWide(indivControls->hitTest(point) == control &&
                        !control->hitTest(Point16(531 + x, point.y)) &&
                        !control->hitTest(Point16(point.x, 308)),
                    "gold hover bounds are inconsistent");
        mouse(main.x + point.x, main.y + point.y, SDL_EVENT_MOUSE_MOTION);
        drainSidebarEvents();
        verifyGoldText(text.c_str(), goldTooltipChecks);
    }
    vm->_toolBase->leavePanel();
    verifyGoldText(nullptr, goldTooltipChecks);
    const auto immediate = region(486 + x, 265, 133, 43);
    reDrawScreen();
    requireWide(immediate == region(486 + x, 265, 133, 43), "carry footer retained stale pixels");
    requireWide(control->getExtent() == Rect16(486 + x, 265, 45, 43) &&
                    region(522 + x, 266, 16, 40) == region(567 + x, 266, 16, 40),
                "gold-to-mass joint differs from the original mass-to-bulk joint");
    for (const auto left : {539, 584}) {
        const auto pie = indivControls->hitTest(Point16(left + x, 274));
        requireWide(pie && pie->getExtent() == Rect16(left + x, 274, 28, 26) &&
                        indivControls->hitTest(Point16(left + x + 27, 299)) == pie,
                    "joined decoration moved a mass or bulk hit region");
    }
    ++footerChecks;
}

Saga2::GameObject* SidebarProbe::createSidebarObject(int prototype, Saga2::ObjectID parent,
                                                     int amount) {
    using namespace Saga2;
    auto vm = g_vm;
    auto object = GameObject::newObject();
    requireWide(object != nullptr, "no spare object for gold fixture");
    object->setProtoNum(prototype);
    object->setExtra(amount);
    object->move(Location(0, 0, 1, parent));
    return object;
}

void SidebarProbe::checkSidebarDisplay(bool wide) {
    using namespace Saga2;
    auto vm = g_vm;

    ConfMan.setBool("widescreen", wide);
    requestDisplayModeChange();
    applyPendingDisplayMode();
    const int x = displayLayout().sidebarOffset;
    setCenterBrother(0);
    setControlPanelsToIndividualMode(0);
    updateContainerWindows();
    updateIndicators();
    // Load both historical defaults and a custom position through the original node
    // serializer, then hide/save/reopen each at its accepted position.
    verifySavedMentalPositions(x);
    reDrawScreen();
    const auto originalPanel = region(460 + x, 20, 180, 420);
    g_platform->capture(
        output / String::format("sidebar-original-%s.ppm", wide ? "wide" : "classic").c_str());
    setControlPanelsToTrioMode();
    updateIndicators();
    reDrawScreen();
    const auto originalGroup = region(460 + x, 20, 180, 420);
    setControlPanelsToIndividualMode(0);
    for (bool pregame : {false, true}) {
        sidebarMenu(pregame);
        requireWide(menConBtn->getExtent().x == 559 + x && indivCenterBtn->getExtent().y == 54 &&
                        indivCviewTop->getExtent().x == 476 + x &&
                        indivCviewTop->getExtent().y == 113,
                    "new sidebar geometry is incorrect");
        sidebarMenu(pregame);
        requireWide(indivControls->hitTest(Point16(486 + x, 265)) == menConBtn,
                    "disabled gold control obscures the original mental control");
        ++goldInactiveChecks;
        if (originalPanel != region(460 + x, 20, 180, 420))
            g_platform->capture(output / "sidebar-disabled-failed.ppm");
        requireWide(originalPanel == region(460 + x, 20, 180, 420),
                    "disabling the layout did not restore original pixels");
        key(SDLK_TAB);
        drainSidebarEvents();
        requireWide(!vm->_indivControlsFlag && originalGroup == region(460 + x, 20, 180, 420),
                    "disabling the layout did not restore group pixels");
        for (auto button : trioMentalBtns) {
            const auto r = button->getExtent();
            requireWide(!button->getEnabled() && !button->hitTest(Point16(r.x, r.y)) &&
                            !button->hitTest(Point16(r.x + 27, r.y + 26)),
                        "disabled group mental control still receives clicks");
        }
        key(SDLK_TAB);
        drainSidebarEvents();
    }
    sidebarMenu(false);
    for (int brother = 0; brother < 3; ++brother) {
        setCenterBrother(brother);
        setControlPanelsToIndividualMode(brother);
        verifyGold(goldTooltipChecks, footerChecks);
        ++goldChecks;
        g_platform->capture(
            output /
            String::format("sidebar-%s-%d.ppm", wide ? "wide" : "classic", brother).c_str());
        hoverGold();
        verifyGoldText(String::format("%s %llu", GOLD_HINT,
                                      static_cast<unsigned long long>(
                                          getCarriedGold(vm->_playerList[brother]->getActor())))
                           .c_str(),
                       goldTooltipChecks);
        captureWithCursor(
            output /
            String::format("gold-tooltip-%s-%d.ppm", wide ? "wide" : "classic", brother).c_str());
        vm->_toolBase->leavePanel();
        verifyGoldText(nullptr, goldTooltipChecks);
        const auto icon = region(495 + x, 274, 25, 12);
        if (coinPixels.empty())
            coinPixels = icon;
        requireWide(icon == coinPixels, "coin artwork changed between brothers or ratios");
        for (bool group : {false, true})
            checkSidebarGroup(wide, brother, group);
    }
    setCenterBrother(0);
    setControlPanelsToIndividualMode(0);
    const auto oldGold = region(486 + x, 265, 133, 43);
    hoverGold();
    const auto goldControl = indivControls->hitTest(Point16(507 + x, 286));
    const auto beforeClickSeed = vm->_rnd->getSeed();
    click(mainWindow, 507 + x, 286);
    drainSidebarEvents();
    requireWide(vm->_toolBase->isMousePanel(goldControl) && getCenterActorPlayerID() == 0 &&
                    isIndivMode() && vm->_rnd->getSeed() == beforeClickSeed &&
                    oldGold == region(486 + x, 265, 133, 43),
                "clicking the gold tooltip changed gameplay or its image");
    ++goldPassiveClicks;
    direct->setExtra(54321);
    verifyGold(goldTooltipChecks, footerChecks);
    ++goldChecks;
    requireWide(oldGold != region(486 + x, 265, 133, 43) &&
                    getCarriedGold(vm->_playerList[0]->getActor()) == originalGold[0] + 77777,
                "gold display did not update after a stack change");
    coins->move(Location(0, 0, 1, ActorBaseID + 1));
    requireWide(getCarriedGold(vm->_playerList[0]->getActor()) == originalGold[0] + 54321 &&
                    getCarriedGold(vm->_playerList[1]->getActor()) == originalGold[1] + 23456,
                "transferred gold was counted for the wrong brother");
    hoverGold();
    // Mutating a carried stack while hovered must update the amount without mouse motion.
    coins->move(Location(0, 0, 1, ActorBaseID));
    updateIndicators();
    coins->move(Location(0, 0, 1, ActorBaseID + 1));
    verifyGold(goldTooltipChecks, footerChecks);
    ++goldChecks;
    // Loading must recreate all ready views at the active sidebar coordinates.
    requireWide(vm->saveGameState(7, "Sidebar layout fixture", false) == kNoError &&
                    vm->loadGameState(7) == kNoError,
                "new layout save/load failed");
    for (int i = 0; i < 3; ++i)
        requireWide(TrioCviews[i]->getExtent().x == 476 + x, "loaded trio slots misplaced");
    requireWide(indivCviewTop->getExtent().x == 476 + x && indivCviewTop->getExtent().y == 113 &&
                    indivCviewBot->getExtent().x == 476 + x,
                "loaded individual slots misplaced");
    verifyGold(goldTooltipChecks, footerChecks);
    ++goldChecks;
    // A zero balance retains the same currency artwork and updates the number.
    std::vector<GameObject*> emptyCoins;
    RecursiveContainerIterator contents(vm->_playerList[2]->getActor());
    GameObject* item = nullptr;
    for (ObjectID id = contents.first(&item); id != Nothing; id = contents.next(&item))
        if (isObject(id) && item->proto() == vm->_objectProtos[354])
            emptyCoins.push_back(item);
    for (auto item : emptyCoins)
        item->move(Location(0, 0, 1, ActorBaseID + 1));
    setCenterBrother(2);
    setControlPanelsToIndividualMode(2);
    verifyGold(goldTooltipChecks, footerChecks);
    requireWide(getCarriedGold(vm->_playerList[2]->getActor()) == 0 &&
                    region(495 + x, 274, 25, 12) == coinPixels,
                "zero gold balance removed or changed the coin artwork");
    g_platform->capture(output /
                        String::format("sidebar-zero-%s.ppm", wide ? "wide" : "classic").c_str());
    ++goldChecks;
    // Reloading destroys fixture object addresses; reacquire them for the next ratio.
    requireWide(vm->loadGameState(6) == kNoError, "cannot reset sidebar fixture");
    bag = createSidebarObject(bagProto, ActorBaseID, 0);
    nested = createSidebarObject(bagProto, bag->thisID(), 0);
    direct = createSidebarObject(354, ActorBaseID, 12345);
    coins = createSidebarObject(354, nested->thisID(), 23456);
    createSidebarObject(352, nested->thisID(), 1);
    sidebarMenu(false);
}

void SidebarProbe::sidebarLayout() {
    using namespace Saga2;
    auto vm = g_vm;
    const auto seed = vm->_rnd->getSeed();
    const auto actor = getCenterActorID();
    const auto position = centerActorCoords();
    const auto originalMode = activeDisplayMode;
    requireWide(vm->saveGameState(6, "Sidebar layout checkpoint", false) == kNoError,
                "cannot checkpoint sidebar fixture");

    for (int i = 0; i < 3; ++i)
        originalGold[i] = getCarriedGold(vm->_playerList[i]->getActor());
    bagProto = -1;
    for (size_t i = 0; i < vm->_objectProtos.size(); ++i)
        if (dynamic_cast<PhysicalContainerProto*>(vm->_objectProtos[i])) {
            bagProto = i;
            break;
        }
    requireWide(bagProto >= 0, "no bag prototype for gold fixture");

    bag = createSidebarObject(bagProto, ActorBaseID, 0);
    nested = createSidebarObject(bagProto, bag->thisID(), 0);
    direct = createSidebarObject(354, ActorBaseID, 12345);
    coins = createSidebarObject(354, nested->thisID(), 23456);
    createSidebarObject(352, nested->thisID(),
                        1); // Jewellery is not spendable Gold Coin currency.
    requireWide(!bag->isOpen() && !nested->isOpen() &&
                    getCarriedGold(vm->_playerList[0]->getActor()) == originalGold[0] + 35801,
                "nested closed bags or coin stacks were counted incorrectly");
    for (bool wide : {false, true})
        checkSidebarDisplay(wide);
    ConfMan.setBool("widescreen", originalMode == DisplayMode::Widescreen);
    requestDisplayModeChange();
    applyPendingDisplayMode();
    requireWide(vm->loadGameState(6) == kNoError && getCenterActorID() == actor &&
                    centerActorCoords() == position && vm->_rnd->getSeed() == seed,
                "sidebar fixture leaked into gameplay");
    for (int i = 0; i < 3; ++i)
        requireWide(getCarriedGold(vm->_playerList[i]->getActor()) == originalGold[i],
                    "fixture gold was not restored");
    requireWide(vm->saveGameState(8, "Sidebar layout checkpoint", false) == kNoError,
                "cannot save restored sidebar checkpoint");
    // Leave the option enabled so the next process verifies its persisted startup value.
    sidebarMenu(false);
    std::ofstream(output / "sidebar-layout.json")
        << "{\"status\":\"passed\",\"mental_clicks\":" << mentalClicks
        << ",\"group_mental_clicks\":" << groupMentalClicks
        << ",\"mental_redraw_checks\":" << mentalRedrawChecks
        << ",\"mental_pressed_checks\":" << mentalPressedChecks
        << ",\"mental_tooltip_checks\":" << mentalPressedChecks
        << ",\"mental_default_positions\":" << mentalDefaultPositions
        << ",\"mental_preserved_positions\":" << mentalPreservedPositions
        << ",\"mental_saved_positions\":" << mentalSavedPositions
        << ",\"container_hover_closes\":" << hoverCloses
        << ",\"container_item_hover_closes\":" << itemHoverCloses
        << ",\"carry_footer_checks\":" << footerChecks << ",\"gold_checks\":" << goldChecks
        << ",\"options_openings\":" << sidebarMenus << ",\"grid_cells\":" << gridCells
        << ",\"grid_edge_checks\":" << gridEdges << ",\"grid_tooltip_checks\":" << gridTooltips
        << ",\"hp_redraw_checks\":" << hpRedraws
        << ",\"grid_button_redraw_checks\":" << gridButtonRedraws
        << ",\"gold_tooltip_checks\":" << goldTooltipChecks
        << ",\"gold_inactive_checks\":" << goldInactiveChecks
        << ",\"gold_passive_clicks\":" << goldPassiveClicks
        << ",\"fixture_restored\":true,\"preference_enabled\":true}\n";
}
} // namespace Native::Probe
namespace Native {
void verifySidebarLayout(const Path& output, const std::function<void(bool)>& menu,
                         const int& menuCount) {
    Probe::SidebarProbe{output, menu, menuCount}.sidebarLayout();
}
} // namespace Native
