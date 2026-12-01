#include "FacetEngine.h"
#include <iostream>
#include <stdexcept>

static void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}
static void checkFacetRouting()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    for (int s = 0; s < 6; ++s)
    {
        guitar.inputNote(1, 30 + s, .8f, false);
        const int open = guitar.stringOpenMidi(s);
        require(guitar.selectedString() == s, "String keyswitch");
        require(guitar.inputNote(1, open, .8f, false) == s, "Locked string");
        require(guitar.inputNote(1, open + 25, .8f, false) == -1, "Locked range");
        guitar.inputNote(1, open + 3, .8f, false);
        guitar.off(1, open + 3);
        require(guitar.stringView(s).activeFret == 0, "Locked pull-off");
        guitar.off(1, open);
    }
    guitar.inputNote(1, 29, .8f, false);
    require(guitar.selectedString() == -1, "Auto keyswitch");
    for (int ch = 1; ch <= 6; ++ch)
        require(guitar.inputNote(ch, 64, .8f, true) == 6 - ch, "MIDI guitar channel");
    guitar.pitchWheel(1, 16383);
    guitar.off(2, 64);
    require(guitar.stringView(5).bendSemitones > 1.9f && guitar.stringView(4).bendSemitones == 0,
            "Independent pitch bend");
    require(guitar.stringView(5).held && !guitar.stringView(4).held, "Independent release");
    guitar.setBendRange(24);
    require(std::abs(guitar.stringView(5).bendSemitones - 24.f) < .001f, "Held bend range change");
    guitar.pitchWheel(1, 0);
    require(std::abs(guitar.stringView(5).bendSemitones + 24.f) < .001f, "Downward bend");
    guitar.pitchWheel(1, 8192);
    require(guitar.stringView(5).bendSemitones == 0, "Wheel centre");
    for (int ch = 1; ch <= 6; ++ch)
        require(guitar.inputNote(ch, 64, .8f, true, true) == ch - 1, "Low string first");
    guitar.setStringTuning(0, 38);
    require(guitar.inputNote(1, 38, .8f, true, true) == 0, "Retuned open string");
    require(guitar.inputNote(1, 62, .8f, true, true) == 0, "Retuned fret 24");
    require(guitar.inputNote(1, 63, .8f, true, true) == -1, "Retuned range limit");
    require(guitar.inputNote(7, 64, .8f, true) == -1, "Unmapped channel");

    FacetEngine doubled;
    doubled.prepare(48000);
    for (int s = 4; s <= 5; ++s)
    {
        doubled.inputNote(1, 30 + s, .8f, false);
        doubled.inputNote(1, doubled.stringOpenMidi(s), .8f, false);
        doubled.inputNote(1, 67, .8f, false);
    }
    doubled.off(1, 67);
    for (int s = 4; s <= 5; ++s)
        require(doubled.stringView(s).held && doubled.stringView(s).activeFret == 0,
                "Shared note-off must pull both locked strings back to their open notes");

    FacetEngine retuned;
    retuned.prepare(48000);
    retuned.inputNote(7, 64, .8f, false);
    retuned.inputNote(7, 67, .8f, false);
    retuned.setStringTuning(5, 62);
    retuned.off(7, 67);
    require(retuned.stringView(5).held && retuned.stringView(5).activeFret == 2,
            "Pull-off after retuning must return to the held MIDI pitch");
    retuned.setStringTuning(5, 65);
    require(!retuned.stringView(5).held && retuned.stringView(5).pressedMask == 0,
            "Retuning beyond a held note must release it");
}
static void checkFacetStrum()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    guitar.setStrum(true, 30.f);
    // Deliberately enter the notes out of order. The default chord maps to six open strings.
    for (int pitch : {64, 48, 60, 41, 55, 45})
        guitar.inputNote(1, pitch, .85f, false);
    for (int i = 0; i < 64; ++i)
        require(guitar.tick() == 0.f, "Chord input must be silent before the stroke");
    guitar.inputNote(1, strumDownNote, .9f, false);
    for (int sample = 0; sample <= 1440; ++sample)
    {
        guitar.tick();
        for (int s = 0; s < 6; ++s)
            require(guitar.stringView(s).activeFret == (sample >= s * 288 ? 0 : -1),
                    "Downstroke order or spacing");
    }
    guitar.reset();
    guitar.setStrum(true, 20.f);
    guitar.inputNote(1, 41, .85f, false);
    guitar.inputNote(1, 64, .85f, false);
    guitar.inputNote(5, 57, .85f, false); // G string, second fret.
    guitar.inputNote(1, strumUpNote, .9f, false);
    guitar.tick();
    require(guitar.stringView(5).activeFret == 0 && guitar.stringView(3).activeFret == -1, "Upstroke starts at high E");
    guitar.off(1, 41);
    for (int i = 0; i < 960; ++i) guitar.tick();
    require(guitar.stringView(3).activeFret == 2 && guitar.stringView(0).activeFret == -1,
            "Dedicated voicing and cancellation of released notes");
    guitar.off(5, -1);
    require(!guitar.stringView(3).held, "All Notes Off releases chord tones");
    guitar.silence(1);
    guitar.inputNote(1, strumDownNote, .9f, false);
    guitar.tick();
    require(!guitar.stringView(5).held && !guitar.stringView(3).held, "All Sound Off clears the chord");
    guitar.setStrum(false, 32.f);
    require(guitar.inputNote(1, 41, .85f, false) == 0 && guitar.stringView(0).held, "Normal picking after Strum");
}

