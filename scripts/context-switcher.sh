#!/usr/bin/env bash
# context-switcher.sh
# ZephyrSync AI context loader for Linux / WSL2 development.
#
# Purpose:
#   Dynamically update the auto-managed context imports in CLAUDE.md
#   according to current git branch and user query keywords.
#
# Usage:
#   ./context-switcher.sh "我要实现 UDP ACK 和 RTT"
#   ./context-switcher.sh --dry-run "Unity 预测校正"
#   ./context-switcher.sh --clean
#
# Design:
#   - Safe against duplicate imports.
#   - Safe against stale branch contexts.
#   - Preserves manual content outside the managed block.
#   - Uses only Bash + coreutils, suitable for WSL2 / Ubuntu.

set -euo pipefail

CLAUDE_MD="${CLAUDE_MD:-CLAUDE.md}"
CONTEXT_DIR="${CONTEXT_DIR:-context}"
BEGIN_MARKER="<!-- ZEPHYRSYNC_CONTEXT_BEGIN -->"
END_MARKER="<!-- ZEPHYRSYNC_CONTEXT_END -->"
DRY_RUN=0
CLEAN=0
USER_INPUT=""

declare -a CONTEXTS=()

usage() {
  cat <<'EOF'
ZephyrSync context switcher

Usage:
  ./context-switcher.sh [--dry-run] "user query"
  ./context-switcher.sh --clean
  ./context-switcher.sh --help

Examples:
  ./context-switcher.sh "实现 POSIX UDP socket 和非阻塞 poll"
  ./context-switcher.sh "Delta Snapshot AOI 带宽预算"
  ./context-switcher.sh --dry-run "Unity 预测校正"

Environment variables:
  CLAUDE_MD=CLAUDE.md       Target Claude context file
  CONTEXT_DIR=context       Directory storing context markdown files
EOF
}

for arg in "$@"; do
  case "$arg" in
    --dry-run)
      DRY_RUN=1
      ;;
    --clean)
      CLEAN=1
      ;;
    --help|-h)
      usage
      exit 0
      ;;
    *)
      if [[ -z "$USER_INPUT" ]]; then
        USER_INPUT="$arg"
      else
        USER_INPUT="$USER_INPUT $arg"
      fi
      ;;
  esac
done

ensure_file() {
  local file="$1"
  if [[ ! -f "$file" ]]; then
    touch "$file"
  fi
}

add_context() {
  local context_file="$1"
  local context_ref="@./${CONTEXT_DIR}/${context_file}"

  # Only add existing files, otherwise warn but continue.
  if [[ ! -f "${CONTEXT_DIR}/${context_file}" ]]; then
    echo "[warn] missing context file: ${CONTEXT_DIR}/${context_file}" >&2
    return 0
  fi

  local existing
  for existing in "${CONTEXTS[@]:-}"; do
    if [[ "$existing" == "$context_ref" ]]; then
      return 0
    fi
  done
  CONTEXTS+=("$context_ref")
}

strip_managed_block() {
  local source_file="$1"
  awk -v begin="$BEGIN_MARKER" -v end="$END_MARKER" '
    $0 == begin {skip=1; next}
    $0 == end {skip=0; next}
    skip != 1 {print}
  ' "$source_file"
}

