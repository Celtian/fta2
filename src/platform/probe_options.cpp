// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/smoke_probe_internal.h"
namespace Native::Probe {
void OptionsProbe::tick() {
    controls.require(++ticks < 150, "Options regression scenario timed out");
    auto active = Saga2::g_vm->_toolBase->topWindow();
    switch (phase) {
    case 0:
        options = active;
        controls.snapshot();
        if (scenario == Credits) {
            auto speech = Saga2::speechTextBtn;
            controls.require(speech && speech->getEnabled() && !speech->isGhosted() &&
                                 speech->isSelected() == Saga2::g_vm->_speechText,
                             "Speech Text checkbox does not reflect the preference");
            controls.click(options->keyTest('C'));
        } else {
            controls.click(options->keyTest(scenario == Save ? 'S' : 'L'));
        }
        phase = 1;
        break;
    case 1:
        dialog = active;
        controls.require(dialog != options && Saga2::ModalWindow::_current == dialog,
                         "Options child dialog did not open");
        if (scenario == EmptyLoad) {
            controls.require(dialog->keyTest(ASCII_ESCAPE) && !dialog->keyTest('Y') &&
                                 !dialog->keyTest('N'),
                             "empty Load still offers a destructive restart");
            if (!cycle)
                g_platform->capture(controls.output / "load-empty.ppm");
            if (cycle % 2)
                controls.click(dialog->keyTest(ASCII_ESCAPE));
            else
                HotKeysProbe::key(SDLK_ESCAPE);
        } else if (scenario == Credits) {
            controls.require(Saga2::resImports->reserved[0] == 110 &&
                                 strlen(Saga2::bookText) > 100 &&
                                 strstr(Saga2::bookText, "Invalid textScript") == nullptr,
                             "original credits text was not generated");
            auto book = dynamic_cast<Saga2::CDocument*>(dialog);
            auto ending = strstr(Saga2::bookText, "The Faery Tale Adventure licensed");
            controls.require(book && ending && String(book->text).ends_with(ending),
                             "credits have stray characters after the final paragraph");
            if (!cycle) {
                g_platform->capture(controls.output / "credits.ppm");
                HotKeysProbe::key(SDLK_RIGHT);
                phase = 5;
                break;
            }
            HotKeysProbe::key(SDLK_ESCAPE);
        } else {
            controls.require(Saga2::textBox && Saga2::textBox->getIndex() == 0,
                             "save/load list did not select the first slot");
            if (scenario == Save) {
                for (auto ch : String("Options regression"))
                    HotKeysProbe::key(SDL_Keycode(ch));
                phase = 2;
                break;
            }
            controls.require(String(Saga2::textBox->getLine(0)) == "Options regression",
                             "Load does not show the menu-created save");
            g_platform->capture(controls.output / "load-saved.ppm");
            // Exercise Cancel before confirming the next opening.
            if (!cycle)
                HotKeysProbe::key(SDLK_ESCAPE);
            else {
                controls.click(dialog->keyTest(ASCII_RETURN));
                phase = 4;
                break;
            }
        }
        phase = 3;
        break;
    case 2:
        if (String(Saga2::textBox->getLine(0)) != "Options regression")
            return;
        g_platform->capture(controls.output / "save-menu.ppm");
        controls.click(dialog->keyTest(ASCII_RETURN));
        phase = 3;
        break;
    case 3:
        // SDL can defer pushed input to the next event-pump iteration.
        if (active == dialog)
            return;
        controls.require(active == options && Saga2::ModalWindow::_current == options,
                         String::format("child dialog did not restore Options focus "
                                        "(scenario=%d cycle=%d top=%d modal=%d)",
                                        int(scenario), cycle, active == options,
                                        Saga2::ModalWindow::_current == options)
                             .c_str());
        controls.unchanged();
        if (scenario == Save) {
            Saga2::SaveFileHeader header;
            controls.require(Saga2::getSaveName(0, header) &&
                                 header.saveName == "Options regression",
                             "menu save was not written or cannot be discovered");
        }
        if (scenario != Save && ++cycle < 3) {
            HotKeysProbe::key(scenario == Credits ? SDLK_C : SDLK_L);
            phase = 1;
        } else {
            HotKeysProbe::key(SDLK_ESCAPE);
            phase = 4;
        }
        break;
    case 5:
        if (++pageTicks < 3)
            return;
        g_platform->capture(controls.output / "credits-next.ppm");
        for (int page = 2; page < 32; page += 2)
            static_cast<Saga2::CDocument*>(dialog)->gotoPage(page);
        pageTicks = 0;
        phase = 6;
        break;
    case 6:
        if (++pageTicks < 3)
            return;
        g_platform->capture(controls.output / "credits-last.ppm");
        controls.clickAt(dialog, 248, 230); // Original red bookmark closes the book.
        phase = 3;
        break;
    default:
        break;
    }
}

} // namespace Native::Probe
