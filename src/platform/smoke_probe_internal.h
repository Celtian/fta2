// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "platform/probe.h"
#include "platform/resources.h"
#include "saga2/fta.h"
#include "saga2/saga2.h"
#include "saga2/actor.h"
#include "saga2/annoy.h"
#include "saga2/audio.h"
#include "saga2/music.h"
#include "saga2/panel.h"
#include "saga2/player.h"
#include "saga2/saveload.h"
#include "saga2/grequest.h"
#include "saga2/modal.h"
#include "saga2/tilemode.h"
#include "saga2/intrface.h"
#include "saga2/uidialog.h"
#include "saga2/gtextbox.h"
#include "saga2/document.h"
#include "saga2/script.h"
#include "saga2/speech.h"
#include "saga2/mouseimg.h"
#include "saga2/gpointer.h"
#include "saga2/contain.h"
#include "saga2/automap.h"
#include "saga2/motion.h"
#include "saga2/grabinfo.h"
namespace Saga2 {
extern char bookText[];
extern gTextBox* textBox;
extern GfxOwnerSelCompButton* speechTextBtn;
extern CDocumentAppearance bookAppearance, scrollAppearance, parchAppearance;
int16 pickSpeechButton(Point16 mouse, int16 size, gPort& textPort);
} // namespace Saga2
namespace Native::Probe {
// Internal input drivers and fixtures for the deterministic smoke scenario.
struct HotKeysProbe {
    Path output;
    bool pregame;
    int phase = 0, cycle = 0, ticks = 0;
    Saga2::gWindow* options = nullptr;
    Saga2::gWindow* help = nullptr;
    uint16 actor = 0;
    uint32 rng = 0;
    Saga2::TilePoint position;
    std::array<uint16, 3> playerFlags{};
    std::array<int, 3> volumes{};
    bool aggression = false, weapon = false, night = false, individual = false, muted = false,
         subtitles = true;
    size_t windowCount = 0;

    void require(bool condition, const char* message);
    static void key(SDL_Keycode code);
    void click(Saga2::gPanel* panel);
    void clickAt(Saga2::gWindow* target, int localX, int localY);
    void mouseAt(Saga2::gWindow* target, int localX, int localY,
                 SDL_EventType type = SDL_EVENT_MOUSE_MOTION);
    void wheelAt(Saga2::gWindow* target, int localX, int localY, float delta,
                 SDL_MouseWheelDirection direction = SDL_MOUSEWHEEL_NORMAL, float horizontal = 0);
    void snapshot();
    void unchanged(bool frozenRng = true);
    void tick();
};

struct OptionsProbe {
    HotKeysProbe controls;
    enum Scenario { EmptyLoad, Credits, Save, Load } scenario;
    int phase = 0, cycle = 0, ticks = 0;
    int pageTicks = 0;
    Saga2::gWindow* options = nullptr;
    Saga2::gWindow* dialog = nullptr;

    void tick();
};

struct DocumentCursorProbe {
    HotKeysProbe controls;
    bool pregame = false, done = false;
    int kind = 0, step = 0, ticks = 0;
    Saga2::gWindow* options = nullptr;
    Saga2::CDocument* document = nullptr;
    std::vector<std::function<void()>> actions;
    std::vector<byte> firstPage, nextPage, thirdPage, lastPage;

    Saga2::CDocumentAppearance& appearance();
    void cursor(int id);
    // Normal parity captures omit cursors. These separate captures include the displayed cursor.
    void capture(const char* name);
    std::vector<byte> pagePixels();
    void move(int x, int y, int expected);
    void wheel(float delta, int x = 80, int y = 80,
               SDL_MouseWheelDirection direction = SDL_MOUSEWHEEL_NORMAL, float horizontal = 0);
    void samePage(std::vector<byte>& expected);
    void wheelCapture(const char* name);
    void wheelChecks();
    void openDocument();
    void checkCreditsPages(int before, int after);
    void prepareWheelCycle(int cycle);
    void preparePageDrag(int x, int y, int before, int after);
    void prepareCycle(int cycle);
    void prepare();
    void tick();
};

struct SpeechToggleProbe {
    HotKeysProbe controls;
    bool pregame = false, expected = false;
    int phase = 0, ticks = 0;
    Saga2::gWindow* options = nullptr;

    void tick();
};

struct SpeechFallbackProbe {
    HotKeysProbe controls;
    int scenario = 0, phase = 0, ticks = 0;
    Saga2::Speech* speech = nullptr;
    std::vector<byte> baseline;
    Saga2::Point16 baselineSize;
    bool done = false;

    void tick();
};

struct ContainerEscapeProbe {
    HotKeysProbe controls;
    Saga2::GameObject* chest = nullptr;
    Saga2::gWindow* parent = nullptr;
    int phase = 0, cycle = 0, ticks = 0, menus = 0, modalTicks = 0;
    bool done = false, expectingMenu = false;

    Saga2::ContainerNode* physical();
    Saga2::ContainerNode* mental();
    void modalTick();
    void tick();
};

struct MapShortcutProbe {
    void doubleClickMap();
    HotKeysProbe controls;
    std::array<Saga2::GameObject*, 3> maps{};
    std::array<std::vector<byte>, 3> pages;
    std::array<Saga2::GameObject*, 3> bags{};
    std::array<Saga2::Location, 3> mapOrigins{}, bagOrigins{};
    std::array<uint16, 3> mapFlags{};
    std::vector<std::function<void()>> actions;
    size_t action = 0;
    std::string initialInventory, inventory;
    Saga2::GameObject* expectedMap = nullptr;
    int expectedBrother = 0;
    Saga2::gWindow* game = nullptr;
    Saga2::gWindow* parent = nullptr;
    Saga2::AutoMap* map = nullptr;
    Saga2::GameObject* bag = nullptr;
    int phase = 0, cycle = 0, modalPhase = 0, ticks = 0;
    bool seen = false, done = false;

    Saga2::GameObject* firstMap(Saga2::GameObject* owner);
    std::string inventoryState();
    void restoreItems();
    void moveInto(Saga2::GameObject* item, Saga2::GameObject* owner);
    void openMap(SDL_Keymod modifiers = SDL_KMOD_NONE);
    void ignored(SDL_Keymod modifiers = SDL_KMOD_NONE);
    void prepareActions();
    Saga2::ContainerNode* bagNode();
    std::vector<byte> pixels();
    void modalTick();
    void tick();
};
void verifyVoicePlayback(const Path& output);
} // namespace Native::Probe
