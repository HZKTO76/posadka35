#!/usr/bin/env bash
# Из unreal/ с четырьмя штатными P35M после TyreFlex. Высота порога в мм.
set -euo pipefail
cd "$(dirname "$0")/.."
input=${1:?Укажите каталог штатных P35M после TyreFlex}
rise=${2:-80}
mkdir -p Saved
q=$(mktemp -d Saved/DentOnset.XXXXXX)
echo "$q"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
python3 Tests/DentOnset.py --rise-mm "$rise" > "$q/dents.csv"
"${CXX:-g++}" -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/CordCut.cpp -o "$q/Cord"
for name in stock_{samara,niva_trail}_tyre_{l,r}; do
    "$q/Cord" "$input" "$q/cut" 0 1 "$name" --heel > "$q/$name.csv"
done
python3 Tests/DentContact.py "$q" > "$q/contact.csv"
echo "DentOnset OK   $q"
