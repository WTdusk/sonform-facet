#pragma once
#include "FretboardState.h"
#include "StringSet.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

class Guitar
{
    struct Voice
    {
        std::vector<float> ring;
        int head = 0, note = -1, channel = 0;
        bool held = false;
        double period = 0, openPeriod = 0, loss = 0, gain = 0, bend = 1;
        float envelope = 0, previous = 0;

        float tap(double delay) const
        {
            const int whole = static_cast<int>(delay);
            int i = head - whole;
            if (i < 0) i += static_cast<int>(ring.size());
            const int j = i == 0 ? static_cast<int>(ring.size()) - 1 : i - 1;
            return ring[i] + static_cast<float>(delay - whole) * (ring[j] - ring[i]);
        }
    };
    std::array<Voice, 6> voices;
    std::array<double, 16> bends {};
    std::array<int, 6> openMidi {strings[0].midi, strings[1].midi, strings[2].midi,
                                 strings[3].midi, strings[4].midi, strings[5].midi};
    double rate = 48000, release = 0, glide = 0, filterA = 0, filterB = 0;
    double low = 0, band = 0;
public:
    float pick = .15f, pickup = .35f, mute = 0;
    int handPosition = 0; // 0 = open position, 1..20 = preferred fret span [handPosition, handPosition + 4]
    int capoFret = 0;
    void setCapo(int fret)
    {
        const int clamped = std::clamp(fret, 0, 12);
        if (clamped == capoFret) return;
        capoFret = clamped;
        for (int s = 0; s < 6; ++s)
            if (voices[s].note >= 0 && voices[s].note < openMidi[static_cast<size_t>(s)] + capoFret)
                voices[s].held = false;
    }
    int currentCapo() const { return capoFret; }
    void setStringTuning(int s, int midiNote)
    {
        if (s >= 0 && s < 6) openMidi[static_cast<size_t>(s)] = std::clamp(midiNote, 28, 76);
    }
    int stringOpenMidi(int s) const
    {
        return (s >= 0 && s < 6) ? openMidi[static_cast<size_t>(s)] : 40;
    }
    void prepare(double sampleRate)
    {
        rate = sampleRate;
        release = std::exp(-1.0 / (.018 * rate));
        glide = 1 - std::exp(-1.0 / (.003 * rate));
        // Trapezoidal state-variable lowpass approximates a loaded single coil.
        filterA = std::tan(3.141592653589793 * std::min(3400.0 / rate, .35));
        filterB = 1 / (1 + filterA * (.78 + filterA));
        for (auto& v : voices)
            v.ring.resize(static_cast<size_t>(std::ceil(rate / 40)) + 8);
        reset();
    }
    void reset()
    {
        for (auto& v : voices) v.note = -1;
        bends.fill(1);
        low = band = 0;
    }
    void pitchWheel(int channel, int value)
    {
        bends[channel - 1] = std::exp2(-(value - 8192) / (8192.0 * 6));
    }
    void off(int channel, int note)
    {
        for (auto& v : voices)
            if (v.channel == channel && (v.note == note || note < 0)) v.held = false;
    }
    void silence(int channel)
    {
        for (auto& v : voices)
            if (v.channel == channel) v.note = -1;
    }
    int pluckString(int best, int channel, int note, float velocity)
    {
        if (best < 0 || best >= 6) return -1;
        const int baseMidi = openMidi[static_cast<size_t>(best)];
        const int fret = note - baseMidi;
        if (fret < capoFret || fret > 24) return -1;
        auto& v = voices[best];
        const auto spec = strings[best];
        v.note = note;
        v.channel = channel;
        v.held = true;
        v.head = 0;
        v.envelope = 1;
        v.period = rate / (440 * std::exp2((note - 69) / 12.0));
        v.openPeriod = rate / (440 * std::exp2((baseMidi - 69) / 12.0));
        v.bend = bends[channel - 1];
        const double period = v.period * v.bend;
        v.gain = std::exp(-6.908 * v.period / (rate * (4.0 + 40 * spec.gauge)));
        v.loss = .11 + 3.0 * spec.gauge;
        // Two travelling velocity plateaus correspond to a triangular initial displacement.
        // Smooth the pick contact across several samples, including the periodic seam.
        const double pos = std::clamp(pick * v.openPeriod / v.period, .025, .85);
        const double width = std::min(.45 * std::min(pos, 1-pos),
                                      (.00004 + .00024 * (1-velocity)) * rate / period);
        const double level = .24 * velocity * std::sqrt(16.2 / spec.tension);
        for (int d = 1; d <= static_cast<int>(std::ceil(period)) + 3; ++d)
        {
            double phase = d / period;
            phase -= std::floor(phase);
            const double edge = phase > .5 + pos * .5 ? phase - 1 : phase;
            const double pulse = std::clamp((edge + width) / (2*width), 0.0, 1.0)
                               - std::clamp((edge - pos + width) / (2*width), 0.0, 1.0);
            v.ring[v.ring.size() - d] = static_cast<float>(level * (pulse-pos));
        }
        v.previous = v.tap(period);
        return best;
    }
    int on(int channel, int note, float velocity)
    {
        int best = -1, cost = 10000;
        const int pos = std::clamp(handPosition, 0, 20);
        for (int s = 0; s < 6; ++s)
        {
            const int fret = note - openMidi[static_cast<size_t>(s)];
            if (fret < capoFret || fret > 24) continue;
            const auto& v = voices[s];
            int score = 0;
            if (fret == capoFret)
            {
                score = 0;
            }
            else if (pos == 0)
            {
                score = fret - capoFret;
            }
            else
            {
                // Prefer frets inside the active [effPos, effPos + 4] hand position box
                const int effPos = std::max(pos, capoFret);
                if (fret >= effPos && fret <= effPos + 4) score = fret - effPos;
                else if (fret < effPos) score = 20 + (effPos - fret) * 4;
                else score = 20 + (fret - (effPos + 4)) * 4;
            }
            if (v.held && v.note >= 0) score += 64;
            if (v.note == note && v.channel == channel) score -= 128;
            if (score < cost) { best = s; cost = score; }
        }
        return pluckString(best, channel, note, velocity);
    }
    FretboardStringView stringView(int s) const
    {
        FretboardStringView out;
        if (s < 0 || s >= 6) return out;
        const auto& v = voices[s];
        if (v.note < 0) return out;
        out.activeFret = std::clamp(v.note - openMidi[static_cast<size_t>(s)], 0, 24);
        out.held = v.held;
        out.level = std::clamp(std::abs(v.previous) * 3.5f + (v.held ? 0.16f : 0.f) * v.envelope, 0.f, 1.f);
        out.bendSemitones = static_cast<float>(-12.0 * std::log2(std::max(0.5, v.bend)));
        if (v.held) out.pressedMask = (1u << static_cast<unsigned>(out.activeFret));
        return out;
    }
    float tick()
    {
        double sum = 0;
        for (auto& v : voices)
        {
            if (v.note < 0) continue;
            v.bend += glide * (bends[v.channel-1] - v.bend);
            const double period = v.period * v.bend;
            const double loss = std::min(.85, v.loss + .45 * mute);
            // Compensate the low-frequency group delay of the two-tap loss filter.
            const float wave = v.tap(period - loss);
            const float next = static_cast<float>((wave + loss * (v.previous-wave))
                              * v.gain * (1 - std::min(.85, mute * v.period * 20 / rate)));
            v.previous = wave;
            // Opposite travelling waves at fixed bridge distances, scaled for string length.
            const double bridge = .047 * v.openPeriod * v.bend;
            const double neck = .235 * v.openPeriod * v.bend;
            auto read = [&](double span) { return v.tap((period-span)*.5) - v.tap((period+span)*.5); };
            sum += v.envelope * ((1-pickup)*read(bridge) + pickup*read(neck));
            v.ring[v.head] = next;
            if (++v.head == static_cast<int>(v.ring.size())) v.head = 0;
            if (!v.held)
            {
                v.envelope = static_cast<float>(v.envelope * release);
                if (v.envelope < .00001f) v.note = -1;
            }
        }
        const double b = filterB * (band + filterA * (sum-low));
        const double y = low + filterA*b;
        band = 2*b-band;
        low = 2*y-low;
        return static_cast<float>(std::tanh(y));
    }
};
