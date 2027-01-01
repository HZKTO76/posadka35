#!/usr/bin/env bash
# После TermsView.py. Результат остаётся в указанном каталоге проверки.
set -euo pipefail
out=${1:?bash Tests/TermsProof.sh Saved/Terms}
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    local frame=$1 label=$2
    convert "scene/$frame.jpg" -resize 634x266! -background '#131d25' -gravity southwest \
        -splice 0x44 -font "$font" -pointsize 19 -fill '#e8edea' -annotate +15+11 "$label" miff:-
}
{
    tile t1-148 '01    Витя выходит к друзьям'
    tile t1-3650 '02    У отбойника'
    tile t1-961 '03    Витя      «Я вам дверь открыл»'
    tile t1-1234 '04    Утюг      «Это я дверь открыл»'
    tile t1-1807 '05    Царёв      «И сколько из нас уйдёт?»'
    tile t1-4411 '06    Сделка     /     Утюг сомневается'
    tile t2-3895 '07    Альтернатива     /     Царёв целится'
    tile t2-4510 '08    После выстрела'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x72 -gravity northwest \
        -font "$font" -pointsize 27 -fill '#ffd58f' -annotate +16+18 'ПОСАДКА 35     /     92     У ОТБОЙНИКА' \
        -gravity northeast -pointsize 19 -fill '#b9ccc9' -annotate +16+25 'Blender 4.3 · P35H и P35M · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Terms.jpg
