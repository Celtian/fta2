// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/widescreen_probe_internal.h"
namespace Native {
using namespace Probe;
namespace {
using namespace Saga2;

void drainMentalEvents() {
    auto vm = g_vm;
    if (GameMode::_newmodeFlag)
        GameMode::update();
    Event event;
    while (g_platform->pollEvent(event)) {
        if (event.type == EVENT_KEYDOWN)
            vm->_toolBase->handleKeyStroke(event);
        else if (event.type == EVENT_MOUSEMOVE || event.type == EVENT_LBUTTONDOWN ||
                 event.type == EVENT_LBUTTONUP || event.type == EVENT_MOUSEWHEEL)
            vm->_toolBase->handleMouse(event, g_platform->getMillis());
    }
}

void mentalWheel(int x, int y, float delta) {
    int count = 0;
    auto windows = SDL_GetWindows(&count);
    requireWide(count == 1, "mental wheel fixture needs one SDL window");
    auto window = windows[0];
    SDL_free(windows);
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_WHEEL;
    event.wheel.windowID = SDL_GetWindowID(window);
    requireWide(SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window), x + 0.5f, y + 0.5f,
                                              &event.wheel.mouse_x, &event.wheel.mouse_y),
                "cannot map mental wheel");
    event.wheel.y = delta;
    requireWide(SDL_PushEvent(&event), "cannot inject mental wheel");
    drainMentalEvents();
}

struct MentalScrollContext {
    int wide, sidebar, group, brother;
};

struct MentalScrollCounts {
    int wheels = 0, numbers = 0, redraws = 0, categories = 0, interactions = 0, loads = 0;
};

// A category fixture ends before any save reload replaces the object and window pools.
struct MentalScrollCategory {
    const Path& output;
    MentalScrollCounts& counts;
    MentalScrollContext context;
    int part;
    ContainerNode* node;
    ContainerWindow* window;
    ContainerView& view;
    Rect16 box, grid;
    GameObject *container = nullptr, *item = nullptr;
    std::vector<std::pair<ObjectID, TilePoint>> children;
    ObjectID borrowedParent = Nothing;
    int gx = 0, gy = 0, x = 0, y = 0;

    void borrowAbility() {
        // Empty original categories borrow one existing intangible for this
        // isolated test, then restore its location and original parent.
        for (int id = 0; id < objectCount; ++id) {
            auto candidate = GameObject::objectAddress(id);
            if (dynamic_cast<IntangibleObjProto*>(candidate->proto()) &&
                isObject(candidate->IDParent())) {
                borrowedParent = candidate->IDParent();
                children.emplace_back(id, candidate->getLocation());
                break;
            }
        }
    }

    void collectChildren() {
        ContainerIterator iter(container);
        GameObject* child;
        while (iter.next(&child) != Nothing)
            children.emplace_back(child->thisID(), child->getLocation());
        if (children.empty())
            borrowAbility();
        requireWide(!children.empty(), "mental fixture needs an original ability");
    }

    void prepare() {
        container = view._containerObject;
        collectChildren();
        // Keep the actual category's abilities, temporarily out of visible rows.
        for (const auto& [id, location] : children)
            GameObject::objectAddress(id)->move(Location(TilePoint(19, 0, 1), container->thisID()));
        item = GameObject::objectAddress(children.front().first);
        item->move(Location(TilePoint(19, 3, 1), container->thisID()));
        reDrawScreen();
        grid = view.getExtent();
        gx = box.x + grid.x;
        gy = box.y + grid.y;
        x = gx + view._iconOrigin.x + 16;
        y = gy + view._iconOrigin.y + 16;
    }

    void position(int expected) {
        requireWide(view._scrollPosition == expected, "mental wheel position mismatch");
        ++counts.wheels;
    }

    void parity() {
        const auto before = region(gx, gy, grid.width, grid.height);
        reDrawScreen();
        requireWide(before == region(gx, gy, grid.width, grid.height),
                    "mental immediate redraw differs from full redraw");
        ++counts.redraws;
    }

    std::vector<byte> slot(int row, int col) {
        return region(gx + view._iconOrigin.x + col * 36, gy + view._iconOrigin.y + row * 36, 32,
                      32);
    }

