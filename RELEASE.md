# SONFORM Facet 0.2.0

Windows x64 · VST3 和独立版 · [English](#english)

- 新增 **MPE Lower Zone**。自动选弦时可逐音推弦、揉弦，并用压力和 CC74 调节阻尼和亮度。
- 新增 **MPE Per String**。通道 2–7 分别驱动六根弦，可反转弦序。通道 1 控制整区表达和延音踏板。
- MPE 默认关闭。开关、弦序和手动弯音范围随工程保存。旧工程继续使用原有输入方式。
- 反转弦序或切换 MPE 分弦方式时停止旧音，并保留踏板状态和已协商的弯音范围。延迟到达的松键不会停止同弦上的新音。

运行 Windows 安装包，可分别选择 VST3、独立版及其安装目录。便携 ZIP 可用于手动安装。安装包和便携 ZIP 都附有对应源码和许可证，并可用发布附件中的 SHA-256 校验值核对。二进制文件未作 Authenticode 签名。

[下载 0.2.0](https://github.com/WTdusk/sonform-facet/releases/tag/v0.2.0) · [演奏说明](README.md#mpe-演奏) · [旧版 0.1.0](https://github.com/WTdusk/sonform-facet/releases/tag/v0.1.0)

## English

Windows x64 · VST3 and standalone

- Added **MPE Lower Zone** with automatic string assignment and per-note pitch bend, pressure for damping, and CC74 for brightness.
- Added **MPE Per String** for fixed string assignment on channels 2–7, with reversible string order. Channel 1 controls zone expression and sustain.
- MPE is off by default. Projects save the mode, string order, and manual bend range. Existing projects keep their previous input mode.
- Changing MPE routing or string order stops sounding notes and keeps the pedal state and negotiated bend range. A late Note Off leaves the new note on that string sounding.

Use the Windows installer to choose VST3, standalone, or both and set each destination. The portable ZIP supports manual installation. Both packages include the corresponding source and license. SHA-256 checksums are provided with the release assets. The binaries are unsigned.

[Download 0.2.0](https://github.com/WTdusk/sonform-facet/releases/tag/v0.2.0) · [Playing guide](README.md#mpe) · [Previous release 0.1.0](https://github.com/WTdusk/sonform-facet/releases/tag/v0.1.0)
