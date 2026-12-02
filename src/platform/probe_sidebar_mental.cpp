// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/sidebar_probe_internal.h"
namespace Native::Probe {
void SidebarProbe::verifySavedMentalPositions(int x) {
    using namespace Saga2;
    auto vm = g_vm;
    const std::array<Rect16, 3> savedPositions{
        Rect16(478, 114, 158, 215), Rect16(692, 114, 158, 215), Rect16(60, 80, 158, 215)};
    for (int part = 0; part < 3; ++part) {
        ContainerNode node(*vm->_cnm, ActorBaseID, ContainerNode::kMentalType);
        node.getPosition() = savedPositions[part];
        node._mindType = part;
        const auto expected = part == 2 ? savedPositions[part] : Rect16(478 + x, 114, 158, 215);
        for (int repeat = 0; repeat < 2; ++repeat) {
            MemoryWriteStreamDynamic saved;
            node.write(&saved);
            MemoryReadStream input(saved.getData(), saved.size());
            node.read(&input);
            node.show();
            requireWide(node.getWindow()->getExtent() == expected && node._mindType == part,
                        "loaded mental default or custom position was not restored");
            ++mentalSavedPositions;
            node.hide();
        }
    }
}

Saga2::ContainerNode* SidebarProbe::openMental(const SidebarGroup& context, int part,
                                               Saga2::Point16 point) {
    using namespace Saga2;
    auto vm = g_vm;
    const auto [wide, group, brother, r, closeIndex] = context;
    const int px = point.x, py = point.y;
    const int x = displayLayout().sidebarOffset;

    auto existing = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
    const auto expected = existing ? (existing->getWindow() ? existing->getWindow()->getExtent()
                                                            : existing->getPosition())
                                   : Rect16(478 + x, 114, 158, 215);
    if (group)
        setCenterBrother((brother + 1) % 3);
    const auto main = mainWindow->getExtent();
    mouse(main.x + r.x + px, main.y + r.y + py, SDL_EVENT_MOUSE_MOTION);
    drainSidebarEvents();
    Point16 actualOffset, expectedOffset;
    auto cursor = vm->_pointer->getImage(actualOffset);
    const auto actualSize = cursor->_size;
    const std::vector<byte> actualText(cursor->_data, cursor->_data + actualSize.x * actualSize.y);
    const char* labels[] = {IDEAS_INVENT, SPELL_INVENT, SKILL_INVENT};
    vm->_mouseInfo->setText(labels[part]);
    cursor = vm->_pointer->getImage(expectedOffset);
    requireWide(
        actualSize == cursor->_size && actualOffset == expectedOffset &&
            actualText ==
                std::vector<byte>(cursor->_data, cursor->_data + cursor->_size.x * cursor->_size.y),
        "mental tooltip did not match the hovered category");
    mouse(main.x + r.x + px, main.y + r.y + py, SDL_EVENT_MOUSE_BUTTON_DOWN);
    drainSidebarEvents();
    const auto pressed = region(r.x, r.y, r.width, r.height);
    if (part == 0 && px == 0 && py == 0)
        g_platform->capture(output / String::format("sidebar-pressed-%s-%s-%d.ppm",
                                                    wide ? "wide" : "classic",
                                                    group ? "group" : "individual", brother)
                                         .c_str());
    reDrawScreen();
    requireWide(pressed == region(r.x, r.y, r.width, r.height),
                "pressed mental button retained stale pixels");
    ++mentalPressedChecks;
    mouse(main.x + r.x + px, main.y + r.y + py, SDL_EVENT_MOUSE_BUTTON_UP);
    drainSidebarEvents();
    updateContainerWindows();
    auto node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
    requireWide(node && node->getWindow() && node->_mindType == part &&
                    getCenterActorPlayerID() == brother && bool(vm->_indivControlsFlag) != group,
                String::format("mental control mismatch: wide=%d group=%d brother=%d "
                               "requested=%d actual=%d center=%d panel=%d visible=%d",
                               wide, group, brother, part, node ? node->_mindType : -1,
                               getCenterActorPlayerID(), vm->_indivControlsFlag,
                               node && node->getWindow())
                    .c_str());
    requireWide(node->getWindow()->getExtent() == expected,
                "mental window did not follow its default or remembered position");
    if (existing)
        ++mentalPreservedPositions;
    else {
        ++mentalDefaultPositions;
        if (part == 0 && px == 0 && py == 0)
            g_platform->capture(output / String::format("mental-position-%s-%s-%d.ppm",
                                                        wide ? "wide" : "classic",
                                                        group ? "group" : "individual", brother)
                                             .c_str());
    }
    // Check the normally updated mental and selection/HP pixels first.
    const auto immediate = region(559 + x, r.y - 2, 64, 93);
    reDrawScreen();
    requireWide(immediate == region(559 + x, r.y - 2, 64, 93),
                "mental or selection control retained stale pixels");
    ++mentalClicks;
    groupMentalClicks += group;
    ++mentalRedrawChecks;
    return node;
}

void SidebarProbe::closeMental(SidebarGroup& context) {
    using namespace Saga2;
    auto vm = g_vm;
    const bool wide = context.wide, group = context.group;
    const int brother = context.brother;

    auto node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
    auto window = node->getWindow();
    auto& view = window->getView();
    const auto viewBox = view.getExtent();
    const auto windowBox = window->getExtent();
    bool itemHovered = false;
    for (int py = 0; py < viewBox.height && !itemHovered; py += 8)
        for (int px = 0; px < viewBox.width && !itemHovered; px += 8)
            if (auto item = view.pickObject(Point16(px, py))) {
                mouse(windowBox.x + viewBox.x + px, windowBox.y + viewBox.y + py,
                      SDL_EVENT_MOUSE_MOTION);
                drainSidebarEvents();
                requireWide(vm->_cnm->_mouseInView &&
                                vm->_cnm->_lastPickedObjectID == item->thisID() &&
                                vm->_cnm->_mouseText[0],
                            "inventory hover did not cache its item text");
                // Display the actual cached object label without advancing
                // simulation.
                vm->_mouseInfo->setText(vm->_cnm->_mouseText);
                itemHovered = true;
                ++itemHoverCloses;
            }
    if (!itemHovered) {
        mouse(windowBox.x + 50, windowBox.y + 4, SDL_EVENT_MOUSE_MOTION);
        drainSidebarEvents();
    }
    const bool capture = context.closeIndex++ == 0;
    const auto name = String::format("%s-%s-%d", wide ? "wide" : "classic",
                                     group ? "group" : "individual", brother);
    if (capture)
        captureWithCursor(output / (String("tooltip-before-close-") + name + ".ppm").c_str());
    key(SDLK_ESCAPE);
    drainSidebarEvents();
    updateContainerWindows();
    requireWide(!vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType),
                "mental container did not close");
    requireWide(!vm->_cnm->_mouseInView && !vm->_cnm->_mouseText[0] &&
                    vm->_cnm->_lastPickedObjectID == Nothing,
                "closed inventory retained delayed tooltip state");
    Point16 actualOffset, expectedOffset;
    auto cursor = vm->_pointer->getImage(actualOffset);
    const auto size = cursor->_size;
    const std::vector<byte> pixels(cursor->_data, cursor->_data + size.x * size.y);
    vm->_mouseInfo->setText(nullptr);
    cursor = vm->_pointer->getImage(expectedOffset);
    requireWide(size == cursor->_size && actualOffset == expectedOffset &&
                    pixels == std::vector<byte>(cursor->_data,
                                                cursor->_data + cursor->_size.x * cursor->_size.y),
                "Escape retained visible tooltip pixels");
    ++hoverCloses;
    if (capture)
        captureWithCursor(output / (String("tooltip-after-close-") + name + ".ppm").c_str());
}

