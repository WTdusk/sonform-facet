#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "FretboardState.h"
#include "GuitarEditor.h"
#if TELECASTER_FACGCE
#include "FacetMpe.h"
#else
#include "Guitar.h"
#endif

class GuitarProcessor final : public juce::AudioProcessor, private juce::AsyncUpdater
{
#if TELECASTER_FACGCE
    Telecaster guitar;
#else
    Guitar guitar;
#endif
    static juce::AudioProcessorValueTreeState::ParameterLayout parameters()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        auto addF = [&](const char* id, const char* label, float lo, float hi, float initial)
        {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID(id, 1), label, juce::NormalisableRange<float>(lo, hi), initial));
        };
        auto addI = [&](const char* id, const char* label, int lo, int hi, int initial)
        {
            layout.add(std::make_unique<juce::AudioParameterInt>(
                juce::ParameterID(id, 1), label, lo, hi, initial));
        };

#if !TELECASTER_FACGCE
        addF("pick", "Pick distance / scale", .03f, .24f, .15f);
        addF("pickup", "Bridge to neck", 0, 1, 0.f);
#else
        addF("pickup", "Pickup selector", 0, 1, 0.f);
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("midiGuitar", 1), "MIDI Guitar", false));
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("lowFirst", 1), "MIDI Guitar Low String First", false));
        addI("bendRange", "Pitch Bend Range (semitones)", 1, 24, 2);
        addF("slideTime", "Slide duration ms", 40.f, 320.f, 140.f);
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("strum", 1), "Strum Mode", false));
        addF("strumTime", "Strum duration ms", 10.f, 90.f, 32.f);
#endif
        addF("mute", "Palm mute", 0, 1, 0.f);
        addF("volume", "Guitar volume", 0, 1, .85f);
        addF("tone", "Guitar tone", 0, 1, 1.f);
        addI("handPos", "Fret hand position", 0, 20, 0);
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("capoOn", 1), "Capo", false));
        addI("capoFret", "Capo fret", 1, 12, 2);

        for (int s = 0; s < 6; ++s)
        {
            const juce::String id = "tune" + juce::String(s);
            const juce::String label = "String " + juce::String(6 - s) + " tuning";
            layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), label, -5, 5, 0));
        }

        // Configurable MIDI CC assignments (0 = Off, 1..119 = CC number)
        addI("ccHandPos", "CC Hand Position", 0, 119, 20);
        addI("ccMute", "CC Palm Mute", 0, 119, 1);
        addI("ccVolume", "CC Volume", 0, 119, 7);
        addI("ccTone", "CC Tone", 0, 119, 74);
#if TELECASTER_FACGCE
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID("stringIntent", 1),
            "Auto string intent", juce::StringArray{"Let ring", "Melody first"}, 0));
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID("strumRange", 1), "Strum strings",
            juce::StringArray{"All strings", "Strings 6-4", "Strings 5-3", "Strings 4-2", "Strings 3-1",
                              "Strings 6-3", "Strings 5-2", "Strings 4-1"}, 0));
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("mpe", 1), "MPE", false));
        addI("mpeBendRange", "MPE Member Bend Range (semitones)", 1, 96, 48);
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("mpeByString", 1), "MPE Per String", false));
#endif
        return layout;
    }

    struct UiEvent
    {
        enum class Kind : uint8_t { fretPluck, fretRelease, keyswitch, panic };
        Kind kind = Kind::panic;
        int a = 0;
        int b = 0;
        float vel = 0.8f;
    };

    juce::AudioProcessorValueTreeState state {*this, nullptr, "Guitar", parameters()};
#if !TELECASTER_FACGCE
    std::atomic<float>* pick = state.getRawParameterValue("pick");
