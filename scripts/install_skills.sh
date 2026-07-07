#!/usr/bin/env bash
set -euo pipefail

SRC_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DST_DIR="${1:-$(pwd)}"

mkdir -p "$DST_DIR/.claude" "$DST_DIR/docs" "$DST_DIR/scripts"
cp -r "$SRC_DIR/.claude/skills" "$DST_DIR/.claude/"
cp -r "$SRC_DIR/docs/"* "$DST_DIR/docs/"
cp "$SRC_DIR/scripts/validate_skills.py" "$DST_DIR/scripts/validate_skills.py"
chmod +x "$DST_DIR/scripts/validate_skills.py"

if [[ ! -f "$DST_DIR/CLAUDE.md" ]]; then
  cp "$SRC_DIR/CLAUDE.skills.template.md" "$DST_DIR/CLAUDE.md"
  echo "Created $DST_DIR/CLAUDE.md"
else
  echo "CLAUDE.md already exists. Template not overwritten. See $SRC_DIR/CLAUDE.skills.template.md"
fi

python3 "$DST_DIR/scripts/validate_skills.py" "$DST_DIR/.claude/skills"
