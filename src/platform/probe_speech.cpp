#include <optional>
// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/smoke_probe_internal.h"
namespace Native::Probe {
void SpeechToggleProbe::tick() {
    controls.require(++ticks < 50, "Speech Text toggle timed out");
    auto vm = Saga2::g_vm;
    auto button = Saga2::speechTextBtn;
    switch (phase) {
    case 0:
        options = vm->_toolBase->topWindow();
        controls.snapshot();
        controls.require(button->getEnabled() && !button->isGhosted() &&
                             button->isSelected() == controls.subtitles &&
                             vm->_speechText == controls.subtitles,
                         "Speech Text did not retain its previous value");
        expected = !controls.subtitles;
        controls.click(button);
        phase = 1;
        break;
    case 1:
        if (vm->_speechText != expected)
            return; // SDL may defer pushed input to its next pump.
        controls.require(button->isSelected() == expected &&
                             ConfMan.getBool("subtitles") == expected,
                         "checkbox and saved preference disagree");
        ConfMan.setInt("music_volume", controls.volumes[0] / 2);
        vm->syncSoundSettings();
        ConfMan.setInt("music_volume", controls.volumes[0]);
        vm->syncSoundSettings();
        controls.require(vm->_speechText == expected && ConfMan.getBool("subtitles") == expected,
                         "volume synchronization reset Speech Text");
        controls.subtitles = expected;
        phase = 2;
        break;
    case 2:
        controls.unchanged();
        g_platform->capture(controls.output / String::format("speech-%s-%s.ppm",
                                                             pregame ? "pregame" : "options",
                                                             expected ? "on" : "off")
                                                  .c_str());
        phase = 3;
        controls.clickAt(options, 15, 90);
        break;
    case 3:
        if (ConfMan.getInt("speech_volume") != 0)
            return;
        controls.clickAt(options, 182, 90);
        phase = 4;
        break;
    case 4:
        if (ConfMan.getInt("speech_volume") != 255)
            return;
        controls.clickAt(options, 99, 90);
        phase = 5;
        break;
    case 5: {
        const int volume = ConfMan.getInt("speech_volume");
        if (volume == 255)
            return;
        controls.require(volume > 0 && volume < 255, "Speech Volume midpoint is invalid");
        vm->saveConfig();
        Config saved;
        saved.file = ConfMan.file;
        saved.load();
        controls.require(saved.getInt("speech_volume") == volume,
                         "Speech Volume preference was not saved");
        ConfMan.setInt("speech_volume", controls.volumes[2]);
        vm->syncSoundSettings();
        auto night = options->hitTest(Saga2::Point16(23, 214));
        controls.require(night && night->getExtent() == Saga2::Rect16(14, 206, 18, 17),
                         "Night checkbox is not below Speech Text");
        std::ofstream(controls.output /
                      (pregame ? "options-audio-pregame.json" : "options-audio-game.json"))
            << "{\"status\":\"passed\",\"speech_levels\":[0," << volume
            << ",255],\"preference_saved\":true,\"night_bounds\":[14,206,18,17]}\n";
        controls.clickAt(options, 31, 222);
        phase = 6;
        break;
    }
    case 6:
        if (vm->_showNight == controls.night)
            return;
        controls.clickAt(options, 14, 206);
        phase = 7;
        break;
    case 7:
        if (vm->_showNight != controls.night)
            return;
        controls.unchanged();
        phase = 8;
        if (pregame)
            static_cast<Saga2::requestInfo*>(options->_userData)->running = false;
        else
            HotKeysProbe::key(SDLK_ESCAPE);
        break;
    default:
        break;
    }
}

static std::optional<Saga2::Point16> findContinueChoice(Saga2::Speech& speech) {
    for (int y = 0; y < 480; y += 2)
        for (int x = 0; x < 560; x += 2) {
            const Saga2::Point16 point(x, y);
            if (Saga2::pickSpeechButton(point, speech._speechImage._size.x, speech._textPort) == 1)
                return point;
        }
    return std::nullopt;
}

void SpeechFallbackProbe::tick() {
    auto vm = Saga2::g_vm;
    controls.require(++ticks < 100, "unvoiced dialogue did not finish");
    switch (phase) {
    case 0: {
        controls.require(Saga2::speechList.speechCount() == 0, "unexpected pending speech");
        ConfMan.setBool("subtitles", scenario % 2 == 0);
        vm->syncSoundSettings();
        speech = Saga2::speechList.newTask(Saga2::getCenterActorID(), Saga2::Speech::kSpNoAnimate);
        controls.require(speech != nullptr, "cannot create fallback speech");
        char plain[] = "Unvoiced dialogue remains readable.";
        char choices[] = "Missing voice must keep this dialogue readable.\n@Continue\n@Wait";
        controls.require(speech->append(scenario < 2 ? plain : choices, scenario < 2 ? 0 : 9999),
                         "cannot append fallback speech");
        speech->activate();
        phase = 1;
        break;
    }
    case 1: {
        if (Saga2::speechList.currentActive() == speech && !speech->_speechImage._data)
            return; // The original renderer need not draw on every loop iteration.
        controls.require(Saga2::speechList.currentActive() == speech &&
                             speech->_speechImage._data && !speech->longEnough(),
                         String::format("fallback speech failed (scenario=%d current=%d bitmap=%d)",
                                        scenario, Saga2::speechList.currentActive() == speech,
                                        Saga2::speechList.currentActive() == speech &&
                                            speech->_speechImage._data != nullptr)
                             .c_str());
        auto size = speech->_speechImage._size;
        std::vector<byte> pixels(speech->_speechImage._data,
                                 speech->_speechImage._data + speech->_speechImage.bytes());
        controls.require(
            std::count_if(pixels.begin(), pixels.end(), [](byte v) { return v != 0; }) > 100,
            "fallback speech did not render readable glyphs");
        if (scenario % 2 == 0) {
            baseline = pixels;
            baselineSize = size;
        } else {
            controls.require(size.x == baselineSize.x && size.y == baselineSize.y &&
                                 pixels == baseline,
                             "unchecked Speech Text suppressed unvoiced dialogue or choices");
            g_platform->capture(controls.output / (scenario == 1 ? "speech-no-voice.ppm"
                                                                 : "speech-missing-voice.ppm"));
        }
        if (scenario < 2) {
            HotKeysProbe::key(SDLK_SPACE);
            phase = 3;
        } else {
            controls.require(Saga2::speechButtonCount == 2, "dialogue choices disappeared");
            g_platform->delayMillis(4000); // Controlled virtual time in the smoke scenario.
            phase = 2;
        }
        break;
    }
    case 2: {
        controls.require(Saga2::speechList.currentActive() == speech && speech->longEnough(),
                         "choice dialogue did not wait for input after its reading timer");
        HotKeysProbe::key(SDLK_G);
        const auto choice = findContinueChoice(*speech);
        controls.require(choice.has_value(), "cannot locate the Continue choice");
        controls.clickAt(vm->_toolBase->topWindow(), choice->x, choice->y);
        phase = 3;
        break;
    }
    case 3:
        if (Saga2::speechList.currentActive() == speech)
            return;
        controls.require(Saga2::speechList.speechCount() == 0,
                         "dismissed dialogue left a pending speech task");
        if (++scenario == 4) {
            vm->saveConfig();
            done = true;
        } else {
            phase = 0;
        }
        break;
    }
}

static void voiceProbeRequire(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(std::string("Voice probe: ") + message);
}
static void findVoiceRecordings(std::array<uint32, 3>& ids, std::array<int, 2>& samples) {
    auto require = voiceProbeRequire;
    std::ifstream input(voiceArchive.c_str(), std::ios::binary);
    byte header[12];
    require(bool(input.read(reinterpret_cast<char*>(header), 12)), "cannot read voice header");
    input.seekg(READ_LE_UINT32(header + 4));
    require(bool(input.read(reinterpret_cast<char*>(header), 12)) && !memcmp(header, "TALK", 4),
            "voice group is missing");
    const uint32 table = READ_LE_UINT32(header + 4), length = READ_LE_UINT32(header + 8);
    unsigned found = 0;
    for (uint32 entry = 0; entry < length && found < 2; entry += 12) {
        input.seekg(table + entry);
        require(bool(input.read(reinterpret_cast<char*>(header), 12)), "cannot read voice entry");
        if (header[0] < 'A' || header[0] > 'J' || !isDigit(header[1]) || !isDigit(header[2]) ||
            !isDigit(header[3]))
            continue;
        int small = (header[0] - 'A') * 1000 + (header[1] - '0') * 100 + (header[2] - '0') * 10 +
                    header[3] - '0';
        if (!small)
            continue;
        ids[found] = READ_BE_UINT32(header);
        samples[found++] = small;
    }
    require(found == 2, "not enough test recordings");
}

static void drainVoiceQueue(const std::array<uint32, 3>& ids) {
    auto audio = Saga2::g_vm->_audio;
    auto mixer = g_platform->getMixer();
    auto require = voiceProbeRequire;

    int ticks = 0;
    while (audio->saying(ids[0]) || audio->saying(ids[1])) {
        require(++ticks < 20000, "voice queue did not finish");
        if (audio->playFlag())
            audio->playMe();
        mixer->advance(4800);
    }
    require(!audio->talking(), "finished voice still playing");
}

static void verifyFinalVoiceRecording() {
    auto require = voiceProbeRequire;
    auto* audio = Saga2::g_vm->_audio;
    auto* mixer = g_platform->getMixer();
    uint32 tail[] = {MKTAG('I', '1', '9', '4'), 0};
    require(Saga2::sayVoice(tail), "recording beyond the 256 MiB boundary was not loaded");
    audio->playMe();
    require(audio->talking(), "last archive recording did not start");
    int tailTicks = 0;
    while (audio->talking()) {
        require(++tailTicks < 20000, "last archive recording did not finish");
        mixer->advance(4800);
    }
    audio->playFlag();
    require(!audio->saying(tail[0]), "last archive recording retained an active marker");
}

static void verifyVoicedDialogue(const Path& output, Saga2::ObjectID actor,
                                const std::array<uint32, 3>& ids,
                                const std::array<int, 2>& samples) {
    auto require = voiceProbeRequire;
    auto* vm = Saga2::g_vm;
    auto* audio = vm->_audio;
    auto* mixer = g_platform->getMixer();
    for (int variant = 0; variant < 3; ++variant) {
        ConfMan.setBool("subtitles", variant == 0);
        vm->syncSoundSettings();
        auto speech = Saga2::speechList.newTask(actor, Saga2::Speech::kSpNoAnimate);
        require(speech != nullptr, "cannot create voiced dialogue");
        char plain[] = "Original voice playback regression.";
        char choice[] = "Original voice playback regression.\n@Continue\n@Wait";
        require(speech->append(variant == 2 ? choice : plain, samples[0]), "append failed");
        char empty[] = "";
        require(speech->append(empty, samples[1]), "second segment append failed");
        speech->activate();
        Saga2::updateSpeech();
        require(Saga2::speechList.currentActive() == speech && !speech->longEnough(),
                "dialogue completed while voice was queued");
        const auto pixels = speech->_speechImage._data;
        const auto bytes = speech->_speechImage.bytes();
        const bool glyphs = pixels && std::any_of(pixels, pixels + bytes, [](byte p) { return p; });
        require(glyphs == (variant != 1), "Speech Text did not follow voice availability");
        require(Saga2::speechButtonCount == (variant == 2 ? 2 : 0), "voiced choices disappeared");
        audio->playMe();
        mixer->advance(1);
        require(!speech->longEnough(), "dialogue ended before audio completion");
        g_platform->capture(output / Path(String::format("voice-dialogue-%d.ppm", variant)));
        if (variant == 1) {
            speech->abortSpeech();
            require(speech->longEnough() && audio->_speechQueue.empty(),
                    "skipping dialogue retained voice segments");
        } else {
            drainVoiceQueue(ids);
            require(speech->longEnough(), "dialogue did not finish with its voice");
        }
        speech->dispose();
    }
}

void verifyVoicePlayback(const Path& output) {
    auto require = voiceProbeRequire;
    auto vm = Saga2::g_vm;
    auto audio = vm->_audio;
    auto mixer = g_platform->getMixer();
    require(vm->_speechVoice, "validated voice archive was not enabled");
    require(Saga2::speechList.speechCount() == 0, "unexpected initial dialogue");
    const auto rng = vm->_rnd->getSeed();
    const auto actor = Saga2::getCenterActorID();
    const auto position = Saga2::centerActorCoords();
    const auto subtitles = ConfMan.getBool("subtitles");
    const auto volume = ConfMan.getInt("speech_volume");
    std::array<uint32, 3> ids{};
    std::array<int, 2> samples{};
    findVoiceRecordings(ids, samples);
    uint32 missing[] = {ids[0], MKTAG('Z', '9', '9', '9'), 0};
    require(!Saga2::sayVoice(missing) && audio->_speechQueue.empty(),
            "partially missing utterance was queued");
    ConfMan.setInt("speech_volume", 0);
    vm->syncSoundSettings();
    require(!Saga2::sayVoice(ids.data()), "zero volume suppressed text fallback");
    ConfMan.setInt("speech_volume", 192);
    ConfMan.setBool("speech_mute", true);
    vm->syncSoundSettings();
    require(!Saga2::sayVoice(ids.data()), "muted voice suppressed text fallback");
    ConfMan.setBool("speech_mute", false);
    vm->syncSoundSettings();
    require(!Saga2::sayVoiceAt(ids.data(), Saga2::Point32(10000, 10000)),
            "inaudible distant voice suppressed text fallback");
    require(Saga2::sayVoice(ids.data()) && audio->_speechQueue.size() == 2,
            "valid utterance was not accepted before playback");
    audio->playMe();
    require(audio->talking(), "decoded recording did not start");
    mixer->pauseAll(true);
    mixer->advance(480000);
    mixer->pauseAll(false);
    require(audio->talking(), "pause advanced voice playback");
    audio->stopVoice();
    require(!audio->talking() && audio->_speechQueue.empty() && !audio->saying(ids[0]) &&
                !audio->saying(ids[1]),
            "aborting voice left pending segments");
    require(Saga2::sayVoice(ids.data()), "voice replay failed");
    drainVoiceQueue(ids);
    verifyFinalVoiceRecording();
    verifyVoicedDialogue(output, actor, ids, samples);
    ConfMan.setInt("speech_volume", volume);
    ConfMan.setBool("subtitles", subtitles);
    vm->syncSoundSettings();
    require(vm->_rnd->getSeed() == rng && Saga2::getCenterActorID() == actor &&
                Saga2::centerActorCoords() == position,
            "voice test changed simulation state");
    std::ofstream(output / "voice-playback.json")
        << "{\"status\":\"passed\",\"recordings\":3,\"dialogue_variants\":3,"
           "\"large_archive_offset\":true,\"pause\":true,\"abort_queue\":true,\"missing_fallback\":"
           "true,"
           "\"muted_fallback\":true,\"simulation_unchanged\":true}\n";
}

} // namespace Native::Probe