void SidebarProbe::checkSidebarGroup(bool wide, int brother, bool group) {
    using namespace Saga2;
    auto vm = g_vm;
    const int x = displayLayout().sidebarOffset;
    if (group)
        setControlPanelsToTrioMode();
    else
        setControlPanelsToIndividualMode(brother);
    auto button = group ? trioMentalBtns[brother] : menConBtn;
    if (group) {
        requireWide(!indivControls->getEnabled(), "gold panel remains enabled in group view");
        ++goldInactiveChecks;
    }
    const auto r = button->getExtent();
    requireWide(r.x == 559 + x && r.y == 22 + (group ? 150 * brother : 0) && r.width == 28 &&
                    r.height == 27,
                "mental button geometry is incorrect");
    auto panel = group ? trioControls : indivControls;
    const int top = 22 + (group ? 150 * brother : 0);
    auto hp = panel->hitTest(Point16(592 + x, top));
    auto center = group ? centerBtns[brother] : indivCenterBtn;
    auto band = group ? bandingBtns[brother] : indivBandingBtn;
    auto aggression = group ? aggressBtns[brother] : indivAggressBtn;
    auto armor = panel->hitTest(Point16(592 + x, top + 64));
    ArmorAttributes armorAttributes;
    vm->_playerList[brother]->getActor()->totalArmorAttributes(armorAttributes);
    const std::array<gPanel*, 6> cells{button, hp, center, band, aggression, armor};
    auto stats = vm->_playerList[brother]->getEffStats();
    const int base = vm->_playerList[brother]->getBaseStats().vitality;
    const auto healthText = String::format("%s %d/%d", HEALTH_HINT, stats->vitality, base);
    const auto armorText =
        String::format(DESC_ARMOR, armorAttributes.damageAbsorbtion, armorAttributes.damageDivider,
                       armorAttributes.defenseBonus);
    const std::array<const char*, 6> labels{
        IDEAS_INVENT,
        healthText.c_str(),
        getCenterActorPlayerID() == brother ? ON_CENTER : OFF_CENTER,
        isBanded(brother) ? ON_BANDED : OFF_BANDED,
        isAggressive(brother) ? ON_AGRESS : OFF_AGRESS,
        armorAttributes.damageAbsorbtion == 0 && armorAttributes.defenseBonus == 0
            ? NO_ARMOR
            : armorText.c_str()};
    for (int cell = 0; cell < 6; ++cell) {
        auto control = cells[cell];
        requireWide(control != nullptr, "missing grid control");
        const auto bounds = control->getExtent();
        requireWide(bounds.x == 559 + x + 33 * (cell % 2) && bounds.y == top + 32 * (cell / 2) &&
                        bounds.width == 28 && bounds.height == 27,
                    "sidebar cell does not follow the 2 by 3 grid");
        ++gridCells;
        for (const auto point :
             {Point16(bounds.x, bounds.y), Point16(bounds.x + 27, bounds.y),
              Point16(bounds.x, bounds.y + 26), Point16(bounds.x + 27, bounds.y + 26)}) {
            requireWide(panel->hitTest(point) == control, "grid corner belongs to another control");
            requireWide(!control->hitTest(Point16(bounds.x + 28, point.y)) &&
                            !control->hitTest(Point16(point.x, bounds.y + 27)),
                        "grid hit region extends into its gap");
            ++gridEdges;
            const auto main = mainWindow->getExtent();
            mouse(main.x + 100, main.y + 100, SDL_EVENT_MOUSE_MOTION);
            drainSidebarEvents();
            mouse(main.x + point.x, main.y + point.y, SDL_EVENT_MOUSE_MOTION);
            drainSidebarEvents();
            Point16 actualOffset, expectedOffset;
            auto cursor = vm->_pointer->getImage(actualOffset);
            const auto size = cursor->_size;
            const std::vector<byte> pixels(cursor->_data, cursor->_data + size.x * size.y);
            // The mental control retains three tooltip regions within its cell.
            const char* mentalLabels[] = {IDEAS_INVENT, SPELL_INVENT, SKILL_INVENT};
            vm->_mouseInfo->setText(cell == 0 ? mentalLabels[(point.x - bounds.x) * 3 / 28]
                                              : labels[cell]);
            cursor = vm->_pointer->getImage(expectedOffset);
            requireWide(size == cursor->_size && actualOffset == expectedOffset &&
                            pixels ==
                                std::vector<byte>(cursor->_data, cursor->_data + size.x * size.y),
                        "grid corner tooltip belongs to another control");
            ++gridTooltips;
        }
    }
    auto verifyGrid = [&] {
        const auto immediate = region(559 + x, top, 61, 91);
        reDrawScreen();
        requireWide(immediate == region(559 + x, top, 61, 91),
                    "compact grid retained stale button or HP pixels");
    };
    const auto vitality = stats->vitality;
    for (int value : {0, 1, base / 4, base / 2, base}) {
        stats->vitality = value;
        updateIndicators();
        verifyGrid();
        ++hpRedraws;
    }
    stats->vitality = vitality;
    updateIndicators();
    for (auto control : {center, band, aggression}) {
        const auto bounds = control->getExtent();
        const auto main = mainWindow->getExtent();
        for (const auto point :
             {Point16(bounds.x, bounds.y), Point16(bounds.x + 27, bounds.y + 26)}) {
            mouse(main.x + point.x, main.y + point.y, SDL_EVENT_MOUSE_MOTION);
            drainSidebarEvents();
            mouse(main.x + point.x, main.y + point.y, SDL_EVENT_MOUSE_BUTTON_DOWN);
            drainSidebarEvents();
            verifyGrid();
            mouse(main.x + point.x, main.y + point.y, SDL_EVENT_MOUSE_BUTTON_UP);
            drainSidebarEvents();
            verifyGrid();
            gridButtonRedraws += 2;
        }
    }
    SidebarGroup context{wide, group, brother, r, 0};
    auto open = [&](int part, int px, int py) {
        return openMental(context, part, Point16(px, py));
    };
    auto close = [&] { closeMental(context); };
    for (int part = 0; part < 3; ++part) {
        // Both corners of every horizontal category, including subdivision
        // boundaries.
        open(part, (part * r.width + 2) / 3, 0);
        close();
        open(part, ((part + 1) * r.width + 2) / 3 - 1, r.height - 1);
        close();
    }
    auto node = open(0, 0, r.height / 2);
    auto window = node->getWindow();
    // The original default window overlaps lower sidebar rows. Move it aside
    // using the same partial redraw as dragging, before clicking behind it.
    auto oldExtent = window->getExtent();
    auto newExtent = oldExtent;
    newExtent.x = 60;
    window->setExtent(newExtent);
    updateWindowSection(oldExtent);
    updateWindowSection(newExtent);
    // Switching category for the selected brother must reuse the existing window.
    click(mainWindow, r.x + r.width - 1, r.y + r.height / 2);
    drainSidebarEvents();
    updateContainerWindows();
    node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
    requireWide(node && node->getWindow() == window && node->_mindType == 2 &&
                    window->getExtent() == newExtent,
                "switching mental category did not reuse its window");
    ++mentalPreservedPositions;
    ++mentalClicks;
    groupMentalClicks += group;
    const auto immediate = region(559 + x, r.y - 2, 64, 93);
    if (group)
        g_platform->capture(
            output /
            String::format("sidebar-group-%s-%d.ppm", wide ? "wide" : "classic", brother).c_str());
    reDrawScreen();
    requireWide(immediate == region(559 + x, r.y - 2, 64, 93),
                "reused mental control retained stale pixels");
    ++mentalRedrawChecks;
    if (group)
        open(1, (r.width + 2) / 3, r.height / 2);
    close();
}
} // namespace Native::Probe
