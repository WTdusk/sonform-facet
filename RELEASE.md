# SONFORM Facet 0.4.3

Windows x64 · VST3 and standalone · [English](#english)

## 本版更新

- **中英双语界面与实时切换**：新增完整的简体中文界面本地化（默认显示中文），可在 **设置 → 语言（SETTINGS → LANGUAGE）** 中随时实时切换 **中文** 与 **English**，语言选择随宿主工程与预设保存（旧工程加载默认中文）。
- **DAW 自动化参数汉化**：宿主自动化参数显示名与选项同步提供中文显示（保持原有参数 ID 不变，完全兼容历史工程）。
- **状态条排版自适应**：优化演奏页底部状态胶囊宽度计算，确保中文标签完整显示不裁切。

## 下载与验证

安装程序可分别安装 VST3 与独立版，包含 Facet 源码和 `LICENSE.md`，发布者为 **WTdusk**。二进制文件未做 Authenticode 数字签名。

- Windows x64 Release 构建通过。
- `facet_dsp` 与 `facet_editor` 测试均通过。
- 安装程序：`SONFORM-Facet-0.4.3-Windows-x64-Setup.exe`。

---

## English

### What’s changed

- **Bilingual UI (Chinese / English) with live switching**: Added full Simplified Chinese UI localization (defaulting to Chinese) with a **LANGUAGE / 语言** selector under **SETTINGS** to switch live between **中文** and **English**, saved with host projects and presets (legacy states default to Chinese).
- **Localized DAW automation parameters**: Host automation parameter display names and choices are localized into Chinese while preserving all internal parameter IDs for full backward compatibility.
- **Adaptive status strip layout**: Updated status pill sizing to measure rendered text width so Chinese labels fit cleanly without clipping.

### Build and verification

The Windows x64 Release build succeeded. Both `facet_dsp` and `facet_editor` checks passed. The installer contains the Facet source and `LICENSE.md`; publisher metadata is **WTdusk**. The binaries are unsigned.
