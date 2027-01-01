# usage: bash tools/title/make.sh [gif | film]   Makes runtime/title.bin (pictures) and runtime/title.snd (sound) for the title screen from the owner's own ROMs.
# Needs build/title/k.sfc, build/lab2/1.sfc and the programs ref, rec and lab (tools/recomp/build.sh).
# Copy both to sdmc:/3ds/twinrun/. Without title.bin the app draws a plain title screen, without title.snd it is silent.
set -e
cd "$(dirname "$0")/../.."
D=build/title; mkdir -p $D/lg $D/k2 $D/s2 $D/s3 $D/f2 $D/out; rm -f $D/f2/*.png
[ -f $D/k.sfc ] || { echo "build/title/k.sfc is missing: the ROM of Kyuuyaku Megami Tensei"; exit 1; }
(STORY=0 SHOTS=$D/k2 AT=3840,4320 ./build/ref.exe $D/k.sfc 4322 $D/k.log - $D/k.dyn > /dev/null) &
(STORY=0 SHOTS=$D/s2 AT=5640 ./build/rec.exe build/lab2/1.sfc 5642 $D/s1.log generated/smt1.leaders > /dev/null) &
(STORY=0 SHOTS=$D/lg EVERY=1 ./build/rec.exe build/lab2/1.sfc 742 $D/lg.log generated/smt1.leaders > /dev/null) &
(STORY=0 WAV=$D/k.wav ./build/ref.exe $D/k.sfc 2700 $D/kw.log - $D/kw.dyn > /dev/null) &
(STORY=0 WAV=$D/s_beam.wav ./build/rec.exe build/lab2/1.sfc 1391 $D/s1a.log generated/smt1.leaders > /dev/null) &
(STORY=0 WAV=$D/s.wav ./build/rec.exe build/lab2/1.sfc 1845 $D/s1b.log generated/smt1.leaders > /dev/null) &
(echo "run 846"; for n in $(seq 0 170); do echo "run 1"; echo "mode7 -"; printf "shot $D/f2/%03d.png\n" $n; done) > $D/move.txt
(STORY=0 ./build/lab.exe build/lab2/1.sfc $D/move.txt generated/smt1.leaders | grep '^m7' > $D/move.log) &
printf "run 1320\nmode7 $D/s3/blue.png\nrun 82\nmode7 $D/s3/colour.png\n" > $D/blue.txt; STORY=0 ./build/lab.exe build/lab2/1.sfc $D/blue.txt generated/smt1.leaders > /dev/null
wait
MSYS2_ARG_CONV_EXCL='/' /c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe /nologo /o+ /codepage:65001 /out:build\\title\\make.exe tools\\title\\make.cs tools\\title\\crawl.cs tools\\title\\gif.cs tools\\title\\film.cs tools\\title\\boot.cs tools\\title\\scare.cs
MSYS2_ARG_CONV_EXCL='/' /c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe /nologo /o+ /codepage:65001 /out:build\\title\\music.exe tools\\title\\music.cs
./$D/music.exe $D/k.wav $D/s_beam.wav $D/out $D/s.wav
./$D/make.exe $D $D/out $1
cp $D/out/title.bin $D/out/title.snd runtime/; ls -l runtime/title.*
