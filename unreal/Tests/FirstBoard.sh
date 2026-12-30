#!/usr/bin/env bash
# From unreal/ after FirstView.py --width 896 --scope. No engine screenshots.
set -euo pipefail
stills=${1:?Usage: FirstBoard.sh STILLS LATE OUT}
late=$2
out=$3
mkdir -p "$out"
font='font=DejaVu Sans'
frame='0x10181f'
primary='0xf2f6fb'
accent='0x98e2ce'
render_board() {
    local file=$1 title=$2
    shift 2
    local inputs=() filters='' stream='' notes='' x y count=0 height
    while (( $# )); do
        inputs+=(-i "$1")
        x=$((24 + count%2 * 790))
        y=$((92 + count/2 * 376))
        filters+="[$count:v]scale=768:320:flags=lanczos,setsar=1[i$count];"
        stream+="[i$count]"
        notes+=",drawtext=$font:fontsize=22:x=$x:y=$((y+331)):fontcolor=$primary:text='$2'"
        count=$((count+1))
        shift 2
    done
    height=$((88+count/2*376+12))
    local layout='0_0|790_0'
    if ((count==4)); then layout+='|0_376|790_376';fi
    if ((count==6)); then layout+='|0_376|790_376|0_752|790_752';fi
    filters+="$stream""xstack=inputs=$count:layout=$layout:fill=$frame,pad=1606:$height:24:92:color=$frame"
    filters+=",drawtext=$font:fontsize=33:x=24:y=26:fontcolor=$primary:text='$title'"
    filters+=",drawtext=$font:fontsize=22:x=w-tw-24:y=34:fontcolor=$accent:text='Blender 4.3 Cycles    /    Геометрия и камеры C++    /    Вне UE'"
    ffmpeg -y -hide_banner -loglevel error "${inputs[@]}" -filter_complex_threads 2 \
        -filter_complex "$filters$notes" -frames:v 1 -q:v 2 -threads 1 "$out/$file.jpg"
}
if [[ ${4:-} == key ]]; then
    render_board SecondKey 'ДВА КЛЮЧА     /     Ты свой. Не стучи.' \
        "$stills/10.25.png" 'До     /     10,25 с     ·     Контрольный ракурс' \
        "$late/10.25.png" 'После     /     10,25 с     ·     Тот же ракурс' \
        "$out/hands/10.25.png" 'Царёв ещё держит кольцо     /     10,25 с' \
        "$out/hands/11.1.png" 'Утюг принимает ключ от бокса     /     11,10 с'
    exit 0
fi
render_board FirstTake 'ДВА КЛЮЧА     /     Первый ряд' \
    "$stills/0.85.png"  '01      Царёв   /   А на БПАН меня кто услышит?' \
    "$stills/2.55.png"  '02      Утюг   /   Я. Весь первый ряд выкупил.' \
    "$stills/4.42.png"  '03      Царёв подаёт знак другу' \
    "$stills/5.62.png"  '04      Утюг нажимает на клавишу записи' \
    "$stills/10.25.png"  '05      Царёв   /   Держи второй ключ.' \
    "$stills/11.56.png" '06      Ты свой. Не стучи.'
render_board Signal 'ПЕРВЫЙ РЯД     /     Один ракурс, 5,62 с' \
    "$stills/5.62.png" 'Вовремя    /    Горит индикатор, шкала показывает уровень' \
    "$late/5.62.png" 'Опоздание    /    Механика в движении, индикатор ещё погашен'