#else
    std::atomic<float>* midiGuitar = state.getRawParameterValue("midiGuitar");
    std::atomic<float>* lowFirst = state.getRawParameterValue("lowFirst");
    std::atomic<float>* bendRange = state.getRawParameterValue("bendRange");
    std::atomic<float>* mpeEnabled = state.getRawParameterValue("mpe");
    std::atomic<float>* mpeBendRange = state.getRawParameterValue("mpeBendRange");
    std::atomic<float>* mpeByString = state.getRawParameterValue("mpeByString");
    std::atomic<float>* stringIntent = state.getRawParameterValue("stringIntent");
    bool guitarMode = false, lowStringFirst = false;
    bool mpeMode = false, mpeStringMode = false;
    FacetMpe mpe;
    juce::MidiBuffer screenMidi;
    std::atomic<float>* slideTime = state.getRawParameterValue("slideTime");
    float lastHostSlideMs = -1.f;
    std::atomic<float>* strumMode = state.getRawParameterValue("strum");
    std::atomic<float>* strumRange = state.getRawParameterValue("strumRange");
    std::atomic<float>* strumTime = state.getRawParameterValue("strumTime");
#endif
    std::atomic<float>* pickup = state.getRawParameterValue("pickup");
    std::atomic<float>* mute = state.getRawParameterValue("mute");
    std::atomic<float>* volume = state.getRawParameterValue("volume");
    std::atomic<float>* tone = state.getRawParameterValue("tone");
    std::atomic<float>* handPos = state.getRawParameterValue("handPos");
    std::atomic<float>* capoOn = state.getRawParameterValue("capoOn");
    std::atomic<float>* capoFret = state.getRawParameterValue("capoFret");
    std::array<std::atomic<float>*, 6> tuneParams{};
    std::atomic<float>* ccHandPos = state.getRawParameterValue("ccHandPos");
    std::atomic<float>* ccMute = state.getRawParameterValue("ccMute");
    std::atomic<float>* ccVolume = state.getRawParameterValue("ccVolume");
    std::atomic<float>* ccTone = state.getRawParameterValue("ccTone");

    // Lock-free MIDI CC -> APVTS sync slots (-1 = no pending update)
    std::atomic<float> pendingHandPos{-1.f};
    std::atomic<float> pendingMute{-1.f};
    std::atomic<float> pendingVolume{-1.f};
    std::atomic<float> pendingTone{-1.f};

    double sampleRateHz = 48000.0;
    double toneState = 0.0;
    double toneAlpha = 0;
    float lastTone = -1;
    juce::SmoothedValue<float> smoothVolume {0.85f};
    juce::SmoothedValue<float> smoothTone {1.0f};
    juce::SmoothedValue<float> smoothPickup {0.0f};

    juce::MidiKeyboardState keyboardState;
    AtomicFretboardState fretboardState;
    juce::AbstractFifo uiFifo {64};
    std::array<UiEvent, 64> uiQueue {};

    static int defaultOpenMidi(int s) noexcept
    {
#if TELECASTER_FACGCE
        return Telecaster::open[s];
#else
        return strings[s].midi;
#endif
    }

    void handleAsyncUpdate() override
    {
        auto applyNorm = [&](const char* id, std::atomic<float>& slot)
        {
            const float val = slot.exchange(-1.f, std::memory_order_relaxed);
            if (val >= 0.f)
                if (auto* p = state.getParameter(id))
                    p->setValueNotifyingHost(std::clamp(val, 0.f, 1.f));
        };
        applyNorm("handPos", pendingHandPos);
        applyNorm("mute", pendingMute);
        applyNorm("volume", pendingVolume);
        applyNorm("tone", pendingTone);
    }

    void pushUiEvent(const UiEvent& ev) noexcept
    {
        auto scope = uiFifo.write(1);
        if (scope.blockSize1 > 0)
            uiQueue[static_cast<size_t>(scope.startIndex1)] = ev;
    }

    void syncTuningsAndHandPos() noexcept
    {
        for (int s = 0; s < 6; ++s)
        {
            const int offset = static_cast<int>(std::lround(tuneParams[static_cast<size_t>(s)]->load(std::memory_order_relaxed)));
            guitar.setStringTuning(s, defaultOpenMidi(s) + offset);
        }
        const int pos = static_cast<int>(std::lround(handPos->load(std::memory_order_relaxed)));
        const int capo = capoOn->load(std::memory_order_relaxed) >= 0.5f
            ? std::clamp(static_cast<int>(std::lround(capoFret->load(std::memory_order_relaxed))), 1, 12)
            : 0;
        guitar.setCapo(capo);
#if TELECASTER_FACGCE
        guitar.setHandPosition(pos);
#else
        guitar.handPosition = pos;
#endif
    }

    void drainUiEvents() noexcept
    {
        const int ready = uiFifo.getNumReady();
        if (ready <= 0) return;
        auto scope = uiFifo.read(ready);
        auto handle = [&](const UiEvent& ev)
        {
            switch (ev.kind)
            {
                case UiEvent::Kind::fretPluck:
                {
                    if (ev.a < 0 || ev.a >= 6 || ev.b < guitar.currentCapo() || ev.b > 24) break;
                    const int note = guitar.stringOpenMidi(ev.a) + ev.b;
#if TELECASTER_FACGCE
                    if (mpeMode)
                        guitar.on(Telecaster::firstEditorChannel + ev.a, note, ev.vel, ev.a);
                    else if (guitar.isStrumming())
                        guitar.inputNote(ev.a + 2, note, ev.vel, false);
                    else
                        guitar.on(ev.a + 2, note, ev.vel);
#else
                    guitar.pluckString(ev.a, 16, note, ev.vel);
#endif
                    fretboardState.lastString.store(ev.a, std::memory_order_relaxed);
                    fretboardState.lastFret.store(ev.b, std::memory_order_relaxed);
                    fretboardState.lastNote.store(note, std::memory_order_relaxed);
                    break;
                }
                case UiEvent::Kind::fretRelease:
                {
                    if (ev.a < 0 || ev.a >= 6 || ev.b < guitar.currentCapo() || ev.b > 24) break;
                    const int note = guitar.stringOpenMidi(ev.a) + ev.b;
#if TELECASTER_FACGCE
                    guitar.off(mpeMode ? Telecaster::firstEditorChannel + ev.a : ev.a + 2, note, 0.f);
#else
                    guitar.off(16, note);
#endif
                    break;
                }
                case UiEvent::Kind::keyswitch:
                {
#if TELECASTER_FACGCE
                    if (legatoForKey(ev.a) >= 2)
                    {
                        const float ms = slideTime->load(std::memory_order_relaxed);
                        guitar.setLegatoMode(legatoForKey(ev.a), ms);
                    }
                    else
                    {
                        guitar.inputNote(1, ev.a, ev.vel, guitarMode, lowStringFirst);
                        guitar.off(1, ev.a, 0.f);
                    }
#endif
                    break;
                }
                case UiEvent::Kind::panic:
                {
                    for (int ch = 1; ch <= inputChannelCount; ++ch)
                        guitar.silence(ch);
#if TELECASTER_FACGCE
                    if (mpeMode) mpe.panic(guitar);
#endif
                    break;
                }
            }
        };
        for (int i = 0; i < scope.blockSize1; ++i)
            handle(uiQueue[static_cast<size_t>(scope.startIndex1 + i)]);
        for (int i = 0; i < scope.blockSize2; ++i)
            handle(uiQueue[static_cast<size_t>(scope.startIndex2 + i)]);
    }

    static constexpr int inputChannelCount =
