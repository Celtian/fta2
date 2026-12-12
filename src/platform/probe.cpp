// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/smoke_probe_internal.h"
namespace Native {
std::function<void()> gameFrameHook;
using namespace Probe;

static void finishDeathProbe(const Path& output, Saga2::Actor* actor, uint16 actorID) {
    auto vm = Saga2::g_vm;
    if (!actor->isDead() || actor->_moveTask != nullptr)
        throw std::runtime_error("Death probe: original death animation did not finish");
    // Also exercise repeated retirement with the actual dead actor as owner.
    Saga2::MotionTask::turn(*actor, static_cast<Saga2::Direction>(0));
    auto motion = actor->_moveTask;
    motion->finishTurn();
    const auto seed = vm->_rnd->getSeed();
    motion->finishTurn();
    if (vm->_rnd->getSeed() != seed)
        throw std::runtime_error("Death probe: repeated retirement consumed RNG");
    vm->_mTaskList->collectRetired();
    g_platform->capture(output / "villager-death.ppm");
    std::ofstream(output / "villager-death.json")
        << "{\"status\":\"passed\",\"actor\":" << actorID
        << ",\"original_death_animation\":true,\"repeated_retirement_rng_unchanged\":true}\n";
    vm->_gameRunning = false;
}

void configureDeathProbe(const Path& output, uint16 actorID) {
    std::filesystem::create_directories(output);
    auto frames = std::make_shared<int>(0);
    gameFrameHook = [output, actorID, frames] {
        auto vm = Saga2::g_vm;
        auto actor = static_cast<Saga2::Actor*>(Saga2::GameObject::objectAddress(actorID));
        if (++*frames == 2) {
            const auto location = actor->getLocation();
            for (int i = 0; i < 3; ++i)
                Saga2::getPlayerActorAddress(i)->getActor()->move(location);
        }
        if (*frames == 20) {
            // Let the camera and active regions reach the villager before the animation.
            actor->_effectiveStats.vitality = 0;
            Saga2::MotionTask::die(*actor);
        }
        if (*frames == 250) {
            finishDeathProbe(output, actor, actorID);
        }
    };
}

void configureVoiceProbe(const Path& output) {
    std::filesystem::create_directories(output);
    auto frames = std::make_shared<int>(0);
    gameFrameHook = [output, frames] {
        if (++*frames == 2) {
            verifyVoicePlayback(output);
            Saga2::g_vm->_gameRunning = false;
        }
    };
}

struct SmokeProbe {
    Path output;
    int frames;

