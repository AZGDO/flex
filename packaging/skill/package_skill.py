#!/usr/bin/env python3
"""Validate and package the flex Agent Skill into a deterministic `.skill` ZIP archive.

Usage:
  python3 packaging/skill/package_skill.py [--check] [--out dist/flex.skill]
"""

from __future__ import annotations

import argparse
import re
import sys
import zipfile
from pathlib import Path

FIXED_ZIP_TIME = (2026, 1, 1, 0, 0, 0)
NAME_RE = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
LINK_RE = re.compile(r"\[[^\]]+\]\(([^)]+)\)")
MCP_TOOL_DEF_RE = re.compile(r'begin_tool\(\s*mut\s+w\s*,\s*"(flex_[a-z0-9_]+)"')
MCP_VERSION_RE = re.compile(r'pub\s+const\s+MCP_SERVER_VERSION\s*:\s*str\s*=\s*"([^"]+)"')
DOC_TOOL_RE = re.compile(r"`(flex_[a-z0-9_]+)`")


def parse_frontmatter(text: str) -> tuple[dict[str, object], str, list[str]]:
    errors: list[str] = []
    if not text.startswith("---\n"):
        return {}, text, ["SKILL.md must start with YAML frontmatter delimiter '---'"]
    end = text.find("\n---\n", 4)
    if end == -1:
        return {}, text, ["SKILL.md frontmatter is missing closing '---'"]

    raw = text[4:end]
    body = text[end + 5 :]
    data: dict[str, object] = {}
    current_map: dict[str, str] | None = None

    for lineno, line in enumerate(raw.splitlines(), start=2):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if line.startswith("  ") and current_map is not None:
            if ":" not in line:
                errors.append(f"SKILL.md:{lineno}: malformed nested metadata entry")
                continue
            k, v = line.strip().split(":", 1)
            current_map[k.strip()] = v.strip().strip('"').strip("'")
            continue
        current_map = None
        if ":" not in line:
            errors.append(f"SKILL.md:{lineno}: malformed frontmatter line")
            continue
        k, v = line.split(":", 1)
        key = k.strip()
        val = v.strip()
        if not val:
            nested: dict[str, str] = {}
            data[key] = nested
            current_map = nested
        else:
            is_quoted = (val.startswith('"') and val.endswith('"')) or (
                val.startswith("'") and val.endswith("'")
            )
            if not is_quoted and ": " in val:
                errors.append(
                    f"SKILL.md:{lineno}: unquoted YAML scalar for {key!r} contains ': ' (quote the value or avoid ': ')"
                )
            data[key] = val.strip('"').strip("'")

    return data, body, errors


def check_relative_links(md_path: Path, skill_dir: Path) -> list[str]:
    errors: list[str] = []
    text = md_path.read_text(encoding="utf-8")
    # Strip fenced code blocks so example snippets are not treated as links.
    stripped = re.sub(r"```.*?```", "", text, flags=re.DOTALL)
    for target in LINK_RE.findall(stripped):
        target = target.strip()
        if not target or target.startswith(("#", "http://", "https://", "mailto:")):
            continue
        rel = target.split("#", 1)[0]
        if not rel:
            continue
        resolved = (md_path.parent / rel).resolve()
        try:
            resolved.relative_to(skill_dir.resolve())
        except ValueError:
            errors.append(f"{md_path.relative_to(skill_dir)}: link escapes skill dir: {target}")
            continue
        if not resolved.exists():
            errors.append(f"{md_path.relative_to(skill_dir)}: broken relative link: {target}")
    return errors


def check_mcp_parity(skill_dir: Path, repo_root: Path, meta: dict[str, object]) -> list[str]:
    errors: list[str] = []
    schemas_path = repo_root / "mcp" / "schemas.blood"
    if not schemas_path.is_file():
        return errors

    schemas_text = schemas_path.read_text(encoding="utf-8")
    live_tools = MCP_TOOL_DEF_RE.findall(schemas_text)
    live_set = set(live_tools)
    if not live_set:
        errors.append("failed to parse any MCP tools from mcp/schemas.blood")
        return errors

    ver_match = MCP_VERSION_RE.search(schemas_text)
    live_version = ver_match.group(1) if ver_match else None

    metadata_map = meta.get("metadata")
    if isinstance(metadata_map, dict):
        rec_count = metadata_map.get("tool_count")
        if rec_count != str(len(live_set)):
            errors.append(
                f"SKILL.md metadata.tool_count={rec_count!r} does not match live mcp/schemas.blood count ({len(live_set)})"
            )
        rec_ver = metadata_map.get("version")
        if live_version and rec_ver != live_version:
            errors.append(
                f"SKILL.md metadata.version={rec_ver!r} does not match MCP_SERVER_VERSION ({live_version!r})"
            )

    mcp_ref = skill_dir / "references" / "mcp-reference.md"
    if not mcp_ref.is_file():
        errors.append("missing references/mcp-reference.md")
        return errors

    doc_tools = set(DOC_TOOL_RE.findall(mcp_ref.read_text(encoding="utf-8")))
    missing = sorted(live_set - doc_tools)
    extra = sorted(doc_tools - live_set)
    if missing:
        errors.append(f"references/mcp-reference.md is missing live MCP tools: {', '.join(missing)}")
    if extra:
        errors.append(f"references/mcp-reference.md documents unknown MCP tools: {', '.join(extra)}")

    # Also ensure SKILL.md and all other references do not cite phantom `flex_*` tools.
    for md in sorted(skill_dir.rglob("*.md")):
        cited = set(DOC_TOOL_RE.findall(md.read_text(encoding="utf-8")))
        unknown = sorted(t for t in cited if t not in live_set and not t.startswith("flex_nt_"))
        if unknown:
            errors.append(
                f"{md.relative_to(skill_dir)} references unknown flex_* tool(s): {', '.join(unknown)}"
            )

    return errors


