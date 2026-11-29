#include "Guitar.h"
#include "Telecaster.h"
#include <iostream>
#include <stdexcept>

static void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}
static double energy(Guitar& guitar, int count)
{
    double sum = 0;
    for (int i = 0; i < count; ++i)
    {
        auto x = guitar.tick();
        require(std::isfinite(x) && std::abs(x) <= 1, "Invalid output");
        sum += x*x;
    }
    return sum / count;
}
// Compare the steady waveform with a fractionally delayed copy near one period.
static double pitchError(Guitar& guitar, double rate, double hz)
{
    energy(guitar, static_cast<int>(rate*.06));
    const int length = static_cast<int>(rate*.08);
    std::vector<double> data(length + static_cast<int>(rate/hz*1.02) + 2);
    for (auto& x : data) x = guitar.tick();
    double best = 1e20;
    int cents = 0;
    for (int c = -24; c <= 24; ++c)
    {
        double period = rate/hz * std::exp2(-c/1200.0);
        int n = static_cast<int>(period);
        double error = 0;
        for (int i = 0; i < length; ++i)
        {
            double y = data[i+n] + (period-n)*(data[i+n+1]-data[i+n]);
            error += (data[i]-y)*(data[i]-y);
        }
        if (error < best) { best = error; cents = c; }
    }
    return cents;
}
static void checkTelecasterRouting()
{
    Telecaster tele;
    tele.prepare(48000);
    for (int s = 0; s < 6; ++s)
    {
        tele.inputNote(1, 30 + s, .8f, false);
        const int open = tele.stringOpenMidi(s);
        require(tele.selectedString() == s, "String keyswitch");
        require(tele.inputNote(1, open, .8f, false) == s, "Locked string");
        require(tele.inputNote(1, open + 25, .8f, false) == -1, "Locked range");
        tele.inputNote(1, open + 3, .8f, false);
        tele.off(1, open + 3);
        require(tele.stringView(s).activeFret == 0, "Locked pull-off");
        tele.off(1, open);
    }
    tele.inputNote(1, 29, .8f, false);
    require(tele.selectedString() == -1, "Auto keyswitch");
    for (int ch = 1; ch <= 6; ++ch)
        require(tele.inputNote(ch, 64, .8f, true) == 6 - ch, "MIDI guitar channel");
    tele.pitchWheel(1, 16383);
    tele.off(2, 64);
    require(tele.stringView(5).bendSemitones > 1.9f && tele.stringView(4).bendSemitones == 0,
            "Independent pitch bend");
    require(tele.stringView(5).held && !tele.stringView(4).held, "Independent release");
    tele.setBendRange(24);
    require(std::abs(tele.stringView(5).bendSemitones - 24.f) < .001f, "Held bend range change");
    tele.pitchWheel(1, 0);
    require(std::abs(tele.stringView(5).bendSemitones + 24.f) < .001f, "Downward bend");
    tele.pitchWheel(1, 8192);
    require(tele.stringView(5).bendSemitones == 0, "Wheel centre");
    for (int ch = 1; ch <= 6; ++ch)
        require(tele.inputNote(ch, 64, .8f, true, true) == ch - 1, "Low string first");
    tele.setStringTuning(0, 38);
    require(tele.inputNote(1, 38, .8f, true, true) == 0, "Retuned open string");
    require(tele.inputNote(1, 62, .8f, true, true) == 0, "Retuned fret 24");
    require(tele.inputNote(1, 63, .8f, true, true) == -1, "Retuned range limit");
    require(tele.inputNote(7, 64, .8f, true) == -1, "Unmapped channel");

    Telecaster doubled;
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

    Telecaster retuned;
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
static void checkTelecasterStrum()
{
    Telecaster tele;
    tele.prepare(48000);
    tele.setStrum(true, 30.f);
    // Deliberately enter the notes out of order. The default chord maps to six open strings.
    for (int pitch : {64, 48, 60, 41, 55, 45})
        tele.inputNote(1, pitch, .85f, false);
    for (int i = 0; i < 64; ++i)
        require(tele.tick() == 0.f, "Chord input must be silent before the stroke");
    tele.inputNote(1, strumDownNote, .9f, false);
    for (int sample = 0; sample <= 1440; ++sample)
    {
        tele.tick();
        for (int s = 0; s < 6; ++s)
            require(tele.stringView(s).activeFret == (sample >= s * 288 ? 0 : -1),
                    "Downstroke order or spacing");
    }
    tele.reset();
    tele.setStrum(true, 20.f);
    tele.inputNote(1, 41, .85f, false);
    tele.inputNote(1, 64, .85f, false);
    tele.inputNote(5, 57, .85f, false); // G string, second fret.
    tele.inputNote(1, strumUpNote, .9f, false);
    tele.tick();
    require(tele.stringView(5).activeFret == 0 && tele.stringView(3).activeFret == -1, "Upstroke starts at high E");
    tele.off(1, 41);
    for (int i = 0; i < 960; ++i) tele.tick();
    require(tele.stringView(3).activeFret == 2 && tele.stringView(0).activeFret == -1,
            "Dedicated voicing and cancellation of released notes");
    tele.off(5, -1);
    require(!tele.stringView(3).held, "All Notes Off releases chord tones");
    tele.silence(1);
    tele.inputNote(1, strumDownNote, .9f, false);
    tele.tick();
    require(!tele.stringView(5).held && !tele.stringView(3).held, "All Sound Off clears the chord");
    tele.setStrum(false, 32.f);
    require(tele.inputNote(1, 41, .85f, false) == 0 && tele.stringView(0).held, "Normal picking after Strum");
}

static void checkPartialStrokesAndTransitions()
{
    Telecaster tele;
    tele.prepare(48000);
    for (int key = 0; key < 14; ++key)
    {
        tele.reset();
        tele.setStrum(true, 30.f);
        for (int s = 0; s < 6; ++s)
            tele.inputNote(s + 2, tele.stringOpenMidi(s), .8f, false);
        tele.inputNote(1, key, .8f, false);
        const int first = (key / 2) % 4;
        const int last = first + (key < 8 ? 2 : 3);
        for (int sample = 0; sample <= 864; ++sample)
        {
            tele.tick();
            for (int s = 0; s < 6; ++s)
            {
                const int distance = key % 2 ? last - s : s - first;
                require(tele.stringView(s).held == (s >= first && s <= last && sample >= distance * 288),
                        "Partial stroke range and physical spacing");
            }
        }
    }
    tele.setStrum(true, 30.f, 1); // 6..4, while the previous high strings ring.
    tele.inputNote(1, strumDownNote, .8f, false);
    for (int i = 0; i < 600; ++i) tele.tick();
    require(tele.stringView(5).held && tele.stringView(0).held, "Earlier high string rings across low stroke");
    tele.reset();
    tele.setStrum(true, 30.f, 6); // 5..2
    for (int s = 0; s < 6; ++s)
        tele.inputNote(s + 2, tele.stringOpenMidi(s), .8f, false);
    tele.inputNote(1, strumUpNote, .8f, false);
    tele.tick();
    require(tele.stringView(4).held && !tele.stringView(5).held, "Selected range starts on string two");
    for (int i = 0; i < 1500; ++i) tele.tick();
    require(tele.stringView(1).held && !tele.stringView(0).held, "Selected range ends on string five");
    tele.inputNote(1, 0, .8f, false);
    tele.tick();
    require(tele.stringView(0).held, "Explicit stroke key overrides selected range");
    tele.setStrum(false, 30.f);
    tele.reset();
    tele.inputNote(2, 41, .8f, false);
    tele.inputNote(7, 69, .8f, false);
    tele.inputNote(7, 71, .8f, false);
    tele.inputNote(7, 20, .8f, false);
    tele.inputNote(7, 73, .8f, false);
    require(tele.stringView(5).slideFromFret == 7, "One-shot slide from fret seven");
    for (int i = 0; i < 8000; ++i) tele.tick();
    tele.off(7, 73);
    require(tele.stringView(5).activeFret == 7 && tele.stringView(5).slideFromFret == -1
            && tele.stringView(0).held, "Return pull with ringing open bass");
}

static void checkKeyboardStringIntent()
{
    Telecaster tele;
    tele.prepare(48000);
    auto play = [&](int note) { return tele.inputNote(1, note, .8f, false); };
    const int original = play(69);
    tele.tick();
    require(play(71) != original && tele.stringView(original).held, "Default keyboard overlap rings");
    tele.reset();
    tele.setMelodyFirst(true);
    const int melody = play(69);
    tele.tick();
    require(play(71) == melody, "Overlapping melody stays on string");
    tele.off(1, 71);
    require(tele.stringView(melody).activeFret == 5 && tele.stringView(melody).held,
            "Keyboard release pulls back to held fret");
    tele.off(1, 69);
    require(!tele.stringView(melody).held, "Keyboard release ends melody");
    tele.reset();
    play(69);
    require(play(71) != melody, "Simultaneous chord notes use separate strings");
    tele.reset();
    play(69);
    tele.tick();
    tele.setLegatoMode(0);
    require(play(71) != melody, "Legato off avoids automatic transitions");
    tele.reset();
    play(69);
    tele.tick();
    tele.selectString(4);
    require(play(71) == 4, "Manual string selection overrides melody");
}

static void checkSingleSlideMode()
{
    for (const int key : {14, 15, 16, 17, 18, 25, 120})
    {
        Telecaster tele;
        tele.prepare(48000);
        tele.inputNote(1, key, .8f, false);
        require(tele.activeLegatoMode() == 2, "Slide keys select one legato mode");
        const int string = tele.inputNote(1, 69, .8f, false);
        require(string >= 0 && tele.stringView(string).slideFromFret < 0, "No automatic slide on attack");
        for (int i = 0; i < 500; ++i) tele.tick();
        require(tele.inputNote(1, 71, .99f, false) == string
                    && tele.stringView(string).slideFromFret >= 0,
                "Keyboard overlap slides on the original string");
        tele.off(1, 69);
        for (int i = 0; i < 8000; ++i) tele.tick();
        const int target = 71 - tele.stringOpenMidi(string);
        require(tele.stringView(string).activeFret == target && tele.stringView(string).slideFromFret < 0,
                "Slide settles at the destination fret");
        tele.off(1, 71);
        require(!tele.stringView(string).held && tele.stringView(string).activeFret == target,
                "Release does not start a slide");
    }
}

static void checkTelecasterCapo()
{
    Telecaster tele;
    tele.prepare(48000);
    require(tele.currentCapo() == 0, "Default capo must be off");
    tele.setCapo(2);
    require(tele.currentCapo() == 2, "Capo fret 2");
    require(tele.inputNote(1, 41, .8f, false) == -1 && tele.inputNote(1, 42, .8f, false) == -1,
            "Notes below capo must be unplayable");
    require(tele.inputNote(1, 43, .8f, false) == 0 && tele.stringView(0).activeFret == 2,
            "Capo fret acts as open string");
    require(tele.inputNote(1, 88, .8f, false) == 5 && tele.stringView(5).activeFret == 24,
            "Fret 24 remains playable with capo");
    require(tele.inputNote(1, 89, .8f, false) == -1, "Above fret 24 remains unplayable");

    // Pull-off to capo'd open string on dedicated channel.
    tele.reset();
    tele.setCapo(2);
    require(tele.inputNote(2, 43, .8f, false) == 0, "Dedicated capo open");
    require(tele.inputNote(2, 46, .8f, false) == 0 && tele.stringView(0).activeFret == 5, "Hammer above capo");
    tele.off(2, 46);
    require(tele.stringView(0).held && tele.stringView(0).activeFret == 2, "Pull-off returns to capo fret");

    // Moving capo above a held note releases it.
    tele.setCapo(5);
    require(!tele.stringView(0).held && tele.stringView(0).pressedMask == 0,
            "Raising capo past held note must release it");

    // Strum with capo at fret 2 plays capo'd open chord at physical fret 2.
    tele.reset();
    tele.setCapo(2);
    tele.setStrum(true, 20.f);
    for (int pitch : {43, 47, 50, 57, 62, 66})
        tele.inputNote(1, pitch, .85f, false);
    tele.inputNote(1, strumDownNote, .9f, false);
    for (int i = 0; i < 1200; ++i) tele.tick();
    for (int s = 0; s < 6; ++s)
        require(tele.stringView(s).activeFret == 2, "Strum with capo plays physical capo fret");

    // MPE respects capo.
    tele.reset();
    tele.setStrum(false, 20.f);
    tele.setCapo(3);
    Telecaster::Expression expr{};
    require(tele.mpeNoteOn(2, 43, .8f, expr) == -1, "MPE below capo rejected");
    require(tele.mpeNoteOn(2, 44, .8f, expr) == 0 && tele.stringView(0).activeFret == 3, "MPE at capo accepted");
}

int main()
{
    try
    {
        checkTelecasterRouting();
        checkTelecasterStrum();
        checkPartialStrokesAndTransitions();
        checkKeyboardStringIntent();
        checkSingleSlideMode();
        checkTelecasterCapo();
        double maxCents = 0;
        for (int rate : {44100, 48000, 96000})
        {
            Guitar g;
            g.prepare(rate);
            require(energy(g, 128) == 0, "Startup noise");
            for (int fret : {0, 12, 24})
            {
                g.reset();
                // Highest first keeps higher strings occupied for same-pitch alternatives.
                for (int s = 5; s >= 0; --s)
                {
                    int note = strings[s].midi + fret;
                    g.reset();
                    for (int high = 5; high > s; --high)
                        g.on(2, strings[high].midi+24, .7f);
                    require(g.on(1, note, .8f) == s, "Wrong string");
                    g.silence(2);
                    require(energy(g, rate/40) > 1e-7, "Silent pluck");
                    double hz = 440*std::exp2((note-69)/12.0);
                    maxCents = std::max(maxCents, std::abs(pitchError(g, rate, hz)));
                }
            }
            g.reset();
            g.on(1, 52, .8f);
            g.pitchWheel(1, 16383);
            require(std::abs(pitchError(g, rate, 440*std::exp2((54-69)/12.0))) <= 4, "Pitch bend");
            g.off(1, 52);
            energy(g, rate/3);
            require(energy(g, 256) < 1e-12, "Release tail");
            double tail[2];
            for (int muted = 0; muted <= 1; ++muted)
            {
                g.reset();
                g.mute = static_cast<float>(muted);
                g.on(1, 40, .8f);
                energy(g, rate/3);
                tail[muted] = energy(g, rate/10);
            }
            require(tail[1] < .02 * tail[0], "Palm mute damping");
        }
        std::cout << "Worst measured pitch error: " << maxCents << " cents\n";
        require(maxCents <= 4, "Tuning");
    }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