render_managed_block() {
  echo "$BEGIN_MARKER"
  echo ""
  echo "# ZephyrSync 自动上下文"
  echo ""
  echo "> 由 \`./context-switcher.sh\` 自动生成。你可以手动编辑本文件其他区域，但不要手改本块。"
  echo ""
  if [[ ${#CONTEXTS[@]} -eq 0 ]]; then
    echo "@./${CONTEXT_DIR}/project-overview.md"
  else
    local context_ref
    for context_ref in "${CONTEXTS[@]}"; do
      echo "$context_ref"
    done
  fi
  echo ""
  echo "$END_MARKER"
}

update_claude_md() {
  ensure_file "$CLAUDE_MD"

  local tmp_body tmp_out
  tmp_body="$(mktemp)"
  tmp_out="$(mktemp)"

  strip_managed_block "$CLAUDE_MD" > "$tmp_body"

  # Keep manual content first, then add managed block.
  cat "$tmp_body" > "$tmp_out"
  if [[ -s "$tmp_out" ]]; then
    printf "\n" >> "$tmp_out"
  fi
  render_managed_block >> "$tmp_out"

  if [[ "$DRY_RUN" -eq 1 ]]; then
    cat "$tmp_out"
  else
    mv "$tmp_out" "$CLAUDE_MD"
    rm -f "$tmp_body"
    echo "[ok] updated $CLAUDE_MD"
    echo "[ok] active contexts:"
    local context_ref
    for context_ref in "${CONTEXTS[@]:-@./${CONTEXT_DIR}/project-overview.md}"; do
      echo "  - $context_ref"
    done
  fi
}

clean_managed_block() {
  ensure_file "$CLAUDE_MD"
  local tmp_out
  tmp_out="$(mktemp)"
  strip_managed_block "$CLAUDE_MD" > "$tmp_out"
  if [[ "$DRY_RUN" -eq 1 ]]; then
    cat "$tmp_out"
  else
    mv "$tmp_out" "$CLAUDE_MD"
    echo "[ok] removed managed context block from $CLAUDE_MD"
  fi
}

if [[ "$CLEAN" -eq 1 ]]; then
  clean_managed_block
  exit 0
fi

# Always include the project baseline.
add_context "project-overview.md"
add_context "linux-wsl2-dev.md"

# --- Branch-based context ---
branch="$(git branch --show-current 2>/dev/null || true)"

case "$branch" in
  main|master|develop|dev)
    add_context "roadmap-milestones.md"
    add_context "testing-benchmark.md"
    ;;
  feature/transport*|transport/*)
    add_context "transport-posix-udp.md"
    add_context "protocol-network.md"
    add_context "testing-benchmark.md"
    ;;
  feature/protocol*|protocol/*)
    add_context "protocol-network.md"
    add_context "testing-benchmark.md"
    ;;
  feature/simulation*|simulation/*)
    add_context "simulation-authoritative.md"
    add_context "protocol-network.md"
    ;;
  feature/replication*|replication/*|feature/delta*|delta/*)
    add_context "replication-delta-aoi.md"
    add_context "protocol-network.md"
    add_context "testing-benchmark.md"
    ;;
  feature/aoi*|aoi/*)
    add_context "replication-delta-aoi.md"
    add_context "testing-benchmark.md"
    ;;
  feature/unity*|unity/*|feature/sdk*|sdk/*)
    add_context "unity-csharp-sdk.md"
    add_context "protocol-network.md"
    add_context "simulation-authoritative.md"
    ;;
  feature/lag*|lag/*|feature/combat*|combat/*)
    add_context "lag-compensation-combat.md"
    add_context "simulation-authoritative.md"
    add_context "testing-benchmark.md"
    ;;
  feature/bot*|bot/*|feature/benchmark*|benchmark/*|perf/*)
    add_context "testing-benchmark.md"
    add_context "replication-delta-aoi.md"
    ;;
  hotfix/*|fix/*)
    add_context "debugging-hotfix.md"
    add_context "testing-benchmark.md"
    ;;
esac

# --- Query-based context ---
# Lowercase ASCII part; Chinese keywords are matched directly.
query_lc="$(printf '%s' "$USER_INPUT" | tr '[:upper:]' '[:lower:]')"

contains_any() {
  local text="$1"
  shift
  local kw
  for kw in "$@"; do
    if [[ "$text" == *"$kw"* ]]; then
      return 0
    fi
  done
  return 1
}

if [[ -n "$USER_INPUT" ]]; then
  if contains_any "$query_lc" "udp" "socket" "posix" "poll" "epoll" "ack" "rtt" "rto" "连接" "握手" "丢包" "乱序" "重传" "非阻塞"; then
    add_context "transport-posix-udp.md"
    add_context "protocol-network.md"
  fi

  if contains_any "$query_lc" "packet" "protocol" "bytewriter" "bytereader" "bitwriter" "snapshot" "inputbundle" "protobuf" "序列化" "协议" "字节序" "量化"; then
    add_context "protocol-network.md"
  fi

  if contains_any "$query_lc" "tick" "world" "movement" "input" "authoritative" "prediction" "reconcile" "插值" "预测" "校正" "权威" "移动" "模拟"; then
    add_context "simulation-authoritative.md"
  fi

  if contains_any "$query_lc" "delta" "baseline" "aoi" "grid" "interest" "bandwidth" "replication" "快照" "增量" "九宫格" "兴趣" "带宽" "可见"; then
    add_context "replication-delta-aoi.md"
  fi

  if contains_any "$query_lc" "unity" "c#" "csharp" "space shooter" "boss room" "client" "sdk" "gameobject" "transform" "客户端"; then
    add_context "unity-csharp-sdk.md"
  fi

  if contains_any "$query_lc" "lag" "compensation" "combat" "fire" "hit" "weapon" "shoot" "延迟补偿" "命中" "射击" "战斗" "回溯"; then
    add_context "lag-compensation-combat.md"
  fi

  if contains_any "$query_lc" "test" "gtest" "benchmark" "bot" "csv" "metrics" "asan" "ubsan" "压测" "测试" "指标" "报告" "性能"; then
    add_context "testing-benchmark.md"
  fi

  if contains_any "$query_lc" "resume" "interview" "jd" "面试" "简历" "项目描述" "求职"; then
    add_context "interview-resume.md"
  fi

  if contains_any "$query_lc" "error" "bug" "crash" "debug" "asan" "wireshark" "tcpdump" "崩溃" "调试" "报错" "定位"; then
    add_context "debugging-hotfix.md"
  fi
fi

update_claude_md