def validate_skill(skill_dir: Path, repo_root: Path) -> list[str]:
    errors: list[str] = []
    if not skill_dir.is_dir():
        return [f"skill directory not found: {skill_dir}"]

    skill_md = skill_dir / "SKILL.md"
    if not skill_md.is_file():
        return [f"missing required SKILL.md in {skill_dir}"]

    text = skill_md.read_text(encoding="utf-8")
    meta, body, fm_errors = parse_frontmatter(text)
    errors.extend(fm_errors)

    name = meta.get("name")
    if not isinstance(name, str) or not name:
        errors.append("SKILL.md frontmatter missing required 'name'")
    else:
        if len(name) > 64 or not NAME_RE.match(name):
            errors.append(f"SKILL.md name {name!r} must be <=64 chars lowercase kebab-case")
        if name != skill_dir.name:
            errors.append(f"SKILL.md name {name!r} must match directory name {skill_dir.name!r}")

    desc = meta.get("description")
    if not isinstance(desc, str) or not desc:
        errors.append("SKILL.md frontmatter missing required 'description'")
    elif len(desc) > 1024:
        errors.append(f"SKILL.md description is {len(desc)} chars (spec limit: 1024)")

    if not body.strip():
        errors.append("SKILL.md body must not be empty")

    openai_yaml = skill_dir / "agents" / "openai.yaml"
    if not openai_yaml.is_file():
        errors.append("missing agents/openai.yaml")
    else:
        ytext = openai_yaml.read_text(encoding="utf-8")
        for req in ("display_name:", "short_description:", "default_prompt:"):
            if req not in ytext:
                errors.append(f"agents/openai.yaml missing {req}")

    for md in sorted(skill_dir.rglob("*.md")):
        errors.extend(check_relative_links(md, skill_dir))

    errors.extend(check_mcp_parity(skill_dir, repo_root, meta))
    return errors


def build_archive(skill_dir: Path, out_path: Path) -> list[str]:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    files = sorted(p for p in skill_dir.rglob("*") if p.is_file() and p.name != ".DS_Store")
    entries: list[str] = []

    with zipfile.ZipFile(out_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for file_path in files:
            rel = file_path.relative_to(skill_dir).as_posix()
            arcname = f"{skill_dir.name}/{rel}"
            zi = zipfile.ZipInfo(arcname, date_time=FIXED_ZIP_TIME)
            zi.compress_type = zipfile.ZIP_DEFLATED
            zi.external_attr = 0o644 << 16
            zf.writestr(zi, file_path.read_bytes())
            entries.append(arcname)

    # Verify archive structure
    with zipfile.ZipFile(out_path, "r") as zf:
        bad = zf.testzip()
        if bad is not None:
            raise RuntimeError(f"corrupt zip member in {out_path}: {bad}")
        names = zf.namelist()
        expected_root = f"{skill_dir.name}/SKILL.md"
        if expected_root not in names:
            raise RuntimeError(f"archive missing {expected_root}")

    return entries


def main() -> int:
    repo_root = Path(__file__).resolve().parents[2]
    parser = argparse.ArgumentParser(description="Validate and package the flex LLM .skill archive.")
    parser.add_argument(
        "--skill-dir",
        type=Path,
        default=repo_root / ".agents" / "skills" / "flex",
        help="Path to the skill directory (default: .agents/skills/flex)",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=repo_root / "dist" / "flex.skill",
        help="Output .skill archive path (default: dist/flex.skill)",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Validate only; do not write the .skill archive",
    )
    args = parser.parse_args()

    errors = validate_skill(args.skill_dir, repo_root)
    if errors:
        print("skill validation failed:", file=sys.stderr)
        for err in errors:
            print(f"  - {err}", file=sys.stderr)
        return 1

    skill_md_lines = len((args.skill_dir / "SKILL.md").read_text(encoding="utf-8").splitlines())
    print(f"ok: validated {args.skill_dir} (SKILL.md: {skill_md_lines} lines)")

    if args.check:
        return 0

    entries = build_archive(args.skill_dir, args.out)
    size = args.out.stat().st_size
    print(f"ok: packaged {args.out} ({size} bytes, {len(entries)} files)")
    for entry in entries:
        print(f"  {entry}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
