// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "platform/widescreen_probe_internal.h"
namespace Native::Probe {
struct SidebarProbe {
    Path output;
    std::function<void(bool)> sidebarMenu;
    const int& sidebarMenus;
    void drainSidebarEvents();

    void verifyGoldText(const char* expected, int& goldTooltipChecks);

    void hoverGold();

    void verifyGold(int& goldTooltipChecks, int& footerChecks);

    static Saga2::GameObject* createSidebarObject(int prototype, Saga2::ObjectID parent,
                                                  int amount);

    int goldTooltipChecks = 0, goldInactiveChecks = 0, goldPassiveClicks = 0, footerChecks = 0;
    int mentalClicks = 0, groupMentalClicks = 0, mentalRedrawChecks = 0;
    int mentalPressedChecks = 0, goldChecks = 0;
    int mentalDefaultPositions = 0, mentalPreservedPositions = 0, mentalSavedPositions = 0;
    int hoverCloses = 0, itemHoverCloses = 0;
    int gridCells = 0, gridEdges = 0, gridTooltips = 0, hpRedraws = 0, gridButtonRedraws = 0;
    std::vector<byte> coinPixels;
    void verifySavedMentalPositions(int x);

    std::array<uint64, 3> originalGold{};
    int bagProto = -1;
    Saga2::GameObject *bag = nullptr, *nested = nullptr, *direct = nullptr, *coins = nullptr;
    struct SidebarGroup {
        bool wide, group;
        int brother;
        Saga2::Rect16 button;
        int closeIndex;
    };
    Saga2::ContainerNode* openMental(const SidebarGroup& context, int part, Saga2::Point16 point);
    void closeMental(SidebarGroup& context);
    void checkSidebarGroup(bool wide, int brother, bool group);
    void checkSidebarDisplay(bool wide);

    void sidebarLayout();
};
} // namespace Native::Probe
