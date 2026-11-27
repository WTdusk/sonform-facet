#include <juce_audio_utils/juce_audio_utils.h>
#include "GuitarEditor.h"
#include "FacetMpe.h"
#include <iostream>
#include <chrono>

template<class T>
static T* findControl(juce::Component& parent, const juce::String& name)
{
    for (auto* child : parent.getChildren())
    {
        if (auto* match = dynamic_cast<T*>(child))
        {
            if constexpr (std::is_same_v<T, juce::ComboBox>)
            {
                if (match->getItemText(0) == name) return match;
            }
            else if (match->getButtonText() == name) return match;
        }
        if (auto* match = findControl<T>(*child, name)) return match;
    }
    return nullptr;
}

static bool checkMpeRouting()
{
    Telecaster guitar;
    guitar.prepare(48000);
    FacetMpe mpe;
    mpe.reset(48);
    auto send = [&](const juce::MidiMessage& msg) { mpe.handleExpression(guitar, msg); };
    auto bend = [&](int string, double expected)
    {
        return std::abs(guitar.stringView(string).bendSemitones - expected) < .01;
    };
    auto cc = [&](int ch, int controller, int value)
    {
        send(juce::MidiMessage::controllerEvent(ch, controller, value));
    };
    auto rpn = [&](int ch, int parameter, int value)
    {
        cc(ch, 101, 0);
        cc(ch, 100, parameter);
        cc(ch, 6, value);
    };

    cc(1, 64, 127);
    send(juce::MidiMessage::pitchWheel(16, 9216));
    const int low = mpe.noteOn(guitar, juce::MidiMessage::noteOn(16, 41, .8f));
    const int high = mpe.noteOn(guitar, juce::MidiMessage::noteOn(2, 64, .8f));
    if (low != 0 || high != 5 || !bend(low, 6) || !bend(high, 0)) return false;
    rpn(2, 0, 12);
    if (!bend(low, 1.5) || !bend(high, 0)) return false;
    mpe.noteOff(guitar, juce::MidiMessage::noteOff(16, 41));
    send(juce::MidiMessage::pitchWheel(16, 8192));
    if (!guitar.stringView(low).held || !bend(low, 1.5)) return false;
    const int next = mpe.noteOn(guitar, juce::MidiMessage::noteOn(16, 45, .8f));
    if (next != 1 || !bend(next, 0)) return false;
    send(juce::MidiMessage::pitchWheel(1, 16383));
    if (!bend(low, 3.5) || !bend(high, 2) || !bend(next, 2)) return false;
    cc(1, 64, 0);
    if (guitar.stringView(low).held || !guitar.stringView(next).held) return false;
    rpn(1, 6, 4);
    if (mpe.isMember(16) || !mpe.isMember(5) || guitar.stringView(next).activeFret >= 0) return false;
    send(juce::MidiMessage::pitchWheel(2, 9216));
    const int restarted = mpe.noteOn(guitar, juce::MidiMessage::noteOn(2, 41, .8f));
    if (restarted != 0 || !bend(restarted, 6)) return false;

    // A late Note Off for a replaced fret must leave the new note sounding.
    const int higherFret = mpe.noteOn(guitar, juce::MidiMessage::noteOn(2, 43, .8f), 0);
    mpe.noteOff(guitar, juce::MidiMessage::noteOff(2, 41));
    if (higherFret != 0 || !guitar.stringView(0).held || guitar.stringView(0).activeFret != 2) return false;
    cc(1, 64, 127);
    cc(1, 123, 0);
    if (!guitar.stringView(0).held || !bend(0, 6)) return false;
    cc(1, 64, 0);
    if (guitar.stringView(0).held) return false;
    cc(1, 120, 0);
    if (guitar.stringView(0).activeFret >= 0) return false;
    if (mpe.noteOn(guitar, juce::MidiMessage::noteOn(2, 41, .8f), 0) != 0 || !bend(0, 6)) return false;

    // Six playable strings must stay independent even with aggressive hand-position scoring.
    mpe.panic(guitar);
    mpe.reset(48);
    guitar.setHandPosition(20);
    for (int s = 0; s < 6; ++s)
        mpe.noteOn(guitar, juce::MidiMessage::noteOn(s + 8, 64, .8f));
    for (int s = 0; s < 6; ++s)
        if (!guitar.stringView(s).held) return false;
    return true;
}

