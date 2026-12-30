#!/usr/bin/env bash
# Из unreal/. Реальный вывод HUD, подставные Canvas и машина.
set -euo pipefail
bash Tests/DawnDirections.sh "${1:?Usage: bash Tests/FamiliarDirections.sh output-directory}" Familiar