    int frame = 0;
    bool active = false;
    Saga2::TilePoint initial, saved;
    uint16 selected = 0;
    int musicVolume = 0;
    std::unique_ptr<HotKeysProbe> ui;
    std::unique_ptr<OptionsProbe> options;
    std::unique_ptr<SpeechToggleProbe> toggle;
    std::unique_ptr<SpeechFallbackProbe> speech;
    std::unique_ptr<DocumentCursorProbe> cursor;
    std::unique_ptr<ContainerEscapeProbe> container;
    std::unique_ptr<MapShortcutProbe> map;
    bool initialSubtitles = true, speechChecked = false;
    SmokeProbe(const Path& destination, int frameLimit) : output(destination), frames(frameLimit) {
        initialSubtitles = ConfMan.getBool("subtitles");
    }
    static void keypad(SDL_Scancode scancode, SDL_Keycode key) {
        SDL_Event ev{};
        ev.type = SDL_EVENT_KEY_DOWN;
        ev.key.scancode = scancode;
        ev.key.key = key;
        ev.key.down = true;
        if (!SDL_PushEvent(&ev))
            throw std::runtime_error("Smoke probe: cannot inject keypad input");
    }
    void record(const char* phase) {
        auto pos = Saga2::centerActorCoords();
        std::ofstream log(output / "state.jsonl", std::ios::app);
        log << "{\"phase\":\"" << phase << "\",\"frame\":" << frame
            << ",\"actor\":" << Saga2::getCenterActorID() << ",\"u\":" << pos.u
            << ",\"v\":" << pos.v << ",\"z\":" << pos.z
            << ",\"rng\":" << Saga2::g_vm->_rnd->getSeed() << "}\n";
    }
    void captureInitialState() {
        auto vm = Saga2::g_vm;
        if (vm->_speechText != initialSubtitles)
            throw std::runtime_error("Speech Text preference was reset at startup");
        std::ofstream(output / "speech-startup.json")
            << "{\"subtitles\":" << (vm->_speechText ? "true" : "false") << "}\n";
        initial = Saga2::centerActorCoords();
        record("initial");
        g_platform->capture(output / "initial.ppm");
    }
    void verifyMovement() {
        record("moved");
        auto pos = Saga2::centerActorCoords();
        if (pos.u == initial.u && pos.v == initial.v)
            throw std::runtime_error("Smoke probe: movement did not change actor position");
    }
    void selectPhillip() {
        Saga2::playSound(MKTAG('C', 'L', 'K', 1));
        keypad(SDL_SCANCODE_KP_2, SDLK_KP_2);
    }
    void verifyPhillip() {
        record("switched");
        if (Saga2::getCenterActorID() != 32769)
            throw std::runtime_error("Smoke probe: keypad 2 did not select Phillip");
        g_platform->capture(output / "controlled.ppm");
    }
    void saveCheckpoint() {
        auto vm = Saga2::g_vm;
        saved = Saga2::centerActorCoords();
        selected = Saga2::getCenterActorID();
        if (vm->saveGameState(1, "Native round trip", false) != kNoError)
            throw std::runtime_error("Smoke probe: save failed");
        record("saved");
    }
    void selectKevin() { keypad(SDL_SCANCODE_KP_3, SDLK_KP_3); }
    void restoreCheckpoint() {
        auto vm = Saga2::g_vm;
        vm->loadGameState(1);
        auto pos = Saga2::centerActorCoords();
        if (Saga2::getCenterActorID() != selected || pos.u != saved.u || pos.v != saved.v ||
            pos.z != saved.z)
            throw std::runtime_error("Smoke probe: restore changed actor state");
        record("restored");
    }
    void loadOriginalSave() {
        auto vm = Saga2::g_vm;
        std::unique_ptr<InSaveFile> original(vm->getSaveFileManager()->openForLoading("fta2.002"));
        if (original) {
            vm->loadGameState(2);
            record("original-save-loaded");
        }
    }
    void verifyHotKeys() {
        auto vm = Saga2::g_vm;
        auto parent = vm->_toolBase->topWindow();
        for (bool pregame : {false, true}) {
            ui = std::make_unique<HotKeysProbe>();
            ui->output = output;
            ui->pregame = pregame;
            Saga2::OptionsDialog(pregame);
            // A modal close schedules stack restoration for the next event loop.
            if (Saga2::GameMode::_newmodeFlag)
                Saga2::GameMode::update();
            ui->require(ui->phase == 4 && ui->cycle == 6,
                        "repeated opening scenario did not finish");
            ui->require(vm->_toolBase->topWindow() == parent,
                        "Options did not restore the game window");
            ui->unchanged();
            ui.reset();
        }
        record("hotkeys-checked");
    }
    void muteMusic() {
        musicVolume = ConfMan.getInt("music_volume");
        HotKeysProbe::key(SDLK_M);
    }
    void verifyMutedMixer() {
        auto vm = Saga2::g_vm;
        if (!ConfMan.getBool("music_mute"))
            throw std::runtime_error("Smoke probe: M did not mute music");
        auto tone = new Audio::AudioStream;
        tone->rate = 48000;
        tone->samples = {0.25f, -0.25f};
        Audio::SoundHandle sound;
        g_platform->getMixer()->playStream(Audio::Mixer::kSFXSoundType, &sound, tone);
        auto before = g_platform->getMixer()->sampleCounts();
        g_platform->getMixer()->advance(4800);
        auto after = g_platform->getMixer()->sampleCounts();
        if (after.first != before.first || after.second == before.second)
            throw std::runtime_error("Smoke probe: music mute silenced effects or leaked music");
        ConfMan.setInt("music_volume", musicVolume / 2);
        vm->syncSoundSettings();
        g_platform->getMixer()->advance(4800);
        if (g_platform->getMixer()->sampleCounts().first != before.first)
            throw std::runtime_error("Smoke probe: volume adjustment bypassed music mute");
        ConfMan.setInt("music_volume", musicVolume);
        vm->syncSoundSettings();
        HotKeysProbe::key(SDLK_M);
    }
    void verifyMusicResume() {
        if (ConfMan.getBool("music_mute"))
            throw std::runtime_error("Smoke probe: M did not unmute music");
        if (ConfMan.getInt("music_volume") != musicVolume)
            throw std::runtime_error("Smoke probe: M changed the saved music volume");
        auto before = g_platform->getMixer()->sampleCounts().first;
        g_platform->getMixer()->advance(4800);
        if (g_platform->getMixer()->sampleCounts().first == before)
            throw std::runtime_error("Smoke probe: music did not resume output");
        record("music-toggle-checked");
    }
    std::vector<std::filesystem::path> hideMenuSaves(const std::filesystem::path& saveDir,
                                                     const std::filesystem::path& backup) {
        auto vm = Saga2::g_vm;
        std::vector<std::filesystem::path> hidden;
        for (int i = 0; i < Saga2::kNumEditLines; ++i) {
            auto name = vm->getSavegameFile(i);
            auto file = saveDir / std::string(name);
            if (std::filesystem::exists(file)) {
                std::filesystem::rename(file, backup / std::string(name));
                hidden.push_back(file);
            }
        }
        return hidden;
    }
    void verifyOptions() {
        auto vm = Saga2::g_vm;
        auto parent = vm->_toolBase->topWindow();
        // Hide only test saves to exercise a fresh user's empty Load state.
        auto saveDir = std::filesystem::path(g_platform->saves.directory);
        auto backup = output / "menu-save-backup";
        std::filesystem::create_directories(backup);
        std::vector<std::filesystem::path> hidden;
        hidden = hideMenuSaves(saveDir, backup);
        // A malformed file must not be offered as a loadable game.
        auto damaged = saveDir / "fta2.049";
        std::ofstream(damaged, std::ios::binary) << "Not a saved game";
        HotKeysProbe menuSaved;
        for (auto scenario : {OptionsProbe::EmptyLoad, OptionsProbe::Credits, OptionsProbe::Save,
                              OptionsProbe::Load}) {
            if (scenario == OptionsProbe::Load) {
                Saga2::setCenterActor(Saga2::PlayerActorID(1));
                menuSaved.require(Saga2::getCenterActorID() != menuSaved.actor,
                                  "load test did not change selection before restoring");
            }
            options = std::make_unique<OptionsProbe>();
            options->scenario = scenario;
            options->controls.output = output;
            Saga2::OptionsDialog(false);
            if (Saga2::GameMode::_newmodeFlag)
                Saga2::GameMode::update();
            options->controls.require(options->phase == 4 && vm->_toolBase->topWindow() == parent &&
                                          Saga2::ModalWindow::_current == nullptr,
                                      "Options scenario did not finish and restore the game");
            if (scenario == OptionsProbe::Load) {
                // Loading resumes the world and redraws it; only open dialogs freeze RNG.
                menuSaved.unchanged(false);
            } else {
                options->controls.unchanged();
                if (scenario == OptionsProbe::Save)
                    menuSaved = options->controls;
            }
            options.reset();
        }
        std::filesystem::remove(damaged);
        for (auto& file : hidden)
            std::filesystem::rename(backup / file.filename(), file);
        std::filesystem::remove(backup);
        record("options-regressions-checked");
    }
    void verifyDocumentCursors(Saga2::gWindow* parent) {
        auto vm = Saga2::g_vm;
        for (bool pregame : {false, true}) {
            for (int kind = 0; kind < 3; ++kind) {
                cursor = std::make_unique<DocumentCursorProbe>();
                cursor->pregame = pregame;
                cursor->kind = kind;
                cursor->controls.output = output;
                Saga2::OptionsDialog(pregame);
                if (Saga2::GameMode::_newmodeFlag)
                    Saga2::GameMode::update();
                cursor->controls.require(cursor->done && vm->_toolBase->topWindow() == parent &&
                                             Saga2::ModalWindow::_current == nullptr,
                                         "document cursor scenario did not finish");
                cursor->controls.unchanged(false);
                cursor.reset();
            }
        }
        record("document-cursors-checked");
        record("document-wheel-checked");
    }
    void verifySpeechToggles(Saga2::gWindow* parent) {
        auto vm = Saga2::g_vm;
        for (bool pregame : {false, true}) {
            int repetitions = pregame && ConfMan.getBool("subtitles") ? 5 : 4;
            for (int repeat = 0; repeat < repetitions; ++repeat) {
                toggle = std::make_unique<SpeechToggleProbe>();
                toggle->pregame = pregame;
                toggle->controls.output = output;
                Saga2::OptionsDialog(pregame);
                if (Saga2::GameMode::_newmodeFlag)
                    Saga2::GameMode::update();
                toggle->controls.require(toggle->phase == 8,
                                         "Speech Text toggle scenario did not close");
                toggle->controls.unchanged();
                toggle.reset();
            }
        }
        if (vm->_speechText || ConfMan.getBool("subtitles"))
            throw std::runtime_error("Mouse toggles did not leave Speech Text unchecked");
        HotKeysProbe::key(SDLK_M);
    }
    void verifyDocumentsAndSubtitles() {
        auto parent = Saga2::g_vm->_toolBase->topWindow();
        verifyDocumentCursors(parent);
        verifySpeechToggles(parent);
    }
    void verifyMutedSubtitles() {
        auto vm = Saga2::g_vm;
        if (vm->_speechText || !ConfMan.getBool("music_mute"))
            throw std::runtime_error("M reset Speech Text or did not mute");
        HotKeysProbe::key(SDLK_M);
    }
    void verifyUnavailableVoiceRequests(uint32* missing) {
        uint32 empty[] = {0};
        if (Saga2::sayVoiceAt(missing, Saga2::Point32(0, 0)) || Saga2::sayVoice(missing) ||
            Saga2::sayVoiceAt(empty, Saga2::Point32(0, 0)) ||
            Saga2::sayVoiceAt(nullptr, Saga2::Point32(0, 0)))
            throw std::runtime_error("Unavailable voice was reported as successful");
    }
    void prepareSpeechFallback() {
        auto vm = Saga2::g_vm;
        if (vm->_speechText || ConfMan.getBool("music_mute"))
            throw std::runtime_error("M reset Speech Text or did not unmute");
        uint32 missing[] = {MKTAG('Z', '9', '9', '9'), 0};
        verifyUnavailableVoiceRequests(missing);
        vm->_speechVoice = true; // Missing resources must fail even with voice enabled.
        bool accepted = Saga2::sayVoiceAt(missing, Saga2::Point32(0, 0));
        vm->syncSoundSettings();
        if (accepted)
            throw std::runtime_error("Missing voice resource was reported as successful");
        speech = std::make_unique<SpeechFallbackProbe>();
        speech->controls.output = output;
    }
    void advanceSpeech() {
        if (!speech || speechChecked)
            return;
        speech->tick();
        if (!speech->done)
            return;
        speechChecked = true;
        record("speech-text-checked");
    }
    void advanceContainer() {
        if (speechChecked && !container) {
            container = std::make_unique<ContainerEscapeProbe>();
            container->controls.output = output;
        }
        if (container && !container->done) {
            container->tick();
            if (container->done)
                record("container-escape-checked");
        }
    }
    void advanceMap() {
        if (container && container->done && !map) {
            map = std::make_unique<MapShortcutProbe>();
            map->controls.output = output;
        }
        if (map && !map->done) {
            map->tick();
            if (map->done)
                record("map-shortcut-checked");
        }
    }
    void advanceScenarios() {
        advanceSpeech();
        advanceContainer();
        advanceMap();
    }
    void moveMouse() {
        Event ev;
        ev.mouse = {380, 330};
        ev.type = frame == 20 ? EVENT_MOUSEMOVE : frame == 21 ? EVENT_LBUTTONDOWN : EVENT_LBUTTONUP;
        Saga2::g_vm->_toolBase->handleMouse(ev, g_platform->getMillis());
    }
    void verifyKevinSelection() {
        if (Saga2::getCenterActorID() != 32770)
            throw std::runtime_error("Smoke probe: keypad 3 did not select Kevin");
    }
    void selectJulian() { keypad(SDL_SCANCODE_KP_1, SDLK_KP_1); }
    void verifyJulianSelection() {
        if (Saga2::getCenterActorID() != 32768)
            throw std::runtime_error("Smoke probe: keypad 1 did not select Julian");
    }
    void runScheduledChecks() {
        struct Check {
            int frame;
            void (SmokeProbe::*run)();
        };
        static constexpr Check checks[] = {{1, &SmokeProbe::captureInitialState},
                                           {20, &SmokeProbe::moveMouse},
                                           {21, &SmokeProbe::moveMouse},
                                           {100, &SmokeProbe::moveMouse},
                                           {180, &SmokeProbe::verifyMovement},
                                           {181, &SmokeProbe::selectPhillip},
                                           {190, &SmokeProbe::verifyPhillip},
                                           {220, &SmokeProbe::saveCheckpoint},
                                           {221, &SmokeProbe::selectKevin},
                                           {222, &SmokeProbe::verifyKevinSelection},
                                           {230, &SmokeProbe::restoreCheckpoint},
                                           {235, &SmokeProbe::selectJulian},
                                           {236, &SmokeProbe::verifyJulianSelection},
                                           {240, &SmokeProbe::loadOriginalSave},
                                           {241, &SmokeProbe::verifyHotKeys},
                                           {242, &SmokeProbe::muteMusic},
                                           {243, &SmokeProbe::verifyMutedMixer},
                                           {244, &SmokeProbe::verifyMusicResume},
                                           {245, &SmokeProbe::verifyOptions},
                                           {246, &SmokeProbe::verifyDocumentsAndSubtitles},
                                           {247, &SmokeProbe::verifyMutedSubtitles},
                                           {248, &SmokeProbe::prepareSpeechFallback}};
        for (const auto& check : checks)
            if (frame == check.frame)
                (this->*check.run)();
    }
    void tickActiveDialog() {
        if (ui)
            ui->tick();
        if (options)
            options->tick();
        if (toggle)
            toggle->tick();
        if (cursor)
            cursor->tick();
    }
    bool readyToFinish() const {
        return frame >= frames && speechChecked && map && map->done;
    }
    void finishScenario() {
        if (readyToFinish()) {
            auto [music, effects] = g_platform->getMixer()->sampleCounts();
            std::ofstream audio(output / "audio.json");
            audio << "{\"music_nonzero_samples\":" << music
                  << ",\"effects_nonzero_samples\":" << effects << "}\n";
            if (!music || !effects)
                throw std::runtime_error("Smoke probe: silent music/effects");
            record("finished");
            g_platform->capture(output / "final.ppm");
            g_platform->quitting = true;
        }
    }
    bool routeModalProbe() {
        if (map && !map->done && Saga2::ModalWindow::_current) {
            map->modalTick();
            return true;
        }
        if (container && !container->done && Saga2::ModalWindow::_current) {
            container->modalTick();
            return true;
        }
        return false;
    }
    void tick() {

        if (routeModalProbe())
            return;
        if (active) {
            tickActiveDialog();
            return;
        }
        active = true;
        struct Guard {
            bool& flag;
            ~Guard() { flag = false; }
        } guard{active};
        ++frame;
        runScheduledChecks();
        advanceScenarios();
        finishScenario();
    }
};

void configureSmokeProbe(const Path& output, int frames) {
    std::filesystem::create_directories(output);
    auto state = std::make_shared<SmokeProbe>(output, frames);
    gameFrameHook = [state] { state->tick(); };
}

} // namespace Native
