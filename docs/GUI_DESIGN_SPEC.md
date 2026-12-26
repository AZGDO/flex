# `flex` Native GUI — `cocos` Visual, Motion & Signature Animation Spec (`Tempered Steel`)

> **Locked Style Decision:** **`Tempered Steel`** (User-confirmed — `cocos Style 02 Precision Obsidian Tool` 85% + `Style 10 Terminal Code Monochrome` 15%, anchored directly to [docs/styles.css](styles.css), [docs/favicon.svg](favicon.svg), and [docs/assets/flex-blades.png](assets/flex-blades.png), layered over `Style 12 Native System Utility` OS window framing).
> **Design Discipline:** Sharp, calibrated, zero-ornament professional reverse-engineering instrument with **0ms instant response on `100+/day` IDA hotkeys** paired with **bespoke, Apple-grade 120Hz GPU animations** for Startup, Binary Analysis, Function Discovery, and Fear Mode.

---

## 1. Verified `Tempered Steel` Token Ladder (Dark Obsidian Default + Brushed Mineral Light)

*Programmatically verified via `cocos/scripts/color_math.py`: **0 WCAG 2.2 AA failures, 0 APCA-W3 `|Lc| < 60` warnings**. Authored as strict 3-tier W3C DTCG JSON compiled via `ui.tokens.resolve_dtcg_with(..., TierPolicy.Strict)` and `ui.tokens.oklch_to_srgba8`.*

### 1.1 5-Plane Surface, Ink, Border, Accent & Status Tokens

| `ui.tokens` Role | Dark Hex (Default) | Dark OKLCH | Light Hex (Brushed Mineral) | Light OKLCH | Worst-Plane Contrast (D / L) |
|---|---|---|---|---|---|
| `tones[0]` `surface.sunken` | `#090b0f` | `oklch(0.1492 0.0093 264.0)` | `#e8ebef` | `oklch(0.9389 0.0063 255.5)` | Disasm / Pseudo-C / Fear / Hex / CFG ground |
| `tones[1]` `surface.canvas` | `#0d0f13` | `oklch(0.1681 0.0090 264.3)` | `#f2f4f7` | `oklch(0.9665 0.0045 258.3)` | App shell & sidebar (`ΔL +1.88% / +2.76%`) |
| `tones[2]` `surface.elevated` | `#14171e` | `oklch(0.2047 0.0147 266.9)` | `#f8f9fb` | `oklch(0.9819 0.0029 264.5)` | Panes, CFG block body, toolbar (`+3.66% / +1.54%`) |
| `tones[3]` `surface.overlay` | `#1b2029` | `oklch(0.2426 0.0188 262.1)` | `#fcfdfe` | `oklch(0.9936 0.0017 247.8)` | Tab bars, CFG block header (`+3.79% / +1.17%`) |
| `tones[4]` `surface.floating` | `#232935` | `oklch(0.2804 0.0238 264.1)` | `#fdfdfe` | `oklch(0.9943 0.0013 286.4)` | `⌘K`, `G`/`X`/`N`/`Y` popovers (`+3.79% / +0.08%`) |
| `border.subtle / default / strong` | `rgba(231,234,240, 0.07 / 0.13 / 0.24)` | — | `rgba(19,23,30, 0.08 / 0.14 / 0.26)` | — | `1px` hairlines (`0.5px` on `≥2x` Retina); zero double `2px` seams |
| `ink.primary` | `#e7eaf0` | `oklch(0.9365 0.0087 264.5)` | `#13171e` | `oklch(0.2037 0.0153 261.6)` | `12.10:1 Lc -90.5` / `15.02:1 Lc +92.7` |
| `ink.secondary` | `#c1c9d7` | `oklch(0.8340 0.0214 261.8)` | `#3c4554` | `oklch(0.3884 0.0282 260.6)` | `8.75:1 Lc -69.9` / `8.09:1 Lc +80.4` |
| `ink.muted` | `#b0b9c9` | `oklch(0.7837 0.0248 262.1)` | `#535d6e` | `oklch(0.4761 0.0302 261.0)` | `7.38:1 Lc -60.6` / `5.56:1 Lc +70.8` |
| `cta.bg` / `cta.ink` | `#e7eaf0` / `#0d0f13` | — | `#13171e` / `#f6f8fa` | — | `15.92:1` / `16.87:1` |
| `accent` (`wash` / `rim`) | `#92bce6` (`13%` / `34%`) | `oklch(0.7801 0.0752 248.8)` | `#235282` (`10%` / `28%`) | `oklch(0.4307 0.0948 251.4)` | `7.33:1 Lc -60.3` / `6.75:1 Lc +75.6` |
| `status.ok / warn / err` | `#52cf8d` / `#ebae42` / `#f58a82` | `L 0.768 / 0.789 / 0.747` | `#146b42` / `#8a5300` / `#9e241f` | `L 0.468 / 0.494 / 0.461` | Min `6.14:1` dark / `5.29:1` light |

