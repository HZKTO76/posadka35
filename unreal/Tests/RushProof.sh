#!/usr/bin/env bash
# Из unreal/. В after запустить Wave.sh --local. В before собрать WaveExport из ba14ba7.
set -euo pipefail
out=${1:?Usage: bash Tests/RushProof.sh results [PosadkaData] [UtugBake] [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t clips < <(seq 184 8 248; seq 360 8 456; seq 576 8 728)
mapfile -t other < <(seq 0 8 176; seq 256 8 352; seq 464 8 568; seq 736 8 1432)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    view() {
        local version=$1
        shift
        "${P35_BPY:-python}" Tests/WaveView.py "$data" "$utug" "$out/$version" --plan 4 --beat 1 --width 400 --samples 3 "$@"
    }
    view after --save-lens "${clips[@]}"
    view before --match-lens "$out/after/scene" "${clips[@]}"
    view after "${other[@]}"
fi
cd "$out"
for version in before after; do
    for tick in "${clips[@]}"; do
        test -s "after/scene/t4-1-$tick.lens"
        test -s "$version/scene/t4-$tick.jpg"
        printf "file '%s/scene/t4-%s.jpg'\n" "$version" "$tick"
    done > "$version.list"
done
for tick in $(seq 0 8 1432); do
    test -s "after/scene/t4-$tick.jpg"
    printf "file 'after/scene/t4-%s.jpg'\n" "$tick"
done > rush.list
enc=(-c:v libx264 -crf 28 -pix_fmt yuv420p -preset veryslow -c:a aac -b:a 40k -movflags +faststart)
font='drawtext=font=DejaVu Sans'
sound=(-f s16le -ar 48000 -ac 2 -i after/audio/wave27.raw)
# При 120 тактах за секунду один шаг экспорта равен 400 парам отсчётов.
ffmpeg -v error -nostdin -y -f concat -safe 0 -i before.list -f concat -safe 0 -i after.list "${sound[@]}" \
    -filter_complex "[0:v][1:v]hstack=inputs=2,settb=1/15,setpts=N,fps=15,pad=800:232:0:32:color=0x101922,drawbox=x=399:y=32:w=2:h=168:c=0x101922:t=fill,$font:text='ДО':fontsize=15:x=15:y=9:fontcolor=0xcedbeb,$font:text='ПОСЛЕ':fontsize=15:x=415:y=9:fontcolor=0x82ebd0,$font:text='ПОСАДКА 35   /   ПРОРЫВ':fontsize=14:x=15:y=h-23:fontcolor=0xf9d39b,$font:text='Blender 4.3   ·   одна камера   ·   вне UE':fontsize=14:x=w-tw-15:y=h-23:fontcolor=0xc2d5e4,setsar=1[v];[2:a]asplit=3[a][b][c];[a]atrim=start_sample=73600:end_sample=102400,asetpts=PTS-STARTPTS,afade=t=in:d=0.008,afade=t=out:st=0.59:d=0.01[d];[b]atrim=start_sample=144000:end_sample=185600,asetpts=PTS-STARTPTS,afade=t=in:d=0.008,afade=t=out:st=0.856:d=0.01[e];[c]atrim=start_sample=230400:end_sample=294400,asetpts=PTS-STARTPTS,afade=t=in:d=0.008,afade=t=out:st=1.321:d=0.012[f];[d][e][f]concat=n=3:v=0:a=1[s]" \
    -map '[v]' -map '[s]' "${enc[@]}" Compare.mp4
ffmpeg -v error -nostdin -y -f concat -safe 0 -i rush.list "${sound[@]}" \
    -vf "settb=1/15,setpts=N,fps=15,pad=400:224:0:28:color=0x101922,$font:text='ПОСАДКА 35   /   93':x=12:y=9:fontsize=11:fontcolor=0xffd28d,$font:text='Blender 4.3   ·   вне UE':x=w-tw-12:y=8:fontsize=11:fontcolor=0xc2d5e4,$font:text='ПРОРЫВ   /   МОСТ':x=(w-tw)/2:y=h-20:fontsize=12:fontcolor=0xf5eee7,setsar=1" \
    "${enc[@]}" Rush.mp4
for file in Compare.mp4 Rush.mp4; do
    ffmpeg -v error -xerror -i "$file" -f null -
    ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact "$file"
done
