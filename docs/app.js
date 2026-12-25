/* ============================================================================
 * flex — Interactive Workbench, Fear Explorer, Benchmarks, 15-Pkg DAG & ⌘K
 * Zero-dependency, XSS-safe, clip-path sliding tabs, 0ms hotkeys, OS polarity.
 * ============================================================================ */
(() => {
  "use strict";

  const root = document.documentElement;
  const liveRegion = document.getElementById("live-region");
  const params = new URLSearchParams(window.location.search);

  function announce(msg) {
    if (!liveRegion) return;
    liveRegion.textContent = "";
    requestAnimationFrame(() => { liveRegion.textContent = msg; });
  }

  const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  }[c]));

  /* ------------------------------------------------------------------------
   * 1. Appearance Controller (Auto OS Sync + Dark / Light + URL Override)
   * ------------------------------------------------------------------------ */
  const osLightMq = window.matchMedia("(prefers-color-scheme: light)");
  const urlTheme = params.get("theme");
  let themePref = (urlTheme === "light" || urlTheme === "dark")
    ? urlTheme
    : (() => {
        try {
          const saved = localStorage.getItem("flex-theme-pref");
          return (saved === "light" || saved === "dark" || saved === "auto") ? saved : "auto";
        } catch { return "auto"; }
      })();

  function resolveTheme(pref) {
    if (pref === "light" || pref === "dark") return pref;
    return osLightMq.matches ? "light" : "dark";
  }

  function applyThemePref(pref, suppressTransition, persist) {
    themePref = pref;
    const resolved = resolveTheme(pref);
    if (suppressTransition) root.classList.add("theme-switching");
    root.setAttribute("data-theme", resolved);
    root.setAttribute("data-theme-pref", pref);
    const metaTheme = document.querySelector('meta[name="theme-color"]');
    if (metaTheme) metaTheme.setAttribute("content", resolved === "light" ? "#f5f6f8" : "#121213");

    document.querySelectorAll("[data-theme-pref]").forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.themePref === pref));
    });
    syncAllClipTabs(true);

    if (persist) {
      try { localStorage.setItem("flex-theme-pref", pref); } catch { /* ignore */ }
    }
    if (suppressTransition) {
      requestAnimationFrame(() => {
        requestAnimationFrame(() => root.classList.remove("theme-switching"));
      });
    }
  }

  function cycleTheme() {
    const cur = root.getAttribute("data-theme");
    const next = cur === "light" ? "dark" : "light";
    applyThemePref(next, true, true);
    announce(`Switched to ${next} mode`);
  }

  osLightMq.addEventListener?.("change", () => {
    if (themePref === "auto") applyThemePref("auto", true, false);
  });
  document.querySelectorAll("[data-theme-pref]").forEach((btn) => {
    btn.addEventListener("click", () => {
      const next = btn.dataset.themePref;
      applyThemePref(next, true, true);
      announce(`Appearance set to ${next}`);
    });
  });

  /* ------------------------------------------------------------------------
   * 2. Dual-Layer Clip-Path Seamless Sliding Tabs (0ms on mount & keyboard)
   * ------------------------------------------------------------------------ */
  const clipContainers = Array.from(document.querySelectorAll("[data-clip-tabs]"));
  const clipState = new WeakMap();

  function initClipTabs(container) {
    const buttons = Array.from(container.querySelectorAll(".seg-btn"));
    if (!buttons.length) return;
    const layer = document.createElement("div");
    layer.className = "seg-clip-layer";
    layer.setAttribute("aria-hidden", "true");
    layer.innerHTML = buttons.map((b) => `<span class="seg-clip-item">${esc(b.textContent)}</span>`).join("");
    container.appendChild(layer);
    container.dataset.clipReady = "true";
    clipState.set(container, { buttons, layer });

    container.addEventListener("keydown", () => {
      container.dataset.instant = "true";
    });
    container.addEventListener("pointerdown", () => {
      container.dataset.instant = "false";
    });
  }

  function syncClipTab(container, instant) {
    const st = clipState.get(container);
    if (!st) return;
    const active = st.buttons.find((b) => b.getAttribute("aria-selected") === "true" || b.getAttribute("aria-pressed") === "true");
    if (!active) return;
    const prevInstant = container.dataset.instant;
    if (instant) container.dataset.instant = "true";

    const layerW = st.layer.offsetWidth;
    if (layerW > 0) {
      const leftPx = Math.max(0, active.offsetLeft - 3);
      const rightPx = Math.max(0, layerW - (leftPx + active.offsetWidth));
      st.layer.style.setProperty("--cl", `${leftPx.toFixed(1)}px`);
      st.layer.style.setProperty("--cr", `${rightPx.toFixed(1)}px`);
    }
    if (instant) {
      requestAnimationFrame(() => { container.dataset.instant = prevInstant || "false"; });
    }
  }

  function syncAllClipTabs(instant) {
    clipContainers.forEach((c) => syncClipTab(c, instant));
  }

  clipContainers.forEach(initClipTabs);
  if ("ResizeObserver" in window) {
    const ro = new ResizeObserver((entries) => {
      for (const entry of entries) syncClipTab(entry.target, true);
    });
    clipContainers.forEach((c) => ro.observe(c));
  }
  applyThemePref(themePref, false, false);

  /* ------------------------------------------------------------------------
   * 3. Semantic Icon Persistence (data-jiggling completes hover arc smoothly)
   * ------------------------------------------------------------------------ */
  document.addEventListener("animationstart", (e) => {
    if (e.animationName === "icon-pop" && e.target instanceof Element) {
      e.target.setAttribute("data-jiggling", "");
    }
  });
  const clearJiggle = (e) => {
    if (e.animationName === "icon-pop" && e.target instanceof Element) {
      e.target.removeAttribute("data-jiggling");
    }
  };
  document.addEventListener("animationend", clearJiggle);
  document.addEventListener("animationcancel", clearJiggle);

  /* ------------------------------------------------------------------------
   * 4. Pointer-Tracking Corner Speculars (.edge-highlight) & Blade Parallax
   * ------------------------------------------------------------------------ */
  const fineMotion =
    window.matchMedia("(hover: hover) and (pointer: fine)").matches &&
    !window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  if (fineMotion) {
    document.querySelectorAll(".edge-highlight").forEach((card) => {
      card.addEventListener("pointermove", (e) => {
        const r = card.getBoundingClientRect();
        const hx = (((e.clientX - r.left) / Math.max(1, r.width)) * 100).toFixed(1);
        const hy = (((e.clientY - r.top) / Math.max(1, r.height)) * 100).toFixed(1);
        card.style.setProperty("--hx", `${hx}%`);
        card.style.setProperty("--hy", `${hy}%`);
      });
    });

    const bladeStage = document.getElementById("blade-stage");
    if (bladeStage) {
      bladeStage.addEventListener("pointermove", (e) => {
        const r = bladeStage.getBoundingClientRect();
        const nx = (e.clientX - r.left) / Math.max(1, r.width) - 0.5;
        const ny = (e.clientY - r.top) / Math.max(1, r.height) - 0.5;
        bladeStage.style.setProperty("--px", `${(nx * 10).toFixed(1)}px`);
        bladeStage.style.setProperty("--py", `${(ny * 6).toFixed(1)}px`);
      });
      bladeStage.addEventListener("pointerleave", () => {
        bladeStage.style.setProperty("--px", "0px");
        bladeStage.style.setProperty("--py", "0px");
      });
    }
  }

  /* ------------------------------------------------------------------------
   * 5. Scroll Progress Hairline, Header Hairline Fallback & Scroll-Spy Rail
   * ------------------------------------------------------------------------ */
  const progressFill = document.getElementById("progress-fill");
  const siteHeader = document.getElementById("site-header");
  const navLinks = Array.from(document.querySelectorAll(".nav-links a"));
  const spyLinks = Array.from(document.querySelectorAll(".spy-link"));
  const observedIds = ["top", "breakthroughs", "workbench", "fear-mode", "benchmarks", "architecture", "quickstart"];
  const observedSections = observedIds.map((id) => document.getElementById(id)).filter(Boolean);

  let scrollRaf = 0;
  function updateScroll() {
    scrollRaf = 0;
    const y = window.scrollY;
    if (siteHeader) siteHeader.classList.toggle("is-scrolled", y > 10);
    if (progressFill) {
      const maxScroll = Math.max(1, document.documentElement.scrollHeight - window.innerHeight);
      const frac = Math.max(0, Math.min(1, y / maxScroll));
      progressFill.style.transform = `scaleX(${frac.toFixed(4)})`;
    }
  }
  window.addEventListener("scroll", () => {
    if (!scrollRaf) scrollRaf = requestAnimationFrame(updateScroll);
  }, { passive: true });
  updateScroll();

  function setActiveSection(id) {
    navLinks.forEach((a) => a.classList.toggle("active", a.getAttribute("href") === `#${id}`));
    spyLinks.forEach((a) => a.classList.toggle("is-active", a.dataset.spy === id));
  }
  setActiveSection("top");

  if ("IntersectionObserver" in window && observedSections.length) {
    const spy = new IntersectionObserver((entries) => {
      let best = null;
      for (const e of entries) {
        if (e.isIntersecting && (!best || e.intersectionRatio > best.intersectionRatio)) best = e;
      }
      if (best) setActiveSection(best.target.id);
    }, { rootMargin: "-18% 0px -56% 0px", threshold: [0.05, 0.25, 0.5] });
    observedSections.forEach((s) => spy.observe(s));
  }

  /* ------------------------------------------------------------------------
   * 6. Mobile Drawer (focus restoration + Esc)
   * ------------------------------------------------------------------------ */
  const menuBtn = document.getElementById("menu-toggle");
  const drawerCloseBtn = document.getElementById("drawer-close");
  const drawer = document.getElementById("mobile-drawer");
  const scrim = document.getElementById("drawer-scrim");
  let drawerOpen = false;

  function setDrawer(open) {
    if (!drawer || !scrim) return;
    drawerOpen = open;
    menuBtn?.setAttribute("aria-expanded", String(open));
    if (open) {
      drawer.hidden = false;
      scrim.hidden = false;
      requestAnimationFrame(() => {
        drawer.classList.add("open");
        scrim.classList.add("open");
        drawerCloseBtn?.focus();
      });
    } else {
      drawer.classList.remove("open");
      scrim.classList.remove("open");
      setTimeout(() => {
        if (!drawerOpen) {
          drawer.hidden = true;
          scrim.hidden = true;
        }
      }, 150);
      menuBtn?.focus();
    }
  }
  menuBtn?.addEventListener("click", () => setDrawer(!drawerOpen));
  drawerCloseBtn?.addEventListener("click", () => setDrawer(false));
  scrim?.addEventListener("click", () => setDrawer(false));
  drawer?.querySelectorAll("a").forEach((a) => a.addEventListener("click", () => setDrawer(false)));

  /* ------------------------------------------------------------------------
   * 7. Blur-Masked Copy -> Check Morph Helper + Fallback Selection
   * ------------------------------------------------------------------------ */
  const copyTimers = new WeakMap();

  async function copyTextWithFeedback(btn, text, fallbackNode) {
    const label = btn?.querySelector(".copy-text");
    const morph = btn?.querySelector(".copy-morph");
    try {
      await navigator.clipboard.writeText(text);
      if (copyTimers.has(btn)) clearTimeout(copyTimers.get(btn));
      btn?.classList.add("is-copied");
      if (morph) morph.dataset.copied = "true";
      if (label) label.textContent = "Copied";
      announce("Copied to clipboard");
      const timer = setTimeout(() => {
        btn?.classList.remove("is-copied");
        if (morph) morph.dataset.copied = "false";
        if (label) label.textContent = "Copy";
      }, 1500);
      copyTimers.set(btn, timer);
    } catch {
      if (fallbackNode) {
        const range = document.createRange();
        range.selectNodeContents(fallbackNode);
        const sel = window.getSelection();
        sel?.removeAllRanges();
        sel?.addRange(range);
      }
      announce("Copy unavailable — text selected, press Ctrl+C or Cmd+C");
    }
  }

  const heroBuildBtn = document.getElementById("copy-hero-build");
  const heroBuildCode = document.getElementById("hero-build-cmd");
  heroBuildBtn?.addEventListener("click", () => {
    if (heroBuildCode) copyTextWithFeedback(heroBuildBtn, heroBuildCode.textContent, heroBuildCode);
  });

  /* ------------------------------------------------------------------------
   * 8. Deterministic Zero-Dep Syntax Highlighter (XSS-safe)
   * ------------------------------------------------------------------------ */
  const KW_BLOOD = new Set([
    "namespace", "pub", "const", "fn", "let", "mut", "while", "true", "false", "if",
    "else", "match", "return", "break", "for", "in", "struct", "u8", "u16", "u32",
    "u64", "i64", "bool", "str", "Mem", "Vec", "V256", "Package"
  ]);
  const KW_C = new Set([
    "uint64_t", "uint32_t", "uint128_t", "uint64_u", "uint128_u", "uintptr_t",
    "v256_t", "float", "double", "int", "void", "if", "else", "for", "while",
    "return", "break", "typedef"
  ]);

  function highlightLine(line, lang) {
    if (lang === "tsv") {
      if (line.startsWith("//")) return `<span class="tok-cmt">${esc(line)}</span>`;
      return esc(line).replace(/\b0x[0-9a-fA-F]+\b/g, (m) => `<span class="tok-num">${m}</span>`);
    }
    if (lang === "sh") {
      const trim = line.trimStart();
      if (trim.startsWith("#")) return `<span class="tok-cmt">${esc(line)}</span>`;
      return esc(line)
        .replace(/(&#39;[^&#]*&#39;|&quot;[^&]*&quot;)/g, '<span class="tok-str">$1</span>')
        .replace(/(^|\s)(--?[a-zA-Z0-9_-]+)/g, '$1<span class="tok-kw">$2</span>');
    }

    let codePart = line;
    let cmtPart = "";
    const cmtIdx = line.indexOf("//");
    if (cmtIdx !== -1) {
      codePart = line.slice(0, cmtIdx);
      cmtPart = line.slice(cmtIdx);
    } else if (line.trimStart().startsWith("/*") || line.trimStart().startsWith("*")) {
      return `<span class="tok-cmt">${esc(line)}</span>`;
    }

    const kwSet = lang === "c" ? KW_C : KW_BLOOD;
    const tokenRe = /("(?:\\.|[^"\\])*")|(\b0x[0-9a-fA-F]+(?:u64|u32|u)?\b|\b\d+(?:u64|u32|u)?\b)|(\b[A-Za-z_][A-Za-z0-9_]*\b)/g;
    let out = "";
    let last = 0;
    let m;
    while ((m = tokenRe.exec(codePart)) !== null) {
      out += esc(codePart.slice(last, m.index));
      if (m[1]) {
        out += `<span class="tok-str">${esc(m[1])}</span>`;
      } else if (m[2]) {
        out += `<span class="tok-num">${esc(m[2])}</span>`;
      } else if (m[3]) {
        const w = m[3];
        if (kwSet.has(w)) {
          out += `<span class="tok-kw">${esc(w)}</span>`;
        } else if (w.startsWith("fear_") || w.startsWith("fd_v_") || w.startsWith("f_") || w.startsWith("OS_")) {
          out += `<span class="tok-fn">${esc(w)}</span>`;
        } else {
          out += esc(w);
        }
      }
      last = tokenRe.lastIndex;
    }
    out += esc(codePart.slice(last));
    if (cmtPart) out += `<span class="tok-cmt">${esc(cmtPart)}</span>`;
    return out;
  }

  /* ------------------------------------------------------------------------
   * 9. Band 2 — Interactive Workbench (4 Specimens, <=74-col clean lines)
   * ------------------------------------------------------------------------ */
  const SPECIMENS = {
    arm64: {
      arch: "ARM64 · Mach-O 64",
      disasmMeta: "-[Greeter greet:] · 10 insns · 1 block",
      srcMeta: "blood check & build clean",
      cmds: {
        fear: "flex decompile test_objc_arm64 --function '-[Greeter greet:]' --fear",
        c:    "flex decompile test_objc_arm64 --function '-[Greeter greet:]'",
      },
      disasm: [
        { hdr: "; -[Greeter greet:] @ 0x100000868" },
        { addr: "100000868", bytes: "d10083ff", asm: "sub   sp, sp, #0x20", g: 1, note: "Allocate 32-byte stack frame" },
        { addr: "10000086c", bytes: "f9000fe0", asm: "str   x0, [sp, #0x18]", g: 2, note: "Spill self (x0) into local_18" },
        { addr: "100000870", bytes: "f9000be1", asm: "str   x1, [sp, #0x10]", g: 2, note: "Spill _cmd (x1) into local_10" },
        { addr: "100000874", bytes: "b9000fe2", asm: "str   w2, [sp, #0xc]", g: 2, note: "Spill 32-bit arg (w2) into local_c" },
        { addr: "100000878", bytes: "b9400fe8", asm: "ldr   w8, [sp, #0xc]", g: 3, note: "Reload 32-bit arg into w8" },
        { addr: "10000087c", bytes: "f9400fe9", asm: "ldr   x9, [sp, #0x18]", g: 4, note: "Reload self pointer into x9" },
        { addr: "100000880", bytes: "b9400929", asm: "ldr   w9, [x9, #0x8]", g: 4, note: "Load Greeter.count ivar at +0x8" },
        { addr: "100000884", bytes: "0b090100", asm: "add   w0, w8, w9", g: 5, note: "32-bit wrapping addition into w0" },
        { addr: "100000888", bytes: "910083ff", asm: "add   sp, sp, #0x20", g: 6, note: "Tear down 32-byte stack frame" },
        { addr: "10000088c", bytes: "d65f03c0", asm: "ret", g: 6, note: "Return w0 to caller" },
      ],
      fear: [
        { t: "// -[Greeter greet:] @ 0x100000868 | arch=arm64 | insns=10" },
        { t: "pub fn f___Greeter_greet__(" },
        { t: "    mut mem: Mem, a0: u64, a1: u64, a2: u64," },
        { t: "    a3: u64, a4: u64, a5: u64," },
        { t: ") -> u64 {" },
        { t: "    let __r = Vec.with_capacity<u64>(32u64)" },
        { t: "    for _i in 0u64..32u64 { __r.push(0u64) }" },
        { t: "    __r[0u64] = a0; __r[1u64] = a1; __r[2u64] = a2" },
        { t: "    mem.sp = fear_sub(mem.sp, 32u64)", g: 1 },
        { t: "    fear_store_u64(mut mem, fear_add(mem.sp, 24u64), __r[0u64])", g: 2 },
        { t: "    fear_store_u64(mut mem, fear_add(mem.sp, 16u64), __r[1u64])", g: 2 },
        { t: "    let w2 = fear_trunc(__r[2u64], 32u64)", g: 2 },
        { t: "    fear_store_u32(mut mem, fear_add(mem.sp, 12u64), w2)", g: 2 },
        { t: "    __r[8u64] = fear_load_u32(mem, fear_add(mem.sp, 12u64))", g: 3 },
        { t: "    __r[9u64] = fear_load_u64(mem, fear_add(mem.sp, 24u64))", g: 4 },
        { t: "    // field: Greeter.count (+0x8)", g: 4 },
        { t: "    __r[9u64] = fear_load_u32(mem, fear_add(__r[9u64], 8u64))", g: 4 },
        { t: "    let sum = fear_add(fear_trunc(__r[8u64], 32u64),", g: 5 },
        { t: "                       fear_trunc(__r[9u64], 32u64))", g: 5 },
        { t: "    __r[0u64] = fear_trunc(sum, 32u64)", g: 5 },
        { t: "    mem.sp = fear_add(mem.sp, 32u64)", g: 6 },
        { t: "    return __r[0u64]", g: 6 },
        { t: "}" },
      ],
      c: [
        { t: "// -[Greeter greet:] @ 0x100000868 | arch=arm64 | insns=10" },
        { t: "uint64_t f___Greeter_greet__(" },
        { t: "    uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3," },
        { t: "    uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7" },
        { t: ") {" },
        { t: "    uint64_t x0 = a0, x1 = a1, x2 = a2;" },
        { t: "    uint64_t x8, x9;" },
        { t: "    uint64_t local_18, local_10;", g: 1 },
        { t: "    uint32_t local_c;", g: 1 },
        { t: "" },
        { t: "    local_18 = x0;", g: 2 },
        { t: "    local_10 = x1;", g: 2 },
        { t: "    local_c = x2;", g: 2 },
        { t: "    x8 = local_c;", g: 3 },
        { t: "    x9 = local_18;", g: 4 },
        { t: "    x9 = *(uint32_t *)(x9 + 0x8);", g: 4 },
        { t: "    x0 = (uint32_t)(x8 + x9);", g: 5 },
        { t: "    return x0;", g: 6 },
        { t: "}" },
      ],
    },
    x86_loop: {
      arch: "x86-64 · ELF64",
      disasmMeta: "list_sum · 9 insns · 4 blocks · 29 bytes",
      srcMeta: "Direct-SSA loop structuring · 0 unknowns",
      cmds: {
        fear: "flex decompile demo.so --function list_sum --fear",
        c:    "flex decompile demo.so --function list_sum",
      },
      disasm: [
        { hdr: "; list_sum @ 0x1100 (clang -O2 -shared)" },
        { addr: "00001100", bytes: "31c0", asm: "xor   eax, eax", g: 1, note: "Zero accumulator before null guard" },
        { addr: "00001102", bytes: "4885ff", asm: "test  rdi, rdi", g: 1, note: "Check if head == NULL" },
        { addr: "00001105", bytes: "7415", asm: "je    short 0x111c", g: 1, note: "Early return 0 when head == NULL" },
        { addr: "00001107", bytes: "660f1f84…", asm: "nop   [rax+rax]", g: 2, note: "Loop alignment padding (folded out)" },
        { addr: "00001110", bytes: "480307", asm: "add   rax, [rdi]", g: 3, note: "Load Node.value (+0x0) and accumulate" },
        { addr: "00001113", bytes: "488b7f08", asm: "mov   rdi, [rdi+8]", g: 4, note: "Advance cursor via Node.next (+0x8)" },
        { addr: "00001117", bytes: "4885ff", asm: "test  rdi, rdi", g: 5, note: "Test next != NULL" },
        { addr: "0000111a", bytes: "75f4", asm: "jne   short 0x1110", g: 5, note: "Back-edge to structured loop header" },
        { addr: "0000111c", bytes: "c3", asm: "ret", g: 6, note: "Return final sum in rax" },
      ],
      fear: [
        { t: "// list_sum @ 0x1100 | insns=9 | unknowns=0 | indirects=0" },
        { t: "pub fn f_list_sum(" },
        { t: "    mut mem: Mem, a0: u64, a1: u64, a2: u64," },
        { t: "    a3: u64, a4: u64, a5: u64," },
        { t: ") -> u64 {" },
        { t: "    let r_rdi: u64 = a0 // head" },
        { t: "    let v1: u64 = 0u64; let v2: u64 = 0u64; let v3: u64 = 0u64" },
        { t: "    let v4: u64 = 0u64; let v5: u64 = 0u64" },
        { t: "    if fear_eq(r_rdi, 0u64) != 0u64 {", g: 1 },
        { t: "        v1 = 0u64", g: 1 },
        { t: "    } else {", g: 2 },
        { t: "        v2 = r_rdi; v3 = 0u64", g: 2 },
        { t: "        while true {", g: 2 },
        { t: "            v4 = fear_add(v3, fear_load_u64(mem, v2))", g: 3 },
        { t: "            // field: Node.next (+0x8)", g: 4 },
        { t: "            v5 = fear_load_u64(mem, fear_add(v2, 8u64))", g: 4 },
        { t: "            if fear_ne(v5, 0u64) != 0u64 {", g: 5 },
        { t: "                v2 = v5; v3 = v4", g: 5 },
        { t: "            } else {", g: 5 },
        { t: "                v1 = v4; break", g: 5 },
        { t: "            }" },
        { t: "        }" },
        { t: "    }" },
        { t: "    return v1", g: 6 },
        { t: "}" },
      ],
      c: [
        { t: "/* list_sum @ 0x1100" },
        { t: " * 29 bytes, 4 blocks, 9 instructions; state ok" },
        { t: " */" },
        { t: "uint64_t list_sum(uint64_t rdi)" },
        { t: "{" },
        { t: "    uint64_t v1, v2, v3, v4, v5;" },
        { t: "" },
        { t: "    if (rdi == 0) {", g: 1 },
        { t: "        v1 = 0;", g: 1 },
        { t: "    } else {", g: 2 },
        { t: "        v2 = rdi; v3 = 0;", g: 2 },
        { t: "        for (;;) {", g: 2 },
        { t: "            v4 = v3 + *(uint64_u *)(uintptr_t)v2;", g: 3 },
        { t: "            v5 = *(uint64_u *)(uintptr_t)(v2 + 8);", g: 4 },
        { t: "            if (v5 != 0) {", g: 5 },
        { t: "                v2 = v5; v3 = v4;", g: 5 },
        { t: "            } else {", g: 5 },
        { t: "                v1 = v4; break;", g: 5 },
        { t: "            }" },
        { t: "        }" },
        { t: "    }" },
        { t: "    return v1;", g: 6 },
        { t: "}" },
      ],
    },
    avx2: {
      arch: "x86-64 · VEX / AVX2",
      disasmMeta: "vec_dot4 · 7 insns · 1 block · 26 bytes",
      srcMeta: "lift/vec_lift.blood bit-exact SIMD lanes",
      cmds: {
        fear: "flex decompile demo.so --function vec_dot4 --fear",
        c:    "flex decompile demo.so --function vec_dot4",
      },
      disasm: [
        { hdr: "; vec_dot4 @ 0x1120 (clang -O2 -mavx2 -mfma)" },
        { addr: "00001120", bytes: "c5f81007", asm: "vmovups   xmm0, [rdi]", g: 1, note: "Load 4×f32 vector a into xmm0" },
        { addr: "00001124", bytes: "c5f85906", asm: "vmulps    xmm0, xmm0, [rsi]", g: 1, note: "Packed f32 lane multiply (op=3, ec=3, 128b)" },
        { addr: "00001128", bytes: "c5fa16c8", asm: "vmovshdup xmm1, xmm0", g: 2, note: "Duplicate odd f32 lanes (unary op=65)" },
        { addr: "0000112c", bytes: "c5f858c1", asm: "vaddps    xmm0, xmm0, xmm1", g: 3, note: "Horizontal pair sum across 4×f32 lanes" },
        { addr: "00001130", bytes: "c5f9c6c801", asm: "vshufpd   xmm1, xmm0, xmm0, 1", g: 4, note: "Shuffle high 64-bit half into low lane (imm=1)" },
        { addr: "00001135", bytes: "c5fa58c1", asm: "vaddss    xmm0, xmm0, xmm1", g: 5, note: "Final scalar f32 add into lane 0" },
        { addr: "00001139", bytes: "c3", asm: "ret", g: 5, note: "Return scalar float in xmm0[31:0]" },
      ],
      fear: [
        { t: "// vec_dot4 @ 0x1120 | insns=7 | unknowns=0 | V256 lanes" },
        { t: "pub fn f_vec_dot4(" },
        { t: "    mut mem: Mem, a0: u64, a1: u64," },
        { t: "    a2: u64, a3: u64, a4: u64, a5: u64," },
        { t: ") -> u64 {" },
        { t: "    let r_rdi: u64 = a0; let r_rsi: u64 = a1" },
        { t: "    let va = V256 { w0: fear_load_u64(mem, r_rdi),", g: 1 },
        { t: "        w1: fear_load_u64(mem, fear_add(r_rdi, 8u64)),", g: 1 },
        { t: "        w2: 0u64, w3: 0u64 }", g: 1 },
        { t: "    let vb = V256 { w0: fear_load_u64(mem, r_rsi),", g: 1 },
        { t: "        w1: fear_load_u64(mem, fear_add(r_rsi, 8u64)),", g: 1 },
        { t: "        w2: 0u64, w3: 0u64 }", g: 1 },
        { t: "    let v1 = fear_v_bin(3u64, 3u64, 128u64, va, vb) // mulps", g: 1 },
        { t: "    let v2 = fear_v_un(65u64, 3u64, 128u64, v1)     // shdup", g: 2 },
        { t: "    let v3 = fear_v_bin(1u64, 3u64, 128u64, v1, v2) // addps", g: 3 },
        { t: "    let v4 = fear_v_bin_imm(", g: 4 },
        { t: "        57u64, 4u64, 128u64, v3, v3, 1u64)          // shufpd", g: 4 },
        { t: "    let lo = fear_fadd(fear_trunc(v3.w0, 32u64),", g: 5 },
        { t: "                       fear_trunc(v4.w0, 32u64), 32u64)", g: 5 },
        { t: "    return fear_or(fear_and(v3.w0, fear_not(fear_mask(32u64))),", g: 5 },
        { t: "                   fear_trunc(lo, 32u64))", g: 5 },
        { t: "}" },
      ],
      c: [
        { t: "/* vec_dot4 @ 0x1120" },
        { t: " * 26 bytes, 1 block, 7 instructions; state ok" },
        { t: " */" },
        { t: "float vec_dot4(uint64_t rdi, uint64_t rsi)" },
        { t: "{" },
        { t: "    v256_t va = fd_v_u128(*(uint128_u *)(uintptr_t)rdi);", g: 1 },
        { t: "    v256_t vb = fd_v_u128(*(uint128_u *)(uintptr_t)rsi);", g: 1 },
        { t: "    v256_t v1 = fd_v_bin(3u, 3u, 128u, va, vb);   /* mulps */", g: 1 },
        { t: "    v256_t v2 = fd_v_un(65u, 3u, 128u, v1);       /* shdup */", g: 2 },
        { t: "    v256_t v3 = fd_v_bin(1u, 3u, 128u, v1, v2);   /* addps */", g: 3 },
        { t: "    v256_t v4 = fd_v_bin_imm(", g: 4 },
        { t: "        57u, 4u, 128u, v3, v3, 1);                /* shufpd */", g: 4 },
        { t: "    uint32_t s = as_u32(as_f32((uint32_t)v3.w0)", g: 5 },
        { t: "                      + as_f32((uint32_t)v4.w0));", g: 5 },
        { t: "    return as_f32(s);", g: 5 },
        { t: "}" },
      ],
    },
    vtable: {
      arch: "x86-64 · Stripped C++ RTTI",
      disasmMeta: "eval_shape · 11 insns · 2 virtual calls",
      srcMeta: "cli/rtti.blood + 512-arm fear_dispatch",
      cmds: {
        fear: "flex decompile shapes_stripped.so --address 0x1240 --fear",
        c:    "flex decompile shapes_stripped.so --address 0x1240",
      },
      disasm: [
        { hdr: "; eval_shape(Shape const*) @ 0x1240 (stripped ELF)" },
        { addr: "00001240", bytes: "53", asm: "push  rbx", g: 1, note: "Save callee-saved rbx (this pointer)" },
        { addr: "00001241", bytes: "4889fb", asm: "mov   rbx, rdi", g: 1, note: "Preserve Shape* this in rbx" },
        { addr: "00001244", bytes: "488b07", asm: "mov   rax, [rdi]", g: 2, note: "Load vptr from Shape* object header (+0x0)" },
        { addr: "00001247", bytes: "ff5010", asm: "call  qword [rax+0x10]", g: 3, note: "Virtual call vtable[2] (Rect/Square::area)" },
        { addr: "0000124a", bytes: "486bc01f", asm: "imul  rax, rax, 0x1f", g: 4, note: "Scale area result by 31" },
        { addr: "0000124e", bytes: "488b13", asm: "mov   rdx, [rbx]", g: 5, note: "Reload vptr after first virtual call" },
        { addr: "00001251", bytes: "4889df", asm: "mov   rdi, rbx", g: 5, note: "Restore this argument in rdi" },
        { addr: "00001254", bytes: "4889c5", asm: "mov   rbp, rax", g: 4, note: "Hold scaled area across second call" },
        { addr: "00001257", bytes: "ff5218", asm: "call  qword [rdx+0x18]", g: 6, note: "Virtual call vtable[3] (Rect/Square::perim)" },
        { addr: "0000125a", bytes: "4801e8", asm: "add   rax, rbp", g: 7, note: "Combine area * 31 + perim" },
        { addr: "0000125d", bytes: "5bc3", asm: "pop   rbx; ret", g: 7, note: "Restore rbx and return result in rax" },
      ],
      fear: [
        { t: "// sub_1240 @ 0x1240 | stripped RTTI: Shape -> Rect, Square" },
        { t: "pub fn f_sub_1240(" },
        { t: "    mut mem: Mem, a0: u64, a1: u64, a2: u64," },
        { t: "    a3: u64, a4: u64, a5: u64," },
        { t: ") -> u64 {" },
        { t: "    let r_rbx: u64 = a0 // Shape* this", g: 1 },
        { t: "    let vptr0 = fear_load_u64(mem, r_rbx)", g: 2 },
        { t: "    // vtable[2]: Rect::area / Square::area (fear_classes.tsv)", g: 3 },
        { t: "    let fn_area = fear_load_u64(mem, fear_add(vptr0, 16u64))", g: 3 },
        { t: "    let area = fear_indirect_call(", g: 3 },
        { t: "        mut mem, fn_area, r_rbx, 0u64, 0u64, 0u64, 0u64, 0u64)", g: 3 },
        { t: "    let scaled = fear_mul(area, 31u64)", g: 4 },
        { t: "    let vptr1 = fear_load_u64(mem, r_rbx)", g: 5 },
        { t: "    // vtable[3]: Rect::perim / Square::perim", g: 6 },
        { t: "    let fn_perim = fear_load_u64(mem, fear_add(vptr1, 24u64))", g: 6 },
        { t: "    let perim = fear_indirect_call(", g: 6 },
        { t: "        mut mem, fn_perim, r_rbx, 0u64, 0u64, 0u64, 0u64, 0u64)", g: 6 },
        { t: "    return fear_add(scaled, perim)", g: 7 },
        { t: "}" },
      ],
      c: [
        { t: "/* sub_1240 @ 0x1240" },
        { t: " * Stripped C++ virtual dispatch (36/36 round-trip verified)" },
        { t: " */" },
        { t: "typedef uint64_t (*vfn1_t)(uint64_t);" },
        { t: "uint64_t sub_1240(uint64_t rdi)" },
        { t: "{" },
        { t: "    uint64_t vptr0 = *(uint64_u *)(uintptr_t)rdi;", g: 2 },
        { t: "    vfn1_t fn_area = (vfn1_t)*(uint64_u *)(uintptr_t)(vptr0 + 16);", g: 3 },
        { t: "    uint64_t scaled = fn_area(rdi) * 31ULL;", g: 4 },
        { t: "    uint64_t vptr1 = *(uint64_u *)(uintptr_t)rdi;", g: 5 },
        { t: "    vfn1_t fn_perim = (vfn1_t)*(uint64_u *)(uintptr_t)(vptr1 + 24);", g: 6 },
        { t: "    return scaled + fn_perim(rdi);", g: 7 },
        { t: "}" },
      ],
    },
  };

  const wbState = { specimen: "arm64", lang: "fear", mobilePane: "fear", activeGroup: null, pinnedGroup: null };
  const wbArchBadge = document.getElementById("wb-arch-badge");
  const wbCmd = document.getElementById("wb-cmd");
  const wbDisasmMeta = document.getElementById("wb-disasm-meta");
  const wbSrcTitle = document.getElementById("wb-src-title");
  const wbSrcMeta = document.getElementById("wb-src-meta");
  const wbDisasmEl = document.getElementById("wb-disasm-lines");
  const wbSourceEl = document.getElementById("wb-source-lines");
  const wbGrid = document.getElementById("wb-grid");
  const wbTraceHint = document.getElementById("wb-trace-hint");
  const wbCopyBtn = document.getElementById("copy-wb");

  function applyTraceGroup(g) {
    wbState.activeGroup = g;
    const spec = SPECIMENS[wbState.specimen];
    wbGrid?.querySelectorAll("[data-group]").forEach((el) => {
      el.classList.toggle("is-linked", g != null && Number(el.dataset.group) === g);
    });
    if (wbTraceHint) {
      if (g == null) {
        wbTraceHint.textContent = "Hover or click any line to trace instruction → lifted statement";
      } else {
        const hit = spec.disasm.find((d) => d.g === g && d.note);
        wbTraceHint.textContent = hit ? `Trace #${g}: ${hit.note}` : `Trace #${g}`;
      }
    }
  }

  function renderWorkbench(instantTabs) {
    const spec = SPECIMENS[wbState.specimen];
    if (!spec) return;

    document.querySelectorAll("[data-specimen]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.specimen === wbState.specimen));
    });
    document.querySelectorAll("[data-src-lang]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.srcLang === wbState.lang));
    });
    document.querySelectorAll("[data-mobile-pane]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.mobilePane === wbState.mobilePane));
    });

    if (wbGrid) wbGrid.dataset.activeMobile = wbState.mobilePane;
    if (wbArchBadge) wbArchBadge.textContent = spec.arch;
    if (wbCmd) wbCmd.textContent = spec.cmds[wbState.lang];
    if (wbDisasmMeta) wbDisasmMeta.textContent = spec.disasmMeta;
    if (wbSrcTitle) wbSrcTitle.textContent = wbState.lang === "fear" ? "FEAR MODE BLOOD" : "STRUCTURED C";
    if (wbSrcMeta) wbSrcMeta.textContent = spec.srcMeta;

    if (wbDisasmEl) {
      wbDisasmEl.innerHTML = spec.disasm.map((row) => {
        if (row.hdr) return `<div class="disasm-hdr">${esc(row.hdr)}</div>`;
        const attr = row.g ? ` data-group="${row.g}" tabindex="0"` : "";
        const cls = row.g ? "disasm-line is-traceable" : "disasm-line";
        return `<div class="${cls}"${attr}><span class="da-addr">${esc(row.addr)}</span><span class="da-bytes">${esc(row.bytes)}</span><span class="da-asm">${esc(row.asm)}</span></div>`;
      }).join("");
    }

    const lines = wbState.lang === "fear" ? spec.fear : spec.c;
    if (wbSourceEl) {
      wbSourceEl.innerHTML = lines.map((row, idx) => {
        const attr = row.g ? ` data-group="${row.g}" tabindex="0"` : "";
        const cls = row.g ? "code-line is-traceable" : "code-line";
        return `<div class="${cls}"${attr}><span class="ln-num">${idx + 1}</span><span class="ln-text">${highlightLine(row.t, wbState.lang)}</span></div>`;
      }).join("");
    }

    wbState.pinnedGroup = null;
    applyTraceGroup(null);
    syncAllClipTabs(Boolean(instantTabs));
  }

  wbGrid?.addEventListener("pointerover", (e) => {
    if (wbState.pinnedGroup != null) return;
    const row = e.target.closest("[data-group]");
    applyTraceGroup(row ? Number(row.dataset.group) : null);
  });
  wbGrid?.addEventListener("pointerleave", () => {
    if (wbState.pinnedGroup == null) applyTraceGroup(null);
  });
  wbGrid?.addEventListener("click", (e) => {
    const row = e.target.closest("[data-group]");
    if (!row) return;
    const g = Number(row.dataset.group);
    wbState.pinnedGroup = wbState.pinnedGroup === g ? null : g;
    applyTraceGroup(wbState.pinnedGroup);
  });
  wbGrid?.addEventListener("focusin", (e) => {
    const row = e.target.closest("[data-group]");
    if (row) applyTraceGroup(Number(row.dataset.group));
  });

  document.querySelectorAll("[data-specimen]").forEach((b) => {
    b.addEventListener("click", () => { wbState.specimen = b.dataset.specimen; renderWorkbench(false); });
  });
  document.querySelectorAll("[data-src-lang]").forEach((b) => {
    b.addEventListener("click", () => {
      wbState.lang = b.dataset.srcLang;
      if (wbState.mobilePane !== "disasm") wbState.mobilePane = wbState.lang;
      renderWorkbench(false);
    });
  });
  document.querySelectorAll("[data-mobile-pane]").forEach((b) => {
    b.addEventListener("click", () => {
      wbState.mobilePane = b.dataset.mobilePane;
      if (b.dataset.mobilePane === "fear" || b.dataset.mobilePane === "c") {
        wbState.lang = b.dataset.mobilePane;
      }
      renderWorkbench(false);
    });
  });
  wbCopyBtn?.addEventListener("click", () => {
    const spec = SPECIMENS[wbState.specimen];
    const text = (wbState.lang === "fear" ? spec.fear : spec.c).map((l) => l.t).join("\n");
    copyTextWithFeedback(wbCopyBtn, text, wbSourceEl);
  });
  renderWorkbench(true);

  /* ------------------------------------------------------------------------
   * 10. Band 3 — Fear Mode Workspace Explorer (Real commit 68477a7 files)
   * ------------------------------------------------------------------------ */
  const WS_FILES = {
    prelude: {
      name: "fear_prelude.blood",
      lang: "blood",
      body: `namespace fear_out

// Cross-OS syscall ABI selectors (Mem.os_kind)
pub const OS_LINUX_X64: u64 = 0u64
pub const OS_LINUX_I386: u64 = 1u64
pub const OS_DARWIN_X64: u64 = 2u64
pub const OS_WINDOWS_NT: u64 = 3u64
pub const OS_FREEBSD_X64: u64 = 4u64

pub struct Mem {
    pub bytes: Vec<u8>,
    pub base: u64,
    pub sp: u64,
    pub heap_ptr: u64,
    pub os_kind: u64,
    pub last_unknown: u64,
    pub last_syscall: u64,
    pub halted: bool,
    pub exit_code: u64,
    pub stdout_buf: Vec<u8>,
}

pub fn fear_syscall6(
    mut mem: Mem, nr: u64,
    a0: u64, a1: u64, a2: u64, a3: u64, a4: u64, a5: u64,
) -> u64 { ... }

pub fn fear_v_bin(op: u64, ec: u64, bits: u64, a: V256, b: V256) -> V256
pub fn fear_unknown_mem(mut mem: Mem, id: u64)   // never fabricated`,
    },
    classes: {
      name: "fear_classes.tsv",
      lang: "tsv",
      body: `class   base   vtable_va  typeinfo_va  slot  method_va  method_blood_name
Rect    Shape  0x3d80     0x3dc0       0     0x1140     f_sub_1140
Rect    Shape  0x3d80     0x3dc0       2     0x1180     f_sub_1180
Rect    Shape  0x3d80     0x3dc0       3     0x11a0     f_sub_11a0
Square  Shape  0x3de0     0x3e20       2     0x11c0     f_sub_11c0
Square  Shape  0x3de0     0x3e20       3     0x11e0     f_sub_11e0

// Recovered from stripped ELF .data.rel.ro by cli/rtti.blood (evidence-only).`,
    },
    types: {
      name: "fear_types.blood",
      lang: "blood",
      body: `namespace fear_out

// Recovered metadata index for Fear Mode refactoring.

// === Demangled Symbols ===
// f__Z14parse_positiveRKNSt7__cxx1112basic_stringIc...
//   -> parse_positive(std::string const&).cold
// f__ZN9__gnu_cxx30__throw_concurrence_lock_errorEv
//   -> __gnu_cxx::__throw_concurrence_lock_error()

// === Objective-C Metadata ===
// @interface Greeter (instance_size=24)
//   +0x8  count: i
//   +0x10 label: r*

// === DWARF Structs / Classes / Unions ===
// struct Node (size=16)
//   +0x0 value
//   +0x8 next`,
    },
    index: {
      name: "fear_index.tsv",
      lang: "tsv",
      body: `wave  scc  module    va      name       blood_name  size  insns  unk
0     0    mod_0000  0x1000  _init      f__init     27    8      0
0     6    mod_0000  0x1100  list_sum   f_list_sum  29    9      0
0     7    mod_0000  0x1120  vec_dot4   f_vec_dot4  26    7      0
1     4    mod_0000  0x10b0  __dtors    f___dtors   54    14     0

// 14-column bottom-up wave queue: rename wave-0 leaves first so callers
// inherit verified typed signatures via blood check.`,
    },
    mod: {
      name: "mod_0000.blood",
      lang: "blood",
      body: `namespace fear_out

// module mod_0000 | wave 0..1 | Tarjan SCCs preserved intact

// list_sum @ 0x1100 | insns=9 | unknowns=0 | indirects=0
pub fn f_list_sum(
    mut mem: Mem, a0: u64, a1: u64, a2: u64,
    a3: u64, a4: u64, a5: u64,
) -> u64 {
    let r_rdi: u64 = a0 // head
    let v1: u64 = 0u64; let v2: u64 = 0u64; let v3: u64 = 0u64
    let v4: u64 = 0u64; let v5: u64 = 0u64
    if fear_eq(r_rdi, 0u64) != 0u64 {
        v1 = 0u64
    } else {
        v2 = r_rdi; v3 = 0u64
        while true {
            v4 = fear_add(v3, fear_load_u64(mem, v2))
            // field: Node.next (+0x8)
            v5 = fear_load_u64(mem, fear_add(v2, 8u64))
            if fear_ne(v5, 0u64) != 0u64 {
                v2 = v5; v3 = v4
            } else {
                v1 = v4; break
            }
        }
    }
    return v1
}`,
    },
    rodata: {
      name: "fear_rodata.blood",
      lang: "blood",
      body: `namespace fear_out

// Chunked static section loader (up to 4 MiB / 131K relocs).
// Emits companion fear_image_sections.tsv for large binaries.
fn fear_init_c0(mut mem: Mem) {
    // .rodata @ 0x2000 (const tables & string literals)
    fear_store_u64(mut mem, 0x2000u64, 0x3f8000003f800000u64)
    fear_store_u64(mut mem, 0x2008u64, 0x4000000040000000u64)
    // .data.rel.ro @ 0x3d80 (Itanium ABI vtable slots)
    fear_store_u64(mut mem, 0x3d90u64, 0x1180u64)
}

pub fn fear_init_mem(mut mem: Mem) {
    fear_init_c0(mut mem)
}`,
    },
    pkg: {
      name: "package.blood",
      lang: "blood",
      body: `Package {
    name: "fear_out",
    version: "0.1.0",
    entry: "fear_out.main",
}`,
    },
  };

  let activeWs = "prelude";
  const wsCodeEl = document.getElementById("ws-code");
  const wsActiveFileEl = document.getElementById("ws-active-file");
  const wsTabs = Array.from(document.querySelectorAll("[data-ws]"));
  const wsCopyBtn = document.getElementById("copy-ws");

  function setWsFile(key) {
    const file = WS_FILES[key];
    if (!file || !wsCodeEl) return;
    activeWs = key;
    if (wsActiveFileEl) wsActiveFileEl.textContent = file.name;
    wsTabs.forEach((t) => {
      const sel = t.dataset.ws === key;
      t.setAttribute("aria-selected", String(sel));
      t.tabIndex = sel ? 0 : -1;
    });
    wsCodeEl.innerHTML = file.body.split("\n").map((line, i) => (
      `<div class="code-line"><span class="ln-num">${i + 1}</span><span class="ln-text">${highlightLine(line, file.lang)}</span></div>`
    )).join("");
  }

  wsTabs.forEach((tab, idx) => {
    tab.addEventListener("click", () => setWsFile(tab.dataset.ws));
    tab.addEventListener("keydown", (e) => {
      if (e.key === "ArrowDown" || e.key === "ArrowRight") {
        e.preventDefault();
        const next = wsTabs[(idx + 1) % wsTabs.length];
        setWsFile(next.dataset.ws);
        next.focus();
      } else if (e.key === "ArrowUp" || e.key === "ArrowLeft") {
        e.preventDefault();
        const prev = wsTabs[(idx - 1 + wsTabs.length) % wsTabs.length];
        setWsFile(prev.dataset.ws);
        prev.focus();
      }
    });
  });
  wsCopyBtn?.addEventListener("click", () => {
    const file = WS_FILES[activeWs];
    if (file) copyTextWithFeedback(wsCopyBtn, file.body, wsCodeEl);
  });
  setWsFile("prelude");

  /* ------------------------------------------------------------------------
   * 11. Band 4 — URL-Synced M1 Max Benchmark Telemetry
   * ------------------------------------------------------------------------ */
  const DATA = JSON.parse(document.getElementById("bench-data").textContent);
  const benchState = {
    view: ["10t", "1t", "rss", "inproc"].includes(params.get("view")) ? params.get("view") : "10t",
    filter: ["all", "sqlite", "lua", "big"].includes(params.get("filter")) ? params.get("filter") : "all",
    scale: params.get("scale") === "linear" ? "linear" : "log",
    showFd: params.get("fd") === "1",
    query: params.get("q") || "",
    sortCol: "flex",
    sortDir: "desc",
  };

  const benchSearch = document.getElementById("bench-search");
  const benchEmpty = document.getElementById("bench-empty");
  const benchEmptyMsg = document.getElementById("bench-empty-msg");
  const benchResetBtn = document.getElementById("bench-reset");
  const benchChartEl = document.getElementById("bench-chart");
  const benchTableWrap = document.getElementById("bench-table-wrap");
  const benchTbodyEl = document.getElementById("bench-tbody");
  const benchNoteEl = document.getElementById("bench-note");

  if (benchSearch) benchSearch.value = benchState.query;

  const fmtTime = (ms) => ms == null ? "—" : (ms >= 60000 ? `${(ms / 60000).toFixed(1)} min` : (ms >= 1000 ? `${(ms / 1000).toFixed(2)} s` : `${ms.toFixed(1)} ms`));
  const fmtRss = (mb) => mb == null ? "—" : (mb >= 1024 ? `${(mb / 1024).toFixed(2)} GB` : `${Math.round(mb)} MB`);
  const fmtRatio = (o, f) => (o == null || f == null || f <= 0) ? "—" : ((o / f >= 100) ? `${Math.round(o / f)}×` : `${(o / f).toFixed(1)}×`);

  function syncBenchUrl() {
    try {
      const next = new URLSearchParams(window.location.search);
      if (benchState.view !== "10t") next.set("view", benchState.view); else next.delete("view");
      if (benchState.filter !== "all") next.set("filter", benchState.filter); else next.delete("filter");
      if (benchState.scale !== "log") next.set("scale", benchState.scale); else next.delete("scale");
      if (benchState.showFd) next.set("fd", "1"); else next.delete("fd");
      if (benchState.query.trim()) next.set("q", benchState.query.trim()); else next.delete("q");
      const qs = next.toString();
      history.replaceState(null, "", `${window.location.pathname}${qs ? `?${qs}` : ""}${window.location.hash}`);
    } catch { /* file:// origin */ }
  }

  function scaleFrac(val, maxVal, minVal) {
    if (val == null || val <= 0 || maxVal <= 0) return 0;
    if (benchState.scale === "linear") return Math.max(0.015, Math.min(1, val / maxVal));
    const lo = Math.log10(Math.max(1, minVal * 0.5));
    const hi = Math.log10(Math.max(lo + 0.5, maxVal * 1.15));
    return Math.max(0.025, Math.min(1, (Math.log10(Math.max(1, val)) - lo) / (hi - lo)));
  }

  function renderBench(instantTabs) {
    document.querySelectorAll("[data-view]").forEach((b) => {
      b.setAttribute("aria-pressed", String(b.dataset.view === benchState.view));
    });
    document.querySelectorAll("[data-filter]").forEach((b) => {
      b.setAttribute("aria-pressed", String(b.dataset.filter === benchState.filter));
    });
    const scaleBtn = document.getElementById("scale-toggle");
    if (scaleBtn) {
      scaleBtn.setAttribute("aria-pressed", String(benchState.scale === "log"));
      scaleBtn.textContent = benchState.scale === "log" ? "Scale: Log" : "Scale: Linear";
    }
    const fdBtn = document.getElementById("fd-toggle");
    if (fdBtn) {
      fdBtn.setAttribute("aria-pressed", String(benchState.showFd));
      fdBtn.textContent = benchState.showFd ? "fast-decomp: Shown" : "fast-decomp: Hidden";
    }
    document.querySelectorAll(".fd-only").forEach((el) => { el.hidden = !benchState.showFd; });

    document.querySelectorAll("th[aria-sort]").forEach((th) => {
      const btn = th.querySelector("[data-sort]");
      if (!btn) return;
      th.setAttribute("aria-sort", btn.dataset.sort === benchState.sortCol
        ? (benchState.sortDir === "asc" ? "ascending" : "descending")
        : "none");
    });

    const isMem = benchState.view === "rss";
    const fmt = isMem ? fmtRss : fmtTime;
    const src = benchState.view === "inproc" ? DATA.inproc : DATA.exports;
    const q = benchState.query.trim().toLowerCase();

    const rows = src
      .filter((r) => {
        const famOk = benchState.filter === "all"
          || (benchState.filter === "sqlite" ? r.name.startsWith("sqlite")
            : benchState.filter === "lua" ? r.name.startsWith("lua")
            : r.name.startsWith("big-"));
        const qOk = !q || r.name.toLowerCase().includes(q) || (r.fmt && r.fmt.toLowerCase().includes(q));
        return famOk && qOk;
      })
      .map((r) => {
        const flexVal = benchState.view === "1t" ? r.flex_1t_ms : benchState.view === "10t" ? r.flex_10t_ms : isMem ? r.flex_rss_mb : r.flex_total_10t_ms;
        const fdVal = benchState.showFd ? (benchState.view === "1t" ? r.fd_1t_ms : benchState.view === "10t" ? r.fd_10t_ms : isMem ? r.fd_rss_mb : r.fd_total_10t_ms) : null;
        const idaVal = isMem ? (r.ida_rss_mb ?? null) : (r.ida_wall_ms ?? null);
        const ghidraVal = isMem ? (r.ghidra_pub_rss_mb ?? null) : (r.ghidra_pub_ms ?? null);
        const refVal = idaVal ?? ghidraVal ?? fdVal;
        const refKind = idaVal != null ? "vs IDA" : (ghidraVal != null ? "vs Gh*" : (fdVal != null ? "vs fd" : null));
        return { ...r, flexVal, fdVal, idaVal, ghidraVal, refVal, refKind, ratio: flexVal > 0 && fdVal != null ? fdVal / flexVal : 0 };
      })
      .sort((a, b) => {
        let av = a.flexVal ?? -1;
        let bv = b.flexVal ?? -1;
        if (benchState.sortCol === "name") { av = a.name; bv = b.name; }
        else if (benchState.sortCol === "funcs") { av = a.funcs || 0; bv = b.funcs || 0; }
        else if (benchState.sortCol === "fd") { av = a.fdVal ?? -1; bv = b.fdVal ?? -1; }
        else if (benchState.sortCol === "ida") { av = a.idaVal ?? -1; bv = b.idaVal ?? -1; }
        else if (benchState.sortCol === "ghidra") { av = a.ghidraVal ?? -1; bv = b.ghidraVal ?? -1; }
        else if (benchState.sortCol === "ratio") { av = a.ratio; bv = b.ratio; }
        return av < bv ? (benchState.sortDir === "asc" ? -1 : 1) : av > bv ? (benchState.sortDir === "asc" ? 1 : -1) : 0;
      });

    if (benchNoteEl) {
      benchNoteEl.textContent = isMem
        ? "PEAK RSS (MB/GB) · LOWER IS BETTER"
        : "WALL TIME (MS/S/MIN) · LOWER IS BETTER";
    }

    syncAllClipTabs(Boolean(instantTabs));

    if (rows.length === 0) {
      if (benchEmpty) benchEmpty.hidden = false;
      if (benchEmptyMsg) {
        benchEmptyMsg.textContent = q
          ? `No fixtures match “${benchState.query.trim()}” in the ${benchState.filter} filter.`
          : `No fixtures available in the ${benchState.filter} filter for this metric.`;
      }
      if (benchChartEl) benchChartEl.hidden = true;
      if (benchTableWrap) benchTableWrap.hidden = true;
      syncBenchUrl();
      return;
    }

    if (benchEmpty) benchEmpty.hidden = true;
    if (benchChartEl) benchChartEl.hidden = false;
    if (benchTableWrap) benchTableWrap.hidden = false;

    let maxVal = 0;
    let minVal = Infinity;
    for (const r of rows) {
      for (const v of [r.flexVal, r.fdVal, r.idaVal, r.ghidraVal]) {
        if (v > 0) {
          maxVal = Math.max(maxVal, v);
          minVal = Math.min(minVal, v);
        }
      }
    }
    if (!Number.isFinite(minVal)) minVal = 1;

    const bar = (cls, val, title) => val > 0
      ? `<div class="bar-track" title="${esc(title)}"><div class="bar-fill ${cls}" style="transform:scaleX(${scaleFrac(val, maxVal, minVal).toFixed(4)})"></div></div>`
      : "";

    if (benchChartEl) {
      benchChartEl.innerHTML = rows.map((r) => `
        <div class="chart-row">
          <div class="chart-label" title="${esc(r.name)}">${esc(r.name)}</div>
          <div class="chart-bars">
            ${bar("bar-flex", r.flexVal, `flex: ${fmt(r.flexVal)}`)}
            ${bar("bar-fd", r.fdVal, `fast-decomp: ${fmt(r.fdVal)}`)}
            ${bar("bar-ida", r.idaVal, `IDA Pro 9.4: ${fmt(r.idaVal)}`)}
            ${bar("bar-ghidra", r.ghidraVal, `Ghidra 12.2*: ${fmt(r.ghidraVal)}`)}
          </div>
          <div class="chart-ratio">${r.refVal != null ? `<strong>${fmtRatio(r.refVal, r.flexVal)}</strong> ${esc(r.refKind)}` : esc(fmt(r.flexVal))}</div>
        </div>
      `).join("");
    }

    if (benchTbodyEl) {
      benchTbodyEl.innerHTML = rows.map((r) => `
        <tr class="craft-row">
          <td class="mono">${esc(r.name)}</td>
          <td class="num">${(r.funcs || 0).toLocaleString()}</td>
          <td class="num mono">${esc(fmt(r.flexVal))}</td>
          <td class="num mono fd-only"${benchState.showFd ? "" : " hidden"}>${esc(fmt(r.fdVal))}</td>
          <td class="num mono fd-only"${benchState.showFd ? "" : " hidden"}>${r.fdVal != null ? esc(fmtRatio(r.fdVal, r.flexVal)) : "—"}</td>
          <td class="num mono">${esc(fmt(r.idaVal))}</td>
          <td class="num mono">${esc(fmt(r.ghidraVal))}</td>
        </tr>
      `).join("");
    }

    syncBenchUrl();
  }

  document.querySelectorAll("[data-view]").forEach((b) => {
    b.addEventListener("click", () => { benchState.view = b.dataset.view; renderBench(false); });
  });
  document.querySelectorAll("[data-filter]").forEach((b) => {
    b.addEventListener("click", () => { benchState.filter = b.dataset.filter; renderBench(false); });
  });
  document.getElementById("scale-toggle")?.addEventListener("click", () => {
    benchState.scale = benchState.scale === "log" ? "linear" : "log";
    renderBench(false);
  });
  document.getElementById("fd-toggle")?.addEventListener("click", () => {
    benchState.showFd = !benchState.showFd;
    renderBench(false);
  });
  benchSearch?.addEventListener("input", () => {
    benchState.query = benchSearch.value;
    renderBench(true);
  });
  benchSearch?.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && benchSearch.value) {
      e.preventDefault();
      benchSearch.value = "";
      benchState.query = "";
      renderBench(true);
    }
  });
  benchResetBtn?.addEventListener("click", () => {
    benchState.filter = "all";
    benchState.query = "";
    if (benchSearch) benchSearch.value = "";
    renderBench(false);
  });
  document.querySelectorAll("[data-sort]").forEach((b) => {
    b.addEventListener("click", () => {
      const col = b.dataset.sort;
      benchState.sortDir = benchState.sortCol === col
        ? (benchState.sortDir === "asc" ? "desc" : "asc")
        : (col === "name" ? "asc" : "desc");
      benchState.sortCol = col;
      renderBench(true);
    });
  });
  renderBench(true);

  /* ------------------------------------------------------------------------
   * 12. Band 5A — 15-Package Interactive Acyclic DAG (Exact Verified Counts)
   * ------------------------------------------------------------------------ */
  const PACKAGES = [
    { id: "core",      tier: 0, x: 14,  y: 84,  sub: "types · hash · Insn",   files: "7 files · 1,174 lines",   deps: [],                           metric: "0 steady-state allocs",  role: "Zero dependencies: IDs, Va, RegSet (256-bit), BitSet, Worklist, FxHash + U64Map, zero-alloc Bytes formatters, frozen Insn & FuncGraph contracts." },
    { id: "image",     tier: 0, x: 14,  y: 230, sub: "ELF · PE · Mach-O",     files: "21 files · 9,408 lines",  deps: [],                           metric: "16/16 fixtures exact",   role: "Zero-copy mmap ELF64/32, PE32+/32, Mach-O 64 (thin/fat), Objective-C, DWARF v2–v5, Microsoft PDB MSF 7.00, and C++/Rust/MSVC demangler." },

    { id: "ir",        tier: 1, x: 214, y: 14,  sub: "SoA SSA · CFG · Dom",   files: "6 files · 1,220 lines",   deps: ["core"],                     metric: "reused via clear()",     role: "SoA SSA Function (inst/blk/edge/pool/site vectors), INTR_VEC_* SIMD opcodes, SysV/Win64/Darwin AbiDesc, compact Summary, reusable Cfg & DomTree." },
    { id: "x86",       tier: 1, x: 214, y: 64,  sub: "2,204 codes · 17ns",    files: "8 files · 8,084 lines",   deps: ["core"],                     metric: "0 errors / 8.06M insns", role: "Flat L1D table-driven x86-64 decoder (Legacy, VEX2/3, x87 — 2,204 encodings, 2,159 deduplicated templates) plus Intel formatter." },
    { id: "arm64",     tier: 1, x: 214, y: 114, sub: "AArch64 · C + Fear",    files: "6 files · 3,383 lines",   deps: ["core"],                     metric: "12/12 unit tests",       role: "AArch64 decoder, formatter, Fear Mode Blood emitter, and structured C emitter with stack-slot and ADRP page folding." },
    { id: "x86_32",    tier: 1, x: 214, y: 164, sub: "IA-32 · ModRM+SIB",     files: "5 files · 2,262 lines",   deps: ["core"],                     metric: "12/12 unit tests",       role: "IA-32 protected-mode decoder, Intel-syntax formatter, and direct Fear Mode Blood emitter for ELF32 & PE32 binaries." },
    { id: "arm32",     tier: 1, x: 214, y: 214, sub: "ARMv7-A · cond+shift",  files: "5 files · 1,796 lines",   deps: ["core"],                     metric: "14/14 unit tests",       role: "ARMv7-A / AArch32 instruction decoder with conditional predicates and barrel-shifter operands, formatter, and Fear emitter." },
    { id: "riscv64",   tier: 1, x: 214, y: 264, sub: "RV64IM + basic RVC",    files: "5 files · 1,751 lines",   deps: ["core"],                     metric: "12/12 unit tests",       role: "RISC-V 64-bit integer + multiply/divide + compressed 16-bit RVC decoder, formatter, and direct Fear Mode emitter." },
    { id: "mips",      tier: 1, x: 214, y: 314, sub: "MIPS32/64 · LE & BE",   files: "5 files · 1,473 lines",   deps: ["core"],                     metric: "12/12 unit tests",       role: "Little- and big-endian MIPS32/MIPS64 decoder, formatter, and direct Fear Mode Blood emitter." },

    { id: "lift",      tier: 2, x: 428, y: 40,  sub: "direct SSA · AVX2",     files: "10 files · 4,043 lines",  deps: ["core", "ir", "x86"],        metric: "−99.13% Chromium unk",   role: "Direct x86-64 → SoA SSA lifting, flag liveness & fusion, epoch GVN, Braun block params, and 128/256-bit SSE/AVX2/FMA vector engine (vec_lift.blood)." },
    { id: "discover",  tier: 2, x: 428, y: 188, sub: "PoolTasks · CFG",       files: "16 files · 8,937 lines",  deps: ["core", "image", "x86"],     metric: "99.91% exact parity",    role: "Parallel PoolTasks function discovery on ImgSnap, settle loop, jump-table recovery, noreturn fixpoint, and monotonic gap scanning." },

    { id: "opt",       tier: 3, x: 616, y: 40,  sub: "stack · DCE · Summary", files: "10 files · 2,831 lines",  deps: ["core", "ir"],               metric: "bitwidth-exact eval",    role: "@overflow(wrap) bitwidth-exact evaluation, cascading DCE, dirty_slots stack slot promotion, and bottom-up interprocedural Summary." },
    { id: "structure", tier: 3, x: 616, y: 132, sub: "regions · DomTree",     files: "12 files · 6,548 lines",  deps: ["core", "ir"],               metric: "62/62 unit tests",       role: "LoopForest, Regions tree (If/Switch/Loop), Lengauer–Tarjan dominators, verify_regions_with checker, and safe flat fallback." },

    { id: "emit",      tier: 4, x: 794, y: 108, sub: "C + Fear + syscalls",   files: "15 files · 16,778 lines", deps: ["core", "ir", "structure"],  metric: "4/4 C libs compile",     role: "Zero-AST streaming C & Fear Mode emitters, cross-OS syscall engine (Linux/Darwin/FreeBSD/Windows NT), libc/C++ shims, V256 runtime, and field-offset folding." },

    { id: "cli",       tier: 5, x: 966, y: 162, sub: "SCC waves · RTTI",      files: "13 files · 5,235 lines",  deps: ["core", "image", "ir", "x86", "x86_32", "arm64", "arm32", "riscv64", "mips", "discover", "lift", "opt", "structure", "emit"], metric: "1T == 10T exact", role: "Tarjan SCC wave scheduler, coarse PoolTasks, chunked fear_init_cN & 512-arm fear_dispatch, stripped-ELF RTTI recovery (rtti.blood), --symbols TSV, and multi-arch CLI." },
  ];

  const VISUAL_EDGES = [
    ["core", "ir"], ["core", "x86"], ["core", "arm64"], ["core", "x86_32"], ["core", "arm32"], ["core", "riscv64"], ["core", "mips"],
    ["image", "discover"], ["x86", "discover"],
    ["ir", "lift"], ["x86", "lift"],
    ["ir", "opt"], ["ir", "structure"], ["ir", "emit"],
    ["structure", "emit"],
    ["lift", "cli"], ["opt", "cli"], ["emit", "cli"], ["discover", "cli"],
    ["arm64", "cli"], ["x86_32", "cli"], ["arm32", "cli"], ["riscv64", "cli"], ["mips", "cli"],
  ];

  const PKG_MAP = Object.fromEntries(PACKAGES.map((p) => [p.id, p]));
  const NODE_W = 142;
  const NODE_H = 40;

  const dagEdgesEl = document.getElementById("dag-edges");
  const dagNodesEl = document.getElementById("dag-nodes");
  const dagMobileEl = document.getElementById("dag-mobile-matrix");
  const dagNameEl = document.getElementById("dag-name");
  const dagFilesEl = document.getElementById("dag-files");
  const dagRoleEl = document.getElementById("dag-role");
  const dagDepsEl = document.getElementById("dag-deps");
  const dagMetricEl = document.getElementById("dag-metric");

  function buildDag() {
    if (dagEdgesEl) {
      dagEdgesEl.innerHTML = VISUAL_EDGES.map(([fromId, toId]) => {
        const a = PKG_MAP[fromId];
        const b = PKG_MAP[toId];
        const x1 = a.x + NODE_W;
        const y1 = a.y + NODE_H / 2;
        const x2 = b.x;
        const y2 = b.y + NODE_H / 2;
        const dx = Math.max(24, (x2 - x1) * 0.45);
        const d = `M ${x1} ${y1} C ${x1 + dx} ${y1}, ${x2 - dx} ${y2}, ${x2} ${y2}`;
        return `<path class="dag-edge" data-from="${fromId}" data-to="${toId}" d="${d}" marker-end="url(#dag-arr)"/>`;
      }).join("");
    }
    if (dagNodesEl) {
      dagNodesEl.innerHTML = PACKAGES.map((p) => `
        <g class="dag-node" data-pkg="${p.id}" tabindex="0" role="button" aria-label="Inspect ${p.id} package" aria-pressed="false">
          <rect x="${p.x}" y="${p.y}" width="${NODE_W}" height="${NODE_H}" rx="2"/>
          <text class="dag-title" x="${p.x + NODE_W / 2}" y="${p.y + 17}" text-anchor="middle">${esc(p.id)}</text>
          <text class="dag-sub" x="${p.x + NODE_W / 2}" y="${p.y + 31}" text-anchor="middle">${esc(p.sub)}</text>
        </g>
      `).join("");
    }
    if (dagMobileEl) {
      const TIER_NAMES = [
        "L0 · Foundation",
        "L1 · IR & 6 CPU Targets",
        "L2 · Lifting & Discovery",
        "L3 · Optimize & Structure",
        "L4 · Code Emission",
        "L5 · CLI Driver",
      ];
      dagMobileEl.innerHTML = TIER_NAMES.map((label, tier) => {
        const group = PACKAGES.filter((p) => p.tier === tier);
        return `
          <div class="tier-group">
            <span class="tier-label">${esc(label)}</span>
            <div class="tier-pills">
              ${group.map((p) => `<button class="pkg-pill" type="button" data-pkg-pill="${p.id}">${esc(p.id)}</button>`).join("")}
            </div>
          </div>
        `;
      }).join("");
    }
  }

  function selectPkg(id) {
    const pkg = PKG_MAP[id];
    if (!pkg) return;

    const upSet = new Set(pkg.deps);
    const downSet = new Set(PACKAGES.filter((p) => p.deps.includes(id)).map((p) => p.id));

    document.querySelectorAll(".dag-node").forEach((n) => {
      const nid = n.dataset.pkg;
      const isAct = nid === id;
      const isUp = upSet.has(nid);
      const isDown = downSet.has(nid);
      n.classList.toggle("is-active", isAct);
      n.classList.toggle("is-up", !isAct && isUp);
      n.classList.toggle("is-down", !isAct && isDown);
      n.classList.toggle("is-dim", !isAct && !isUp && !isDown);
      n.setAttribute("aria-pressed", String(isAct));
    });

    document.querySelectorAll(".dag-edge").forEach((e) => {
      const f = e.dataset.from;
      const t = e.dataset.to;
      const isUpEdge = t === id && upSet.has(f);
      const isDownEdge = f === id && downSet.has(t);
      e.classList.toggle("is-up", isUpEdge);
      e.classList.toggle("is-down", isDownEdge);
      e.classList.toggle("is-dim", !isUpEdge && !isDownEdge);
    });

    document.querySelectorAll("[data-pkg-pill]").forEach((p) => {
      const pid = p.dataset.pkgPill;
      p.classList.toggle("is-active", pid === id);
      p.classList.toggle("is-up", pid !== id && upSet.has(pid));
      p.classList.toggle("is-down", pid !== id && downSet.has(pid));
    });

    if (dagNameEl) dagNameEl.textContent = pkg.id;
    if (dagFilesEl) dagFilesEl.textContent = pkg.files;
    if (dagRoleEl) dagRoleEl.textContent = pkg.role;
    if (dagMetricEl) dagMetricEl.textContent = `✓ ${pkg.metric}`;
    if (dagDepsEl) {
      dagDepsEl.innerHTML = pkg.deps.length
        ? pkg.deps.map((d) => `<button class="dep-chip" type="button" data-jump-pkg="${esc(d)}">${esc(d)}</button>`).join("")
        : `<span class="dep-none">none (leaf package)</span>`;
    }
  }

  buildDag();
  dagNodesEl?.addEventListener("click", (e) => {
    const n = e.target.closest(".dag-node");
    if (n) selectPkg(n.dataset.pkg);
  });
  dagNodesEl?.addEventListener("keydown", (e) => {
    if (e.key !== "Enter" && e.key !== " ") return;
    const n = e.target.closest(".dag-node");
    if (n) { e.preventDefault(); selectPkg(n.dataset.pkg); }
  });
  dagMobileEl?.addEventListener("click", (e) => {
    const p = e.target.closest("[data-pkg-pill]");
    if (p) selectPkg(p.dataset.pkgPill);
  });
  dagDepsEl?.addEventListener("click", (e) => {
    const c = e.target.closest("[data-jump-pkg]");
    if (c) selectPkg(c.dataset.jumpPkg);
  });
  selectPkg("lift");

  /* ------------------------------------------------------------------------
   * 13. Band 5B — Zero-JS-Style 0fr -> 1fr Disclosures (+ beforematch ⌘F)
   * ------------------------------------------------------------------------ */
  document.querySelectorAll(".disclosure-trigger").forEach((btn) => {
    const panelId = btn.getAttribute("aria-controls");
    const panel = panelId ? document.getElementById(panelId) : null;
    if (!panel) return;

    const setOpen = (open) => {
      btn.setAttribute("aria-expanded", String(open));
      panel.dataset.open = String(open);
      if (open) {
        panel.removeAttribute("hidden");
      } else {
        setTimeout(() => {
          if (panel.dataset.open !== "true") panel.setAttribute("hidden", "until-found");
        }, 210);
      }
    };

    btn.addEventListener("click", () => setOpen(btn.getAttribute("aria-expanded") !== "true"));
    panel.addEventListener("beforematch", () => setOpen(true));
  });

  /* ------------------------------------------------------------------------
   * 14. Band 6 — CLI Quickstart Recipes (incl. Round-Trip Verification)
   * ------------------------------------------------------------------------ */
  const CLI_SNIPPETS = {
    gui: `# macOS: build release flex-gui & package signed /Applications/flex.app
packaging/macos/build_app.sh

# Or build flex-gui directly (Metal on macOS, Vulkan/wgpu on Linux)
blood build gui.main --release -o ./flex-gui
./flex-gui target_binary

# Zero-GPU terminal workbench (shares the full interactive session engine)
blood build tui_app.main --release -o ./flex-tui
./flex-tui target_binary`,
    build: `# Build standalone zero-GUI CLI with peak LLVM optimizations (Blood 0.0.19+)
blood build cli.main --release --opt 3 --lto full -o ./flex

# Inspect container headers, sections, demangled symbols & RTTI
./flex info sqlite-musl-O2

# Export all functions to a compilable single C file across 10 cores
./flex export sqlite-musl-O2 --out out.c --single-file --jobs 10`,
    fear: `# Export an SCC-clustered, blood check-clean Fear Mode workspace
./flex export sqlite-musl-O2 --out out_fear --fear --jobs 10

# Verify the entire generated workspace with Blood as a type oracle
cd out_fear && blood check

# Emit a single self-contained .blood file with optional host syscalls
./flex export m-musl-O2 --out out_fear.blood --lang blood --single-file`,
    roundtrip: `# Compile, decompile, recompile & assert bit-exact output vs native ELF
# 36/36 Fear Mode Blood tests (C + C++ vtables + SIMD + syscalls)
python3 tools/fear_roundtrip.py --flex ./flex

# 26/26 Structured C round-trip tests (clang -fsyntax-only + native run)
python3 tools/roundtrip.py --flex ./flex`,
    arm64: `# Inspect Mach-O 64 (thin or universal fat) with ObjC & DWARF
./flex info test_objc_arm64
./flex info test_cpp_arm64.dSYM/Contents/Resources/DWARF/test_cpp_arm64

# Disassemble & decompile real Apple Silicon ARM64 ObjC methods
./flex disasm test_objc_arm64 --function '-[Greeter greet:]'
./flex decompile test_objc_arm64 --function '-[Greeter greet:]' --fear`,
    multi: `# Inspect, disassemble & export ELF32/64 and PE32 multi-arch targets
./flex info firmware_mips_be.elf
./flex functions app_rv64.elf --json
./flex disasm app_arm32.elf --function main
./flex export legacy_win32.exe --out out_x86_32 --fear

# In-process benchmark & zero-copy external TSV symbol sidecar
./flex bench sqlite-musl-O2 --jobs 10 --repeat 5 --json
./flex export stripped.elf --symbols symbols.tsv --out out_fear --fear`,
  };

  /* ------------------------------------------------------------------------
   * 13b. Band 0.5 — Native Desktop GUI Screenshot Switcher
   * ------------------------------------------------------------------------ */
  const GUI_SHOTS = {
    workbench: {
      src: "assets/gui-workbench-dark.jpg",
      alt: "flex-gui native desktop workbench showing synchronized disassembly, Pseudo-C decompilation, xrefs inspector, and problems dock",
      badge: "SURGICAL CARBON · METAL 2× RETINA",
      caption: "Synchronized Disassembly, Pseudo-C / Fear Blood / SSA IR, Xrefs, navigation band, and Problems dock with zero-alloc virtualized scrolling and native macOS titlebar integration.",
      keys: `<kbd class="kbd-cap">Space</kbd> graph <kbd class="kbd-cap">F5</kbd> decompile <kbd class="kbd-cap">X</kbd> xrefs <kbd class="kbd-cap">N</kbd> rename`,
    },
    cfg: {
      src: "assets/gui-cfg-dark.jpg",
      alt: "flex-gui control flow graph view showing Sugiyama layout, orthogonal back-edges, floating zoom HUD, and interactive minimap",
      badge: "SUGIYAMA CFG · LIQUID GLASS HUD",
      caption: "Interactive Control Flow Graph with collision-free orthogonal back-edges, block drag, floating zoom HUD, trackpad pinch-to-zoom, and draggable minimap overview.",
      keys: `<kbd class="kbd-cap">Space</kbd> toggle <kbd class="kbd-cap">⌘+</kbd> zoom <kbd class="kbd-cap">Fit</kbd> frame graph`,
    },
    patch: {
      src: "assets/gui-patch-dark.jpg",
      alt: "flex-gui Smart Patch Instruction modal showing one-click NOP/Invert/Force Jump actions, inline assembly, auto-adapt byte preview, and NOP padding",
      badge: "6-ARCH PATCHER · LIVE BYTE PREVIEW",
      caption: "Smart Patch Instruction modal with pure-Blood mini-assembler, Raw Hex mode, one-click NOP / Invert Branch / Force Jump / Ret imm actions, auto-adapt byte diff, and patched binary export.",
      keys: `<kbd class="kbd-cap">Alt+P</kbd> patch <kbd class="kbd-cap">↵</kbd> apply <kbd class="kbd-cap">⌘Z</kbd> undo`,
    },
    panels: {
      src: "assets/gui-panels-dark.jpg",
      alt: "flex-gui showing Segments, Structures, and live Script/IDC REPL console panels alongside disassembly and Pseudo-C",
      badge: "IDA PRO PANELS · SCRIPT / IDC REPL",
      caption: "Complete IDA inspector suite — Functions, Strings, Imports, Segments, Xrefs, Local Types, Structs, Enums, Stack Frame, Call Graph, BinDiff, Debugger, and live Script / IDC REPL console.",
      keys: `<kbd class="kbd-cap">Shift+F9</kbd> structs <kbd class="kbd-cap">Shift+F10</kbd> enums <kbd class="kbd-cap">Ctrl+K</kbd> stack`,
    },
    light: {
      src: "assets/gui-workbench-light.jpg",
      alt: "flex-gui native desktop workbench rendered in Clinical Alabaster light mode",
      badge: "CLINICAL ALABASTER · LIGHT POLARITY",
      caption: "Calibrated dual-polarity design system — Surgical Carbon & Vermilion (Dark) and Clinical Alabaster & Surgical Crimson (Light) — with crisp hairlines and APCA-checked contrast.",
      keys: `<kbd class="kbd-cap">⌘,</kbd> preferences <kbd class="kbd-cap">⌘K</kbd> command palette`,
    },
  };

  const guiShotImg = document.getElementById("gui-shot-img");
  const guiShotBadge = document.getElementById("gui-shot-badge");
  const guiShotCaption = document.getElementById("gui-shot-caption");
  const guiShotKeys = document.getElementById("gui-shot-keys");

  function setGuiShot(key, instantTabs) {
    const s = GUI_SHOTS[key];
    if (!s || !guiShotImg) return;
    document.querySelectorAll("[data-gui-shot]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.guiShot === key));
    });
    guiShotImg.src = s.src;
    guiShotImg.alt = s.alt;
    if (guiShotBadge) guiShotBadge.textContent = s.badge;
    if (guiShotCaption) guiShotCaption.textContent = s.caption;
    if (guiShotKeys) guiShotKeys.innerHTML = s.keys;
    syncAllClipTabs(Boolean(instantTabs));
  }
  document.querySelectorAll("[data-gui-shot]").forEach((b) => {
    b.addEventListener("click", () => setGuiShot(b.dataset.guiShot, false));
  });
  setGuiShot("workbench", true);

  let activeCli = "gui";
  const cliCodeEl = document.getElementById("cli-code");
  const cliCopyBtn = document.getElementById("copy-cli");

  function setCliTab(key, instantTabs) {
    const code = CLI_SNIPPETS[key];
    if (!code || !cliCodeEl) return;
    activeCli = key;
    document.querySelectorAll("[data-cli]").forEach((b) => {
      b.setAttribute("aria-selected", String(b.dataset.cli === key));
    });
    cliCodeEl.innerHTML = code.split("\n").map((line, i) => (
      `<div class="code-line"><span class="ln-num">${i + 1}</span><span class="ln-text">${highlightLine(line, "sh")}</span></div>`
    )).join("");
    syncAllClipTabs(Boolean(instantTabs));
  }
  document.querySelectorAll("[data-cli]").forEach((b) => {
    b.addEventListener("click", () => setCliTab(b.dataset.cli, false));
  });
  cliCopyBtn?.addEventListener("click", () => {
    copyTextWithFeedback(cliCopyBtn, CLI_SNIPPETS[activeCli], cliCodeEl);
  });
  setCliTab("gui", true);

  /* ------------------------------------------------------------------------
   * 15. Global 0ms ⌘K Command Palette (+ 1.5pt pointer-park slop guard)
   * ------------------------------------------------------------------------ */
  const cmdkTrigger = document.getElementById("cmdk-trigger");
  const cmdkScrim = document.getElementById("cmdk-scrim");
  const cmdkDialog = document.getElementById("cmdk-dialog");
  const cmdkInput = document.getElementById("cmdk-input");
  const cmdkList = document.getElementById("cmdk-list");

  const COMMANDS = [
    { id: "sec-gui",  label: "Jump to Native Desktop GUI (IDA Drop-In)", group: "Section",    run: () => jumpTo("#desktop-gui") },
    { id: "gui-cfg",  label: "GUI View: CFG Graph & Minimap",            group: "GUI",        run: () => { setGuiShot("cfg", false); jumpTo("#desktop-gui"); } },
    { id: "gui-pat",  label: "GUI View: 6-Arch Smart Patcher",           group: "GUI",        run: () => { setGuiShot("patch", false); jumpTo("#desktop-gui"); } },
    { id: "gui-pnl",  label: "GUI View: IDA Panels & Script REPL",       group: "GUI",        run: () => { setGuiShot("panels", false); jumpTo("#desktop-gui"); } },
    { id: "gui-lgt",  label: "GUI View: Clinical Alabaster Light Mode",  group: "GUI",        run: () => { setGuiShot("light", false); jumpTo("#desktop-gui"); } },
    { id: "sec-brk",  label: "Jump to Verified Breakthroughs",           group: "Section",    run: () => jumpTo("#breakthroughs") },
    { id: "sec-wb",   label: "Jump to Interactive Workbench",            group: "Section",    run: () => jumpTo("#workbench") },
    { id: "sec-fear", label: "Jump to Fear Mode Explorer",               group: "Section",    run: () => jumpTo("#fear-mode") },
    { id: "sec-bmk",  label: "Jump to M1 Max Benchmarks",                group: "Section",    run: () => jumpTo("#benchmarks") },
    { id: "sec-dag",  label: "Jump to 25-Package Architecture DAG",      group: "Section",    run: () => jumpTo("#architecture") },
    { id: "sec-tgt",  label: "Jump to Targets, Formats & Metadata",      group: "Section",    run: () => jumpTo("#targets") },
    { id: "sec-cli",  label: "Jump to Install, GUI & CLI Quickstart",    group: "Section",    run: () => jumpTo("#quickstart") },
    { id: "wb-arm",   label: "Workbench: ARM64 ObjC (-[Greeter greet:])", group: "Specimen",  run: () => { wbState.specimen = "arm64"; renderWorkbench(true); jumpTo("#workbench"); } },
    { id: "wb-x86",   label: "Workbench: x86-64 Struct Loop (list_sum)",  group: "Specimen",  run: () => { wbState.specimen = "x86_loop"; renderWorkbench(true); jumpTo("#workbench"); } },
    { id: "wb-avx",   label: "Workbench: AVX2 / FMA SIMD (vec_dot4)",     group: "Specimen",  run: () => { wbState.specimen = "avx2"; renderWorkbench(true); jumpTo("#workbench"); } },
    { id: "wb-vtbl",  label: "Workbench: Stripped C++ VTable (eval_shape)", group: "Specimen", run: () => { wbState.specimen = "vtable"; renderWorkbench(true); jumpTo("#workbench"); } },
    { id: "bmk-10t",  label: "Benchmarks: 10T Export Wall Time",         group: "Telemetry",  run: () => { benchState.view = "10t"; renderBench(true); jumpTo("#benchmarks"); } },
    { id: "bmk-rss",  label: "Benchmarks: Peak RSS Memory",              group: "Telemetry",  run: () => { benchState.view = "rss"; renderBench(true); jumpTo("#benchmarks"); } },
    { id: "bmk-fd",   label: "Benchmarks: Toggle fast-decomp Reference", group: "Telemetry",  run: () => { benchState.showFd = !benchState.showFd; renderBench(true); jumpTo("#benchmarks"); } },
    { id: "thm-auto", label: "Appearance: Follow OS (Auto)",             group: "Theme",      run: () => { applyThemePref("auto", true, true); announce("Appearance set to Auto"); } },
    { id: "thm-dark", label: "Appearance: Matte Carbon Dark",            group: "Theme",      run: () => { applyThemePref("dark", true, true); announce("Switched to dark mode"); } },
    { id: "thm-lgt",  label: "Appearance: Machined Mineral Light",       group: "Theme",      run: () => { applyThemePref("light", true, true); announce("Switched to light mode"); } },
    { id: "act-copy", label: "Copy flex-gui macOS Build Command",        group: "Action",     run: () => { if (heroBuildCode) copyTextWithFeedback(heroBuildBtn, heroBuildCode.textContent, heroBuildCode); } },
  ];

  function jumpTo(hash) {
    const el = document.querySelector(hash);
    if (el) el.scrollIntoView({ behavior: "auto", block: "start" });
  }

  let cmdkOpen = false;
  let cmdkActive = 0;
  let cmdkFiltered = COMMANDS;
  let prevFocus = null;
  let pointerParked = false;
  let lastPtrX = 0;
  let lastPtrY = 0;

  function renderCmdkList() {
    if (!cmdkList) return;
    const q = (cmdkInput?.value || "").trim().toLowerCase();
    cmdkFiltered = q
      ? COMMANDS.filter((c) => c.label.toLowerCase().includes(q) || c.group.toLowerCase().includes(q))
      : COMMANDS;
    if (cmdkActive >= cmdkFiltered.length) cmdkActive = 0;

    if (cmdkFiltered.length === 0) {
      cmdkList.innerHTML = `<li class="cmdk-empty">No commands match “${esc(cmdkInput.value.trim())}”. Press Esc to close.</li>`;
      cmdkInput?.removeAttribute("aria-activedescendant");
      return;
    }

    cmdkList.innerHTML = cmdkFiltered.map((c, idx) => `
      <li id="cmdk-opt-${c.id}" class="cmdk-row${idx === cmdkActive ? " is-active" : ""}" role="option" aria-selected="${idx === cmdkActive}" data-cmd-idx="${idx}">
        <span>${esc(c.label)}</span>
        <span class="cmdk-row-meta">
          <span class="cmdk-group">${esc(c.group)}</span>
        </span>
      </li>
    `).join("");
    cmdkInput?.setAttribute("aria-activedescendant", `cmdk-opt-${cmdkFiltered[cmdkActive].id}`);
    cmdkList.querySelector(".cmdk-row.is-active")?.scrollIntoView({ block: "nearest" });
  }

  let cmdkCloseTimer = 0;

  function openCmdk() {
    if (!cmdkScrim || !cmdkInput) return;
    if (cmdkCloseTimer) {
      clearTimeout(cmdkCloseTimer);
      cmdkCloseTimer = 0;
    }
    prevFocus = document.activeElement;
    cmdkOpen = true;
    cmdkActive = 0;
    pointerParked = true;
    cmdkInput.value = "";
    cmdkScrim.dataset.open = "false";
    cmdkScrim.hidden = false;
    renderCmdkList();
    // Force initial closed pose before flipping to open so entrance transition always plays.
    void cmdkScrim.offsetWidth;
    cmdkScrim.dataset.open = "true";
    cmdkInput.focus();
  }

  function closeCmdk() {
    if (!cmdkScrim) return;
    cmdkOpen = false;
    cmdkScrim.dataset.open = "false";
    if (cmdkCloseTimer) clearTimeout(cmdkCloseTimer);
    const delay = matchMedia("(prefers-reduced-motion: reduce)").matches ? 0 : 120;
    const focusTarget = prevFocus;
    prevFocus = null;
    cmdkCloseTimer = setTimeout(() => {
      cmdkCloseTimer = 0;
      if (!cmdkOpen) cmdkScrim.hidden = true;
    }, delay);
    if (focusTarget && typeof focusTarget.focus === "function") focusTarget.focus();
  }

  cmdkTrigger?.addEventListener("click", openCmdk);
  cmdkScrim?.addEventListener("mousedown", (e) => {
    if (e.target === cmdkScrim) closeCmdk();
  });
  cmdkInput?.addEventListener("input", () => {
    cmdkActive = 0;
    pointerParked = true;
    renderCmdkList();
  });
  cmdkList?.addEventListener("pointermove", (e) => {
    const dist = Math.hypot(e.clientX - lastPtrX, e.clientY - lastPtrY);
    if (pointerParked && dist < 1.5) return;
    pointerParked = false;
    lastPtrX = e.clientX;
    lastPtrY = e.clientY;
    const row = e.target.closest("[data-cmd-idx]");
    if (!row) return;
    const idx = Number(row.dataset.cmdIdx);
    if (idx !== cmdkActive) {
      cmdkActive = idx;
      renderCmdkList();
    }
  });
  cmdkList?.addEventListener("wheel", () => { pointerParked = true; }, { passive: true });
  cmdkList?.addEventListener("click", (e) => {
    const row = e.target.closest("[data-cmd-idx]");
    if (!row) return;
    const item = cmdkFiltered[Number(row.dataset.cmdIdx)];
    closeCmdk();
    if (item) item.run();
  });
  cmdkDialog?.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      e.preventDefault();
      closeCmdk();
    } else if (e.key === "ArrowDown") {
      e.preventDefault();
      pointerParked = true;
      if (cmdkFiltered.length) { cmdkActive = (cmdkActive + 1) % cmdkFiltered.length; renderCmdkList(); }
    } else if (e.key === "ArrowUp") {
      e.preventDefault();
      pointerParked = true;
      if (cmdkFiltered.length) { cmdkActive = (cmdkActive - 1 + cmdkFiltered.length) % cmdkFiltered.length; renderCmdkList(); }
    } else if (e.key === "Home") {
      e.preventDefault();
      pointerParked = true;
      cmdkActive = 0;
      renderCmdkList();
    } else if (e.key === "End") {
      e.preventDefault();
      pointerParked = true;
      if (cmdkFiltered.length) { cmdkActive = cmdkFiltered.length - 1; renderCmdkList(); }
    } else if (e.key === "Enter" && cmdkFiltered[cmdkActive]) {
      e.preventDefault();
      const item = cmdkFiltered[cmdkActive];
      closeCmdk();
      item.run();
    }
  });

  /* ------------------------------------------------------------------------
   * 16. Global 0ms Keyboard Shortcuts (safe editable-input guards)
   * ------------------------------------------------------------------------ */
  document.addEventListener("keydown", (e) => {
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === "k") {
      e.preventDefault();
      if (cmdkOpen) closeCmdk(); else openCmdk();
      return;
    }
    if (e.key === "Escape") {
      if (cmdkOpen) { closeCmdk(); return; }
      if (drawerOpen) { setDrawer(false); return; }
    }

    const el = e.target;
    const inEditable = el && (
      ["INPUT", "TEXTAREA", "SELECT"].includes(el.tagName) || el.isContentEditable
    );
    if (inEditable || e.metaKey || e.ctrlKey || e.altKey || cmdkOpen) return;

    if (e.key === "/") {
      e.preventDefault();
      jumpTo("#benchmarks");
      benchSearch?.focus();
    } else if (e.key === "t" || e.key === "T") {
      cycleTheme();
    }
  });

  /* Re-sync clip-path pills after web fonts settle */
  if (document.fonts?.ready) {
    document.fonts.ready.then(() => syncAllClipTabs(true));
  }
})();