static bool checkMpeProcessor(juce::AudioProcessor& processor, juce::TextButton& mpeMode)
{
    using Message = juce::MidiMessage;
    auto render = [&](int changedChannel, bool applyPressure, int timbre)
    {
        processor.reset();
        juce::AudioBuffer<float> audio(2, 2048);
        juce::MidiBuffer midi;
        midi.addEvent(Message::noteOn(16, 41, .8f), 32);
        if (applyPressure) midi.addEvent(Message::channelPressureChange(changedChannel, 127), 192);
        if (timbre >= 0) midi.addEvent(Message::controllerEvent(changedChannel, 74, timbre), 192);
        processor.processBlock(audio, midi);
        return audio;
    };
    auto difference = [](const auto& a, const auto& b, int start, int end)
    {
        float max = 0;
        for (int i = start; i < end; ++i)
            max = std::max(max, std::abs(a.getSample(0, i) - b.getSample(0, i)));
        return max;
    };

    if (!processor.supportsMPE() || mpeMode.getToggleState()) return false;
    mpeMode.setToggleState(true, juce::sendNotificationSync);
    if (mpeMode.getButtonText() != "MPE: ON") return false;
    const auto dry = render(16, false, -1);
    const auto pressure = render(16, true, -1);
    const auto timbre = render(16, false, 0);
    const auto other = render(2, true, 0);
    const auto global = render(1, true, 0);
    if (dry.getMagnitude(0, 32) != 0 || dry.getMagnitude(32, 2016) == 0
        || difference(dry, pressure, 0, 192) != 0 || difference(dry, pressure, 192, 2048) < .00001f
        || difference(dry, timbre, 192, 2048) < .00001f || difference(dry, global, 192, 2048) < .00001f
        || difference(dry, other, 0, 2048) != 0)
        return false;

    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    std::unique_ptr<juce::AudioProcessor> restored(createPluginFilter());
    restored->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    bool enabled = false;
    for (auto* param : restored->getParameters())
        if (auto* id = dynamic_cast<juce::AudioProcessorParameterWithID*>(param); id && id->paramID == "mpe")
            enabled = param->getValue() == 1;
    mpeMode.setToggleState(false, juce::sendNotificationSync);
    processor.reset();
    return enabled;
}

static bool checkMpePerString(juce::AudioProcessor& processor, juce::TextButton& mpeMode,
                              guitar_ui::SettingsSubpage& settings)
{
    auto* fixed = findControl<juce::TextButton>(settings, "MPE Per String");
    auto* order = findControl<juce::TextButton>(settings, "Ch 1 = low string");
    if (!fixed || !order || fixed->isVisible() || fixed->getToggleState()) return false;

    auto plays = [&](int channel, int note)
    {
        processor.reset();
        juce::AudioBuffer<float> audio(2, 256);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(channel, note, .8f), 0);
        processor.processBlock(audio, midi);
        return audio.getMagnitude(0, audio.getNumSamples()) > .00001f;
    };
    auto syncUi = [&] { settings.syncState(FretboardSnapshot{}, 0, 0); };
    mpeMode.setToggleState(true, juce::sendNotificationSync);
    syncUi();
    if (!fixed->isVisible() || order->isEnabled() || !plays(8, 41)) return false;
    fixed->setToggleState(true, juce::sendNotificationSync);
    syncUi();
    if (!order->isEnabled() || order->getButtonText() != "Ch 2 = low string"
        || !plays(2, 88) || plays(2, 41) || !plays(7, 41) || plays(8, 41)) return false;

    juce::AudioBuffer<float> beforeSwitch(2, 256);
    juce::MidiBuffer pedal;
    pedal.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0);
    pedal.addEvent(juce::MidiMessage::noteOn(2, 88, .8f), 0);
    processor.processBlock(beforeSwitch, pedal);
    if (beforeSwitch.getMagnitude(0, 256) <= .00001f) return false;
    order->setToggleState(true, juce::sendNotificationSync);
    juce::AudioBuffer<float> afterSwitch(2, 256);
    juce::MidiBuffer empty;
    processor.processBlock(afterSwitch, empty);
    if (afterSwitch.getMagnitude(192, 64) > .00001f) return false;

    // A pedal pressed before the order change must still sustain new notes.
    juce::AudioBuffer<float> sustained(2, 4096), held(2, 4096);
    juce::MidiBuffer phrase;
    phrase.addEvent(juce::MidiMessage::noteOn(2, 41, .8f), 0);
    phrase.addEvent(juce::MidiMessage::noteOff(2, 41), 64);
    processor.processBlock(sustained, phrase);
    processor.reset();
    phrase.addEvent(juce::MidiMessage::noteOn(2, 41, .8f), 0);
    processor.processBlock(held, phrase);
    if (held.getMagnitude(2048, 2048) <= .00001f
        || std::abs(sustained.getMagnitude(2048, 2048) - held.getMagnitude(2048, 2048)) > .00001f)
        return false;
    if (!plays(2, 41) || plays(2, 88) || !plays(7, 88)) return false;

    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    std::unique_ptr<juce::AudioProcessor> restored(createPluginFilter());
    restored->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    juce::AudioProcessorParameter* fixedParameter = nullptr;
    for (auto* param : restored->getParameters())
        if (auto* id = dynamic_cast<juce::AudioProcessorParameterWithID*>(param); id && id->paramID == "mpeByString")
            fixedParameter = param;
    if (!fixedParameter || fixedParameter->getValue() != 1) return false;

    auto xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
    if (!xml) return false;
    auto legacyState = juce::ValueTree::fromXml(*xml);
    legacyState.removeChild(legacyState.getChildWithProperty("id", "mpeByString"), nullptr);
    juce::AudioProcessor::copyXmlToBinary(*legacyState.createXml(), saved);
    restored->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    if (fixedParameter->getValue() != 0) return false;

    order->setToggleState(false, juce::sendNotificationSync);
    fixed->setToggleState(false, juce::sendNotificationSync);
    const bool autoRestored = plays(8, 41);
    mpeMode.setToggleState(false, juce::sendNotificationSync);
    processor.reset();
    syncUi();
    return autoRestored && !fixed->isVisible();
}

