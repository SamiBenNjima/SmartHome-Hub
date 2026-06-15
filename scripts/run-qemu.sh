#!/usr/bin/env bash
#
# run-qemu.sh — lance le firmware SmartHome Hub dans QEMU (xtensa/esp32).
#
# Sprint 0 : ossature. L'assertion de smoke-test sera finalisée au Sprint 5.
# Usage :
#   ./scripts/run-qemu.sh         # interactif (Ctrl+A puis X pour quitter)
#   ./scripts/run-qemu.sh --ci    # mode CI : boot, vérifie les logs, sort
#
set -euo pipefail

FIRMWARE_DIR="$(cd "$(dirname "$0")/../firmware" && pwd)"
CI_MODE="${1:-}"

cd "$FIRMWARE_DIR"

# Construit l'image flashable si nécessaire.
if [ ! -f build/smarthome_hub.bin ]; then
  echo ">> Build du firmware…"
  idf.py build
fi

if [ "$CI_MODE" == "--ci" ]; then
  echo ">> Boot QEMU (mode CI, timeout 30 s)…"
  # On capture la sortie série et on cherche les marqueurs de boot attendus.
  LOG="$(timeout 30 idf.py qemu monitor 2>&1 || true)"

  echo "$LOG"

  # Assertions de smoke-test (à enrichir au fil des sprints).
  echo "$LOG" | grep -q "scheduler running" \
    || { echo "FAIL: l'ordonnanceur n'a pas démarré"; exit 1; }
  echo "$LOG" | grep -q "heartbeat alive" \
    || { echo "FAIL: la tâche heartbeat ne tourne pas"; exit 1; }

  echo "OK: boot QEMU validé."
else
  echo ">> Boot QEMU (interactif). Quitter : Ctrl+A puis X."
  idf.py qemu monitor
fi
