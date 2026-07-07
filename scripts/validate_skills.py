#!/usr/bin/env python3
"""Validate a Claude/Agent Skills directory for basic structure."""
from __future__ import annotations

import re
import sys
from pathlib import Path

FRONTMATTER_RE = re.compile(r"^---\n(.*?)\n---\n", re.DOTALL)


def validate_skill(path: Path) -> list[str]:
    errors: list[str] = []
    skill_file = path / "SKILL.md"
    if not skill_file.exists():
        return [f"{path}: missing SKILL.md"]
    text = skill_file.read_text(encoding="utf-8")
    m = FRONTMATTER_RE.match(text)
    if not m:
        errors.append(f"{skill_file}: missing YAML frontmatter")
        return errors
    fm = m.group(1)
    if "name:" not in fm:
        errors.append(f"{skill_file}: missing name")
    if "description:" not in fm:
        errors.append(f"{skill_file}: missing description")
    desc_match = re.search(r"description:\s*(.*)", fm)
    if desc_match:
        desc = desc_match.group(1).strip()
        if len(desc) < 40:
            errors.append(f"{skill_file}: description too short for reliable triggering")
        if len(desc) > 500:
            errors.append(f"{skill_file}: description too long; may be truncated")
    body = text[m.end():].strip()
    if len(body) < 300:
        errors.append(f"{skill_file}: body seems too short")
    if "rm -rf /" in text or "curl " in text and "| bash" in text:
        errors.append(f"{skill_file}: review potentially dangerous shell instruction")
    return errors


def main() -> int:
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".claude/skills")
    if not root.exists():
        print(f"Missing skills directory: {root}", file=sys.stderr)
        return 2
    skill_dirs = sorted(p for p in root.iterdir() if p.is_dir())
    if not skill_dirs:
        print(f"No skill directories found in {root}", file=sys.stderr)
        return 2
    all_errors: list[str] = []
    for d in skill_dirs:
        all_errors.extend(validate_skill(d))
    if all_errors:
        print("Skill validation failed:")
        for e in all_errors:
            print(f"- {e}")
        return 1
    print(f"OK: validated {len(skill_dirs)} skills in {root}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
