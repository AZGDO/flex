# Packaging `flex-gui`

This directory contains native desktop packaging assets for `flex-gui`.
The `flex` CLI binary remains completely separate with zero GUI or C-library dependencies.

## macOS (`.app` Bundle)

Requires macOS 14.0+ and Blood `0.0.19+`.

```sh
packaging/macos/build_app.sh
```

What `build_app.sh` does:
1. Builds `gui.main` in release mode (`blood build gui.main --release`).
2. Rasterizes `assets/icons/flex-icon-1024.svg` into a 1024×1024 PNG using `rsvg-convert` (preferred), `qlmanage` (macOS built-in), or an exact pure-Python fallback, then generates `flex.icns` via `sips` + `iconutil`.
3. Assembles `dist/flex.app/Contents/{MacOS/flex-gui,Resources/flex.icns,Info.plist}` (registered for `.flx`, `.elf`, `.exe`, `.dll`, `.dylib`, and `.bin`).
4. Runs `plutil -lint`, prints bundle size, and lists linked frameworks with `otool -L`.

Useful flags:
- `--out DIR` — write `flex.app` into `DIR` instead of `dist/`.
- `--icon-only` — generate and verify only `flex.icns` (useful on headless CI).
- `--binary PATH` — package a prebuilt `flex-gui` binary without invoking `blood build`.

## Linux (Desktop Entry)

1. Build the release binary:
   ```sh
   blood build gui.main --release -o dist/flex-gui
   install -Dm755 dist/flex-gui ~/.local/bin/flex-gui
   ```
2. Install the scalable icon and desktop entry:
   ```sh
   install -Dm644 assets/icons/flex.svg ~/.local/share/icons/hicolor/scalable/apps/flex.svg
   install -Dm644 assets/icons/flex-symbolic.svg ~/.local/share/icons/hicolor/symbolic/apps/flex-symbolic.svg
   install -Dm644 packaging/linux/flex.desktop ~/.local/share/applications/flex.desktop
   update-desktop-database ~/.local/share/applications/ 2>/dev/null || true
   ```

Do not commit generated `dist/`, `.app`, `.icns`, `.skill`, or compiled binaries into git.

## LLM Agent Skill (`flex.skill`)

The canonical Agent Skill source lives at [`.agents/skills/flex/`](../.agents/skills/flex/SKILL.md) (compatible with `npx skills add AZGDO/flex`, Claude Code, Codex, Cursor, Gemini CLI, and REA companion workflows).

To validate frontmatter, relative links, and 43-tool `mcp/schemas.blood` parity, and build a deterministic `.skill` archive (`dist/flex.skill`):

```sh
python3 packaging/skill/package_skill.py            # validates & writes dist/flex.skill
python3 packaging/skill/package_skill.py --check    # validate only (CI / pre-commit)
```