    void checkWheelNavigation() {
        const auto first = slot(0, 0);
        requireWide(std::count(first.begin(), first.end(), byte(37)) > 0 &&
                        std::count(first.begin(), first.end(), byte(24)) > 0,
                    "mental placeholder is missing muted digits or outline");
        ++counts.numbers;
        mouse(x, y, SDL_EVENT_MOUSE_MOTION);
        drainMentalEvents();
        mentalWheel(x, y, -0.25f);
        position(0);
        mentalWheel(x, y, -0.75f);
        position(1);
        parity();
        requireWide(first != slot(0, 0), "mental numbering did not advance");
        ++counts.numbers;
        mentalWheel(x, y, -100);
        position(16);
        parity();
        mentalWheel(x, y, -1);
        position(16);
        mentalWheel(x, y, 1);
        position(15);
        mentalWheel(x, y, 100);
        position(0);
        parity();
        mentalWheel(x, y, -0.5f);
        mouse(10, 10, SDL_EVENT_MOUSE_MOTION);
        drainMentalEvents();
        mouse(x, y, SDL_EVENT_MOUSE_MOTION);
        drainMentalEvents();
        mentalWheel(x, y, -0.5f);
        position(0);
        mentalWheel(x, y, -0.5f);
        position(1);
        mentalWheel(gx - 1, gy, -1);
        position(1);
        mentalWheel(gx, gy - 1, -1);
        position(1);
        mentalWheel(gx, gy, -1);
        position(2);
        mentalWheel(gx + grid.width - 1, gy + grid.height - 1, -1);
        position(3);
        mentalWheel(gx + grid.width, gy, -1);
        position(3);
        mentalWheel(gx, gy + grid.height, -1);
        position(3);
    }

    void checkInputGuards() {
        auto vm = g_vm;
        const int brother = context.brother;
        vm->_cnm->_objToGet = item;
        mentalWheel(x, y, -1);
        position(3);
        vm->_cnm->_objToGet = nullptr;
        mouse(x, y, SDL_EVENT_MOUSE_BUTTON_DOWN);
        drainMentalEvents();
        mentalWheel(x, y, -1);
        position(3);
        mouse(x, y, SDL_EVENT_MOUSE_BUTTON_UP);
        drainMentalEvents();
        // Cover this grid with another brother's real mental window.
        auto cover = new ContainerNode(*vm->_cnm, ActorBaseID + (brother + 1) % 3,
                                       ContainerNode::kMentalType);
        cover->show();
        cover->getWindow()->setExtent(box);
        mentalWheel(x, y, -1);
        position(3);
        requireWide(cover->getView()->_scrollPosition == 1,
                    "frontmost mental window did not receive wheel");
        delete cover;
    }

    void checkAbilityInteraction() {
        auto vm = g_vm;
        const auto [wide, sidebar, group, brother] = context;
        mentalWheel(x, y, -100);
        position(16);
        const int ix = x + 3 * 36, iy = y + 3 * 36;
        mouse(ix, iy, SDL_EVENT_MOUSE_MOTION);
        drainMentalEvents();
        requireWide(view.pickObject(Point16(view._iconOrigin.x + 3 * 36 + 16,
                                            view._iconOrigin.y + 3 * 36 + 16)) == item &&
                        vm->_cnm->_lastPickedObjectID == item->thisID(),
                    "last mental row does not resolve its actual ability");
        const auto occupied = slot(3, 3);
        // Use the original take/replace path on a newly revealed ability.
        click(window, grid.x + view._iconOrigin.x + 3 * 36 + 16,
              grid.y + view._iconOrigin.y + 3 * 36 + 16);
        drainMentalEvents();
        requireWide(vm->_mouseInfo->getObject() == (item->isTrueSkill() ? nullptr : item),
                    String::format("mental selection %d/%d/%d/%d/%d item=%u trueSkill=%d held=%u",
                                   wide, sidebar, group, brother, part, item->thisID(),
                                   item->isTrueSkill(), vm->_mouseInfo->getObjectId())
                        .c_str());
        if (item->isTrueSkill())
            vm->_mouseInfo->copyObject(item);
        mentalWheel(x, y, 1);
        position(15);
        vm->_mouseInfo->replaceObject();
        mentalWheel(x, y, -1);
        position(16);
        window->update(grid);
        parity();
        requireWide(slot(3, 3) == occupied, "mental take/replace changed ability artwork");
        ++counts.interactions;
        item->move(Location(TilePoint(18, 3, 1), container->thisID()));
        window->update(grid);
        parity();
        const auto last = slot(3, 3);
        requireWide(last != occupied && std::count(last.begin(), last.end(), byte(37)) > 0,
                    "slot 80 did not regain its placeholder");
        ++counts.numbers;
        mouse(10, 10, SDL_EVENT_MOUSE_MOTION);
        drainMentalEvents();
        mouse(ix, iy - 36, SDL_EVENT_MOUSE_MOTION);
        drainMentalEvents();
        requireWide(vm->_cnm->_lastPickedObjectID == item->thisID(),
                    "mental hover did not follow moved ability");
        mentalWheel(ix, iy - 36, 1);
        position(15);
        requireWide(vm->_cnm->_lastPickedObjectID == Nothing && vm->_cnm->_mouseText[0] == 0,
                    "mental wheel retained stale tooltip under stationary pointer");
    }

