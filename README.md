# SONFORM Facet

**中文** · [English](#english)

SONFORM Facet 是 **WTdusk** 开发的六弦物理建模电吉他音源，提供 Windows x64 VST3 与独立程序。它基于阻尼模态合成实时计算弦振动，无需加载采样，输出干净的 DI 信号，可在宿主中自由接入音箱和箱体模拟。

默认调弦从六弦到一弦为 **F1–A1–C2–G2–C3–E3（FACGCE）**，每根弦支持空弦至 24 品。
音名采用 Kontakt 的八度标法（中央 C 为 C3，MIDI 60）。

[下载 0.4.2 Windows x64 安装包](https://github.com/WTdusk/sonform-facet/releases/download/v0.4.2/SONFORM-Facet-0.4.2-Windows-x64-Setup.exe) · [发布页与便携 ZIP](https://github.com/WTdusk/sonform-facet/releases/tag/v0.4.2) · [版本说明](RELEASE.md) · [源码许可](LICENSE.md)

## 安装与上手

运行 Windows x64 安装包，勾选 **VST3**、**独立版**或两者，并分别指定安装目录。VST3 应安装到宿主会扫描的目录（例如 `C:\Program Files\Common Files\VST3`）。

- **VST3**：安装后在宿主中重新扫描插件，在乐器轨道加载 **SONFORM: Facet**。
- **独立版**：启动 `SONFORM Facet.exe`，在 Settings 中选择音频设备和 MIDI 输入，也可直接用界面指板或屏幕键盘试听。
- **手动安装**：从发布页下载并完整解压便携 ZIP，将整个 `SONFORM Facet.vst3` 目录包复制到宿主的 VST3 目录，或直接运行独立版 EXE。

## 界面与演奏

![SONFORM Facet 默认 PLAYER 演奏界面 / Default PLAYER view](docs/images/sonform-facet.png)

界面分为 **PLAYER** 与 **SETTINGS** 两个主页面，点击 **PLAYER** 页右上角齿轮可进入演奏控制子页（**Playing controls**）：

- **延音、闷音与点弦**：在 **Playing controls → ARTICULATION & LEGATO** 选择，或发送默认键位 **MIDI 26（Sustain）**、**27（Palm mute）**、**28（Tapping）**。切换从下一次拨弦或同弦换品生效，已响起的长音继续保留。点弦力度控制指尖敲击强弱与高次泛音，在专用弦通道按住低音再反复按下、松开高音即可点弦与勾回。
- **品丝建模与滑弦音色**：Facet 对品丝与弦的物理接触进行了独立建模——不同品位会按实际有效弦长与品位响应改变高频亮度、后期衰减与击勾电平；连奏滑弦（**Legato slide**，默认 **MIDI 25**，面板可调 **40–320 ms**，通过 MIDI 25 或 C#-1 触发时力度越大滑动越快）会沿用起始拨弦的余振，在过品时根据当前弦余振与滑移速度触发**品冠接触瞬态**（上滑截断旧弦段与下滑露出新品冠的支撑切换响应，及短暂的接触阻尼），并结合各弦上下滑的频谱倾斜与光面弦滑动接触泛音抑制，抵达目标品后自然衰减。旧工程 MIDI 14–18 和 120 均映射至同一连奏滑弦模式。
- **同弦击弦与勾弦**：在通道 2–7 指定一根弦并重叠两个不同音高，上行触发击弦，下行触发勾弦；松开高音回落低音时支持 MIDI Note Off 力度（未提供时按高音按键力度的 45% 估算）。
- **临时连奏键**：按住 **C-1（MIDI 12）** 临时使用击勾弦，按住 **C#-1（MIDI 13）** 临时使用连奏滑弦，松开后恢复原模式；两键同时按住时最后按下的键优先。扫弦模式开启时，C-1 / C#-1 继续用于触发 4–1 弦的下扫 / 上扫。
- **扫弦（Strum mode）**：在 **Playing controls → STRUM** 开启后，先按住和弦，再按 **A-1（MIDI 21）** 下扫或 **A#-1（MIDI 22）** 上扫（也可用界面 **Downstroke / Upstroke** 按钮）。支持 **10–90 ms** 扫弦时长（默认 32 ms）与局部弦区选择；通道 1 自动分弦，通道 2–7 可指定六弦至一弦。
- **物理变调夹（Physical Capo）**：默认关闭且不在指板显示。点击顶栏 **Capo** 或在 **SETTINGS → 6-STRING TUNING** 开启后，可在 1–12 品间夹持并在指板上直接左右拖动。有效空弦音高、击勾/滑弦回落、扫弦、MPE 及屏幕键盘音域同步跟随。
- **琴头朝向（Guitar Orientation）**：**PLAYER** 界面的电吉他默认采用**琴头朝左（Headstock Left）**布局，可在 **SETTINGS → GUITAR VIEW** 随时切换为 **Headstock Right（琴头朝右）**，并随工程状态自动保存。
- **拾音器与音色**：在 **Playing controls** 可调 3 档拾音器混合（琴桥至琴颈）、掌根闷音与手位。
- **参数名称语言**：宿主中显示的参数名称与插件面板文字都跟随系统语言——中文系统显示中文（如「弯音范围（半音）」「变调夹品位」「奏法与连奏」），英文系统保持英文。可用环境变量 `FACET_UI_LANG=zh` 或 `FACET_UI_LANG=en` 强制指定。品牌名（SONFORM / Facet）与键盘上的极简缩写（OF/HP/SU…）保持原样。

### 自定义键位（Keyswitch Map）

向下滚动 **SETTINGS** 页至 **KEYSWITCH MAP** 与 **STRUM MODE KEYSWITCHES**，点击任意动作右侧的音名即可改键，或选择 **Unassigned** 留空：

- 可选键位范围为 **严格低于 C1（MIDI 0–35）** 或 **严格高于 C6（MIDI 97–127）**。
- 选择已被占用的音名时，系统会自动将原键位互换给对方动作。
- **STRUM MODE KEYSWITCHES** 仅在扫弦模式开启时生效。
- 点击 **Reset Keyswitches** 可恢复出厂默认映射，自定义键位随宿主工程保存。

| 默认 MIDI 音符号（C3 = 60） | 功能 |
| --- | --- |
| **12 / 13**（C-1 / C#-1） | 按住临时切换击勾弦 / 滑弦（扫弦模式下触发 4–1 弦下扫 / 上扫） |
| **21 / 22**（A-1 / A#-1） | 按所选弦区下扫 / 上扫（扫弦模式） |
| **23 / 24 / 25**（B-1 / C0 / C#0） | 切换连奏：关闭 / 击勾弦 / 连奏滑弦 |
| **26 / 27 / 28**（D0 / D#0 / E0） | 切换奏法：延音 / 掌根闷音 / 点弦 |
| **29 / 30–35**（F0 / F#0–B0） | 自动选弦 / 锁定六弦至一弦 |
| **19–20、0–11**（出厂未分配，可自定义） | 下一次指定弦击勾 / 滑音（19/20）、其余局部弦区扫弦（0–11） |

### 指定弦与 MIDI Guitar

- **自动选弦与锁弦**：可在演奏控制页选择 **Auto string / Lock string**，或直接使用默认键位 **29（F0）** 恢复自动选弦、**30–35（F#0–B0）** 锁定六弦至一弦（均可在 Keyswitch Map 重映射）。锁弦后仅接受该弦当前调音的空弦至 24 品；自动模式下通道 1 自动分弦，通道 2–7 对应六弦至一弦。
- **MIDI Guitar**：在 **SETTINGS → MIDI INPUT** 开启后，通道 1–6 分别驱动一弦至六弦（点亮 **Ch 1 = low string** 可反转为六弦至一弦），弯音范围可设 **±1 至 ±24 半音**（默认 ±2），开关、通道顺序与弯音范围均随工程保存。

### MPE 演奏

在 **SETTINGS → MIDI INPUT** 开启 **MPE**，并将控制器或宿主设为 **MPE Lower Zone**（通道 1 为主通道，通道 2–16 为成员通道）：

- **自动分弦与逐音表达**：Facet 根据调弦、品位和手位自动分弦，最多同时发声六根弦。成员通道的 **Pitch Bend**（默认 ±48 半音，可调 1–96）、**Channel Pressure**（阻尼）与 **CC74**（泛音亮度）独立作用于对应音符；主通道负责整体区域弯音（默认 ±2 半音）与 **CC64** 延音踏板，并接收 RPN 6 与 RPN 0 配置。
- **MPE Per String**：开启后固定由通道 2–7 驱动一弦至六弦（开启 **Ch 2 = low string** 可反转顺序）。
- 开启 MPE 会暂时挂起 MIDI Guitar、锁弦与扫弦模式，关闭后恢复原有设置。

## 从源码构建

在 Windows x64 上准备 CMake 3.22+ 与 Visual Studio（「使用 C++ 的桌面开发」工作负载）。在仓库根目录下从开发者终端运行：

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `Facet_VST3`：`build/Facet_artefacts/Release/VST3/SONFORM Facet.vst3`（安装时保留整个目录包）。
- `Facet_Standalone`：`build/Facet_artefacts/Release/Standalone/SONFORM Facet.exe`。
- 仅构建和运行 DSP 测试时，配置命令加 `-DFACET_PLUGIN=OFF`。
- 使用 Inno Setup 6.4+ 在对应 `v<版本号>` 标签的干净源码检出中运行 `build-installer.ps1`，可生成安装程序与 `.sha256` 校验文件。

### macOS / Logic Pro

macOS 上同样使用 CMake，需 Xcode 或命令行工具。构建脚本会同时产出 **AU**（Logic Pro、GarageBand、MainStage 使用）、**VST3** 与独立版：

```
./build-mac.sh              # Release，本机架构
UNIVERSAL=1 ./build-mac.sh  # Release，arm64 + x86_64 通用二进制
./install-mac.sh            # 安装到 ~/Library/Audio/Plug-Ins 与 ~/Applications
./package-mac.sh            # 生成 dist/SONFORM-Facet-<版本>-macOS.pkg
./make-dmg.sh               # 把 pkg 与《安装说明》打成一个可分发的 .dmg
```

Logic Pro 只宿主 AU，不识别 VST3，因此 `FORMATS` 中必须保留 `AU`。安装后可用 `auval -v aumu Tfac Hpmd` 校验；校验通过即可在 **AU Instruments → WTdusk → SONFORM: Facet** 载入。

在 Logic 中演奏多通道功能时注意两点：轨道 MIDI 通道需设为 **All**，通道 2–7 的按弦分发才会生效；MPE 需配合 Logic 的 MIDI Mono Mode 与钢琴卷帘的 Note Expression 视图使用。

发布给其他 Mac 时，用 `CODESIGN_IDENTITY="Developer ID Application: …"` 指定证书，配合 `NOTARY_PROFILE` 完成公证，否则 Gatekeeper 会拦截。

没有付费的 Apple Developer Program 账号时只能 ad-hoc 签名，`spctl` 会判定 `rejected (no usable signature)`，接收方首次安装需要在 Finder 中右键 → 打开放行一次。`make-dmg.sh` 生成的 DMG 内附《安装说明.txt》，把这一步写清楚了。`package-mac.sh` 会前置检查证书类型，避免用开发证书打出看似可分发的包。

UI 字体按平台选择：Windows 使用 Segoe UI / Segoe Script，macOS 使用 Helvetica Neue / Snell Roundhand。

## 许可

SONFORM Facet 由 **WTdusk** 开发，项目源码采用 [GNU AGPL-3.0-only](LICENSE.md)。随附的 [JUCE 9.0.2](JUCE-9.0.2/LICENSE.md) 使用其 AGPLv3 许可选项，第三方代码保留各自的许可声明。

---

## English

SONFORM Facet is a physically modeled six-string electric guitar instrument by **WTdusk**, available as Windows x64 VST3 and Standalone. It synthesizes string vibration in real time with damped modal synthesis—no sample libraries required—and outputs a clean DI signal ready for your amp and cabinet chain.

Default tuning is **F1–A1–C2–G2–C3–E3 (FACGCE)** from low to high, with open through 24 frets per string.
Note names follow the Kontakt octave convention (middle C is C3, MIDI 60).

[Download 0.4.2 Windows x64 Installer](https://github.com/WTdusk/sonform-facet/releases/download/v0.4.2/SONFORM-Facet-0.4.2-Windows-x64-Setup.exe) · [Release & Portable ZIP](https://github.com/WTdusk/sonform-facet/releases/tag/v0.4.2) · [Release Notes](RELEASE.md#english)

### Install and play

- **Installer**: Run the Windows x64 setup wizard, choose **VST3**, **Standalone**, or both, and set the destination folder for each component.
- **VST3**: Rescan plug-ins in your DAW and load **SONFORM: Facet** on an instrument track. For manual installation, extract the portable ZIP and copy the entire `SONFORM Facet.vst3` bundle to your DAW’s VST3 folder.
- **Standalone**: Launch `SONFORM Facet.exe`, select your audio device and MIDI input in Settings, or play directly on the fretboard and on-screen keyboard.

### Interface & Performance

The UI is organized into **PLAYER** and **SETTINGS**, with a gear button on the **PLAYER** view opening **Playing controls**:

- **Articulations**: Switch between **Sustain** (MIDI 26), **Palm mute** (MIDI 27), and **Tapping** (MIDI 28). Changes apply to the next pluck or fret change while ringing notes continue naturally.
- **Fret Modeling & Slide Tone**: Facet models per-fret acoustic response (brightness, late decay, and hammer/pull levels) alongside physical fret-crown contact during slides. **Legato slide** (default MIDI 25, 40–320 ms in the panel; velocity controls speed via MIDI 25 or C#-1) carries the initial pluck’s vibration through the shift, exciting dynamic fret-contact transients when crossing crowns (both upward interception and downward release onto newly exposed crowns, with brief contact damping), combined with per-string directional spectral tilt and plain-string partial damping. Legacy MIDI notes 14–18 and 120 map to the same mode.
- **Hold Legato Keys**: Hold **C-1 (MIDI 12)** for temporary hammer-on/pull-off or **C#-1 (MIDI 13)** for temporary legato slide (last pressed wins; releasing restores your base mode). In Strum mode, C-1 and C#-1 trigger 4–1 downstrokes and upstrokes.
- **String Selection & Keyswitch Map**: Default keyswitches include **29 (F0)** for automatic string selection and **30–35 (F#0–B0)** to lock strings 6–1. In **SETTINGS → KEYSWITCH MAP**, you can remap any articulation, legato, string-lock, or strum action to notes below C1 or above C6 (or set **Unassigned**). Assigning an occupied note swaps bindings, **Reset Keyswitches** restores defaults, and mappings save with your project.
- **Strum Mode**: Enable **Strum mode** in **Playing controls → STRUM**, hold a chord, and trigger downstrokes/upstrokes with **A-1 (MIDI 21)** / **A#-1 (MIDI 22)** (10–90 ms duration, selectable string ranges).
- **Physical Capo**: Off and hidden by default. Enable **Capo** in the top bar or **SETTINGS → 6-STRING TUNING** to clamp frets 1–12 and drag directly on the neck. Open pitches, pull-offs, slides, strumming, MPE, and keyboard range all follow the capo.
- **Guitar Orientation**: The **PLAYER** view defaults to **Headstock Left**, and can be switched between **Headstock Left** and **Headstock Right** under **SETTINGS → GUITAR VIEW** (saved with your project).

### MIDI Guitar & MPE

- **MIDI Guitar**: Enable in **SETTINGS → MIDI INPUT** to drive strings 1–6 on channels 1–6 (toggle **Ch 1 = low string** to reverse), with configurable bend range (±1 to ±24 semitones, default ±2).
- **MPE**: Set your controller or host to **MPE Lower Zone** and enable **MPE**. Channel 1 acts as manager (±2 st default, CC64 sustain); channels 2–16 carry per-note pitch bend (±48 st default), channel pressure (damping), and CC74 (brightness). Enable **MPE Per String** to map strings to fixed channels 2–7 (**Ch 2 = low string** reverses order).

### macOS / Logic Pro

The same CMake project builds on macOS with Xcode or the Command Line Tools. The helper scripts produce **AU** (for Logic Pro, GarageBand and MainStage), **VST3**, and the standalone app:

```
./build-mac.sh              # Release, native architecture
UNIVERSAL=1 ./build-mac.sh  # Release, universal arm64 + x86_64
./install-mac.sh            # installs into ~/Library/Audio/Plug-Ins and ~/Applications
./package-mac.sh            # writes dist/SONFORM-Facet-<version>-macOS.pkg
./make-dmg.sh               # bundles the pkg and the install note into a .dmg
```

Logic Pro hosts Audio Units only — it never loads VST3 — so `AU` must stay in `FORMATS`. Validate with `auval -v aumu Tfac Hpmd`, then load **AU Instruments → WTdusk → SONFORM: Facet**.

Two Logic-specific notes: set the track's MIDI channel to **All** so the per-string channels 2–7 reach the plug-in, and use Logic's MIDI Mono Mode together with the piano roll's Note Expression view for MPE.

When distributing to other Macs, pass `CODESIGN_IDENTITY="Developer ID Application: …"` and `NOTARY_PROFILE` for signing and notarization, otherwise Gatekeeper blocks the plug-in.

Without a paid Apple Developer Program membership the build can only be signed ad-hoc, `spctl` reports `rejected (no usable signature)`, and the recipient has to Control-click → Open the package once. `make-dmg.sh` bundles a Chinese install note that walks through it, and `package-mac.sh` refuses anything that is not a Developer ID Application certificate.

UI faces are chosen per platform: Segoe UI / Segoe Script on Windows, Helvetica Neue / Snell Roundhand on macOS.

Both the parameter names reported to the host and the panel text follow the system language: a Chinese system shows Chinese (for example 「弯音范围（半音）」, 「变调夹品位」, 「奏法与连奏」), an English one keeps English. Set `FACET_UI_LANG=zh` or `FACET_UI_LANG=en` to override. Brand marks (SONFORM / Facet) and the compact key abbreviations (OF/HP/SU…) stay as they are.

### Build & License

Run the CMake commands above at the repository root with CMake 3.22+ and Visual Studio (Desktop development with C++). Pass `-DFACET_PLUGIN=OFF` to build and run DSP checks only.

SONFORM Facet is distributed under [GNU AGPL-3.0-only](LICENSE.md). [JUCE 9.0.2](JUCE-9.0.2/LICENSE.md) is used under its AGPLv3 option, and bundled third-party code retains its respective license notices.
