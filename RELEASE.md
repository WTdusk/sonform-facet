# SONFORM Facet 0.4.5

Windows x64 · VST3 and standalone · [English](#english)

## 本版更新

- **手掌闷音物理建模全面升级**：
  - **弦号与品位接触阻尼缩放**：按有效弦长倒数 $q = 2^{f/12}$ 与六弦开弦惯性、缠弦特性重建近琴桥手掌接触阻尼模型，自然呈现低音缠弦（六弦/五弦）厚重 chug 延音与高音弦、高把位干脆收束的物理衰减规律。
  - **双极化基频模态（Dual-Polarization）**：新增与手掌平行的低损耗基频极化分量，在高频泛音快速吸收的同时保留清晰、自然的双斜率音高琴体。
  - **木质拨弦音头重构**：采用平滑 S 曲线起振释放，以模态谐波驱动 500 Hz–2 kHz 中频拨弦核并陡峭压制 4 kHz 以上高频毛刺；将拨片接触瞬态噪声压暗并同步融合至弦体起振，消除脱离琴弦的发散气声；优化全弦起振张力音高回落（Pitch Drop）至自然区间。
  - **力度动态与实时控制优化**：力度重点驱动起振速度、500 Hz–2 kHz 拨弦咬合与拨片瞬态，同时保持琴体音色稳定，并保留 13.5–17 dB 的轻鬼音至重音动态空间；延音过程中实时调节 `Mute` 旋钮/CC 保持瞬时位移连续无爆音，非闷音模式逐样本完全兼容。
- **回归测试补强**：
  - 在 `FacetDSPChecks` 中新增弦号/品位衰减比例、高频泛音优先衰减、力度起振亮度 vs 琴体稳定性、轻重力度动态范围、音高回落及 44.1 / 48 / 96 kHz 实时闷音自动化连续性测试。

## 下载与验证

安装程序可分别安装 VST3 与独立版，包含 Facet 源码和 `LICENSE.md`，发布者为 **WTdusk**。二进制文件未做 Authenticode 数字签名。

- Windows x64 Release 构建通过（VST3 + Standalone + 安装包）。
- `facet_dsp` 与 `facet_editor` 测试均通过。
- 安装程序：`SONFORM-Facet-0.4.5-Windows-x64-Setup.exe`。

---

## English

### What’s changed

- **Palm-mute physical modeling overhaul**:
  - **String-inertia & fret-length contact damping**: Rebuilt palm-bridge damping using inverse vibrating length $q = 2^{f/12}$ and per-string inertia/winding characteristics, delivering weighty low-string chug sustain alongside crisp upper-string and upper-fret tightening.
  - **Dual-polarization fundamental sustain**: Added a lower-loss fundamental polarization component parallel to the palm, yielding realistic two-slope decay that keeps pitched body intact as upper partials rapidly damp out.
  - **Cohesive wooden pick attack**: Replaced abrupt linear onset and high-shelf glare with a smooth S-curve string release and a 500 Hz–2 kHz midrange pluck core with steep >4 kHz rolloff, darkened pick-contact noise fused to the string onset, and subtler full-string pitch relaxation.
  - **Dynamic response & live control**: Coupled velocity primarily to onset speed, midrange pick bite, and transient contact while keeping body timbre stable and preserving 13.5–17 dB of ghost-note-to-accent dynamic range; preserved byte-identical non-muted output and glitch-free real-time `Mute` automation across 44.1 / 48 / 96 kHz.
- **Expanded DSP regression coverage**:
  - Added checks in `FacetDSPChecks` covering string/fret decay scaling, upper-partial damping order, velocity attack-vs-body separation, `pp→ff` dynamic range, pitch relaxation, and live `setMute()` displacement continuity.

### Build and verification

The Windows x64 Release build (VST3, Standalone, and installer) succeeded. Both `facet_dsp` and `facet_editor` checks passed. The installer contains the Facet source and `LICENSE.md`; publisher metadata is **WTdusk**. The binaries are unsigned.
