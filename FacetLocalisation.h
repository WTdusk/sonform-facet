#pragma once

#include <juce_core/juce_core.h>
#include <cstring>

namespace facet::text
{
// Parameter names and panel text are shown verbatim by the host, so they are localised
// once from the user's preferred language. Set FACET_UI_LANG=zh or FACET_UI_LANG=en to
// override, which is also how the localisation can be checked without touching system settings.
inline bool prefersChinese()
{
    static const bool chinese = []
    {
        const auto overrideLang = juce::SystemStats::getEnvironmentVariable ("FACET_UI_LANG", {});

        if (overrideLang.startsWithIgnoreCase ("zh"))
            return true;
        if (overrideLang.startsWithIgnoreCase ("en"))
            return false;

        // getUserLanguage() may carry a region such as "zh-Hans"; the leading language
        // code is what decides, so an English system never flips to Chinese.
        return juce::SystemStats::getUserLanguage().trim().startsWithIgnoreCase ("zh");
    }();

    return chinese;
}

// Picks the Chinese text when the user's language is Chinese, otherwise the English one.
inline juce::String pick (const char* english, const char* chinese)
{
    return prefersChinese() ? juce::String::fromUTF8 (chinese) : juce::String (english);
}

// Panel text is authored in English and translated through this table, so a missing entry
// falls back to the English wording instead of showing a blank label.
inline juce::String tr (const char* english)
{
    if (english == nullptr)
        return {};

    if (! prefersChinese())
        return juce::String (english);

    static constexpr struct { const char* en; const char* zh; } table[] {
        { "PLAYER", "演奏" },
        { "SETTINGS", "设置" },
        { "Back to Player", "返回演奏" },
        { "Return to Player", "返回演奏" },
        { "Playing controls", "演奏控制" },
        { "Open playing controls", "打开演奏控制" },
        { "OUT", "输出" },
        { "PANIC", "全部停止" },
        { "Fit", "适配" },
        { "LABELS: NOTE", "标签：音名" },
        { "LABELS: FRET", "标签：品" },
        { "CAPO", "变调夹" },
        { "OPEN (0-4)", "开放（0-4）" },
        { "Open (0-4)", "开放（0-4）" },
        { "POSITION", "把位" },
        { "LEGATO HOLD", "连奏按住" },
        { "TONE", "音色" },
        { "VOL", "音量" },
        { "BRIDGE", "琴桥" },
        { "MIDDLE", "中间" },
        { "NECK", "琴颈" },
        { "ARTICULATION & LEGATO", "奏法与连奏" },
        { "PLAYING CONTROLS", "演奏控制" },
        { "STRUM", "扫弦" },
        { "ARTICULATION", "奏法" },
        { "LEGATO MODE", "连奏方式" },
        { "SLIDE DURATION", "滑音时长" },
        { "PICKUP SELECTOR (3-WAY)", "拾音器选择（三档）" },
        { "DURATION", "时长" },
        { "VOLUME", "音量" },
        { "PALM MUTE", "掌根闷音" },
        { "HAND POSITION", "左手把位" },
        { "Open", "开放" },
        { "Sustain", "延音" },
        { "Palm Mute", "掌根闷音" },
        { "Palm mute", "掌根闷音" },
        { "Tapping", "点弦" },
        { "Off", "关闭" },
        { "Hammer / Pull", "击勾弦" },
        { "Legato slide", "连奏滑音" },
        { "Bridge", "琴桥" },
        { "Middle", "中间" },
        { "Neck", "琴颈" },
        { "Let ring", "保持余音" },
        { "Melody first", "旋律优先" },
        { "Auto string intent", "自动选弦倾向" },
        { "Auto string", "自动选弦" },
        { "Strum strings", "扫弦范围" },
        { "Strum duration", "扫弦时长" },
        { "Strum mode", "扫弦模式" },
        { "MPE Per String", "MPE 每弦独立" },
        { "Ch 2 = low string", "通道 2 = 低音弦" },
        { "Ch 1 = low string", "通道 1 = 低音弦" },
        { "KEYSWITCH MAP", "键位映射" },
        { "STRUM MODE KEYSWITCHES", "扫弦模式键位" },
        { "ACTION", "功能" },
        { "NOTE", "音符" },
        { "BEHAVIOR", "类型" },
        { "Unassigned", "未分配" },
        { "Below C2", "低于 C2" },
        { "Above C7", "高于 C7" },
        { "Choose a note below C2 or above C7. Selecting an assigned note swaps the two mappings.", "选择 C2 以下或 C7 以上的音符。选中已分配的键位会交换两者的映射。" },
        { "Active only in Strum mode.", "仅在扫弦模式下生效。" },
        { "Reset Keyswitches", "重置键位" },
        { "6-STRING TUNING", "六弦调音" },
        { "MIDI CC CONTROL", "MIDI CC 控制" },
        { "Physical Capo", "物理变调夹" },
        { "Clamped on fretboard (drag on neck)", "夹在指板上（可在琴颈拖动）" },
        { "Off (hidden on guitar view)", "关闭（吉他视图中隐藏）" },
        { "Fret Hand Position (0-20)", "左手把位（0-20）" },
        { "Moves neck bracket & auto-fingering", "移动琴颈标记与自动指法" },
        { "Palm Mute Depth", "掌根闷音深度" },
        { "Controls bridge muting damping", "控制琴桥闷音阻尼" },
        { "Guitar Volume", "吉他音量" },
        { "Controls master instrument volume", "控制乐器总音量" },
        { "Guitar Tone", "吉他音色" },
        { "Controls passive RC lowpass tone", "控制无源 RC 低通音色" },
        { "MIDI CC MONITOR:  Send any MIDI CC to test live routing", "MIDI CC 监视：发送任意 MIDI CC 可测试实时路由" },
        { "MIDI INPUT", "MIDI 输入" },
        { "MIDI Guitar: ON", "MIDI 吉他：开" },
        { "MIDI Guitar: OFF", "MIDI 吉他：关" },
        { "MPE: ON", "MPE：开" },
        { "MPE: OFF", "MPE：关" },
        { "Capo: ON", "变调夹：开" },
        { "Capo: OFF", "变调夹：关" },
        { "One MIDI channel per guitar string. Paused while MPE is enabled.", "每根弦一个 MIDI 通道。开启 MPE 时暂停。" },
        { "MPE Lower Zone. Enable MPE Per String for fixed string channels.", "MPE 低音区。需要固定弦通道时请开启「MPE 每弦独立」。" },
        { "Physical capo. Raises open string pitches and clamps the fretboard (frets 1-12).", "物理变调夹。整体升高空弦音高并夹住指板（1-12 品）。" },
        { "Default MPE member bend range. Incoming MIDI RPN can override it.", "MPE 成员通道的默认弯音范围。传入的 MIDI RPN 可覆盖它。" },
        { "Assign MPE channels 2-7 to fixed strings. Channel 1 controls the whole zone.", "把 MPE 通道 2-7 分配给固定琴弦。通道 1 控制整个区域。" },
        { "Audio idle", "音频空闲" },
        { "Standard", "标准" },
        { " keyswitch note", " 键位音符" },
        { "Off (Retrigger)", "关闭（重新触发）" },
        { "Hammer / Pull (Hold)", "击勾弦（按住）" },
        { "Legato slide (Hold)", "连奏滑音（按住）" },
        { "Next transition: Hammer / Pull", "下一个过渡：击勾弦" },
        { "Next transition: Slide", "下一个过渡：滑音" },
        { "Automatic string selection", "自动选弦" },
        { "Lock string 6", "锁定六弦" },
        { "Lock string 5", "锁定五弦" },
        { "Lock string 4", "锁定四弦" },
        { "Lock string 3", "锁定三弦" },
        { "Lock string 2", "锁定二弦" },
        { "Lock string 1", "锁定一弦" },
        { "Downstroke / Strings 6-4", "下扫 / 6-4 弦" },
        { "Upstroke / Strings 6-4", "上扫 / 6-4 弦" },
        { "Downstroke / Strings 5-3", "下扫 / 5-3 弦" },
        { "Upstroke / Strings 5-3", "上扫 / 5-3 弦" },
        { "Downstroke / Strings 4-2", "下扫 / 4-2 弦" },
        { "Upstroke / Strings 4-2", "上扫 / 4-2 弦" },
        { "Downstroke / Strings 3-1", "下扫 / 3-1 弦" },
        { "Upstroke / Strings 3-1", "上扫 / 3-1 弦" },
        { "Downstroke / Strings 6-3", "下扫 / 6-3 弦" },
        { "Upstroke / Strings 6-3", "上扫 / 6-3 弦" },
        { "Downstroke / Strings 5-2", "下扫 / 5-2 弦" },
        { "Upstroke / Strings 5-2", "上扫 / 5-2 弦" },
        { "Downstroke / Strings 4-1", "下扫 / 4-1 弦" },
        { "Upstroke / Strings 4-1", "上扫 / 4-1 弦" },
        { "Latch", "保持" },
        { "Hold", "按住" },
        { "Next note", "下个音符" },
        { "Trigger", "触发" },
        { "LEGATO", "连奏" },
        { "STRING SELECTION", "选弦" },
        { "STRUM / SELECTED RANGE", "扫弦 / 选中范围" },
        { "STRUM / FIXED RANGES", "扫弦 / 固定范围" },
        { "C0  |  Hammer / Pull (Hold)", "C0  |  击勾弦（按住）" },
        { "C#0  |  Legato slide (Hold)", "C#0  |  连奏滑音（按住）" },
        { "A0  |  Downstroke (Strum mode)", "A0  |  下扫（扫弦模式）" },
        { "A#0  |  Upstroke (Strum mode)", "A#0  |  上扫（扫弦模式）" },
        { "B0  |  Legato: Off (Retrigger)", "B0  |  连奏：关闭（重新触发）" },
        { "C1  |  Legato: Hammer-On / Pull-Off", "C1  |  连奏：击弦 / 勾弦" },
        { "C#1  |  Legato: Slide (Velocity -> Speed)", "C#1  |  连奏：滑音（力度 → 速度）" },
        { "D1  |  Articulation: Sustain", "D1  |  奏法：延音" },
        { "D#1  |  Articulation: Palm Mute", "D#1  |  奏法：掌根闷音" },
        { "E1  |  Articulation: Tapping", "E1  |  奏法：点弦" },
        { "Downstroke (Strings 4-1)", "下扫（4-1 弦）" },
        { "Upstroke (Strings 4-1)", "上扫（4-1 弦）" },
        { "Downstroke", "下扫" },
        { "Upstroke", "上扫" },
        { " (Strings ", "（" },
        { ")", " 弦）" },
        { "Lock string ", "锁定 " },
        { "Bend +/- ", "弯音 ±" },
        { "MPE Bend +/- ", "MPE 弯音 ±" },
        { " st", " 半音" },
        { "0 st", "0 半音" },
        { " ms", " 毫秒" },
        { "CAPO ", "变调夹 " },
        { "POS ", "把位 " },
        { " (Mod)", "（调制）" },
        { " (Vol)", "（音量）" },
        { " (Expr)", "（表情）" },
        { " (Pos)", "（把位）" },
        { " (Tone)", "（音色）" },
        { "LAST MIDI CC RECEIVED:  CC ", "最近收到的 MIDI CC：  " },
        { "Fret ", "第 " },
        { " fret (+", " 品（+" },
        { " st)", " 半音）" },
        { "Capo: F", "变调夹：第 " },
        { " -> ", " → " },
        { "  |  24 Frets  |  ", "  |  24 品  |  " },
        { "CC ", "CC " },
        { " string", " 弦" },
        { "String ", "第 " },
        { " fret", " 品" },
    };

    for (const auto& entry : table)
        if (std::strcmp (entry.en, english) == 0)
            return juce::String::fromUTF8 (entry.zh);

    return juce::String (english);
}
}
