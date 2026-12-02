// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/smoke_probe_internal.h"
namespace Native::Probe {
Saga2::CDocumentAppearance& DocumentCursorProbe::appearance() {
    return kind == 0   ? Saga2::bookAppearance
           : kind == 1 ? Saga2::scrollAppearance
                       : Saga2::parchAppearance;
}

void DocumentCursorProbe::cursor(int id) {
    auto image = Saga2::mouseCursors[id];
    int hotspot = id == Saga2::kMouseArrowImage ? 0 : 7;
    controls.require(
        CursorMan.visible && CursorMan.w == image->_size.x && CursorMan.h == image->_size.y &&
            CursorMan.hotX == hotspot && CursorMan.hotY == hotspot &&
            CursorMan.pixels == std::vector<byte>(image->_data, image->_data + image->bytes()),
        String::format("wrong document cursor pixels or hotspot (kind=%d step=%d expected=%d)",
                       kind, step, id)
            .c_str());
    Saga2::Point16 offset;
    Saga2::g_vm->_pointer->getImage(offset);
    controls.require(offset.x == -hotspot && offset.y == -hotspot,
                     "document pointer offset does not match its hotspot");
}

static byte capturedCursorPixel(byte color, const Saga2::Point16& point,
                                const Saga2::Point16& origin) {
    int cx = point.x - origin.x, cy = point.y - origin.y;
    if (!CursorMan.visible || cx < 0 || cy < 0 || cx >= CursorMan.w || cy >= CursorMan.h)
        return color;
    const byte pixel = CursorMan.pixels[cy * CursorMan.w + cx];
    if (pixel != CursorMan.key)
        color = pixel;
    return color;
}

void DocumentCursorProbe::capture(const char* name) {
    auto screen = g_platform->lockScreen();
    byte palette[768];
    g_platform->getPaletteManager()->grabPalette(palette, 0, 256);
    Saga2::Point16 origin;
    Saga2::g_vm->_pointer->getImageCurPos(origin);
    std::ofstream out(
        controls.output /
            String::format("cursor-%s-%s.ppm", pregame ? "pregame" : "game", name).c_str(),
        std::ios::binary);
    out << "P6\n640 480\n255\n";
    for (int y = 0; y < 480; ++y) {
        for (int x = 0; x < 640; ++x) {
            byte color = static_cast<byte*>(screen->pixels)[y * screen->pitch + x];
            color = capturedCursorPixel(color, Saga2::Point16(x, y), origin);
            out.write(reinterpret_cast<char*>(palette + color * 3), 3);
        }
    }
    g_platform->unlockScreen();
}

std::vector<byte> DocumentCursorProbe::pagePixels() {
    auto screen = g_platform->lockScreen();
    auto box = document->getExtent();
    std::vector<byte> pixels;
    for (int y = box.y; y < box.y + box.height; ++y) {
        auto row = static_cast<byte*>(screen->pixels) + y * screen->pitch + box.x;
        pixels.insert(pixels.end(), row, row + box.width);
    }
    g_platform->unlockScreen();
    return pixels;
}

void DocumentCursorProbe::move(int x, int y, int expected) {
    actions.push_back([=, this] { controls.mouseAt(document, x, y); });
    actions.push_back([=, this] { cursor(expected); });
}

void DocumentCursorProbe::wheel(float delta, int x, int y, SDL_MouseWheelDirection direction,
                                float horizontal) {
    actions.push_back(
        [=, this] { controls.wheelAt(document, x, y, delta, direction, horizontal); });
}

void DocumentCursorProbe::samePage(std::vector<byte>& expected) {
    actions.push_back([this, &expected] {
        controls.require(pagePixels() == expected, "wheel page differs from original navigation");
        controls.require(Saga2::g_vm->_toolBase->topWindow() == document &&
                             Saga2::ModalWindow::_current == document,
                         "wheel input changed modal focus");
        // Ambient audio continues its timed random selection during long documents.
        controls.unchanged(false);
    });
}

void DocumentCursorProbe::wheelCapture(const char* name) {
    actions.push_back([=, this] {
        g_platform->capture(controls.output /
                            String::format("wheel-%s-%s-%s.ppm", pregame ? "pregame" : "game",
                                           kind == 1 ? "scroll" : "parchment", name)
                                .c_str());
    });
}

void DocumentCursorProbe::wheelChecks() {
    wheelCapture("before");
    wheel(1, 80, 190); // Up remains previous-page input even over the lower half.
    samePage(firstPage);
    actions.push_back([] { HotKeysProbe::key(SDLK_DOWN); });
    actions.push_back([this] {
        nextPage = pagePixels();
        controls.require(nextPage != firstPage, "vertical document has no second page");
    });
    actions.push_back([] { HotKeysProbe::key(SDLK_UP); });
    samePage(firstPage);
    wheel(-0.25f);
    samePage(firstPage);
    wheel(0, 80, 80, SDL_MOUSEWHEEL_NORMAL, 3);
    samePage(firstPage);
    wheel(-4, -10, 100);
    auto close = appearance().closeRect;
    wheel(-4, close.x + close.width / 2, close.y + close.height / 2);
    samePage(firstPage);
    wheel(-0.25f);
    samePage(firstPage);
    wheel(-0.5f); // Fractional input sums to exactly one notch.
    samePage(nextPage);
    wheelCapture("after");
    wheel(1);
    samePage(firstPage);
    actions.push_back([this] { controls.clickAt(document, 80, 190); });
    samePage(nextPage);
    actions.push_back([this] { controls.clickAt(document, 80, 80); });
    samePage(firstPage);
    actions.push_back([] {
        HotKeysProbe::key(SDLK_DOWN);
        HotKeysProbe::key(SDLK_DOWN);
    });
    actions.push_back([this] {
        thirdPage = pagePixels();
        controls.require(thirdPage != firstPage && thirdPage != nextPage,
                         "vertical document has no third page");
    });
    actions.push_back([] {
        HotKeysProbe::key(SDLK_UP);
        HotKeysProbe::key(SDLK_UP);
    });
    samePage(firstPage);
    wheel(-2);
    samePage(thirdPage);
    wheel(2);
    samePage(firstPage);
    wheel(1, 80, 80, SDL_MOUSEWHEEL_FLIPPED);
    samePage(nextPage);
    wheel(-1, 80, 80, SDL_MOUSEWHEEL_FLIPPED);
    samePage(firstPage);
    actions.push_back([this] {
        for (int page = 1; page < 32; ++page)
            document->gotoPage(page);
    });
    actions.push_back([this] { lastPage = pagePixels(); });
    wheel(-100);
    samePage(lastPage);
    wheel(1);
    actions.push_back(
        [this] { controls.require(pagePixels() != lastPage, "wheel cannot leave the last page"); });
    wheel(-1);
    samePage(lastPage);
    wheel(100);
    samePage(firstPage);
    actions.push_back([this] { cursor(Saga2::kMousePgUpImage); });
}

void DocumentCursorProbe::openDocument() {
    if (kind == 0)
        HotKeysProbe::key(SDLK_C);
    else if (kind == 1)
        Saga2::openScroll(Saga2::resImports->reserved[0]);
    else
        Saga2::openParchment(Saga2::resImports->reserved[0]);
}

void DocumentCursorProbe::prepareCycle(int cycle) {
    auto app = appearance();
    const bool vertical = kind != 0;
    const int before = vertical ? Saga2::kMousePgUpImage : Saga2::kMousePgLeftImage;
    const int after = vertical ? Saga2::kMousePgDownImage : Saga2::kMousePgRightImage;

    // Position the pointer in the future document, then open without a motion event.
    int x = vertical ? 80 : cycle % 2 ? 300 : 100;
    int y = vertical ? cycle % 2 ? 190 : 80 : 120;
    actions.push_back([=, this] {
        auto box = options->getExtent();
        controls.mouseAt(options, app.windowPos.x + x - box.x, app.windowPos.y + y - box.y);
    });
    actions.push_back([this] { openDocument(); });
    actions.push_back(
        [=, this] {
            document = dynamic_cast<Saga2::CDocument*>(Saga2::g_vm->_toolBase->topWindow());
            controls.require(document && document != options &&
                                 Saga2::ModalWindow::_current == document,
                             "document did not open with modal focus");
            cursor(cycle % 2 ? after : before);
            firstPage = pagePixels();
        });
    if (vertical) {
        if (!cycle) {
            wheelChecks();
        } else {
            wheel(-0.25f); // The previous opening left 0.75 of a notch pending.
            samePage(firstPage);
            wheel(-0.75f);
            actions.push_back([this] {
                controls.require(pagePixels() != firstPage,
                                 "fractional wheel input did not accumulate after reopening");
            });
            wheel(1);
            samePage(firstPage);
        }
        } else if (!cycle) {
            wheel(-2, 100, 120);
            samePage(firstPage);
        }
        if (!cycle) {
            if (!vertical) {
                for (int px : {100, 196, 197, 300, 196, 300, 100})
                    move(px, 120, px < 197 ? before : after);
                actions.push_back([this] { capture("left"); });
                move(300, 120, after);
                actions.push_back([this] { capture("right"); });
                actions.push_back([this] { controls.clickAt(document, 300, 120); });
                actions.push_back([this] {
                    nextPage = pagePixels();
                    controls.require(nextPage != firstPage,
                                     "right-page click did not advance credits");
                });
                actions.push_back([this] { controls.clickAt(document, 100, 120); });
                actions.push_back([this] {
                    controls.require(pagePixels() == firstPage,
                                     "left-page click did not return to the first spread");
                });
                actions.push_back([this] { controls.clickAt(document, 100, 120); });
                actions.push_back([this] {
                    controls.require(pagePixels() == firstPage, "first-page limit changed");
                    cursor(Saga2::kMousePgLeftImage);
                    for (int page = 2; page < 32; page += 2)
                        document->gotoPage(page);
                });
                actions.push_back([this] { lastPage = pagePixels(); });
                actions.push_back([this] { controls.clickAt(document, 300, 120); });
                actions.push_back([this] {
                    controls.require(pagePixels() == lastPage, "last-page limit changed");
                    cursor(Saga2::kMousePgRightImage);
                });
                actions.push_back([this] { controls.clickAt(document, 100, 120); });
                actions.push_back([this] {
                    controls.require(pagePixels() != lastPage, "cannot leave the last spread");
                });
                actions.push_back([this] { controls.clickAt(document, 300, 120); });
                actions.push_back([this] {
                    controls.require(pagePixels() == lastPage, "cannot return to the last spread");
                });
            } else {
                for (int py : {80, app.windowPos.height / 2 - 1, app.windowPos.height / 2, 190, 80})
                    move(80, py, py < app.windowPos.height / 2 ? before : after);
            }
            move(-10, 100, Saga2::kMouseArrowImage);
            move(app.closeRect.x + app.closeRect.width / 2,
                 app.closeRect.y + app.closeRect.height / 2, Saga2::kMouseArrowImage);
            if (!vertical)
                actions.push_back([this] { capture("bookmark"); });
            move(x, y, before);
            actions.push_back(
                [=, this] { controls.mouseAt(document, x, y, SDL_EVENT_MOUSE_BUTTON_DOWN); });
            int dragX = vertical ? x : 300, dragY = vertical ? 190 : y;
            move(dragX, dragY, after);
            actions.push_back(
                [=, this] { controls.mouseAt(document, dragX, dragY, SDL_EVENT_MOUSE_BUTTON_UP); });
            actions.push_back([=, this] { cursor(after); });
        }
        if (vertical && !cycle) {
            actions.push_back([this] { document->gotoPage(0); });
            wheel(-0.75f);
            samePage(firstPage);
        }
        move(x, y, cycle % 2 ? after : before);
        actions.push_back([=, this] {
            if ((cycle < 2 && kind == 0) || (cycle == 0 && kind != 0))
                HotKeysProbe::key(SDLK_ESCAPE);
            else
                controls.clickAt(document, app.closeRect.x + app.closeRect.width / 2,
                                 app.closeRect.y + app.closeRect.height / 2);
        });
        actions.push_back([=, this] {
            controls.require(Saga2::g_vm->_toolBase->topWindow() == options &&
                                 Saga2::ModalWindow::_current == options,
                             "closing document did not restore Options focus");
            cursor(Saga2::kMouseArrowImage);
            controls.unchanged(false);
            if (!vertical)
                capture(cycle < 2 ? "closed-escape" : "closed-bookmark");
        });
        actions.push_back([this] { controls.wheelAt(options, 100, 100, -2); });
        actions.push_back([this] {
            controls.require(Saga2::g_vm->_toolBase->topWindow() == options &&
                                 Saga2::ModalWindow::_current == options,
                             "wheel input changed Options focus");
            cursor(Saga2::kMouseArrowImage);
            controls.unchanged(false);
        });
}

void DocumentCursorProbe::prepare() {
    options = Saga2::g_vm->_toolBase->topWindow();
    controls.snapshot();
    auto app = appearance();
    bool vertical = kind != 0;
    int before = vertical ? Saga2::kMousePgUpImage : Saga2::kMousePgLeftImage;
    int after = vertical ? Saga2::kMousePgDownImage : Saga2::kMousePgRightImage;
    for (int cycle = 0; cycle < (kind == 0 ? 4 : 2); ++cycle)
        prepareCycle(cycle);
    actions.push_back([this] {
        done = true;
        if (pregame)
            static_cast<Saga2::requestInfo*>(options->_userData)->running = false;
        else
            HotKeysProbe::key(SDLK_ESCAPE);
    });
}

void DocumentCursorProbe::tick() {
    if (actions.empty())
        prepare();
    controls.require(++ticks < 1000, "document cursor scenario timed out");
    if (ticks % 3 == 0 && step < int(actions.size())) {
        auto action = actions[step++]; // Advance before a nested scroll/parchment event loop.
        try {
            action();
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(
                String::format("Document probe (kind=%d step=%d): %s", kind, step, error.what())
                    .c_str());
        }
    }
}

} // namespace Native::Probe