static bool checkCapo(juce::AudioProcessor& processor, juce::AudioProcessorEditor& editor)
{
    auto* capoBtn = findControl<juce::TextButton>(editor, "Capo: OFF");
    if (!capoBtn || capoBtn->getParentComponent() != &editor || !capoBtn->isVisible()
        || capoBtn->getBounds().isEmpty() || capoBtn->getToggleState())
        return false;

    auto plays = [&](int note)
    {
        processor.reset();
        juce::AudioBuffer<float> audio(2, 256);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, note, .8f), 0);
        processor.processBlock(audio, midi);
        return audio.getMagnitude(0, audio.getNumSamples()) > .00001f;
    };

    if (!plays(41)) return false;
    capoBtn->setToggleState(true, juce::sendNotificationSync);
    if (capoBtn->getButtonText() != "Capo: F2") return false;
    if (plays(41) || !plays(43)) return false;

    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    std::unique_ptr<juce::AudioProcessor> restored(createPluginFilter());
    restored->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    juce::AudioProcessorParameter* capoOnParam = nullptr;
    for (auto* param : restored->getParameters())
        if (auto* id = dynamic_cast<juce::AudioProcessorParameterWithID*>(param); id && id->paramID == "capoOn")
            capoOnParam = param;
    if (!capoOnParam || capoOnParam->getValue() != 1.f) return false;

    auto xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
    if (!xml) return false;
    auto legacyState = juce::ValueTree::fromXml(*xml);
    legacyState.removeChild(legacyState.getChildWithProperty("id", "capoOn"), nullptr);
    legacyState.removeChild(legacyState.getChildWithProperty("id", "capoFret"), nullptr);
    juce::AudioProcessor::copyXmlToBinary(*legacyState.createXml(), saved);
    restored->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    if (capoOnParam->getValue() != 0.f) return false;

    capoBtn->setToggleState(false, juce::sendNotificationSync);
    const bool restoredOff = capoBtn->getButtonText() == "Capo: OFF" && plays(41);
    processor.reset();
    return restoredOff;
}

