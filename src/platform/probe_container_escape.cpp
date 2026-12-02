// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/smoke_probe_internal.h"
namespace Native::Probe {
Saga2::ContainerNode* ContainerEscapeProbe::physical() {
    return Saga2::g_vm->_cnm->find(chest->thisID(), Saga2::ContainerNode::kPhysicalType);
}

Saga2::ContainerNode* ContainerEscapeProbe::mental() {
    return Saga2::g_vm->_cnm->find(Saga2::getCenterActorID(), Saga2::ContainerNode::kMentalType);
}

void ContainerEscapeProbe::modalTick() {
    if (!expectingMenu) {
        controls.require(++modalTicks < 10, "Options did not consume its closing Escape");
        return;
    }
    controls.require(++menus <= 2, "Escape opened Options before closing containers");
    modalTicks = 0;
    auto tool = Saga2::g_vm->_toolBase;
    controls.require(tool->topWindow() == Saga2::ModalWindow::_current &&
                         tool->topWindow()->getExtent().height == Saga2::kOptBoxYSize,
                     "expected Options after container navigation");
    HotKeysProbe::key(SDLK_ESCAPE);
    expectingMenu = false;
}

void ContainerEscapeProbe::tick() {
    controls.require(
        ++ticks < 100,
        String::format("container Escape navigation did not finish (phase=%d cycle=%d)", phase,
                       cycle)
            .c_str());
    auto vm = Saga2::g_vm;
    auto tool = vm->_toolBase;
    switch (phase) {
    case 0: {
        parent = tool->topWindow();
        verifyContainerOwners(controls.output);
        auto position = Saga2::centerActorCoords();
        int nearest = 32767;
        for (int id = 0; id < Saga2::objectCount; ++id) {
            auto obj = Saga2::GameObject::objectAddress(id);
            if (dynamic_cast<Saga2::PhysicalContainerProto*>(obj->proto()) && !obj->isOpen() &&
                !obj->isLocked() && obj->world() == Saga2::getCenterActor()->world()) {
                int distance = (obj->getWorldLocation() - position).quickHDistance();
                if (distance < nearest) {
                    chest = obj;
                    nearest = distance;
                }
            }
        }
        controls.require(chest != nullptr && nearest <= 32,
                         "no nearby unlocked original-data container");
        controls.snapshot();
        std::ofstream(controls.output / "container-escape.json")
            << "{\"object\":" << chest->thisID() << ",\"name\":\"" << chest->objName() << "\"}\n";
        phase = 1;
        break;
    }
    case 1:
        controls.require(chest->open(Saga2::getCenterActorID()), "cannot open container");
        Saga2::updateContainerWindows();
        controls.require(physical() && physical()->getWindow() && chest->isOpen(),
                         "container did not open");
        if (cycle == 0) {
            g_platform->capture(controls.output / "container-open.ppm");
            expectingMenu = true;
            HotKeysProbe::key(SDLK_O);
            phase = 2;
        } else {
            phase = 3;
        }
        break;
    case 2:
        if (expectingMenu)
            return;
        controls.require(menus == 1 && physical() && physical()->getWindow() && chest->isOpen() &&
                             tool->topWindow() == physical()->getWindow(),
                         "O or modal Escape closed the underlying container");
        phase = 3;
        break;
    case 3:
        // Close the frontmost of two windows, even with the pointer outside it.
        Saga2::OpenMindContainer(Saga2::getCenterActorPlayerID(), true, cycle % 3);
        controls.require(mental() && mental()->getWindow() &&
                             tool->topWindow() == mental()->getWindow(),
                         "mental container did not open above the physical container");
        controls.mouseAt(parent, 4, 475);
        HotKeysProbe::key(SDLK_ESCAPE);
        phase = 4;
        break;
    case 4: {
        controls.require(!mental() && chest->isOpen() && physical() &&
                             tool->topWindow() == physical()->getWindow(),
                         "Escape did not close only the frontmost container");
        if (cycle % 2) {
            // A visible container still has priority after the game regains keyboard focus.
            controls.clickAt(parent, 4, 475);
        }
        const auto box = physical()->getWindow()->getView().getExtent();
        controls.mouseAt(physical()->getWindow(), box.x + 8, box.y + 8);
        phase = 7;
        break;
    }
    case 7:
        controls.require(vm->_cnm->_mouseInView &&
                             tool->isMousePanel(&physical()->getWindow()->getView()),
                         "physical inventory hover was not entered before Escape");
        HotKeysProbe::key(SDLK_ESCAPE);
        phase = 5;
        break;
    case 5:
        controls.require(!physical() && !chest->isOpen() && tool->topWindow() == parent &&
                             Saga2::ModalWindow::_current == nullptr,
                         "Escape did not close the physical object and restore the game");
        controls.require(!vm->_cnm->_mouseInView && !vm->_cnm->_mouseText[0] &&
                             vm->_cnm->_lastPickedObjectID == Saga2::Nothing,
                         "Escape retained physical inventory tooltip state");
        controls.unchanged(false);
        if (cycle == 0)
            g_platform->capture(controls.output / "container-closed.ppm");
        if (++cycle < 12) {
            phase = 1;
        } else {
            expectingMenu = true;
            HotKeysProbe::key(SDLK_ESCAPE);
            phase = 6;
        }
        break;
    case 6:
        if (expectingMenu)
            return;
        controls.require(menus == 2 && tool->topWindow() == parent &&
                             Saga2::ModalWindow::_current == nullptr,
                         "Escape without containers did not open and close Options");
        controls.unchanged(false);
        std::ofstream(controls.output / "container-tooltip.json")
            << "{\"status\":\"passed\",\"physical_closes\":12,\"delayed_text_cleared\":true}\n";
        done = true;
        break;
    }
}

} // namespace Native::Probe