static void checkPartialStrokesAndTransitions()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    for (int key = 0; key < 14; ++key)
    {
        guitar.reset();
        guitar.setStrum(true, 30.f);
        for (int s = 0; s < 6; ++s)
            guitar.inputNote(s + 2, guitar.stringOpenMidi(s), .8f, false);
        guitar.inputNote(1, key, .8f, false);
        const int first = (key / 2) % 4;
        const int last = first + (key < 8 ? 2 : 3);
        for (int sample = 0; sample <= 864; ++sample)
        {
            guitar.tick();
            for (int s = 0; s < 6; ++s)
            {
                const int distance = key % 2 ? last - s : s - first;
                require(guitar.stringView(s).held == (s >= first && s <= last && sample >= distance * 288),
                        "Partial stroke range and physical spacing");
            }
        }
    }
    guitar.setStrum(true, 30.f, 1); // 6..4, while the previous high strings ring.
    guitar.inputNote(1, strumDownNote, .8f, false);
    for (int i = 0; i < 600; ++i) guitar.tick();
    require(guitar.stringView(5).held && guitar.stringView(0).held, "Earlier high string rings across low stroke");
    guitar.reset();
    guitar.setStrum(true, 30.f, 6); // 5..2
    for (int s = 0; s < 6; ++s)
        guitar.inputNote(s + 2, guitar.stringOpenMidi(s), .8f, false);
    guitar.inputNote(1, strumUpNote, .8f, false);
    guitar.tick();
    require(guitar.stringView(4).held && !guitar.stringView(5).held, "Selected range starts on string two");
    for (int i = 0; i < 1500; ++i) guitar.tick();
    require(guitar.stringView(1).held && !guitar.stringView(0).held, "Selected range ends on string five");
    guitar.inputNote(1, 0, .8f, false);
    guitar.tick();
    require(guitar.stringView(0).held, "Explicit stroke key overrides selected range");
    guitar.setStrum(false, 30.f);
    guitar.reset();
    guitar.inputNote(2, 41, .8f, false);
    guitar.inputNote(7, 69, .8f, false);
    guitar.inputNote(7, 71, .8f, false);
    guitar.inputNote(7, 20, .8f, false);
    guitar.inputNote(7, 73, .8f, false);
    require(guitar.stringView(5).slideFromFret == 7, "One-shot slide from fret seven");
    for (int i = 0; i < 8000; ++i) guitar.tick();
    guitar.off(7, 73);
    require(guitar.stringView(5).activeFret == 7 && guitar.stringView(5).slideFromFret == -1
            && guitar.stringView(0).held, "Return pull with ringing open bass");
}

static void checkKeyboardStringIntent()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    auto play = [&](int note) { return guitar.inputNote(1, note, .8f, false); };
    const int original = play(69);
    guitar.tick();
    require(play(71) != original && guitar.stringView(original).held, "Default keyboard overlap rings");
    guitar.reset();
    guitar.setMelodyFirst(true);
    const int melody = play(69);
    guitar.tick();
    require(play(71) == melody, "Overlapping melody stays on string");
    guitar.off(1, 71);
    require(guitar.stringView(melody).activeFret == 5 && guitar.stringView(melody).held,
            "Keyboard release pulls back to held fret");
    guitar.off(1, 69);
    require(!guitar.stringView(melody).held, "Keyboard release ends melody");
    guitar.reset();
    play(69);
    require(play(71) != melody, "Simultaneous chord notes use separate strings");
    guitar.reset();
    play(69);
    guitar.tick();
    guitar.setLegatoMode(0);
    require(play(71) != melody, "Legato off avoids automatic transitions");
    guitar.reset();
    play(69);
    guitar.tick();
    guitar.selectString(4);
    require(play(71) == 4, "Manual string selection overrides melody");
}