// Measure complete processor callbacks, including event dispatch, voicing and output filters.
static void benchmark(double rate, int block, bool strum)
{
    using Clock = std::chrono::steady_clock;
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    for (auto* param : p->getParameters())
        if (auto* id = dynamic_cast<juce::AudioProcessorParameterWithID*>(param))
        {
            if (id->paramID == "strum") param->setValueNotifyingHost(strum ? 1.f : 0.f);
            if (id->paramID == "pickup") param->setValueNotifyingHost(.5f);
        }
    p->prepareToPlay(rate, block);
    juce::AudioBuffer<float> audio(2, block);
    juce::MidiBuffer midi;
    midi.ensureSize(512);
    std::vector<double> times;
    const int frames = static_cast<int>(rate * 4);
    const int step = static_cast<int>(rate * .06);
    const int open[] = {41, 45, 48, 55, 60, 64};
    int next = 0, beat = 0;
    for (int start = 0; start < frames; start += block)
    {
        midi.clear();
        if (next < start + block)
        {
            const int at = next - start;
            if (beat == 0 && !strum)
                midi.addEvent(juce::MidiMessage::noteOn(1, 25, .6f), at);
            if (!strum || beat == 0)
                for (int s = 0; s < 6; ++s)
                    midi.addEvent(juce::MidiMessage::noteOn(s + 2, open[s] + (beat % 2 ? 8 : 5), .8f), at);
            if (strum) midi.addEvent(juce::MidiMessage::noteOn(1, 21 + beat % 2, .85f), at);
            ++beat;
            next += step;
        }
        const auto before = Clock::now();
        p->processBlock(audio, midi);
        const double us = std::chrono::duration<double, std::micro>(Clock::now() - before).count();
        if (start >= rate * .25) times.push_back(us);
    }
    std::sort(times.begin(), times.end());
    const double deadline = 1e6 * block / rate;
    std::cout << rate << "," << block << "," << (strum ? "strum" : "slides") << ","
              << deadline << "," << times[times.size() / 2] << "," << times[times.size() * 99 / 100]
              << "," << times.back() << "," << (times.end() - std::upper_bound(times.begin(), times.end(), deadline)) << "\n";
    p->releaseResources();
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc == 2 && juce::String(argv[1]) == "--benchmark")
    {
        std::cout << "rate,block,phrase,deadline_us,median_us,p99_us,max_us,overruns\n";
        for (double rate : {48000., 96000.})
            for (int block : {64, 128})
                for (bool strum : {false, true}) benchmark(rate, block, strum);
        return 0;
    }
    std::unique_ptr<juce::AudioProcessor> processor(createPluginFilter());
    processor->prepareToPlay(48000, 64);
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditorAndMakeActive());
    if (processor->getName() != "SONFORM: Facet") return 1;
    if (argc == 3 && juce::String(argv[1]) == "--preview")
    {
        auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, 2.f);
        juce::FileOutputStream output(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]));
        if (!output.openedOk() || !output.setPosition(0) || output.truncate().failed()) return 1;
        return juce::PNGImageFormat().writeImageToStream(image, output) ? 0 : 1;
    }
    auto* mode = findControl<juce::TextButton>(*editor, "MIDI Guitar: OFF");
    auto* mpeMode = findControl<juce::TextButton>(*editor, "MPE: OFF");
    auto* menu = findControl<juce::ComboBox>(*editor, "Auto string");
    if (!mode || mode->getParentComponent() != editor.get() || !mode->isVisible()
        || mode->getBounds().isEmpty() || !menu) return 1;
    if (!mpeMode || !mpeMode->isVisible() || mpeMode->getBounds().isEmpty()
        || !checkMpeRouting() || !checkMpeProcessor(*processor, *mpeMode))
    {
        std::cerr << "MPE routing, expression or state failed\n";
        return 1;
    }
    auto* settings = menu->findParentComponentOfClass<guitar_ui::SettingsSubpage>();
    if (!settings) return 1;
    if (!checkMpePerString(*processor, *mpeMode, *settings))
    {
        std::cerr << "MPE fixed-string routing, editor or state failed\n";
        return 1;
    }
    if (!checkCapo(*processor, *editor))
    {
        std::cerr << "Capo routing, editor or state failed\n";
        return 1;
    }
    auto* range = findControl<juce::ComboBox>(*settings, "All strings");
    auto* strum = findControl<juce::TextButton>(*settings, "Strum mode");
    if (!range || !strum || range->getNumItems() != 8 || range->getBounds().isEmpty()) return 1;
    strum->setToggleState(true, juce::sendNotificationSync);
    settings->syncState(FretboardSnapshot{}, 0, 0);
    if (!range->isEnabled()) return 1;
    range->setSelectedId(7, juce::sendNotificationSync);
    bool rangeApplied = false;
    for (auto* param : processor->getParameters())
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(param); choice && choice->paramID == "strumRange")
            rangeApplied = choice->getIndex() == 6;
    if (!rangeApplied) return 1;
    strum->setToggleState(false, juce::sendNotificationSync);
    settings->syncState(FretboardSnapshot{}, 0, 0);
    if (range->isEnabled()) return 1;

    // Deliver a stale timer frame between the actual menu edit and its asynchronous callback.
    menu->setSelectedId(7, juce::sendNotificationAsync);
    settings->syncState(FretboardSnapshot{}, 0, 0);
    int result = 1;
    juce::MessageManager::callAsync([&]
    {
        if (menu->getSelectedId() == 7)
        {
            juce::AudioBuffer<float> audio(2, 64);
            juce::MidiBuffer midi;
            // F2 is playable automatically, but out of range on the selected high E string.
            midi.addEvent(juce::MidiMessage::noteOn(1, 41, 0.8f), 0);
            processor->processBlock(audio, midi);
            const bool locked = audio.getMagnitude(0, 64) == 0.f;
            midi.addEvent(juce::MidiMessage::noteOn(1, 29, 1.f), 0);
            midi.addEvent(juce::MidiMessage::noteOn(1, 41, .8f), 1);
            processor->processBlock(audio, midi);
            const bool unlocked = audio.getMagnitude(0, 64) > 0.f;
            mode->setToggleState(true, juce::sendNotificationSync);
            settings->syncState(FretboardSnapshot{}, 0, 0);
            result = locked && unlocked && !menu->isEnabled() && mode->getButtonText() == "MIDI Guitar: ON" ? 0 : 1;
        }
        juce::MessageManager::getInstance()->stopDispatchLoop();
    });
    juce::MessageManager::getInstance()->runDispatchLoop();
    if (result) std::cerr << "String selection or MIDI Guitar control failed\n";
    return result;
}
