# SONFORM Facet 0.4.4

Windows x64 · VST3 and standalone · [English](#english)

## 本版更新

- **扫弦模式首音稳定性修复**：
  - 新增 12 ms 扫弦前置容错窗口（收到和弦音后 2 ms 防抖聚合），解决扫弦触发键比和弦音早到 1 个采样或数毫秒时第一下无声的问题；超过窗口或收到 All Notes Off / 模式切换时自动取消，不误触后续和弦。
  - 切换模式或 `prepareToPlay` 时清理按键开关路由状态并在每次 Note-On 重新解析，修复普通模式下按住 MIDI 12/13 切换到扫弦模式后首下被吞的问题。
  - 优化局部弦域（3/4 弦窗口及默认 4–1 弦）自动排弦优先级，优先把音符分配到当前扫弦范围内的弦上，避免排到范围外导致无声。
- **钢琴窗编辑与 MIDI 键盘输入优化**：
  - 同采样内 MIDI 事件改为零堆分配原地分级派发（`Note-Off / CC / 弯音` → `非扫弦键位开关` → `演奏音符` → `扫弦触发`），同时严格保留同一 `(通道, 音高)` 的 `Note-On → Note-Off` 先后顺序，确保键位开关与首音同拍对齐时首音立即生效且不挂音。
  - 普通键盘模式与扫弦模式新增 **CC64 延音踏板** 支持（保留用户自定义 CC 映射优先级），新增 **CC121（Reset All Controllers）** 复位弯音、踏板与临时连奏键。
  - 同弦/同品位重叠音符改为引用计数保持，防止同音首尾重叠时旧 `Note-Off` 提前掐断新音符；滑音模式下前音衰减至接近无声或临近寿命上限时自动回退为重新拨弦。
  - 点弦（Tapping）模式下行重叠音直接作为勾弦立刻发声，更符合 DAW 钢琴窗编辑直觉，同时保留先按低音再点高音回落的演奏方式。
  - 修复指板 UI 调弦联动松键、0 采样块键盘释放丢失、MIDI 越界保护及异步 CC 状态代际校验等边界问题。

## 下载与验证

安装程序可分别安装 VST3 与独立版，包含 Facet 源码和 `LICENSE.md`，发布者为 **WTdusk**。二进制文件未做 Authenticode 数字签名。

- Windows x64 Release 构建通过。
- `facet_dsp` 与 `facet_editor` 测试均通过。
- 安装程序：`SONFORM-Facet-0.4.4-Windows-x64-Setup.exe`。

---

## English

### What’s changed

- **Strum mode first-hit reliability fixes**:
  - Added a 12 ms grace window (with a 2 ms chord-settle window) when a strum trigger arrives slightly before the chord notes, preventing silent first strokes under human timing or DAW event ordering while expiring cleanly if no playable chord arrives.
  - Re-resolved keyswitch actions on Note-On and cleared cached routing on mode transitions and `prepareToPlay()`, fixing swallowed first strokes on MIDI 12/13 after switching from normal mode.
  - Updated partial-range strum auto-voicing to maximize in-range playable strings before minimizing fret cost.
- **Piano-roll & MIDI keyboard improvements**:
  - Implemented zero-allocation, in-place same-sample MIDI tier dispatch so keyswitches apply before same-beat notes while strictly preserving same-key `Note-On → Note-Off` order.
  - Added **CC64 sustain pedal** support to non-MPE keyboard and strum modes (respecting custom CC mappings) and **CC121 (Reset All Controllers)** handling for pitch bend, pedal, and momentary holds.
  - Added per-voice / per-fret overlap hold counting so overlapping same-pitch notes do not cut each other off on stale Note-Offs, plus automatic re-pluck fallback when sliding from a decayed note.
  - Enabled immediate pull-off excitation on descending overlapping notes in Tapping mode while preserving hold-lower → tap-higher → release-higher pull-offs.
  - Hardened MIDI bounds checking, 0-sample screen-keyboard releases, retuning fretboard releases, and async CC state-generation guards.

### Build and verification

The Windows x64 Release build succeeded. Both `facet_dsp` and `facet_editor` checks passed. The installer contains the Facet source and `LICENSE.md`; publisher metadata is **WTdusk**. The binaries are unsigned.
