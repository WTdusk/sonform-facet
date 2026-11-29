# SONFORM Facet

**中文** · [English](#english)

SONFORM Facet 是 WTdusk 开发的六弦物理建模电吉他音源。默认调弦从六弦到一弦为 **F2–A2–C3–G3–C4–E4**，每根弦可演奏到 24 品。音源实时合成弦振动，输出干净的 DI 信号，可在后面接入音箱和箱体模拟。

[下载 0.4.0 Windows x64 安装包](https://github.com/WTdusk/sonform-facet/releases/download/v0.4.0/SONFORM-Facet-0.4.0-Windows-x64-Setup.exe) · [发布页和便携 ZIP](https://github.com/WTdusk/sonform-facet/releases/tag/v0.4.0) · [版本说明](RELEASE.md) · [源码许可](LICENSE.md)

![SONFORM Facet 实际运行界面，显示可演奏的六弦指板、拾音器控件、奏法状态和 MIDI 键盘](docs/images/sonform-facet.png)

## 安装与上手

运行 Windows x64 安装包，勾选 **VST3**、**独立版**或两者，然后分别指定所选格式的安装路径。VST3 应放在宿主扫描的目录，例如 `C:\Program Files\Common Files\VST3`。

- **VST3**：安装后重新扫描插件，在乐器轨道加载 **SONFORM: Facet**。
- **独立版**：启动 `SONFORM Facet.exe`，在 Settings 选择音频设备和 MIDI 输入。也可直接用界面键盘试听。
- **手动安装**：从发布页下载并完整解压便携 ZIP。将整个 `SONFORM Facet.vst3` 文件夹复制到 VST3 目录，或直接运行独立版 EXE。

## 演奏

- **键盘**：默认通道 1 自动选弦，通道 2–7 可指定六弦至一弦。选择 **Melody first** 时，仍按住前音的短音程连奏优先留在原弦。
- **吉他控制器**：在顶栏打开 **MIDI Guitar**，按配置用通道 1–6 逐弦输入。可以反转通道顺序，并设置与控制器一致的弯音范围和调弦。
- **连奏**：在指定弦上重叠两个不同音高，即可击弦、勾弦或滑弦。松开高音会回到仍按住的低品。选择 **Legato slide**（MIDI 25）后可双向滑弦，并用时长滑杆调节速度。
- **扫弦**：打开 **Strum mode**，按住和弦后下扫或上扫。可以调节扫弦时长，也可以选用局部弦区。
- **物理变调夹（Capo）**：默认关闭且不在视图显示。点击顶栏 **Capo** 或在 **TUNING & CC** 开启后，可在 1–12 品间夹持并在指板上直接左右拖动，各弦有效空弦音高、击勾/滑音回落、扫弦、MPE 与底部键盘可演奏范围同步跟随。
- **音色**：调节桥位和颈位拾音器混合、掌根闷音与手位。桥档使用拟合的模态参数，颈档按拾音位置计算。

| MIDI 音符号 | 功能 |
| --- | --- |
| 19 / 20 | 下一次指定弦连奏采用击勾 / 滑音 |
| 21 / 22 | 按所选弦区下扫 / 上扫 |
| 24 / 25 | 持续采用击勾 / 连奏滑弦 |
| 26 / 27 / 28 | 延音 / 掌根闷音 / 点弦 |
| 29 / 30–35 | 自动选弦 / 锁定六弦至一弦 |

扫弦模式下，MIDI 0–13 也能按指定弦区触发。每对键依次为下扫、上扫，弦区依次为 6–4、5–3、4–2、3–1、6–3、5–2、4–1。以 MIDI 音符号为准，宿主的八度标签可能不同。

## MPE 演奏

将控制器或宿主设为 **MPE Lower Zone**，然后打开顶栏 **MPE**。通道 1 控制整区，默认由通道 2–16 发送音符。Facet 按可用品位自动选弦。推弦和揉弦可逐音控制，压力增加阻尼，CC74 调整泛音亮度，主通道 CC64 控制延音踏板。

需要固定按弦输入时，在 **TECHNIQUE & TONE** 打开 **MPE Per String**，将六根弦分配到通道 2–7，默认从一弦到六弦。打开 **Ch 2 = low string** 可反转顺序。固定发送通道 1–6 的控制器需先重映射到 2–7。

成员通道默认弯音范围为 ±48 半音，主通道为 ±2 半音。可在 **TECHNIQUE & TONE** 调整成员通道默认范围，Facet 也接收 MIDI RPN 配置。MPE 默认关闭，模式、弦序和手动弯音范围随工程保存。关闭 MPE 后恢复原有 MIDI Guitar、锁弦及扫弦设置。

## 从源码构建

Windows x64 需要 CMake 3.22 或更新版本，以及带「使用 C++ 的桌面开发」工作负载的 Visual Studio。以下命令在开发者终端运行。仓库包含 JUCE 9.0.2 和模型参数，构建和运行直接使用仓库内的源码与参数。

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

VST3 和独立版位于 `build/TelecasterFACGCE_artefacts/Release/`。仅构建 DSP 检查时，在配置命令中添加 `-DGUITAR_PLUGIN=OFF`。

使用 Inno Setup 6.4 或更新版本，在对应版本标签的干净源码副本中运行 `./build-installer.ps1`，可生成安装包及 SHA-256 文件。

项目源码采用 [GNU AGPL-3.0-only](LICENSE.md)。随附的 [JUCE](JUCE-9.0.2/LICENSE.md) 使用其 AGPLv3 许可选项，第三方代码保留各自的许可声明。

## English

SONFORM Facet is a physically modeled six-string electric guitar by WTdusk. Its default tuning is **F2–A2–C3–G3–C4–E4** from low to high, with 24 frets per string. It synthesizes string vibration in real time and sends a clean DI signal for use with your preferred amp and cabinet simulation.

[Windows x64 installer 0.4.0](https://github.com/WTdusk/sonform-facet/releases/download/v0.4.0/SONFORM-Facet-0.4.0-Windows-x64-Setup.exe) · [Release and portable ZIP](https://github.com/WTdusk/sonform-facet/releases/tag/v0.4.0) · [Release notes](RELEASE.md#english)

### Install and play

- **Installer** — Choose VST3, standalone, or both, and set the installation folder for each selected format.
- **VST3** — Rescan and load **SONFORM: Facet** on an instrument track. For a manual install, extract the portable ZIP and copy the entire `SONFORM Facet.vst3` bundle to your DAW’s VST3 folder.
- **Standalone** — Run `SONFORM Facet.exe`. Select your audio device and MIDI input in Settings, or use the on-screen keyboard.
- **MIDI** — Channel 1 selects strings automatically. Channels 2–7 address the low through high strings individually. Enable **MIDI Guitar** for six-channel controllers, with configurable string order, tuning, and bend range.
- **Performance** — Overlap notes on a string for hammer-ons, pull-offs, or slides. Select **Legato slide** (MIDI 25) for slides in either direction and set the duration with the slider. Use MIDI notes 26–28 for sustain, palm mute, and tapping. Enable **Strum mode**, hold a chord, and trigger downstrokes or upstrokes with notes 21 and 22.
- **Physical Capo** — Off and hidden by default. Enable **Capo** in the top bar or **TUNING & CC** to clamp frets 1–12 (draggable directly on the neck). Open-string pitches, pull-offs, strumming, MPE, and playable keyboard range follow the capo physically.

### MPE

Set your controller or host to **MPE Lower Zone** and turn on **MPE** in the top bar. Channel 1 controls the zone and channels 2–16 carry notes by default. Pitch bend, pressure, and CC74 control each note’s pitch, damping, and brightness. Manager-channel CC64 controls sustain.

For a fixed channel per string, enable **MPE Per String** in **TECHNIQUE & TONE**. Assign the high through low strings to channels 2–7, or turn on **Ch 2 = low string** to reverse the order. Remap controllers that only send string data on channels 1–6 to channels 2–7. The default bend ranges are ±48 semitones on member channels and ±2 on channel 1. The mode is off by default, and your project saves the mode, string order, and manual member bend range.

### Build and license

The PowerShell commands above build both formats and run the DSP and editor checks. Use CMake 3.22+ and Visual Studio with the Desktop development with C++ workload. JUCE 9.0.2 and the synthesis parameters are included in the repository.

SONFORM Facet is distributed under [GNU AGPL-3.0-only](LICENSE.md). [JUCE](JUCE-9.0.2/LICENSE.md) is used under its AGPLv3 option. Bundled third-party code retains its license notices.