static void checkSingleSlideMode()
{
    for (const int key : {14, 15, 16, 17, 18, 25, 120})
    {
        FacetEngine guitar;
        guitar.prepare(48000);
        guitar.inputNote(1, key, .8f, false);
        require(guitar.activeLegatoMode() == 2, "Slide keys select one legato mode");
        const int string = guitar.inputNote(1, 69, .8f, false);
        require(string >= 0 && guitar.stringView(string).slideFromFret < 0, "No automatic slide on attack");
        for (int i = 0; i < 500; ++i) guitar.tick();
        require(guitar.inputNote(1, 71, .99f, false) == string
                    && guitar.stringView(string).slideFromFret >= 0,
                "Keyboard overlap slides on the original string");
        guitar.off(1, 69);
        for (int i = 0; i < 8000; ++i) guitar.tick();
        const int target = 71 - guitar.stringOpenMidi(string);
        require(guitar.stringView(string).activeFret == target && guitar.stringView(string).slideFromFret < 0,
                "Slide settles at the destination fret");
        guitar.off(1, 71);
        require(!guitar.stringView(string).held && guitar.stringView(string).activeFret == target,
                "Release does not start a slide");
    }
}

static void checkMomentaryLegato()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    guitar.setLegatoMode(2, 190.f);
    guitar.inputNote(1, holdHammerKey, .8f, false);
    require(guitar.baseLegatoMode() == 2 && guitar.activeLegatoMode() == 1 && guitar.activeSlideMs() == 0,
            "Hold hammer overrides the selected slide mode");
    guitar.inputNote(5, 57, .8f, false);
    guitar.inputNote(5, 60, .8f, false);
    require(guitar.stringView(3).slideFromFret < 0, "Hold hammer changes the actual fret transition");
    guitar.off(5, 57);
    guitar.inputNote(2, holdSlideKey, .5f, false);
    require(guitar.activeHoldLegatoKey() == holdSlideKey && guitar.activeSlideMs() == 180.f,
            "Most recently pressed hold key wins with its own slide speed");
    guitar.inputNote(5, 62, .8f, false);
    require(guitar.stringView(3).slideFromFret == 5, "Hold slide starts a slide on the playing channel");
    guitar.off(1, holdSlideKey);
    require(guitar.activeHoldLegatoKey() == holdSlideKey, "Release must match the switch channel");
    guitar.off(2, holdSlideKey);
    require(guitar.activeHoldLegatoKey() == holdHammerKey && guitar.stringView(3).slideFromFret == 5,
            "Releasing slide restores the other held key without cutting off the slide");
    guitar.off(1, holdHammerKey);
    require(guitar.activeHoldLegatoKey() == -1 && guitar.activeLegatoMode() == 2 && guitar.activeSlideMs() == 190.f,
            "Releasing the last hold restores the selected slide mode and speed");

    guitar.inputNote(1, holdSlideKey, .8f, false);
    guitar.inputNote(1, 23, .8f, false);
    require(guitar.baseLegatoMode() == 0 && guitar.activeLegatoMode() == 2, "Mode changes are stored under a hold");
    guitar.off(1, -1);
    require(guitar.activeLegatoMode() == 0, "All Notes Off clears the hold");

    guitar.inputNote(2, holdSlideKey, .8f, false);
    guitar.setStrum(true, 32.f);
    guitar.inputNote(1, holdSlideKey, .8f, false);
    require(guitar.activeLegatoMode() == 0, "Strum mode keeps the MIDI 13 stroke mapping");

    guitar.setStrum(false, 32.f);
    guitar.setLegatoMode(2, 190.f);
    guitar.inputNote(1, 28, .8f, false); // Tapping in single-note mode.
    guitar.inputNote(1, 34, .8f, false); // Lock a string before entering strum mode.
    guitar.setStrum(true, 32.f);
    require(guitar.activeLegatoMode() == 0 && guitar.activeArticulation() == 1,
            "Strum suspends single-note techniques");
    guitar.inputNote(1, 27, .8f, false);
    guitar.inputNote(1, 28, .8f, false);
    guitar.inputNote(1, 24, .8f, false);
    guitar.inputNote(1, 35, .8f, false);
    require(guitar.activeLegatoMode() == 0 && guitar.activeArticulation() == 2 && guitar.selectedString() == 4,
            "Strum suppresses single-note articulations but remembers string selection");
    guitar.setStrum(false, 32.f);
    require(guitar.selectedString() == 4, "Returning to single notes restores the previous string lock");
    guitar.inputNote(1, 29, .8f, false);
    require(guitar.selectedString() == -1, "Automatic string selection clears the lock");
    require(guitar.activeLegatoMode() == 2 && guitar.activeArticulation() == 3 && guitar.activeSlideMs() == 190.f,
            "Returning to single notes restores tapping and legato");
}