    void checkCategoryPaths() {
        const int brother = context.brother;
        mentalWheel(x, y, -0.5f);
        OpenMindContainer(brother, 1, (part + 1) % 3);
        requireWide(view._scrollPosition == 0 && view._wheelRemainder == 0,
                    "sidebar category path did not reset mental scroll");
        ++counts.categories;
        OpenMindContainer(brother, 1, part);
        mentalWheel(x, y, -2.5f);
        position(2);
        OpenMindContainer(brother, 1, part);
        requireWide(view._scrollPosition == 2 && view._wheelRemainder == -0.5f,
                    "same category unexpectedly reset mental scroll");
        ++counts.categories;
        // Keyboard changes must use the same reset, including a stationary grid
        // cursor.
        mouse(x, y, SDL_EVENT_MOUSE_MOTION);
        drainMentalEvents();
        key(part == 0 ? SDLK_S : part == 1 ? SDLK_K : SDLK_I);
        drainMentalEvents();
        requireWide(node->_mindType == (part + 1) % 3 && view._scrollPosition == 0 &&
                        view._wheelRemainder == 0,
                    "keyboard category path did not reset mental scroll");
        ++counts.categories;
        OpenMindContainer(brother, 1, part);
        window->update(grid);
        parity();
    }

    void restoreAndCapture() {
        const auto [wide, sidebar, group, brother] = context;
        for (const auto& [id, location] : children)
            GameObject::objectAddress(id)->move(Location(
                location, borrowedParent == Nothing ? container->thisID() : borrowedParent));
        mentalWheel(x, y, -16);
        position(16);
        window->update(grid);
        parity();
        g_platform->capture(output / String::format("mental-scroll-%d-%d-%d-%d-%d.ppm", wide,
                                                    sidebar, group, brother, part)
                                         .c_str());
    }

    void run() {
        prepare();
        checkWheelNavigation();
        checkInputGuards();
        checkAbilityInteraction();
        checkCategoryPaths();
        restoreAndCapture();
    }
};

void verifyMentalReload(ContainerNode* node, const Rect16& box,
                        const MentalScrollContext& context) {
    const auto [wide, sidebar, group, brother] = context;
    requireWide(
        node && node->getWindow() && node->_mindType == 2 &&
            node->getWindow()->getExtent() == box && node->getView()->_scrollPosition == 0 &&
            node->getView()->_wheelRemainder == 0,
        String::format("mental load %d/%d/%d/%d: node=%p window=%p type=%d rect=%d,%d row=%d "
                       "remainder=%f center=%u",
                       wide, sidebar, group, brother, node, node ? node->getWindow() : nullptr,
                       node ? node->_mindType : -1,
                       node && node->getWindow() ? node->getWindow()->getExtent().x : -1,
                       node && node->getWindow() ? node->getWindow()->getExtent().y : -1,
                       node && node->getView() ? node->getView()->_scrollPosition : -1,
                       node && node->getView() ? node->getView()->_wheelRemainder : -1,
                       getCenterActorID())
            .c_str());
}