### 1.2 11-Role Syntax Palette (Verified on Both `sunken` & `elevated`)
- `syn.addr` `#92bce6` / `#235282` · `syn.bytes` `#a8b4c9` / `#535d6e` · `syn.mnem` `#92bce6` / `#1d4b7a` · `syn.reg` `#c1c9d7` / `#3c4554` · `syn.imm` `#e0b277` / `#8a5300` · `syn.sym` `#d8e5f5` / `#183554` · `syn.str` `#6ad19b` / `#146b42` · `syn.type` `#7ec9cf` / `#12636b` · `syn.cmt` `#b0b9c9` / `#535d6e` · `syn.xref` `#b8abfa` / `#553ba8` · `syn.unmodeled` `#f58a82` / `#9e241f` (always paired with `10%` wash + `2px` left bar + `[!]`/`[?]` glyph).

### 1.3 CVD-Safe CFG Edges & 14px Linear Navigation Band
- **CFG Edges (`|ΔL(true - false)| = +10.0%` D / `+7.7%` L + stroke-pattern backup):**
  - `Taken`: `#5ee09b` / `#157a4b`, solid `1.75px`, filled `TriInst` arrow, `T` badge.
  - `Not-Taken`: `#f07c73` / `#941e19`, dashed (`period: 6, duty: 0.65`), `1.5px`, hollow arrow, `F` badge.
  - `Unconditional`: `#92bce6` / `#235282`, solid `1.5px`.
  - `Loop Back`: `#ebae42` / `#8a5300`, long-dash (`period: 10, duty: 0.72`), `2.0px`, `↺` glyph.
  - `Switch Case`: `#b8abfa` / `#5b3fb3`, solid `1.5px`, `[case N]` pill.
  - `Unresolved Indirect`: `#f09b59` / `#a64312`, dotted (`period: 4, duty: 0.35`), `1.75px`, `[?]` badge.
  - `Crossing Halo`: `3.5px` `surface.sunken` under-stroke on foreground crossing edges.
- **14px Navigation Band:** `User Code` `#5c9be0`/`#2b65a1` · `Lib/PLT` `#45b8b0`/`#18827a` · `Extern` `#9d8ce6`/`#694ec2` · `.rodata` `#d9a24b`/`#b57414` · `.data`/`.bss` `#63a877`/`#3d8554` · `Unexplored` `#2b3240`/`#c2c9d4` · `OP_UNKNOWN` `#e66760`/`#c4302b` (protruding `2px` above bar) · `Current VA Needle` `2px ink.primary` + top `5px` `TriInst` caret.

---

## 2. Geometry, Concentric Radii & Typography

- **Concentric Radii (`R_outer = R_inner + pad`):** `r.cell = 2px` · `r.micro = 4px` (kbd/badges) · `r.ctrl = 6px` (buttons/inputs/tabs/rows/CFG blocks) · `r.track = 10px` (`6 + 4`) · `r.panel = 10px` · `r.modal = 12px` (`6 + 6` for `⌘K`/`G`/`X`). `squircle: false` (machined crispness).
- **Fonts (Tier A SIL OFL 1.1):** UI **`Geist`** (`400/500/600`) + Code/Hex/Tables **`JetBrains Mono`** (`400/500/600`, `TEXT_FLAG_TABULAR_NUMS` + `slashed-zero`, `ligatures: none` in Disasm/Hex, `TextOverflow.EllipsisMiddle` for long demangled symbols, zero `font-weight` shift on hover/active).
- **Density Scale:**
  - Disasm / Hex *(Compact)*: `12.0px` / **`20px` row** · *(Default)*: `12.5px` / **`22px` row** (1:1 synced height with C/Fear pane).
  - CFG block lines: `11.5–12.0px` / **`18px`**.
  - Sidebar / Table rows (`Functions`, `Strings`, `Xrefs`): `12.5px` / **`28px` row** (`≥ 16px` line-box prevents `g/j/p/q/y` descender clip; zero zebra stripes; `1px border.subtle` row dividers).
  - Chrome heights: Titlebar `38px` (`72px` macOS traffic-light inset) · Nav Band `14px` · Tab Bar `30px` · Left Rail `252px` (`[` toggle) · Right Inspector `320px` (`]` toggle) · Bottom Diagnostics `160px` (`⌘J` toggle) · Statusbar `24px`.

