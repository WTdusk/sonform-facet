#pragma once

#include <juce_core/juce_core.h>
#include <array>

namespace guitar_ui::l10n
{
enum class Language { en = 0, zh = 1 };

struct Text
{
    const char* en = nullptr;
    const char* zh = nullptr;
};

inline juce::String tr(Language language, Text text)
{
    return juce::String::fromUTF8(language == Language::zh ? text.zh : text.en);
}

inline constexpr Text articulation {"ARTICULATION", "演奏法"};
inline constexpr Text sustain {"Sustain", "延音"};
inline constexpr Text palmMute {"Palm Mute", "手掌闷音"};
inline constexpr Text tapping {"Tapping", "点弦"};
inline constexpr Text off {"Off", "关闭"};
inline constexpr Text hammerPull {"Hammer / Pull", "击勾弦"};
inline constexpr Text legatoSlide {"Legato slide", "连奏滑音"};
inline constexpr Text downstroke {"Downstroke", "下扫"};
inline constexpr Text upstroke {"Upstroke", "上扫"};
inline constexpr Text letRing {"Let ring", "保留余音"};
inline constexpr Text melodyFirst {"Melody first", "旋律优先"};
inline constexpr Text allStrings {"All strings", "全部琴弦"};
inline constexpr Text headstockLeft {"Headstock Left", "琴头朝左"};
inline constexpr Text headstockRight {"Headstock Right", "琴头朝右"};
inline constexpr Text language {"LANGUAGE", "语言"};
inline constexpr Text midiGuitarOn {"MIDI Guitar: ON", "MIDI 吉他: 开启"};
inline constexpr Text midiGuitarOff {"MIDI Guitar: OFF", "MIDI 吉他: 关闭"};
inline constexpr Text mpeOn {"MPE: ON", "MPE: 开启"};
inline constexpr Text mpeOff {"MPE: OFF", "MPE: 关闭"};
inline constexpr Text capoOn {"Capo: ON", "变调夹: 开启"};
inline constexpr Text capoOff {"Capo: OFF", "变调夹: 关闭"};
inline constexpr Text physicalCapo {"Physical Capo", "物理变调夹"};
inline constexpr Text openPosition {"Open (0-4)", "空弦把位 (0-4)"};
inline constexpr Text openShort {"Open", "空弦把位"};
inline constexpr Text semitones {" st", " 半音"};
inline constexpr Text legato {"LEGATO", "连奏"};
inline constexpr Text strum {"STRUM", "扫弦"};
inline constexpr Text unassigned {"Unassigned", "未分配"};
inline constexpr Text standard {"Standard", "标准调弦"};
inline constexpr Text mpePerString {"MPE Per String", "MPE 逐弦分配"};
inline constexpr Text strumStrings {"Strum strings", "扫弦范围"};
inline constexpr Text autoStringIntent {"Auto string intent", "自动选弦策略"};
inline constexpr Text guitarOrientation {"Guitar orientation", "吉他朝向"};
inline constexpr Text autoString {"Auto string", "自动选弦"};
inline constexpr Text nextHammer {"Next transition: Hammer / Pull", "下一音: 击勾弦"};
inline constexpr Text nextSlide {"Next transition: Slide", "下一音: 滑音"};
inline constexpr Text hammerHold {"Hammer / Pull (Hold)", "击勾弦（按住）"};
inline constexpr Text slideHold {"Legato slide (Hold)", "连奏滑音（按住）"};
inline constexpr Text retrigger {"Off (Retrigger)", "关闭（重新拨弦）"};
inline constexpr Text automaticString {"Automatic string selection", "自动选弦"};
inline constexpr Text strumDownMode {"Downstroke (Strum mode)", "下扫（扫弦模式）"};
inline constexpr Text strumUpMode {"Upstroke (Strum mode)", "上扫（扫弦模式）"};
inline constexpr Text legatoOffAction {"Legato: Off (Retrigger)", "连奏: 关闭（重新拨弦）"};
inline constexpr Text legatoHammerAction {"Legato: Hammer-On / Pull-Off", "连奏: 击勾弦"};
inline constexpr Text legatoSlideAction {"Legato: Slide (Velocity -> Speed)", "连奏: 滑音（力度控制速度）"};
inline constexpr Text sustainAction {"Articulation: Sustain", "演奏法: 延音"};
inline constexpr Text palmMuteAction {"Articulation: Palm Mute", "演奏法: 手掌闷音"};
inline constexpr Text tappingAction {"Articulation: Tapping", "演奏法: 点弦"};
inline constexpr Text latch {"Latch", "锁定"};
inline constexpr Text hold {"Hold", "按住"};
inline constexpr Text nextNote {"Next note", "下一音"};
inline constexpr Text trigger {"Trigger", "触发"};
inline constexpr Text stringSelection {"STRING SELECTION", "选弦"};
inline constexpr Text selectedRange {"STRUM / SELECTED RANGE", "扫弦 / 所选范围"};
inline constexpr Text fixedRanges {"STRUM / FIXED RANGES", "扫弦 / 固定范围"};

inline juce::String stringNumber(Language language, int number)
{
    return tr(language, {"String ", "第 "}) + juce::String(number) + tr(language, {"", " 弦"});
}

inline juce::String stringTuning(Language language, int number)
{
    return stringNumber(language, number) + tr(language, {" tuning", "调弦"});
}

inline juce::String lockString(Language language, int number)
{
    return tr(language, {"Lock string ", "锁定第 "}) + juce::String(number) + tr(language, {"", " 弦"});
}

inline juce::String stringRange(Language language, int lowString, int highString)
{
    return tr(language, {"Strings ", "第 "}) + juce::String(lowString) + "-" + juce::String(highString)
        + tr(language, {"", " 弦"});
}

inline juce::String fixedStrum(Language language, bool down, int range, bool mapRow)
{
    constexpr std::array<std::array<int, 2>, 7> ranges {{{6, 4}, {5, 3}, {4, 2}, {3, 1}, {6, 3}, {5, 2}, {4, 1}}};
    const auto& strings = ranges[static_cast<size_t>(range)];
    const auto name = tr(language, down ? downstroke : upstroke);
    const auto span = stringRange(language, strings[0], strings[1]);
    return mapRow ? name + " / " + span : name + " (" + span + ")";
}

inline juce::StringArray strumRanges(Language language)
{
    return {tr(language, allStrings), stringRange(language, 6, 4), stringRange(language, 5, 3),
            stringRange(language, 4, 2), stringRange(language, 3, 1), stringRange(language, 6, 3),
            stringRange(language, 5, 2), stringRange(language, 4, 1)};
}

inline juce::String fret(Language language, int number)
{
    return tr(language, {"Fret ", "第 "}) + juce::String(number) + tr(language, {"", " 品"});
}

inline juce::String capoFret(Language language, int number)
{
    return number > 0 ? tr(language, {"Capo: F", "变调夹: "}) + juce::String(number) + tr(language, {"", " 品"})
                      : tr(language, capoOff);
}

inline juce::StringArray languages()
{
    return {"English", juce::String::fromUTF8("中文")};
}
} // namespace guitar_ui::l10n
