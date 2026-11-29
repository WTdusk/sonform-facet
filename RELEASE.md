# SONFORM Facet 0.4.0

Windows x64 · VST3 和独立版 · [English](#english)

## 本版更新

- **品丝建模与滑弦音色优化**：
  - 新增**品冠接触建模（Fret Contact Modeling）**：上滑过品时依据当前弦余振与滑移速度动态触发品丝截断瞬态；下滑露出新品冠时将剩余弦振动投影到新支撑点，激发短促阻尼的接触响应与能量衰减，使滑弦与换品具备真实的物理过品质感。
  - 引入**分品位声学响应**与滑弦频谱塑形：按不同品位调整高频亮度、后期衰减与击勾电平，结合各弦上/下滑频谱倾斜及光面弦滑动接触对高次泛音的抑制，沿用起始拨弦余振穿过滑移并在抵达目标品后自然衰减。
  - 统一为单一 **Legato slide** 模式（默认 MIDI 25），支持同弦双向滑弦，面板可调 **40–320 ms**；旧键位 MIDI 14–18 和 120 均映射至该模式，移除自动滑入、松键滑出与落点重拨。
- **临时连奏键（Hold Legato Keys）**：按住 **C0（MIDI 12）** 临时切换为击勾弦，按住 **C#0（MIDI 13）** 临时切换为连奏滑弦（力度控制速度），松开后自动恢复原有模式；双键同时按住时后按优先，扫弦模式下继续触发 4–1 弦扫弦。
- **自定义键位映射（Keyswitch Map）**：在 **SETTINGS** 页面新增 **KEYSWITCH MAP** 与 **STRUM MODE KEYSWITCHES**，保留基础连奏、奏法、**指定弦（29 自动选弦 / 30–35 锁定 6–1 弦）** 与默认扫弦键位，支持重映射到 C2 以下或 C7 以上的任意键位，或设为 **Unassigned** 留空；选择已占用键位时自动互换，支持一键恢复出厂默认，并随宿主工程保存。
- **界面布局重构**：顶栏精简为 **PLAYER** 与 **SETTINGS** 两个主页面，**PLAYER** 页专注指板演奏与当前激活状态展示；点击右上角齿轮可进入 **Playing controls** 子页集中调节奏法、连奏、拾音器与扫弦参数。

## 下载与安装

从发布附件选择所需文件：

| 文件 | 用途 |
| --- | --- |
| `SONFORM-Facet-0.4.0-Windows-x64-Setup.exe` | Windows 安装向导，可分别勾选 VST3、独立版并指定安装路径。 |
| `SONFORM-Facet-0.4.0-Windows-x64.zip` | 便携包手动安装。解压后复制完整 `SONFORM Facet.vst3` 目录包，或直接运行独立版 EXE。 |
| `SHA256SUMS.txt` | 核对安装程序与便携 ZIP 的 SHA-256 校验值。 |

安装包与便携 ZIP 均附带对应源码与 `LICENSE.md`，发布者信息为 **WTdusk**（二进制文件未做 Authenticode 数字签名）。

## 兼容性与验证

- 兼容旧版本工程状态与参数回填（包含 Capo、Strum、MPE 及新增的 Keyswitch Map 映射）。
- Windows x64 Release 构建通过，`facet_dsp` 和 `facet_editor` 测试均通过。

---

## English

Windows x64 · VST3 and standalone

### What’s changed

- **Fret Modeling & Improved Slide Tone**:
  - Added **Fret Contact Modeling**: upward slides excite dynamic fret-crown interception transients scaled by remaining string vibration and slide speed; downward slides project remaining motion onto newly exposed crowns with brief contact damping and bridge/string support handover.
  - Added **per-fret acoustic response** (brightness, late decay, hammer/pull levels) alongside per-string directional spectral tilt and plain-string partial damping. Legato slides carry the initial pluck’s vibration through the shift and decay naturally after arrival.
  - Unified into a single **Legato slide** mode (default MIDI 25) supporting both directions on the same string (40–320 ms in the panel). Legacy MIDI notes 14–18 and 120 map to the same mode; automatic slide-in, release slide-out, and arrival re-picking have been removed.
- **Hold Legato Keys**: Hold **C0 (MIDI 12)** for temporary hammer-on/pull-off or **C#0 (MIDI 13)** for temporary legato slide (velocity controls speed), restoring your base mode on release (last pressed wins if both are held; in Strum mode they continue triggering 4–1 downstrokes/upstrokes).
- **Customizable Keyswitch Map**: Added **KEYSWITCH MAP** and **STRUM MODE KEYSWITCHES** in **SETTINGS**, preserving factory defaults for articulation, legato, **string selection/locking (29 Auto / 30–35 Strings 6–1)**, and strum triggers while allowing remapping below C2 or above C7 (or **Unassigned**). Selecting an already-assigned note swaps bindings automatically. Includes **Reset Keyswitches** and saves with host projects.
- **Refined UI Layout**: Streamlined top bar into **PLAYER** and **SETTINGS**, keeping the main fretboard focused while moving articulation, legato, pickup, and strum controls into **Playing controls** via the top-right gear button.

### Download and install

Choose an asset from the release attachments:

| File | Use |
| --- | --- |
| `SONFORM-Facet-0.4.0-Windows-x64-Setup.exe` | Windows setup wizard with separate destination selection for VST3 and Standalone. |
| `SONFORM-Facet-0.4.0-Windows-x64.zip` | Portable manual install. Extract and copy the full `SONFORM Facet.vst3` bundle or run the standalone EXE. |
| `SHA256SUMS.txt` | Verify SHA-256 checksums for the installer and portable ZIP. |

Both packages include corresponding source code and `LICENSE.md` under **WTdusk** publisher metadata (binaries are unsigned).

### Compatibility and verification

- Preserves project state compatibility and parameter backfilling from earlier releases, including Capo, Strum, MPE, and Keyswitch Map persistence.
- The Windows x64 Release build and both checks (`facet_dsp` and `facet_editor`) passed.