---

## 3. Frequency-Gated Motion Law (Sharp Precision + Apple-Grade Physics)

> **Golden Rule:** Never slow down an expert's hands. Every `100+/day` navigation/editing chord is **`0ms` instant** (`ui.motion.Curve.Snap`). Every spatial transition, state reveal, and live analysis process uses **physically modeled, interruptible, velocity-preserving `ui.motion` springs** with **exits 25–33% faster than entrances**, **`transform`/`opacity`/GPU-canvas only**, inside **`8.33 ms` (120 Hz ProMotion)**.

| Interaction Class | Timing / Blood `ui.motion` Spec | Behavior |
|---|---|---|
| `⌘K`, `G`, `X`, `N`, `Y`, `Tab`/`F5`, `Space`, `;`, `↑↓`/`j k`, `Esc`, Context Menu Open, Theme Switch (1-frame snap) | **`0ms` (`Curve.Snap`)** | Immediate frame-0 render & caret focus; zero repeat lag |
| Button press (`:active`) & icon tap | **`70ms`** (`SWIFT` `scale 0.98`) | Crisp tactile feedback |
| Popover / Tooltip / Inline Rename Anchor | `130ms` in / `90ms` out (`SWIFT`, `scale 0.96 → 1` at trigger origin) | First hover `450ms` delay; adjacent toolbar siblings **`0ms`** |
| Docked Inspector / Diagnostics Drawer / Segmented Pill Glide | **`ui.motion.SWIFT` (`0.20s` in / `0.15s` out, `bounce: 0.0`)** | Interruptible spring retargeting mid-flight (`v.spring`) |
| Modal Dialogs (Raw Binary Loader, Preferences, Snapshot Manager) | `180ms` in / `120ms` out (`SWIFT`, `scale 0.96 → 1` + scrim fade) | Anchored center, zero overshoot |
| CFG Camera Focus Jump (`G` inside Graph / Minimap Click) | **`ui.motion.SNAP` (`0.24s`, `bounce: 0.0`)** (instant if `> 3000px` or `Reduced`) | Smooth velocity-preserving pan/zoom to target basic block |
| Toast Stack (Undo Rename/Patch, Export Complete) | `260ms` in / `180ms` out (`SETTLE`), pauses timer on hover | `5–8s` Undo window; max 3 stacked |
| `prefers-reduced-motion` (`ui.MotionPref.Reduced`) | All spatial slides/scales collapse to `0ms` or `80ms` opacity fade | Signature animations switch to calm determinate opacity/bar telemetry |

---

## 4. Signature Apple-Grade Animations (Owned by Dedicated Neon XHigh Design Worker)

These **four original, unmistakable animations** are crafted specifically for `flex`'s brushed-steel blade & reverse-engineering identity (never generic loading spinners, never glowing purple blobs). All four use **velocity-regulated scalar clocks** (single monotonic `0.0..1.0` progress + spring color weights — zero discrete state teleports when a fast binary finishes in `33 ms`!) and run strictly on GPU `ui.canvas` + `paint_rect`/`paint_text` at **120 Hz** with **0 idle wakeups** once settled:

### 4.1 Startup Animation — *"Tempered Snap-Blade Assembly"* (~`520 ms` total, instant-skip on keypress/click or `Reduced`)
1. **Stage A — Precision Registration (`0–220 ms`):** On `surface.canvas` (`#0d0f13`), a razor-thin `1px` crosshair calibration hairline draws outward from center (`scaleX 0→1`, `ui.motion.SWIFT`) establishing the optical grid. The 4 geometric blade segments of `flex`'s `F` mark ([favicon.svg](favicon.svg)) glide into lock along their exact **30° snap-blade bevel vectors** (top blade from `-18px, -10px`; spine from `0, -14px`; cross-blade from `+16px, 0`; bottom honed steel-blue edge from `-10px, +14px`) with tightly staggered `32 ms` offsets and critically damped springs (`duration: 0.28s, bounce: 0.0`, final steel-blue cutting edge carries a whisper `bounce: 0.08` metallic click-in).
2. **Stage B — Honed Specular Glint (`220–380 ms`):** A single diagonal `45°` machined light sheen (`rgba(231,234,240,0.22)` feathered band, width `14px`) sweeps once across the assembled steel blades (`cubic-bezier(0.16, 1, 0.3, 1)`), illuminating the Tempered Steel Blue cutting edge (`#92bce6`) while subtle `tabular-nums` engine readiness ticks (`6 ARCHS · ELF/PE/MACH-O · 1T==10T`) fade in below (`opacity 0→1`, `translateY 4px→0`).
3. **Stage C — Shared-Element Morph to Workbench (`380–520 ms`):** The assembled blade mark smoothly shrinks & translates via `v.spring` (`duration: 0.26s, bounce: 0.0`) straight into its permanent `18×18px` slot in the top-left titlebar as the Welcome Card (or immediately opened binary workspace) fades in from `scale(0.985) → 1.0`. Pressing any key or clicking skips straight to frame final (`0ms`).

