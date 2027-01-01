#!/usr/bin/env bash
# Из unreal/. Нужны WaveExport, audio/wave28.raw и исходный BaseExport в out.
set -euo pipefail
out=${1:?bash Tests/VaultProof.sh out PosadkaData UtugBake [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t clips < <(seq 248 8 408; seq 704 8 768)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    view() {
        "${P35_BPY:-python3}" Tests/WaveView.py "$data" "$utug" "$out" --plan 5 --beat 1 --width 400 --samples 3 "$@"
    }
    view --save-lens "${clips[@]}"
    # Два экспортёра по очереди используют место под меши. Камеры
    # сохранены из новой версии и подставлены в рендер старой.
    for tick in "${clips[@]}"; do
        cp "$out/scene/t5-$tick.jpg" "$out/scene/new-$tick.jpg"
    done
    view --exporter "$out/BaseExport" --match-lens "$out/scene" "${clips[@]}"
    for tick in "${clips[@]}"; do
        mv "$out/scene/t5-$tick.jpg" "$out/scene/old-$tick.jpg"
        mv "$out/scene/new-$tick.jpg" "$out/scene/t5-$tick.jpg"
    done
    mapfile -t rest < <(seq 0 8 240; seq 416 8 696; seq 776 8 1432)
    view "${rest[@]}"
fi
cd "$out"
for tick in $(seq 0 8 1432); do
    test -s "scene/t5-$tick.jpg"
    printf "file 'scene/t5-%s.jpg'\n" "$tick"
done > vault.list
for version in old t5; do
    for tick in "${clips[@]}"; do
        test -s "scene/t5-1-$tick.lens"
        test -s "scene/$version-$tick.jpg"
        printf "file 'scene/%s-%s.jpg'\n" "$version" "$tick"
    done > "$version.list"
done
enc=(-c:v libx264 -crf 28 -pix_fmt yuv420p -preset veryslow -c:a aac -b:a 40k -movflags +faststart)
font='drawtext=font=DejaVu Sans'
sound=(-f s16le -ar 48000 -ac 2 -i audio/wave28.raw)
ffmpeg -v error -nostdin -y -f concat -safe 0 -i old.list -f concat -safe 0 -i t5.list "${sound[@]}" \
    -filter_complex "[0:v][1:v]hstack=inputs=2,settb=1/15,setpts=N,fps=15,pad=800:232:0:32:color=0x101922,drawbox=x=399:y=32:w=2:h=168:c=0x101922:t=fill,$font:text='ДО':fontsize=15:x=15:y=9:fontcolor=0xcedbeb,$font:text='ПОСЛЕ':fontsize=15:x=415:y=9:fontcolor=0x82ebd0,$font:text='ПОСАДКА 35   /   К ОПОРЕ':fontsize=14:x=15:y=h-23:fontcolor=0xf9d39b,$font:text='Blender 4.3   ·   одна камера   ·   вне UE':fontsize=14:x=w-tw-15:y=h-23:fontcolor=0xc2d5e4,setsar=1[v];[2:a]asplit=2[a][b];[a]atrim=start_sample=99200:end_sample=166400,asetpts=PTS-STARTPTS,afade=t=in:d=0.008,afade=t=out:st=1.39:d=0.01[d];[b]atrim=start_sample=281600:end_sample=310400,asetpts=PTS-STARTPTS,afade=t=in:d=0.008,afade=t=out:st=0.59:d=0.01[e];[d][e]concat=n=2:v=0:a=1[s]" \
    -map '[v]' -map '[s]' "${enc[@]}" Pivot.mp4
ffmpeg -v error -nostdin -y -f concat -safe 0 -i vault.list "${sound[@]}" \
    -vf "settb=1/15,setpts=N,fps=15,pad=400:224:0:28:color=0x101922,$font:text='ПОСАДКА 35   /   93':x=12:y=9:fontsize=11:fontcolor=0xffd28d,$font:text='Blender 4.3   ·   вне UE':x=w-tw-12:y=8:fontsize=11:fontcolor=0xc2d5e4,$font:text='К ОПОРЕ   /   МОСТ':x=(w-tw)/2:y=h-20:fontsize=12:fontcolor=0xf5eee7,setsar=1" \
    "${enc[@]}" Vault.mp4
for file in Pivot.mp4 Vault.mp4; do
    ffmpeg -v error -xerror -i "$file" -f null -
    ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact "$file"
done