static void checkFacetCapo()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    require(guitar.currentCapo() == 0, "Default capo must be off");
    guitar.setCapo(2);
    require(guitar.currentCapo() == 2, "Capo fret 2");
    require(guitar.inputNote(1, 41, .8f, false) == -1 && guitar.inputNote(1, 42, .8f, false) == -1,
            "Notes below capo must be unplayable");
    require(guitar.inputNote(1, 43, .8f, false) == 0 && guitar.stringView(0).activeFret == 2,
            "Capo fret acts as open string");
    require(guitar.inputNote(1, 88, .8f, false) == 5 && guitar.stringView(5).activeFret == 24,
            "Fret 24 remains playable with capo");
    require(guitar.inputNote(1, 89, .8f, false) == -1, "Above fret 24 remains unplayable");

    // Pull-off to capo'd open string on dedicated channel.
    guitar.reset();
    guitar.setCapo(2);
    require(guitar.inputNote(2, 43, .8f, false) == 0, "Dedicated capo open");
    require(guitar.inputNote(2, 46, .8f, false) == 0 && guitar.stringView(0).activeFret == 5, "Hammer above capo");
    guitar.off(2, 46);
    require(guitar.stringView(0).held && guitar.stringView(0).activeFret == 2, "Pull-off returns to capo fret");

    // Moving capo above a held note releases it.
    guitar.setCapo(5);
    require(!guitar.stringView(0).held && guitar.stringView(0).pressedMask == 0,
            "Raising capo past held note must release it");

    // Strum with capo at fret 2 plays capo'd open chord at physical fret 2.
    guitar.reset();
    guitar.setCapo(2);
    guitar.setStrum(true, 20.f);
    for (int pitch : {43, 47, 50, 57, 62, 66})
        guitar.inputNote(1, pitch, .85f, false);
    guitar.inputNote(1, strumDownNote, .9f, false);
    for (int i = 0; i < 1200; ++i) guitar.tick();
    for (int s = 0; s < 6; ++s)
        require(guitar.stringView(s).activeFret == 2, "Strum with capo plays physical capo fret");

    // MPE respects capo.
    guitar.reset();
    guitar.setStrum(false, 20.f);
    guitar.setCapo(3);
    FacetEngine::Expression expr{};
    require(guitar.mpeNoteOn(2, 43, .8f, expr) == -1, "MPE below capo rejected");
    require(guitar.mpeNoteOn(2, 44, .8f, expr) == 0 && guitar.stringView(0).activeFret == 3, "MPE at capo accepted");
}

static double bandPowerAt(FacetEngine& guitar, double sampleRate, double targetHz, int settleSamples, int windowSamples)
{
    for (int i = 0; i < settleSamples; ++i) guitar.tick();
    double re = 0, im = 0;
    const double step = 6.283185307179586 * targetHz / sampleRate;
    for (int i = 0; i < windowSamples; ++i)
    {
        const double x = guitar.tick();
        const double angle = step * i;
        re += x * std::cos(angle);
        im += x * std::sin(angle);
    }
    return (re * re + im * im) / (static_cast<double>(windowSamples) * windowSamples);
}