#if TELECASTER_FACGCE
        Telecaster::lastInputChannel;
#else
        16;
#endif

    void publishPlayedNote(int string, int note) noexcept
    {
        if (string < 0) return;
        fretboardState.lastString.store(string, std::memory_order_relaxed);
        fretboardState.lastFret.store(note - guitar.stringOpenMidi(string), std::memory_order_relaxed);
        fretboardState.lastNote.store(note, std::memory_order_relaxed);
    }

#if TELECASTER_FACGCE
    void clearMpeKeyboardNotes(int channel)
    {
        if (channel == 1)
            for (int member = 2; member <= 16; ++member)
                keyboardState.processNextMidiEvent(juce::MidiMessage::allNotesOff(member));
        else
            keyboardState.processNextMidiEvent(juce::MidiMessage::allNotesOff(channel));
    }
#endif

    void publishFretboardTelemetry(float peak) noexcept
    {
        for (int s = 0; s < 6; ++s)
        {
            fretboardState.storeString(s, guitar.stringView(s));
            fretboardState.openMidi[static_cast<size_t>(s)].store(guitar.stringOpenMidi(s), std::memory_order_relaxed);
        }
#if TELECASTER_FACGCE
        fretboardState.articulation.store(guitar.activeArticulation(), std::memory_order_relaxed);
        fretboardState.legatoMode.store(guitar.activeLegatoMode(), std::memory_order_relaxed);
        fretboardState.handPosition.store(guitar.currentHandPosition(), std::memory_order_relaxed);
        fretboardState.slideMs.store(guitar.activeSlideMs(), std::memory_order_relaxed);
#else
        fretboardState.articulation.store(0, std::memory_order_relaxed);
        fretboardState.legatoMode.store(0, std::memory_order_relaxed);
        fretboardState.handPosition.store(guitar.handPosition, std::memory_order_relaxed);
        fretboardState.slideMs.store(0.f, std::memory_order_relaxed);
#endif
        fretboardState.capoFret.store(guitar.currentCapo(), std::memory_order_relaxed);
        fretboardState.outputPeak.store(peak, std::memory_order_relaxed);
    }

    static guitar_ui::GuitarModelInfo modelInfo()
    {
        guitar_ui::GuitarModelInfo info;
#if TELECASTER_FACGCE
        info.title = "SONFORM: Facet";
        info.subtitle = "MODAL BRIDGE ENGINE";
        info.tuningLabel = "F2 A2 C3 G3 C4 E4";
        info.isTelecaster = true;
        for (int s = 0; s < 6; ++s) info.openMidi[static_cast<size_t>(s)] = Telecaster::open[s];
        info.lowMidi = Telecaster::open[0];
        info.highMidi = Telecaster::open[5] + 24;
#else
        info.title = "STANDARD ELECTRIC GUITAR";
        info.subtitle = "WAVEGUIDE DI ENGINE";
        info.tuningLabel = "E2 A2 D3 G3 B3 E4";
        info.isTelecaster = false;
        for (int s = 0; s < 6; ++s) info.openMidi[static_cast<size_t>(s)] = strings[s].midi;
        info.lowMidi = strings[0].midi;
        info.highMidi = strings[5].midi + 24;
#endif
        return info;
    }

