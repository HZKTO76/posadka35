#!/usr/bin/env bash
# После StarletView.py --summit для обоих вариантов. Результат остаётся в указанном каталоге проверки.
set -euo pipefail
out=${1:?bash Tests/SummitProof.sh Saved/Summit}
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    local frame=$1 label=$2
    convert "scene/$frame.jpg" -resize 634x266! -background '#131d25' -gravity southwest \
        -splice 0x44 -font "$font" -pointsize 19 -fill '#e8edea' -annotate +15+11 "$label" miff:-
}
{
    tile t2.84  '01    Дюша на связи     /     заход со стороны города'
    tile t4.22  '02    Утюг следит за крышей. Царёв ведёт.'
    tile t10.40 '03    Погасить снос между огнями'
    tile t18.60 '04    К двери вдвоём'
    tile t23.81 '05    Царёв даёт отсчёт'
    tile t26.71 '06    Утюг     /     два удара'
    tile t29.56 '07    Другой путь     /     код Ромы из №86'
    tile t29.26 '08    Проход в пентхаус открыт'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x72 -gravity northwest \
        -font "$font" -pointsize 27 -fill '#ffd58f' -annotate +16+18 'ПОСАДКА 35     /     93     ДВА ОГНЯ' \
        -gravity northeast -pointsize 19 -fill '#b9ccc9' -annotate +16+25 'Blender 4.3 · C++ и P35H · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Summit.jpg
