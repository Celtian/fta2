// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/widescreen_probe_internal.h"
namespace Native::Probe {
void WidescreenProbe::sidebarMenu(bool pregame) {
    action = Sidebar;
    pregameMenu = pregame;
    modalPhase = modalTicks = 0;
    sidebarBefore = ConfMan.getBool("alternate_sidebar");
    Saga2::OptionsDialog(pregame);
    requireWide(ConfMan.getBool("alternate_sidebar") != sidebarBefore &&
                    !Saga2::ModalWindow::_current,
                "sidebar checkbox did not toggle and close");
    if (Saga2::GameMode::_newmodeFlag)
        Saga2::GameMode::update();
    Saga2::applyPendingDisplayMode();
    requireWide(Saga2::menConBtn->getExtent().width ==
                    (ConfMan.getBool("alternate_sidebar") ? 28 : 44),
                "sidebar layout was not applied immediately");
    ++sidebarMenus;
}

void WidescreenProbe::sidebarLayout() {
    verifySidebarLayout(output, [this](bool pregame) { sidebarMenu(pregame); }, sidebarMenus);
}

void WidescreenProbe::inspectModal(Saga2::gWindow* dialog) {
    if (modalPhase++ == 0) {
        if (inspectingMapPanning) {
            checkMapPanning(dynamic_cast<Saga2::AutoMap*>(dialog));
        } else if (inspectingExploration) {
            auto map = Saga2::pAutoMap;
            requireWide(map && map == dialog && !map->getCheatFlag() &&
                            map->_trackPos == Saga2::centerActorCoords() &&
                            map->_centerCoords == (map->_trackPos >> metaShift) &&
                            Saga2::g_vm->_currentMapNum == explorationMap &&
                            Saga2::getCenterActor()->world()->_mapNum == explorationMap,
                        "brother's map has the wrong position, world or exploration mode");
            g_platform->capture(output / String::format("exploration-%s-%d-%d.ppm",
                                                        activeDisplayMode == DisplayMode::Widescreen
                                                            ? "wide"
                                                            : "classic",
                                                        explorationBrother, explorationStep)
                                             .c_str());
        } else
            g_platform->capture(output / "wide-modal.ppm");
        key(SDLK_ESCAPE);
    }
}

void WidescreenProbe::sidebarModalTick(Saga2::gWindow* dialog) {

    if (modalPhase == 0) {
        auto checkbox = dialog->hitTest(Saga2::Point16(223, 168));
        requireWide(checkbox && checkbox->getExtent() == Saga2::Rect16(214, 160, 18, 17),
                    "missing New layout checkbox");
        click(dialog, 231, 176); // Include the bottom-right hit/redraw edge.
        modalPhase = 1;
    } else if (modalPhase == 1 && ConfMan.getBool("alternate_sidebar") != sidebarBefore) {
        const auto name =
            String::format("sidebar-options-%s-%s-%s.ppm",
                           activeDisplayMode == DisplayMode::Widescreen ? "wide" : "classic",
                           pregameMenu ? "pregame" : "game", sidebarBefore ? "off" : "on");
        g_platform->capture(output / name.c_str());
        if (pregameMenu)
            static_cast<Saga2::requestInfo*>(dialog->_userData)->running = false;
        else
            key(SDLK_ESCAPE);
        modalPhase = 2;
    }
    return;
}

void WidescreenProbe::beginOptionsModal(Saga2::gWindow* dialog) {
    const auto r = dialog->getExtent();
    options = dialog;
    requireWide(r.height == 263 && r.y == 72, "Options geometry changed");
    auto wide = dialog->hitTest(Saga2::Point16(223, 145));
    auto night = dialog->hitTest(Saga2::Point16(23, 214));
    auto aggression = dialog->hitTest(Saga2::Point16(23, 145));
    requireWide(wide && night && aggression, "missing Options checkbox");
    const auto extent = wide->getExtent();
    requireWide(extent.x == 214 && extent.y == aggression->getExtent().y && extent.width == 18 &&
                    extent.height == 17,
                "Widescreen checkbox is not aligned");
    requireWide(night->getExtent() == Saga2::Rect16(14, 206, 18, 17),
                "Night checkbox is not at the bottom of the first column");
    requireWide(Saga2::TextWidth(&Saga2::Helv11Font, "Widescreen (16:9)", -1, 0) <= 95,
                "Widescreen label does not fit its column");
    optionsLayouts |=
        1 << ((activeDisplayMode == DisplayMode::Widescreen ? 2 : 0) + (pregameMenu ? 1 : 0));
    requested = !ConfMan.getBool("widescreen");
    checkboxPixels = {};
    checkboxPixels[!requested] = region(r.x + 214, r.y + 137, 18, 17);
    labelPixels = region(r.x + 235, r.y + 137, 95, 17);
    checkboxClicks = 1;
    g_platform->capture(output / "wide-options.ppm");
    click(dialog, 223, 145);
    modalPhase = 1;
}

static void captureOptionsCheckbox(const Path& output, bool pregame, bool selected,
                                   int& optionsCaptures) {
    const std::string capture =
        std::string("options-") +
        (activeDisplayMode == DisplayMode::Widescreen ? "wide-" : "classic-") +
        (pregame ? "pregame-" : "game-") + (selected ? "checked" : "unchecked");
    const int captureBit = 1 << ((activeDisplayMode == DisplayMode::Widescreen ? 4 : 0) +
                                 (pregame ? 2 : 0) + (selected ? 1 : 0));
    if (!(optionsCaptures & captureBit)) {
        g_platform->capture(output / (capture + ".ppm"));
        optionsCaptures |= captureBit;
    }
}

void WidescreenProbe::checkOptionsCheckbox(Saga2::gWindow* dialog) {
    const auto r = dialog->getExtent();
    const bool selected = checkboxClicks % 2 ? requested : !requested;
    if (ConfMan.getBool("widescreen") != selected)
        return;
    requireWide((activeDisplayMode == DisplayMode::Widescreen) == selected &&
                    g_platform->getWidth() == (selected ? 854 : 640) &&
                    r.x == (g_platform->getWidth() - r.width) / 2,
                "mode or centered Options did not update immediately");
    const auto pixels = region(r.x + 214, r.y + 137, 18, 17);
    if (checkboxPixels[selected].empty())
        checkboxPixels[selected] = pixels;
    else
        requireWide(checkboxPixels[selected] == pixels,
                    "checkbox retained pixels from the other state");
    requireWide(labelPixels == region(r.x + 235, r.y + 137, 95, 17),
                "checkbox redraw changed its label");
    captureOptionsCheckbox(output, pregameMenu, selected, optionsCaptures);
    if (checkboxClicks < 5) {
        // Exercise right, bottom and bottom-right pixels as real SDL clicks.
        const Point points[] = {{231, 145}, {223, 153}, {231, 153}, {223, 145}};
        const auto point = points[checkboxClicks - 1];
        ++checkboxClicks;
        click(dialog, point.x, point.y);
        return;
    }
    if (action == Toggle && pregameMenu)
        static_cast<Saga2::requestInfo*>(options->_userData)->running = false;
    else
        key(action == Save      ? SDLK_S
            : action == Load    ? SDLK_L
            : action == NewGame ? SDLK_N
                                : SDLK_ESCAPE);
    modalPhase = 2;
}

void WidescreenProbe::modalTick() {
    requireWide(++modalTicks < 80, "modal input timed out");
    auto dialog = Saga2::ModalWindow::_current;
    requireWide(dialog != nullptr, "missing modal");
    const auto r = dialog->getExtent();
    if (activeDisplayMode == DisplayMode::Widescreen)
        requireWide(r.x == (854 - r.width) / 2, "dialog is not centered");
    if (action == Inspect) {
        inspectModal(dialog);
        return;
    }
    if (action == Sidebar) {
        sidebarModalTick(dialog);
        return;
    }
    if (modalPhase == 0) {
        beginOptionsModal(dialog);
    } else if (modalPhase == 1) {
        checkOptionsCheckbox(dialog);
    } else if (modalPhase == 2 && dialog != options) {
        requireWide(Saga2::textBox != nullptr, "expected save/load list");
        if (action == Save) {
            for (char c : std::string("Widescreen regression"))
                key(SDL_Keycode(c));
            modalPhase = 3;
        } else {
            requireWide(std::string(Saga2::textBox->getLine(0)) == "Widescreen regression",
                        "Load did not find the saved game");
            key(SDLK_RETURN);
            modalPhase = 4;
        }
    } else if (modalPhase == 3 &&
               std::string(Saga2::textBox->getLine(0)) == "Widescreen regression") {
        key(SDLK_RETURN);
        modalPhase = 4;
    } else if (modalPhase == 4 && dialog == options && action == Save) {
        key(SDLK_ESCAPE);
        modalPhase = 5;
    }
}

void WidescreenProbe::menu(Action next, bool pregame) {
    // Match the outer event loop between successive synchronous dialogs.
    if (Saga2::GameMode::_newmodeFlag)
        Saga2::GameMode::update();
    action = next;
    pregameMenu = pregame;
    modalPhase = modalTicks = 0;
    Saga2::OptionsDialog(pregame);
    requireWide(!Saga2::ModalWindow::_current, "Options did not close");
    if (Saga2::GameMode::_newmodeFlag)
        Saga2::GameMode::update();
    const uint32 seed = Saga2::g_vm->_rnd->getSeed();
    const auto actor = Saga2::getCenterActorID();
    const auto position = Saga2::centerActorCoords();
    const bool individual = Saga2::g_vm->_indivControlsFlag;
    Saga2::applyPendingDisplayMode();
    requireWide((activeDisplayMode == DisplayMode::Widescreen) == requested &&
                    g_platform->getWidth() == (requested ? 854 : 640),
                "wrong mode after closing Options");
    requireWide(seed == Saga2::g_vm->_rnd->getSeed() && actor == Saga2::getCenterActorID() &&
                    position == Saga2::centerActorCoords() &&
                    individual == Saga2::g_vm->_indivControlsFlag,
                "transition advanced the simulation or changed the control panel");
}

void WidescreenProbe::inspect(const std::function<void()>& open) {
    if (Saga2::GameMode::_newmodeFlag)
        Saga2::GameMode::update();
    action = Inspect;
    modalPhase = modalTicks = 0;
    open();
    requireWide(modalPhase > 0 && !Saga2::ModalWindow::_current,
                "inspection did not open and close a dialog");
    if (Saga2::GameMode::_newmodeFlag)
        Saga2::GameMode::update();
}

} // namespace Native::Probe