public:
    GuitarProcessor() : AudioProcessor(BusesProperties().withOutput("DI", juce::AudioChannelSet::stereo(), true))
    {
        for (int s = 0; s < 6; ++s)
        {
            tuneParams[static_cast<size_t>(s)] = state.getRawParameterValue("tune" + juce::String(s));
            fretboardState.openMidi[static_cast<size_t>(s)].store(defaultOpenMidi(s), std::memory_order_relaxed);
        }
    }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
#if TELECASTER_FACGCE
    bool supportsMPE() const override { return true; }
#endif
    double getTailLengthSeconds() const override { return .25; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void prepareToPlay(double rate, int) override
    {
        sampleRateHz = std::max(8000.0, rate);
        guitar.prepare(sampleRateHz);
#if TELECASTER_FACGCE
        screenMidi.ensureSize(2048);
        mpe.reset(static_cast<int>(mpeBendRange->load()));
#endif
        syncTuningsAndHandPos();
        smoothVolume.reset(sampleRateHz, 0.015);
        smoothTone.reset(sampleRateHz, 0.02);
        smoothPickup.reset(sampleRateHz, 0.02);
        toneState = 0.0;
        lastTone = -1;
    }
    void reset() override
    {
        guitar.reset();
#if TELECASTER_FACGCE
        mpe.panic(guitar);
#endif
        keyboardState.reset();
        toneState = 0.0;
        lastTone = -1;
        publishFretboardTelemetry(0.f);
    }
    void releaseResources() override { reset(); }
    bool isBusesLayoutSupported(const BusesLayout& layout) const override
    {
        auto out = layout.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    }
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals guard;
        syncTuningsAndHandPos();

        const float pickupVal = pickup->load();
        float muteVal = mute->load();
        float volVal = volume->load();
        float tonVal = tone->load();

#if TELECASTER_FACGCE
        guitar.selectString(fretboardState.selectedString.load(std::memory_order_relaxed));
        const bool newMpe = mpeEnabled->load() >= 0.5f;
        const bool newMpeStringMode = newMpe && mpeByString->load() >= 0.5f;
        const bool newMode = !newMpe && midiGuitar->load() >= 0.5f;
        const bool newLowFirst = lowFirst->load() >= 0.5f;
        const int newMpeRange = static_cast<int>(mpeBendRange->load());
        guitar.setBendRange(static_cast<int>(bendRange->load()));
        if (newMpe != mpeMode || newMpeStringMode != mpeStringMode || newMode != guitarMode
            || ((newMode || newMpeStringMode) && newLowFirst != lowStringFirst))
        {
            for (int ch = 1; ch <= inputChannelCount; ++ch)
            {
                guitar.silence(ch);
                guitar.pitchWheel(ch, 8192);
            }
            guitarMode = newMode;
            lowStringFirst = newLowFirst;
            if (newMpe || mpeMode)
                clearMpeKeyboardNotes(1);
            if (newMpe != mpeMode)
            {
                guitar.setMpeZoneExpression({});
                mpe.reset(newMpeRange);
            }
            mpeMode = newMpe;
            mpeStringMode = newMpeStringMode;
        }
        mpe.setMemberRange(guitar, newMpeRange);
        guitar.setMelodyFirst(!guitarMode && !mpeMode && stringIntent->load() >= .5f);
        guitar.setStrum(!guitarMode && !mpeMode && strumMode->load() >= 0.5f,
                        strumTime->load(), static_cast<int>(strumRange->load()));
        guitar.setMute(muteVal);
        const float hostSlideMs = slideTime->load(std::memory_order_relaxed);
        if (hostSlideMs != lastHostSlideMs && guitar.activeLegatoMode() >= 2)
            guitar.setLegatoMode(guitar.activeLegatoMode(), hostSlideMs);
        lastHostSlideMs = hostSlideMs;
#else
        guitar.pick = pick->load();
        guitar.pickup = pickupVal;
        guitar.mute = muteVal;
#endif
        smoothVolume.setTargetValue(volVal);
        smoothTone.setTargetValue(tonVal);
        smoothPickup.setTargetValue(pickupVal);

        drainUiEvents();
#if TELECASTER_FACGCE
        screenMidi.clear();
        if (mpeMode && audio.getNumSamples() > 0)
            keyboardState.processNextMidiBuffer(screenMidi, 0, audio.getNumSamples(), true);
        else
#endif
            keyboardState.processNextMidiBuffer(midi, 0, audio.getNumSamples(), audio.getNumSamples() > 0);

        const int mapHand = static_cast<int>(std::lround(ccHandPos->load(std::memory_order_relaxed)));
        const int mapMute = static_cast<int>(std::lround(ccMute->load(std::memory_order_relaxed)));
        const int mapVol  = static_cast<int>(std::lround(ccVolume->load(std::memory_order_relaxed)));
        const int mapTone = static_cast<int>(std::lround(ccTone->load(std::memory_order_relaxed)));

        int cursor = 0;
        float peak = 0.f;

        auto render = [&](int end)
        {
            for (; cursor < end; ++cursor)
            {
#if TELECASTER_FACGCE
                const double x = guitar.tick(smoothPickup.getNextValue());
#else
                const double x = guitar.tick();
#endif
                const float vol = smoothVolume.getNextValue();
                const float ton = smoothTone.getNextValue();
                if (ton != lastTone)
                {
                    const double cutoff = 650.0 * std::pow(21.5, static_cast<double>(ton));
                    toneAlpha = 1.0 - std::exp(-6.283185307179586 * std::min(cutoff, sampleRateHz * 0.44) / sampleRateHz);
                    lastTone = ton;
                }
                toneState += toneAlpha * (x - toneState);
                const float out = static_cast<float>(toneState) * vol;

                peak = std::max(peak, std::abs(out));
                for (int ch = 0; ch < audio.getNumChannels(); ++ch)
                    audio.setSample(ch, cursor, out);
            }
        };

        bool ccTriggered = false;
#if TELECASTER_FACGCE
        auto screenEvent = screenMidi.begin();
        const auto screenEnd = screenMidi.end();
        auto playScreenUntil = [&](int end)
        {
            while (screenEvent != screenEnd && (*screenEvent).samplePosition <= end)
            {
                const auto event = *screenEvent++;
                render(event.samplePosition);
                const auto msg = event.getMessage();
                const int note = msg.getNoteNumber();
                if (msg.isNoteOn() && (note >= 36 || legatoForKey(note) >= 0 || (note >= 23 && note <= 28)))
                    publishPlayedNote(guitar.on(1, note, msg.getFloatVelocity(), -1), note);
                else if (msg.isNoteOff())
                    guitar.off(1, note, msg.getFloatVelocity());
            }
        };
#endif
        for (const auto meta : midi)
        {
#if TELECASTER_FACGCE
            playScreenUntil(meta.samplePosition - 1);
#endif
            render(juce::jlimit(0, audio.getNumSamples(), meta.samplePosition));
            if (meta.numBytes > 3) continue;
            const auto msg = meta.getMessage();
            const int ch = msg.getChannel();
#if TELECASTER_FACGCE
            if (mpeMode)
            {
                if (msg.isNoteOn() || msg.isNoteOff())
                {
                    const int note = msg.getNoteNumber();
                    if (msg.isNoteOff())
                        keyboardState.processNextMidiEvent(msg);
                    if (mpe.isMember(ch) && (!mpeStringMode || ch <= 7) && note >= 36 && legatoForKey(note) < 0)
                    {
                        const int target = mpeStringMode ? midiGuitarString(ch - 1, lowStringFirst) : -1;
                        if (msg.isNoteOn())
                        {
                            const int string = mpe.noteOn(guitar, msg, target);
                            if (string >= 0)
                                keyboardState.processNextMidiEvent(msg);
                            publishPlayedNote(string, note);
                        }
                        else
                            mpe.noteOff(guitar, msg);
                    }
                    else if (ch == 1 && msg.isNoteOn() && (legatoForKey(note) >= 0 || (note >= 23 && note <= 28)))
                        guitar.on(1, note, msg.getFloatVelocity(), -1);
                    continue;
                }
                const auto result = mpe.handleExpression(guitar, msg);
                if (result == FacetMpe::MessageResult::notesCleared)
                    clearMpeKeyboardNotes(ch);
                if (result != FacetMpe::MessageResult::passThrough) continue;
            }
#endif
            if (msg.isAllSoundOff()) guitar.silence(ch);
            else if (msg.isAllNotesOff()) guitar.off(ch, -1);
            else if (msg.isController())
            {
                const int cc = msg.getControllerNumber();
                const int val = msg.getControllerValue();
                const float norm = static_cast<float>(val) / 127.f;
                fretboardState.lastCcNum.store(cc, std::memory_order_relaxed);
                fretboardState.lastCcVal.store(val, std::memory_order_relaxed);

                if (mapHand > 0 && cc == mapHand)
                {
                    const int pos = std::clamp(static_cast<int>(std::lround(norm * 20.f)), 0, 20);
#if TELECASTER_FACGCE
                    guitar.setHandPosition(pos);
#else
                    guitar.handPosition = pos;
#endif
                    pendingHandPos.store(static_cast<float>(pos) / 20.f, std::memory_order_relaxed);
                    ccTriggered = true;
                }
                if (mapMute > 0 && cc == mapMute)
                {
#if TELECASTER_FACGCE
                    guitar.setMute(norm);
#else
                    guitar.mute = norm;
#endif
                    pendingMute.store(norm, std::memory_order_relaxed);
                    ccTriggered = true;
                }
                if (mapVol > 0 && cc == mapVol)
                {
                    smoothVolume.setTargetValue(norm);
                    pendingVolume.store(norm, std::memory_order_relaxed);
                    ccTriggered = true;
                }
                if (mapTone > 0 && cc == mapTone)
                {
                    smoothTone.setTargetValue(norm);
                    pendingTone.store(norm, std::memory_order_relaxed);
                    ccTriggered = true;
                }
            }
            else if (msg.isNoteOn())
            {
#if TELECASTER_FACGCE
                if (msg.getNoteNumber() >= 29 && msg.getNoteNumber() <= 35)
                    fretboardState.selectedString.store(msg.getNoteNumber() - 30, std::memory_order_relaxed);
                const int s = guitar.inputNote(ch, msg.getNoteNumber(), msg.getFloatVelocity(), guitarMode, lowStringFirst);
#else
                const int s = guitar.on(ch, msg.getNoteNumber(), msg.getFloatVelocity());
#endif
                publishPlayedNote(s, msg.getNoteNumber());
            }
            else if (msg.isNoteOff())
            {
#if TELECASTER_FACGCE
                guitar.off(ch, msg.getNoteNumber(), msg.getFloatVelocity());
#else
                guitar.off(ch, msg.getNoteNumber());
#endif
            }
            else if (msg.isPitchWheel()) guitar.pitchWheel(ch, msg.getPitchWheelValue());

        }
#if TELECASTER_FACGCE
        playScreenUntil(audio.getNumSamples());
#endif
        render(audio.getNumSamples());
        if (ccTriggered) triggerAsyncUpdate();
        publishFretboardTelemetry(peak);
        midi.clear();
    }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override
    {
        return new guitar_ui::GuitarEditor(
            *this, state, keyboardState, fretboardState, modelInfo(),
            [this](int s, int f, float vel) { pushUiEvent({UiEvent::Kind::fretPluck, s, f, vel}); },
            [this](int s, int f) { pushUiEvent({UiEvent::Kind::fretRelease, s, f, 0.f}); },
            [this](int ks, float vel)
            {
                if (ks >= 29 && ks <= 35)
                    fretboardState.selectedString.store(ks - 30, std::memory_order_relaxed);
                else
                    pushUiEvent({UiEvent::Kind::keyswitch, ks, 0, vel});
            },
            [this] { keyboardState.allNotesOff(0); pushUiEvent({UiEvent::Kind::panic, 0, 0, 0.f}); });
    }
    void getStateInformation(juce::MemoryBlock& data) override
    {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, data);
    }
    void setStateInformation(const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary(data, size))
            if (xml->hasTagName(state.state.getType()))
            {
                auto restored = juce::ValueTree::fromXml(*xml);
                auto backfill = [&](const char* id)
                {
                    if (restored.getChildWithProperty("id", id).isValid()) return;
                    const auto* parameter = state.getParameter(id);
                    juce::ValueTree value("PARAM");
                    value.setProperty("id", id, nullptr);
                    value.setProperty("value", parameter->convertFrom0to1(parameter->getDefaultValue()), nullptr);
                    restored.appendChild(value, nullptr);
                };
                for (const auto* id : {"capoOn", "capoFret"})
                    backfill(id);
#if TELECASTER_FACGCE
                for (const auto* id : {"strum", "strumTime", "stringIntent", "strumRange", "mpe", "mpeBendRange", "mpeByString"})
                    backfill(id);
#endif
                state.replaceState(restored);
            }
    }
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GuitarProcessor(); }
