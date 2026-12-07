# SONFORM Facet 0.4.6

Windows x64 · VST3 and standalone · [English](#english)

## 本版更新

- **Sustain 延音物理建模重构（全 6 弦 × 25 品 × Bridge / Neck 双拾音器）**：
  - 重建全 25 品 Sustain 物理模态参数库（`FacetSustain.h`），引入分级频率相关阻尼建模，消除旧版 0.95 s 后的反物理音量回涨（120/120 长音单调自然衰减）。
  - 显著修正 1 弦 E4 泛音倒挂与高频玻璃尾音、6 弦 F2/E2 的 2 次谐波塌陷与异常频偏、2 弦衰减偏慢与电平偏低、高把位（F07–F22）外推失真以及 Bridge / Neck 拾音器凹陷深度。
  - 按真实拨片释放瞬态重对齐起音相位与增益，全弦起音爆发自然干脆，并统一标定响度与 Single / Strum / MPE 演奏法保持一致。
- **两把吉他自由切换**：
  - **第 1 把琴（默认，原色漆面 + 玳瑁护板）**：使用新版 Sustain 模型，音色更贴近真实 Telecaster。
  - **第 2 把琴（青色漆面 + 白色护板 Telecaster）**：使用旧版 Sustain 模型，保留 0.4.5 原版温润长延音风味。
  - 二者主要在 **Sustain** 音色上有差别，其余演奏法（手掌闷音、点弦、滑音、击勾弦、扫弦、MPE 等）与引擎共用同一套实现。
  - 演奏页「标记: 音名」右侧新增双色漆面色卡小方块，支持一键切换、DAW 参数（`guitarModel`）自动化与工程状态保存；旧工程载入时默认使用第 1 把琴。
- **跨演奏法与高把位平滑连续性**：
  - Sustain → 轻度闷音（`Mute` 从 `0` 起平滑过渡）与 Sustain → 滑音（保持拾音器与模态参数平滑插值）彻底消除零点/首帧断层跳变；高把位 Neck 档相邻品位电平平滑正则化。
- **回归测试补强**：
  - `FacetDSPChecks` 新增两把吉他 Sustain 频谱/包络差异、满闷音与点弦逐样本一致校验；`FacetEditorChecks` 新增吉他切换小方块布局、默认状态与双向切换校验。

## 下载与验证

安装程序可分别安装 VST3 与独立版，包含 Facet 源码和 `LICENSE.md`，发布者为 **WTdusk**。二进制文件未做 Authenticode 数字签名。

- Windows x64 Release 构建通过（VST3 + Standalone + 安装包）。
- `facet_dsp` 与 `facet_editor` 测试均通过。
- 安装程序：`SONFORM-Facet-0.4.6-Windows-x64-Setup.exe`。

---

## English

### What’s changed

- **Sustain physical modeling overhaul (6 strings × 25 frets × Bridge & Neck pickups)**:
  - Rebuilt the full 25-fret Sustain modal parameter bank (`FacetSustain.h`) with hierarchical frequency-dependent damping, eliminating the unphysical >0.95 s late RMS swell (0/120 held-note swell violations).
  - Corrected S1 E4 harmonic inversion and glassy >2 kHz tails, S6 F2/E2 2nd-harmonic collapse and non-physical stretch, S2 decay and relative balance, upper-fret (F07–F22) response, and Bridge-to-Neck pickup comb nulls.
  - Re-aligned pick-release transient onsets for crisp, natural attacks across all 6 strings while preserving nominal gain staging across Single, Strum, and MPE Sustain.
- **Two selectable guitars**:
  - **Guitar 1 (default, natural finish + tortoiseshell pickguard)**: Uses the new Sustain model for higher Telecaster realism.
  - **Guitar 2 (cyan lacquer + 3-ply white pickguard Telecaster)**: Uses the legacy 0.4.5 Sustain model.
  - The two guitars differ primarily in **Sustain** tone and share the exact same engine for all other articulations (palm mute, tapping, slides, legato, strums, MPE, etc.).
  - Added a compact dual-tone finish swatch tile directly after the `LABELS: NOTE` button on the Player page, synced with the automatable `guitarModel` parameter (older projects default to Guitar 1).
- **Smooth cross-articulation & upper-fret continuity**:
  - Blended Sustain continuously into Palm Mute from `mute = 0` and preserved Sustain pickup/stiffness/loss interpolation across Sustain-to-Slide transitions; smoothed adjacent-fret Neck levels on upper frets.
- **Expanded regression tests**:
  - Added `FacetDSPChecks` coverage for Guitar 1 vs Guitar 2 Sustain differences and byte-identical Palm Mute/Tapping, plus `FacetEditorChecks` coverage for swatch placement and toggle behavior.

### Build and verification

The Windows x64 Release build (VST3, Standalone, and installer) succeeded. Both `facet_dsp` and `facet_editor` checks passed. The installer contains the Facet source and `LICENSE.md`; publisher metadata is **WTdusk**. The binaries are unsigned.
