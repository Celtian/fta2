// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "platform/widescreen_probe_internal.h"
namespace Native {
void drainInventoryEvents();
void inventoryWheel(int x, int y, float delta);
namespace InventoryTest {
using namespace Saga2;
class InventoryProbe {
    const Path& output;
    decltype(Saga2::g_vm) vm = Saga2::g_vm;
    std::array<GameObject*, 3> bags{};
    GameObject* item = nullptr;
    std::array<ObjectID, 3> bagIDs{};
    ObjectID itemID = Nothing;
    const decltype(gameFrameHook) hook = gameFrameHook;
    int wheelChecks = 0, placeholders = 0, redraws = 0, options = 0, clocks = 0;
    struct WheelPosition {
        int gridX, gridY, iconX, iconY;
    };
    void checkScrollPosition(const ContainerView& view, int expected);
    void verifyWheelGuards(ContainerWindow* window, ContainerView& view,
                           const WheelPosition& position);
    void verifyCoveredWheel(ContainerWindow* window, ContainerView& view,
                            const WheelPosition& position);
    void closeDecoration(ContainerWindow* window, int wide, int sidebar, int decoration);
    void verifyDecoration(int wide, int sidebar, int decoration);
    struct OptionsState {
        int phase = -3;
        ModalWindow* parentOptions = nullptr;
        int helpClosingTicks = 0;
        bool before = false, nightBefore = false;
        ContainerNode *beneath = nullptr, *mentalBeneath = nullptr;
        int wide = 0, sidebar = 0, pregame = 0;
    };
    void tickOptionsHelp(OptionsState& state, ModalWindow* dialog);
    void tickOptionsDialog(OptionsState& state);
    void verifyOptions(int wide, int sidebar, int pregame);
    void findFixtureObjects();
    void prepareFixture();
    void verifyLayout(int wide, int sidebar);
    void verifySaveAndLoad(int wide, int sidebar);
    void verifyClock(int wide, int sidebar, int sample);

  public:
    explicit InventoryProbe(const Path& path) : output(path) {}
    void run();
};
} // namespace InventoryTest
} // namespace Native
