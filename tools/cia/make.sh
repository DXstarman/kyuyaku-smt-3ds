# usage: bash tools/cia/make.sh   Makes runtime/KyuyakuSMT.cia, the app as a title for the HOME Menu, from runtime/twinrun.elf.
# Needs makerom.exe and bannertool.exe in the folder "ciatools" (their zip files will do), build/lab2/1.sfc and build/lab.exe.
set -e
cd "$(dirname "$0")/../.."
D=build/cia; mkdir -p $D/tools ciatools; export PATH=/usr/bin:$PATH
for z in ciatools/*.zip; do [ -f "$z" ] && /c/Windows/System32/tar.exe -xf "$z" -C $D/tools; done
M=$(find ciatools $D/tools -iname "makerom*.exe" | head -1); B=$(find ciatools $D/tools -iname "bannertool*.exe" | head -1)
[ -n "$M" ] && [ -n "$B" ] || { echo "no tools: makerom.exe or bannertool.exe is not in ciatools"; exit 3; }
printf "run 1320\nmode7 $D/blue.png\nrun 82\nmode7 $D/colour.png\n" > $D/seal.txt; STORY=0 ./build/lab.exe build/lab2/1.sfc $D/seal.txt generated/smt1.leaders > /dev/null
MSYS2_ARG_CONV_EXCL='/' /c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe /nologo /o+ /codepage:65001 /out:build\\cia\\draw.exe tools\\cia\\draw.cs
T=build/title/out; if [ -s runtime/title.bin ] && [ -s $T/final.png ] && [ -s $T/title.wav ]; then ./$D/draw.exe $D/colour.png $D $T/final.png $T/title.wav; else ./$D/draw.exe $D/colour.png $D; fi
"$B" makebanner -i $D/banner.png -a $D/banner.wav -o $D/banner.bnr
"$B" makesmdh -s "Kyuyaku Shin Megami Tensei" -l "Kyuyaku Shin Megami Tensei" -p "DXstarman" -i $D/icon.png -o $D/icon.smdh
"$M" -f cia -target t -exefslogo -elf runtime/twinrun.elf -rsf tools/cia/cia.rsf -icon $D/icon.smdh -banner $D/banner.bnr -major 11 -minor 2 -micro 2 -o runtime/KyuyakuSMT.cia
ls -l runtime/KyuyakuSMT.cia
