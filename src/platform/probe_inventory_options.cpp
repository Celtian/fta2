// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/inventory_probe_internal.h"
namespace Native::InventoryTest {
using namespace Probe;
void InventoryProbe::tickOptionsHelp(OptionsState& state, ModalWindow* dialog) {
    auto& [phase, parentOptions, helpClosingTicks, before, nightBefore, beneath, mentalBeneath,
           wide, sidebar, pregame] = state;
    if (phase == -3) {
        parentOptions = dialog;
        key(SDLK_H);
        ++phase;
    } else if (phase == -2) {
        requireWide(dialog != parentOptions && dialog->getExtent().width == 487 &&
                        dialog->getExtent().height == 336,
                    "Hot Keys did not open above Options");
        const auto close = dialog->keyTest(ASCII_ESCAPE);
        requireWide(
            close && close->getExtent().x == (kOptBoxXSzNS - close->getExtent().width) / 2 &&
                close->getExtent().y + close->getExtent().height <= dialog->getExtent().height - 14,
            "Hot Keys Close is not centered inside the bottom frame");
        g_platform->capture(output /
                            String::format("hotkeys-%d-%d-%d.ppm", wide, sidebar, pregame).c_str());
        if (pregame)
            click(dialog, close->getExtent().x + close->getExtent().width - 1,
                  close->getExtent().y + close->getExtent().height - 1);
        else
            key(SDLK_ESCAPE);
        ++phase;
    } else if (phase == -1) {
        // The nested event loop can tick once after receiving Close,
        // before the help window is destroyed and modal focus restored.
        requireWide(++helpClosingTicks < 10, "Hot Keys did not restore Options modal focus");
        if (dialog == parentOptions)
            ++phase;
    }
}
void InventoryProbe::tickOptionsDialog(OptionsState& state) {
    auto& [phase, parentOptions, helpClosingTicks, before, nightBefore, beneath, mentalBeneath,
           wide, sidebar, pregame] = state;
    auto dialog = ModalWindow::_current;
    if (!dialog)
        return;
    if (phase < 0) {
        tickOptionsHelp(state, dialog);
        return;
    }
    if (phase == 0) {
        inventoryWheel(40, 400, -1);
        requireWide(beneath->getView()->_scrollPosition == 0,
                    "modal dialog allowed inventory wheel through");
        ++wheelChecks;
        inventoryWheel(320, 400, -1);
        requireWide(mentalBeneath->getView()->_scrollPosition == 0,
                    "modal dialog allowed mental wheel through");
        ++wheelChecks;
        auto control = dialog->hitTest(Point16(231, 199));
        requireWide(control && control->getExtent() == Rect16(214, 183, 18, 17),
                    "missing game-time checkbox or incorrect hit bounds");
        click(dialog, 231, 199);
        ++phase;
    } else if (phase == 1 && ConfMan.getBool("show_game_time") != before) {
        requireWide(vm->_showGameTime != before, "clock did not apply in open Options");
        g_platform->capture(
            output / String::format("clock-options-%d-%d-%d.ppm", wide, sidebar, pregame).c_str());
        click(dialog, 15, 90);
        ++phase;
    } else if (phase == 2 && ConfMan.getInt("speech_volume") == 0) {
        click(dialog, 182, 90);
        ++phase;
    } else if (phase == 3 && ConfMan.getInt("speech_volume") == 255) {
        click(dialog, 99, 90);
        ++phase;
    } else if (phase == 4 && ConfMan.getInt("speech_volume") != 255) {
        requireWide(ConfMan.getInt("speech_volume") > 0, "Speech Volume midpoint is not audible");
        auto night = dialog->hitTest(Point16(31, 222));
        requireWide(night && night->getExtent() == Rect16(14, 206, 18, 17),
                    "Night is not below Speech Text");
        click(dialog, 31, 222);
        ++phase;
    } else if (phase == 5 && vm->_showNight != nightBefore) {
        click(dialog, 14, 206);
        ++phase;
    } else if (phase == 6 && vm->_showNight == nightBefore) {
        if (pregame)
            static_cast<requestInfo*>(dialog->_userData)->running = false;
        else
            key(SDLK_ESCAPE);
        ++phase;
    }
}
void InventoryProbe::verifyOptions(int wide, int sidebar, int pregame) {
    if (GameMode::_newmodeFlag)
        GameMode::update();
    auto beneath = new ContainerNode(*vm->_cnm, bags[0]->thisID(), ContainerNode::kPhysicalType);
    bags[0]->setFlags(kObjectOpen, kObjectOpen);
    beneath->show();
    beneath->getWindow()->setExtent(Rect16(0, 150, 268, 320));
    auto mentalBeneath =
        new ContainerNode(*vm->_cnm, getCenterActorID(), ContainerNode::kMentalType);
    mentalBeneath->show();
    mentalBeneath->getWindow()->setExtent(Rect16(300, 260, 158, 215));
    OptionsState state;
    state.beneath = beneath;
    state.mentalBeneath = mentalBeneath;
    state.wide = wide;
    state.sidebar = sidebar;
    state.pregame = pregame;
    const bool before = vm->_showGameTime;
    state.before = before;
    state.nightBefore = vm->_showNight;
    const int speechBefore = ConfMan.getInt("speech_volume");
    gameFrameHook = [&] { tickOptionsDialog(state); };
    OptionsDialog(pregame);
    gameFrameHook = hook;
    if (GameMode::_newmodeFlag)
        GameMode::update();
    requireWide(state.phase == 7 && vm->_showGameTime != before, "clock checkbox timing failed");
    Config saved;
    saved.file = ConfMan.file;
    saved.load();
    const int speech = ConfMan.getInt("speech_volume");
    requireWide(saved.getInt("speech_volume") == speech && speech > 0 && speech < 255,
                "Options did not save the adjusted Speech Volume");
    std::ofstream(output /
                  String::format("options-audio-%d-%d-%d.json", wide, sidebar, pregame).c_str())
        << "{\"status\":\"passed\",\"speech_levels\":[0," << speech
        << ",255],\"preference_saved\":true,\"night_bounds\":[14,206,18,17]}\n";
    ConfMan.setInt("speech_volume", speechBefore);
    vm->syncSoundSettings();
    vm->saveConfig();
    applyPendingDisplayMode();
    requireWide(vm->_showGameTime != before, "clock preference not applied after Options");
    delete mentalBeneath;
    delete beneath;
    bags[0]->setFlags(0, kObjectOpen);
    ++options;
}
} // namespace Native::InventoryTest