void verifyMentalWindow(const Path& output, MentalScrollCounts& counts,
                        const MentalScrollContext& context) {
    auto vm = g_vm;
    const auto [wide, sidebar, group, brother] = context;
    for (int b = 0; b < 3; ++b)
        if (auto old = vm->_cnm->find(ActorBaseID + b, ContainerNode::kMentalType))
            delete old;
    setCenterBrother(brother);
    updateContainerWindows();
    if (group)
        setControlPanelsToTrioMode();
    else
        setControlPanelsToIndividualMode(brother);
    auto node = OpenMindContainer(brother, 1, 0);
    requireWide(node && node->getWindow(), "cannot open mental scroll fixture");
    auto window = node->getWindow();
    auto box = Rect16(30, 65, 158, 215);
    window->setExtent(box);
    for (int part = 0; part < 3; ++part) {
        click(window, part == 0 ? 55 : part == 1 ? 75 : 88, 10);
        drainMentalEvents();
        auto& view = window->getView();
        requireWide(node->_mindType == part && view._scrollPosition == 0 &&
                        view._wheelRemainder == 0 && view._totalRows == 20 &&
                        view._visibleRows == 4 && view._visibleCols == 4,
                    "mental category changed capacity or retained scroll offset");
        MentalScrollCategory category{output, counts, context, part, node, window, view, box};
        category.run();
    }
    // Moving the window retains scroll and uses its current grid bounds.
    box.x = 70;
    box.y = 90;
    window->setExtent(box);
    reDrawScreen();
    mentalWheel(box.x + 20, box.y + 80, 1);
    requireWide(window->getView()._scrollPosition == 15,
                "moved mental window used old wheel bounds");
    ++counts.wheels;
    node->getPosition() = box;
    requireWide(vm->saveGameState(16, "Mental scroll load fixture", false) == kNoError &&
                    vm->loadGameState(16) == kNoError,
                "cannot reload mental scroll fixture");
    updateContainerWindows();
    node = vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType);
    verifyMentalReload(node, box, context);
    ++counts.loads;
    key(SDLK_ESCAPE);
    drainMentalEvents();
    updateContainerWindows();
    requireWide(!vm->_cnm->find(ActorBaseID + brother, ContainerNode::kMentalType) &&
                    vm->_cnm->_mouseText[0] == 0,
                "Escape retained mental window or tooltip");
}

void verifyMentalLayout(const Path& output, MentalScrollCounts& counts, int wide, int sidebar) {
    ConfMan.setBool("widescreen", bool(wide));
    ConfMan.setBool("alternate_sidebar", bool(sidebar));
    requestDisplayModeChange();
    applyPendingDisplayMode();
    for (int group = 0; group < 2; ++group)
        for (int brother = 0; brother < 3; ++brother)
            verifyMentalWindow(output, counts, {wide, sidebar, group, brother});
}
} // namespace

void verifyMentalScrolling(const Path& output) {
    using namespace Saga2;
    auto vm = g_vm;
    requireWide(vm->saveGameState(15, "Mental scroll checkpoint", false) == kNoError,
                "cannot save mental scroll checkpoint");
    const auto seed = vm->_rnd->getSeed();
    MentalScrollCounts counts;
    for (int wide = 0; wide < 2; ++wide)
        for (int sidebar = 0; sidebar < 2; ++sidebar)
            verifyMentalLayout(output, counts, wide, sidebar);
    requireWide(vm->loadGameState(15) == kNoError, "mental scroll fixture was not restored");
    // Loading reactivates regions; discard any activation RNG used by this isolated fixture.
    vm->_rnd->setSeed(seed);
    const auto [wheels, numbers, redraws, categories, interactions, loads] = counts;
    std::ofstream(output / "mental-scroll.json")
        << "{\"status\":\"passed\",\"layouts\":4,\"panels\":2,\"brothers\":3,\"categories\":3,"
        << "\"wheel_checks\":" << wheels << ",\"placeholder_checks\":" << numbers
        << ",\"redraw_checks\":" << redraws << ",\"category_checks\":" << categories
        << ",\"ability_interactions\":" << interactions << ",\"save_load_checks\":" << loads
        << ",\"captures\":72,\"fixture_restored\":true}\n";
}
} // namespace Native
