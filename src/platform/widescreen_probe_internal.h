// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "platform/probe.h"
#include "saga2/saga2.h"

#include "saga2/actor.h"
#include "saga2/automap.h"
#include "saga2/button.h"
#include "saga2/calendar.h"
#include "saga2/code.h"
#include "saga2/contain.h"
#include "saga2/display.h"
#include "saga2/document.h"
#include "saga2/fontlib.h"
#include "saga2/gpointer.h"
#include "saga2/grabinfo.h"
#include "saga2/grequest.h"
#include "saga2/gtextbox.h"
#include "saga2/intrface.h"
#include "saga2/inventory_ui.h"
#include "saga2/localize.h"
#include "saga2/methods.r"
#include "saga2/modal.h"
#include "saga2/motion.h"
#include "saga2/player.h"
#include "saga2/script.h"
#include "saga2/tile.h"
#include "saga2/uidialog.h"

namespace Saga2 {
extern BackWindow* mainWindow;
extern int lockUINest;
extern gTextBox* textBox;
extern WorldMapData* mapList;
extern int16 worldCount;
extern AutoMap* pAutoMap;
extern GfxOwnerSelCompButton *centerBtns[kNumViews], *aggressBtns[kNumViews],
    *bandingBtns[kNumViews];
extern GfxOwnerSelCompButton *indivCenterBtn, *indivAggressBtn, *indivBandingBtn;
extern GfxOwnerSelCompButton *julBtn, *phiBtn, *kevBtn;
extern GfxMultCompButton *portBtns[kNumViews], *indivPortBtn;
extern GfxCompButton* menConBtn;
extern GfxCompButton* trioMentalBtns[kNumViews];
extern gPanelList *trioControls, *indivControls;
extern ReadyContainerView *TrioCviews[kNumViews], *indivCviewTop, *indivCviewBot;
extern StaticPoint16 fineScroll;
extern ObjectID pickedObject;
uint16* builtinVTableAddress(int16, uint8*, CallTable**);
uint8* segmentAddress(uint16, uint16);
void initAutoMap();
void updateMainDisplay();
void updateWindowSection(const Rect16& clip);
} // namespace Saga2
namespace Native {
namespace Probe {
inline constexpr int metaShift = int(Saga2::kTileUVShift) + int(Saga2::kPlatShift);
void requireWide(bool condition, const char* message);
void key(SDL_Keycode value);
void mouse(int x, int y, SDL_EventType type);
void click(Saga2::gWindow* window, int x, int y);
std::vector<byte> region(int x, int y, int width, int height);
void captureWithCursor(const Path& output);
struct WidescreenProbe {
    Path output;
    bool busy = false, requested = false;
    bool pregameMenu = false;
    int modalPhase = 0, modalTicks = 0, frame = 0;
    bool sidebarBefore = false;
    int sidebarMenus = 0;
    int checkboxClicks = 0, optionsLayouts = 0, optionsCaptures = 0;
    std::array<std::vector<byte>, 2> checkboxPixels;
    std::vector<byte> labelPixels;
    enum Action { Toggle, Save, Load, NewGame, Inspect, Sidebar } action = Toggle;
    Saga2::gWindow* options = nullptr;
    Saga2::TilePoint walkingStart;
    bool inspectingExploration = false;
    bool inspectingMapPanning = false;
    int mapPanLayouts = 0, mapPanKeys = 0, mapPanBounds = 0, mapPanRepeats = 0;
    int explorationMap = -1, explorationBrother = -1, explorationStep = -1;

    std::vector<byte> explored() const;
    void checkMapPanning(Saga2::AutoMap* map);
    void mapPanning();
    void exploration();
    void verifyButtonPixels(const std::string& capture);
    struct ButtonChecks;
    void checkButtonPanel(int cycle, bool wide, int individual, ButtonChecks& counts);
    void buttonStates();
    void sidebarMenu(bool pregame);
    void sidebarLayout();
    void inspectModal(Saga2::gWindow *dialog);
    void checkOptionsCheckbox(Saga2::gWindow* dialog);
    void beginOptionsModal(Saga2::gWindow* dialog);
    void sidebarModalTick(Saga2::gWindow* dialog);
    void modalTick();
    void menu(Action next, bool pregame = false);
    void inspect(const std::function<void()>& open);
    void run();
    void tick();
};
} // namespace Probe
void verifySidebarLayout(const Path& output, const std::function<void(bool)>& menu,
                         const int& menuCount);
void verifySpellOrdering(const Path& output);
void verifyMentalScrolling(const Path& output);
void verifyMentalOwners(const Path& output);
void verifyInventoryUI(const Path& output);
void verifyPhysicalOrdering(const Path& output);
void verifyCarriedStorage(const Path& output);
} // namespace Native
