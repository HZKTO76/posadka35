#!/usr/bin/env bash
# После StarletView.py --summit для вариантов 3 и 4. Результат остаётся в указанном каталоге проверки.
set -euo pipefail
out=${1:?bash Tests/DiscProof.sh Saved/Disc}
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    local frame=$1 label=$2
    convert "scene/$frame.jpg" -resize 634x266! -background '#131d25' -gravity southwest \
        -splice 0x44 -font "$font" -pointsize 19 -fill '#e8edea' -annotate +15+11 "$label" miff:-
}
{
    tile t30.65 '01    У Гоши     /     три часа ночи'
    tile t33.75 '02    Царёв      «Ключи отдам. Друга — нет.»'
    tile t40.04 '03    Два удара. Пауза.'
    tile t41.31 '04    Третий удар     /     сигнал Утюга'
    tile t44.95 '05    Царёв сдвигает диск к краю'
    tile t46.80 '06    Подхват второй рукой'
    tile t55.10 '07    Сделка     /     «За мной. Диск у меня.»'
    tile t48.50 '08    Другой путь     /     выстрел за кадром'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x72 -gravity northwest \
        -font "$font" -pointsize 27 -fill '#ffd58f' -annotate +16+18 'ПОСАДКА 35     /     93     ТРЕТИЙ УДАР' \
        -gravity northeast -pointsize 19 -fill '#b9ccc9' -annotate +16+25 'Blender 4.3 · C++ и P35H · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Disc.jpg
