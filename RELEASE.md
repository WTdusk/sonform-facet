# SONFORM Facet 0.4.1

Windows x64 · VST3 and standalone · [English](#english)

## 本版更新

- **音名显示**与 Kontakt 一致，中央 C（MIDI 60）显示为 C3。实际音高和 MIDI 编号保持原值。
- **连奏滑弦**：滑动时减缓基音和低次泛音的衰减，让抵达目标品前的余音更清楚。实时合成手指摩擦声，随滑速和力度变化，绕弦上的摩擦声较明显。
- **单音拨弦**：扩大轻拨与重拨的音色差异，力度会影响高次泛音和音头。
- **扫弦**：扩大轻扫与重扫的力度差异。同一采样点收到和弦与扫弦键时，先更新按弦再触发扫弦。扫弦时隐藏指定弦控件并停用指定弦切换键。退出后恢复原来的指定弦、单音奏法与连奏设置。
- **4–1 弦扫弦键**：恢复 C-1 / C#-1（MIDI 12 / 13）的默认下扫 / 上扫绑定。单音模式下，这对键仍用于临时击勾弦 / 滑弦。旧工程若将扫弦动作保存为未分配，可在 Keyswitch Map 中单独补绑。

## 下载与验证

安装程序可分别安装 VST3 与独立版，包含 Facet 源码和 `LICENSE.md`，发布者为 **WTdusk**。二进制文件未做 Authenticode 数字签名。

- Windows x64 Release 构建通过。
- `facet_dsp` 与 `facet_editor` 测试均通过。
- 安装程序：`SONFORM-Facet-0.4.1-Windows-x64-Setup.exe`。

---

## English

### What’s changed

- **Note names** follow the Kontakt octave convention and display middle C (MIDI 60) as C3. Playback pitch and MIDI note numbers are unchanged.
- **Legato slides** retain more low-partial energy during travel, keeping the sustain clearer before arrival. Synthesized finger friction follows slide speed and velocity and is stronger on wound strings.
- **Single-note picking** has a wider tonal range across MIDI velocities, affecting upper partials and the attack.
- **Strumming** has a wider dynamic range. When chord and strum MIDI events arrive at the same sample, fretting updates before the stroke. Strum mode hides the string selection control and disables its keyswitches. Exiting restores the previous string selection, single-note articulation, and legato settings.
- **Strings 4–1 strum triggers** once again default to C-1 and C#-1 (MIDI 12 and 13) for downstrokes and upstrokes. The same keys still hold hammer/pull or slide in single-note mode. If an existing project saved either strum action as unassigned, rebind it in the Keyswitch Map.

### Build and verification

The Windows x64 Release build succeeded. Both `facet_dsp` and `facet_editor` checks passed. The installer contains the Facet source and `LICENSE.md`; publisher metadata is **WTdusk**. The binaries are unsigned.
