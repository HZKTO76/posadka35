#!/usr/bin/env bash
# Из unreal/. До и после готовятся независимо одним StairsView.py в двух каталогах.
# old/StairsExport из 9e4c539, new/StairsExport из текущей версии.
set -euo pipefail
root=${1:?bash Tests/ThirdProof.sh out [PosadkaData utug --pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$root"/{third,old,new}/scene
shots=($(seq 576 8 680) $(seq 816 8 976))
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    for ver in old new; do
        "${P35_BPY:-python}" Tests/StairsView.py "$data" "$utug" "$root/$ver" --plan 3 --width 416 --samples 4 "${shots[@]}"
    done
    "${P35_BPY:-python}" Tests/BogView.py "$data" "$root/third" --plan 51 --width 400 --samples 3 $(seq 0 8 712)
fi
cd "$root"
for ver in old new; do
    for tick in "${shots[@]}"; do
        test -s "$ver/scene/t3-$tick.jpg"
        printf "file '%s/scene/t3-%s.jpg'\n" "$ver" "$tick"
    done > "$ver.list"
done
for tick in $(seq 0 8 712); do
    test -s "third/scene/tape51-$tick.jpg"
    printf "file 'third/scene/tape51-%s.jpg'\n" "$tick"
done > tape.list
encode=(-c:a aac -b:a 48k -c:v libx264 -pix_fmt yuv420p -crf 25 -preset slow -movflags +faststart)
font='drawtext=font=DejaVu Sans'
# На обоих экранах одни и те же два отрезка. Время монтажа задаёт номер такта.
ffmpeg -nostdin -v error -y -f concat -safe 0 -i old.list -f concat -safe 0 -i new.list \
    -f s16le -ar 48000 -ac 2 -i new/audio/stairs26.raw \
    -filter_complex "[0:v][1:v]hstack=inputs=2,settb=1/15,setpts=N,fps=15,pad=832:240:0:34:color=0x101922,drawbox=x=415:y=34:w=2:h=174:c=0x101922:t=fill,$font:text='ДО':fontsize=15:x=16:y=10:fontcolor=0xcedbeb,$font:text='ПОСЛЕ':fontsize=15:x=432:y=10:fontcolor=0x82ebd0,$font:text='ПОСАДКА 35    /    У БАШНИ':fontsize=14:x=14:y=h-22:fontcolor=0xf9d39b,$font:text='Blender 4.3   ·   сцена C++   ·   вне UE':fontsize=14:x=w-tw-14:y=h-22:fontcolor=0xc2d5e4,setsar=1[v];[2:a]asplit[one][two];[one]atrim=start_sample=230400:end_sample=275200,asetpts=PTS-STARTPTS,afade=t=out:st=0.92:d=0.013[a];[two]atrim=start_sample=326400:end_sample=393600,asetpts=PTS-STARTPTS,afade=t=in:d=0.012[b];[a][b]concat=n=2:v=0:a=1[out]" \
    -map '[v]' -map '[out]' "${encode[@]}" Stairs.mp4
ffmpeg -nostdin -v error -y -f concat -safe 0 -i tape.list -f s16le -ar 48000 -ac 2 -i third/audio/tape51.raw \
    -vf "settb=1/15,setpts=N,fps=15,pad=400:224:0:28:color=0x101922,$font:text='ПОСАДКА 35   /   93':x=12:y=9:fontsize=11:fontcolor=0xffd28d,$font:text='Blender 4.3   ·   вне UE':x=w-tw-12:y=8:fontsize=11:fontcolor=0xccdcdf,$font:text='СТОРОНА Б    /    Две подписи':x=(w-tw)/2:y=h-20:fontsize=12:fontcolor=0xf5eee7,setsar=1" \
    "${encode[@]}" Tape.mp4
for file in Stairs.mp4 Tape.mp4; do
    ffmpeg -v error -xerror -i "$file" -f null -
    ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact "$file"
done