static void checkFacetHarmonics()
{
    constexpr double sr = 48000.0;
    FacetEngine guitar;
    guitar.prepare(sr);

    // Natural harmonics: only valid node frets are playable.
    guitar.inputNote(1, naturalHarmonicKey, .8f, false);
    require(guitar.activeArticulation() == 4, "Natural harmonic articulation selected");
    guitar.selectString(0);
    const int open0 = guitar.stringOpenMidi(0);
    for (int fret = 0; fret <= 24; ++fret)
    {
        const int expectedOrder = FacetEngine::naturalHarmonicOrder(fret);
        const int played = guitar.inputNote(1, open0 + fret, .8f, false);
        if (expectedOrder > 0)
        {
            require(played == 0 && guitar.stringView(0).activeFret == fret
                        && guitar.stringView(0).harmonicOrder == expectedOrder,
                    "Natural harmonic node fret must play with expected harmonic order");
            guitar.off(1, open0 + fret);
        }
        else
        {
            require(played == -1, "Non-harmonic fret must be rejected in natural harmonic mode");
        }
    }

    // Auto-string selection in natural harmonic mode skips strings where the pitch is not a node fret.
    guitar.reset();
    guitar.inputNote(1, naturalHarmonicKey, .8f, false);
    // MIDI 47 is fret 6 on string 0 (invalid) and fret 2 on string 1 (invalid) -> unplayable.
    require(guitar.inputNote(1, 47, .8f, false) == -1, "Pitch with no natural harmonic node on any string rejected");
    // MIDI 52 is fret 11 on string 0 (invalid), fret 7 on string 1 (N=3), fret 4 on string 2 (N=5).
    const int autoString = guitar.inputNote(1, 52, .8f, false);
    require((autoString == 1 || autoString == 2) && guitar.stringView(autoString).harmonicOrder > 1,
            "Auto string selects a valid natural harmonic node");

    // Capo shifts natural harmonic nodes relative to the capo fret.
    guitar.reset();
    guitar.setCapo(2);
    guitar.inputNote(1, naturalHarmonicKey, .8f, false);
    guitar.selectString(0);
    require(guitar.inputNote(1, open0 + 2 + 6, .8f, false) == -1, "Capo non-node fret rejected");
    require(guitar.inputNote(1, open0 + 2 + 12, .8f, false) == 0
                && guitar.stringView(0).harmonicOrder == 2,
            "Capo + 12th fret plays 2nd natural harmonic");

    // Spectral check for natural harmonic N=3 (7th fret on open string 0).
    guitar.reset();
    guitar.setCapo(0);
    guitar.inputNote(1, naturalHarmonicKey, .8f, false);
    require(guitar.inputNote(2, open0 + 7, .8f, false) == 0, "Trigger 7th fret natural harmonic");
    const double openHz = 440.0 * std::exp2((open0 - 69) / 12.0);
    const double nhTarget = bandPowerAt(guitar, sr, openHz * 3.0, 2400, 4800);
    guitar.reset();
    guitar.inputNote(1, naturalHarmonicKey, .8f, false);
    guitar.inputNote(2, open0 + 7, .8f, false);
    const double nhFund = bandPowerAt(guitar, sr, openHz * 1.0, 2400, 4800);
    require(nhTarget > nhFund * 25.0 && nhTarget > 1e-6,
            "7th-fret natural harmonic must be dominated by 3rd open-string partial");

    // Artificial harmonics: playable on any fret, velocity selects harmonic order N = 2, 3, 4, 5.
    guitar.reset();
    guitar.inputNote(1, artificialHarmonicKey, .8f, false);
    require(guitar.activeArticulation() == 5, "Artificial harmonic articulation selected");
    const struct { float velocity; int order; } tiers[] = {
        {.35f, 2}, {.62f, 3}, {.82f, 4}, {.96f, 5}
    };
    const int frettedNote = open0 + 2; // Fret 2 (not a natural harmonic node)
    const double frettedHz = 440.0 * std::exp2((frettedNote - 69) / 12.0);
    for (const auto& tier : tiers)
    {
        guitar.reset();
        guitar.inputNote(1, artificialHarmonicKey, .8f, false);
        require(guitar.inputNote(2, frettedNote, tier.velocity, false) == 0,
                "Artificial harmonic plays on any fret");
        require(guitar.stringView(0).harmonicOrder == tier.order,
                "Velocity selects expected artificial harmonic degree");
        const double targetEnergy = bandPowerAt(guitar, sr, frettedHz * tier.order, 2400, 4800);
        guitar.reset();
        guitar.inputNote(1, artificialHarmonicKey, .8f, false);
        guitar.inputNote(2, frettedNote, tier.velocity, false);
        const double fundEnergy = bandPowerAt(guitar, sr, frettedHz, 2400, 4800);
        require(targetEnergy > fundEnergy * 20.0 && targetEnergy > 1e-6,
                "Artificial harmonic energy must peak at velocity-selected harmonic multiple");
    }

    // Strum mode suspends harmonic articulations and restores them when turned off.
    guitar.setStrum(true, 30.f);
    require(guitar.activeArticulation() == 1, "Strum suspends artificial harmonic");
    guitar.setStrum(false, 30.f);
    require(guitar.activeArticulation() == 5, "Exiting strum restores artificial harmonic");
}

int main()
{
    try
    {
        checkFacetRouting();
        checkFacetStrum();
        checkPartialStrokesAndTransitions();
        checkKeyboardStringIntent();
        checkSingleSlideMode();
        checkMomentaryLegato();
        checkFacetCapo();
        checkFacetHarmonics();
    }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
