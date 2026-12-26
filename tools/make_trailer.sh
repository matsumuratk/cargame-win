#!/bin/bash
# Records every shot from the running game in parallel, then joins them with the music.  usage: make_trailer.sh <workdir> <music offset sec>
cd "$(dirname "$0")/.."; D=$1; OFF=${2:-0}; FF=.toolchain/ff/ffmpeg; mkdir -p $D
[ -z "$3" ] && { rm -f $D/*.mp4 $D/*.pcm; seq 0 13 | grep -vx 7 | xargs -P 3 -I{} timeout 200 ./RAINRUNNER.exe --trailer $D {} 1920 1080 >/dev/null 2>&1; }
rm -f $D/list.txt; for f in $D/[0-9]*.mp4; do echo "file '$(basename $f)'" >> $D/list.txt; done
cat $D/[0-9]*.pcm > $D/sfx.pcm; n=$(stat -c %s $D/sfx.pcm); LEN=$(awk "BEGIN{print $n/4/48000}"); echo "shots $(wc -l < $D/list.txt) length $LEN"
$FF -v error -y -f concat -i $D/list.txt -f s16le -ar 48000 -ac 2 -i $D/sfx.pcm -ss $OFF -i data/music/trailer.ogg -filter_complex "[1:a]volume=0.55,afade=t=in:d=0.3[s];[2:a]afade=t=out:st=36.7:d=0.7,aecho=0.9:0.5:110|230|370:0.35|0.22|0.12,apad[m];[s][m]amix=inputs=2:duration=first:normalize=0,afade=t=out:st=$(awk "BEGIN{print $LEN-1.6}"):d=1.6,alimiter=limit=0.93:level=0,loudnorm=I=-14:TP=-1:LRA=11,aresample=48000[a]" -map 0:v -map "[a]" -c:v libx264 -preset medium -crf 20 -pix_fmt yuv420p -c:a aac -b:a 256k -movflags +faststart -t $LEN Trailer.mp4 && ls -la Trailer.mp4
