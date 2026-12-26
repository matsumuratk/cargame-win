#!/bin/bash
# usage: genimg.sh name "prompt"  -> art/raw/name.png  (OpenAI image generation through the Codex CLI)
cd "$(dirname "$0")/../art"; mkdir -p raw logs
printf 'Use your built-in image generation tool to generate exactly 1 image, then stop. Do not run shell commands, do not copy files, do not write code.\n%s\n' "$2" > logs/$1.txt
codex exec --skip-git-repo-check -s read-only -C "$(pwd -W)" - < logs/$1.txt > logs/$1.log 2>&1
S=$(grep -i "session id" logs/$1.log | head -1 | awk '{print $NF}'); f=$(ls ~/.codex/generated_images/$S/*.png 2>/dev/null | head -1)
[ -n "$S" ] && [ -n "$f" ] && cp "$f" raw/$1.png && echo "ok $1" || { echo "FAIL $1"; tail -3 logs/$1.log; }