### 4.2 Binary Analysis Animation — *"Machined Caliper & Strata Scan"*
Triggered whenever a binary is opened/analyzed (scales seamlessly from `33 ms` fast binaries to `1.2 s+` massive 36k-function images via **velocity-regulated progress**, never flashing awkwardly on fast loads):
1. **Live Navigation Band Materialization:** The `14px` Linear Address Navigation Band acts as a real-time precision instrument. As `image` mmaps and parses headers/sections, a razor-sharp **`2px` Tempered Steel Blue caliper beam** (`#92bce6` with a `28px` feathered trailing `ui.canvas.Ctx.pulse` wake) sweeps left-to-right across the VA address space, **extruding actual section strata** (`.plt`, `.text`, `.rodata`, `.data`, `.eh_frame`, DWARF/ObjC/PDB) into place directly behind the beam rather than showing a fake indeterminate bar!
2. **Velocity-Regulated Lock-In (`cocos` §5.5):** A single continuous scalar `scan_p ∈ [0.0, 1.0]` tracks real phase progress (`mmap 10% → parse 25% → discover 70% → xrefs/types 92% → ready 100%`) through damped velocity smoothing (`vel += (desired - vel) * (1 - exp(-4.8*dt))`). When `scan_p` reaches `1.0`, the beam resolves into the `2px ink.primary` VA needle with a **single `140ms` crisp lock-in flash** along the `1px` titlebar hairline (`#92bce6 → #52cf8d` brief pulse, then settles back to quiet `border.subtle`).
3. **Live Telemetry Ribbon (`28px` collapsible strip):** Shows crisp `ui.kit.rolling_number` `tabular-nums` counters (`sections`, `symbols`, `strings`, `MB/s`) + phase breadcrumb (`MMAP → PARSE → DISCOVER → XREFS`) + instant `Cancel` (`Esc`), smoothly retracting via `ui.motion.SWIFT` (`180ms`) upon completion.

### 4.3 Function Discovery Animation — *"Frontier Crystallization & Call-Wave"*
Makes `flex`'s multi-stage parallel discovery (`discover` Stages 0–3: entry/exports/symbols → direct calls/jump tables → noreturn/tail-calls → gap scan) visually legible and thrilling:
1. **Nav-Band Micro-Ticks & Wave Strata:** As parallel `PoolTasks` chunks report newly discovered functions, `.text` regions on the Navigation Band **crystallize** from recessed `nav.unexplored` (`#2b3240`) into luminous `nav.func.regular` (`#5c9be0`) with subtle `120ms` luminance-settle pulses on newly claimed byte spans; discovered jump tables emit a brief `1px` violet tick (`#b8abfa`); `OP_UNKNOWN` regions snap up their `2px` coral warning ticks (`#e66760`).
2. **Progressive `ui.VList` & Frontier Card:** While scanning a large binary (`> 400 ms`), the active empty center pane displays a clean **Discovery Frontier Telemetry Plate** (a crisp `ui.canvas` live-drawn mini-matrix/constellation showing the 4 discovery stages lighting up with live `rolling_number` counts: `Entry/Sym`, `Calls`, `Jump Tables`, `Gap Scan`, and `insns/sec`). The instant the user clicks ANY streamed function in the left `ui.VList` (or discovery completes), the plate cross-dissolves (`150ms`) straight into the live Disassembly + Decompiler panes with zero jarring cut.

