#pragma once

#include "FretboardState.h"
#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>

// The action IDs are the original MIDI notes expected by the FacetEngine engine.
struct FacetKeyswitchMap
{
    static constexpr int unassigned = -1;
    static constexpr int strumDownHigh = 36, strumUpHigh = 37;
    using Notes = std::array<int, 35>;
    static constexpr Notes actions{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
                                   19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
                                   strumDownHigh, strumUpHigh, naturalHarmonicKey, artificialHarmonicKey};
    static constexpr Notes defaults{ -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 12, 13,
                                    -1, -1, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
                                    12, 13, 17, 18 };

    static constexpr bool isAssignable(int note) noexcept
    {
        return (note >= 0 && note < 36) || (note > 96 && note < 128);
    }

    static constexpr bool isStrumAction(int action) noexcept
    {
        return (action >= 0 && action < 12) || action == 21 || action == 22
            || action == strumDownHigh || action == strumUpHigh;
    }

    static constexpr bool isActionEnabled(int action, bool strumming) noexcept
    {
        return strumming ? !isSingleNoteKeyswitch(action) : !isStrumAction(action);
    }

    static int actionFor(const Notes& notes, int note, bool strumming) noexcept
    {
        if (!isAssignable(note)) return -1;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            const int action = actions[i];
            if (notes[i] == note && isActionEnabled(action, strumming))
                return action;
        }
        return -1;
    }

    Notes snapshot() const
    {
        const juce::SpinLock::ScopedLockType lock(mutex);
        return notes;
    }

    void updateAudioSnapshot(Notes& destination) const noexcept
    {
        const juce::SpinLock::ScopedTryLockType lock(mutex);
        if (lock.isLocked()) destination = notes;
    }

    void assign(size_t index, int note)
    {
        if (index >= notes.size() || (note != unassigned && !isAssignable(note))) return;
        const juce::SpinLock::ScopedLockType lock(mutex);
        const int previous = notes[index];
        if (note == previous) return;
        notes[index] = unassigned;
        if (note != unassigned)
        {
            // A hold and the matching strum action can share a note across modes.
            // Keep that other binding when editing one half of the pair.
            const int replacement = std::find(notes.begin(), notes.end(), previous) == notes.end()
                ? previous : unassigned;
            for (auto& assigned : notes)
                if (assigned == note) assigned = replacement;
        }
        notes[index] = note;
    }

    void reset() { replace(defaults); }

    void restore(const juce::String& text)
    {
        auto restored = defaults;
        if (text.isEmpty()) return reset();
        const auto tokens = juce::StringArray::fromTokens(text, ",", "");
        constexpr int legacy31Count = 31;
        constexpr int legacy33Count = 33;
        const bool legacy31 = tokens.size() == legacy31Count;
        const bool legacy33 = tokens.size() == legacy33Count;
        if (!legacy31 && !legacy33 && tokens.size() != static_cast<int>(restored.size())) return reset();
        std::array<int, 128> seen{};
        seen.fill(-1);
        for (int i = 0; i < tokens.size(); ++i)
        {
            const auto& token = tokens[i];
            const int note = token.getIntValue();
            if (token != juce::String(note) || (note != unassigned && !isAssignable(note))) return reset();
            if (note != unassigned)
            {
                const int other = seen[note];
                const bool sharedHoldAndStrum = (actions[i] == strumDownHigh && other == 12)
                    || (actions[i] == strumUpHigh && other == 13);
                if (other >= 0 && !sharedHoldAndStrum) return reset();
                seen[note] = actions[i];
            }
            restored[static_cast<size_t>(i)] = note;
        }
        if (legacy31)
        {
            restored[31] = restored[12];
            restored[32] = restored[13];
        }
        if (legacy31 || legacy33)
        {
            for (size_t i = 33; i < restored.size(); ++i)
                if (restored[i] != unassigned && seen[restored[i]] >= 0)
                    restored[i] = unassigned;
        }
        replace(restored);
    }

    juce::String serialise() const
    {
        juce::StringArray tokens;
        for (const auto note : snapshot()) tokens.add(juce::String(note));
        return tokens.joinIntoString(",");
    }

private:
    void replace(const Notes& replacement)
    {
        const juce::SpinLock::ScopedLockType lock(mutex);
        notes = replacement;
    }

    mutable juce::SpinLock mutex;
    Notes notes = defaults;
};
