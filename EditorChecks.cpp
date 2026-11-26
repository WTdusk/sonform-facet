#include <juce_audio_utils/juce_audio_utils.h>
#include "GuitarEditor.h"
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
    auto* menu = findControl<juce::ComboBox>(*editor, "Auto string");
    if (!mode || mode->getParentComponent() != editor.get() || !mode->isVisible()
        || mode->getBounds().isEmpty() || !menu) return 1;
    auto* settings = menu->findParentComponentOfClass<guitar_ui::SettingsSubpage>();
    if (!settings) return 1;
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