### 4.4 Fear Mode Animation — *"Tarjan SCC Wave Lattice & Compiler Oracle Pulse"*
Elevates `flex`'s unique compiler-checked Blood refactoring workflow (`--fear`) into a signature visual mode:
1. **Mode Shift Choreography (`Shift+Tab` / `Fear Mode` toggle):**
   - A `2px` honed Tempered Steel Blue → Emerald accent edge sweeps horizontally (`160ms`, `SWIFT`) across the Decompiler pane header as Structured C cross-morphs into `mod_NNNN.blood`, while the left rail smoothly switches to the **Tarjan SCC Bottom-Up Wave Tree** (`Wave 0 Leaves → Wave N Callers`).
   - Inline `// field: Owner.name (+0xOFF)` offset-folded annotations and `fear_unknown_mem` trust badges softly settle in (`120ms` opacity fade) without shifting line heights (`CLS = 0`).
2. **SCC Dependency Wave Cascade:** Inside the Fear Overview / SCC Graph tab, selecting a Wave highlights its strongly connected components and sends a single clean `ui.canvas.Ctx.pulse` trace along outgoing caller edges (leaves → callers), visually showing the analyst exact refactoring order.
3. **Live `blood check` Compiler Oracle Pulse:**
   - Every background `blood check` run drives a velocity-regulated **`2px` hairline scanner** directly across the top border of the Fear Diagnostics / Editor header (`#92bce6` while checking, smoothly decelerating toward `0.94` until the compiler exits).
   - **On `0 errors`:** Progress accelerates to `1.0`, cross-fades Tempered Steel Blue → Emerald (`#52cf8d`) over `smoothstep(0.52, 1.0, p)`, flashes a subtle `180ms` emerald rim pulse on the `✓ blood check · 0 err` pill, and settles cleanly to `0` idle GPU wakeups.
   - **On compiler diagnostic:** Snaps cleanly to `#f58a82` with a crisp `2px` left gutter marker on the exact offending `mod_NNNN.blood:line` and opens the Diagnostics dock (`ui.motion.SWIFT`, `180ms`).

---

## 5. Complete 11-State Matrix, App Icon & QA Gates

- **11-State Completeness:** Every view implements First-Run Empty (with `48px` blade mark & drop zone), Zero Filter Results (keeps filter mounted + `Clear`), Clean Oracle (`✓ 0 err`), Fast Load (`< 400 ms` zero spinner flash), Heavy Load (`> 400 ms` non-blocking Caliper & Frontier telemetry + `Cancel`), Populated 120Hz Nominal, Partial/Degraded (`OP_UNKNOWN`/`OP_INDIRECT_JUMP` inline badges + stripped-symbol TSV prompt), Inline Validation Error (preserves 100% typed input), Fatal/Compile Error (clickable `mod_NNNN.blood:line` + `Copy debug details`), External File Watch (`Reload | Diff`), and Read-Only/Permission-Gated tooltips.
- **Opt-In AI Assist Governance:** Collapsed & disabled by default; visually separates **`✓ Static / blood check Verified`** vs. **`✦ AI Hypothesis`**; never auto-mutates DB — emits per-item `Accept / Reject / Apply & Run blood check` cards with `Undo` toast and instant `Stop` (`Esc`).
- **App Icon (Brushed-Steel Snap-Blade `.icon` / `.svg` / `.ico`):** Evolved directly from [docs/favicon.svg](favicon.svg) (`0 FAIL, 0 WARN` in `brand_library.py check-svg`): `1024×1024` unmasked full-bleed macOS Tahoe `.icon` (Layer 0 `#0d0f13→#14171e` brushed obsidian plate · Layer 1 subtle 45° snap-scoreline · Layer 2 top 3 steel `#e7eaf0` `F` segments inside `760×760` safe zone with `≥ 8%` negative channels · Layer 3 bottom-left `#92bce6` honed cutting edge), verified across `Default / Dark / Clear / Tinted` + Linux `flex.svg` / `flex-symbolic.svg` + Windows `.ico`.
- **QA Gates Required Before Shipping:**
  1. `color_math.py`: `0` WCAG 2.2 AA / APCA `|Lc| < 60` failures; `|ΔL(true - false)| ≥ 7.7%`.
  2. `brand_library.py check-svg`: `0 FAIL, 0 WARN` on all custom SVGs; 100% Tier A OSS fonts.
  3. `blood test`: `0` steady-state heap allocations per frame (`ui.Window.headless`), `0` dropped CFG edges on 500-block switch test, `0` idle GPU wakeups after animations settle.
  4. Native macOS Metal visual QA (`flex-gui --headless --snap` + live window inspection): Dark & Light `Tempered Steel` at `1440×900` and `760×700` across Startup, Analysis, Discovery, Linear+C, CFG+Minimap, Fear Mode+Oracle, Hex+Xrefs, `⌘K`, Empty, and Error states.
