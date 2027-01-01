#!/usr/bin/env bash
# После Tests/Cross.sh и экспорта планов 5 и 6. Титры к листу вне UE.
set -euo pipefail
cd "${1:?bash Tests/CrossProof.sh Saved/Cross}"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    local site=$1 frame=$2 label=$3
    convert "$site/scene/t$frame.jpg" -resize 610x256! -background '#151e28' -gravity southwest \
        -splice 0x41 -font "$font" -pointsize 18 -fill '#e8edea' -annotate +13+10 "$label" miff:-
}
{
    tile tower 1.80 'БАШНЯ     /     Витя требует отдать диск'
    tile bridge 1.80 'МОСТ     /     «Мост закрыли с двух сторон.»'
    tile tower 4.80 'Утюг     «Он же слово дал. Помнишь?»'
    tile bridge 7.20 'Царёв     «У депо Читырку варили.»'
    tile tower 10.90 'Диск у Царёва. Утюг решает, идти ли за ним'
    tile bridge 15.52 'Утюг     «До опоры вместе. Прыгаем?»'
    tile tower 17.94 'Царёв     «Утюг, ляг! Я же просил.»'
    tile bridge 17.94 'Царёв     «На три. Вдохни поглубже.»'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x67 -gravity northwest \
        -font "$font" -pointsize 26 -fill '#ffd58f' -annotate +17+16 'ПОСАДКА 35     /     93     У ОЦЕПЛЕНИЯ' \
        -gravity northeast -pointsize 18 -fill '#b9ccc9' -annotate +18+22 'Blender 4.3 · C++ и P35H · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Cross.jpg
# Два четырёхсекундных фрагмента, по одному с каждой площадки.
# Для прослушивания фон поднят на 12 дБ, игровых PCM здесь нет.
ffmpeg -nostdin -v error -y -f s16le -ar 48000 -ac 2 -i audio/cross16.raw \
    -f s16le -ar 48000 -ac 2 -i audio/cross17.raw \
    -filter_complex '[0:a]atrim=end=4,afade=t=out:st=3.86:d=0.14[t];[1:a]atrim=end=4,afade=t=out:st=3.86:d=0.14[b];[t][b]concat=n=2:v=0:a=1,volume=12dB' \
    -c:a aac -b:a 64k -movflags +faststart Cordon.m4a
