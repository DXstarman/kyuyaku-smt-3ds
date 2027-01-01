# usage: bash tools/demons/make.sh   Makes runtime/demons.bin (the portraits in the compendium) from the owner's ROMs, by letting
# each game show every demon on its own screen. Copy it to sdmc:/3ds/twinrun/. Without it the compendium has no pictures.
# Needs both labs (build.sh lab), build/lab2/1.sfc and 2.sfc. start1.txt and start2.txt play from a new game to a moment from which
# the fusion masters can be called, with two demons in the COMP.
export MSYS2_ARG_CONV_EXCL='/'; D=build/demons; mkdir -p $D
/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe /nologo /r:System.Drawing.dll /out:build\\demons\\pack.exe tools\\demons\\pack.cs || exit 1
{ cat tools/demons/start1.txt; echo "export $D/one.st"; } > $D/s1.txt; { cat tools/demons/start2.txt; echo "export $D/two.st"; } > $D/s2.txt
./build/lab.exe build/lab2/1.sfc $D/s1.txt generated/smt1.leaders > $D/s1.log 2>&1 &
./build/lab2.exe build/lab2/2.sfc $D/s2.txt generated/smt2.leaders > $D/s2.log 2>&1 &
wait
for w in 0 1 2 3 4 5 6 7; do
  { echo "import $D/one.st"; echo "run 30"; echo "talk 4078"; echo "run 200"; echo "tap 0080 4 200"; echo "tap 0080 4 150"; echo "tap 0080 4 120"; echo "run 260"; echo "tap 0080 4 1"; echo "run 230"; echo "keep s"
    for ((d=w; d<255; d+=8)); do printf "back s\npic %X\ntap 0080 4 150\nshot $D/1_%02X.png\n" $d $d; done; } > $D/1_$w.txt
  { echo "import $D/two.st"; echo "run 10"; echo "script 2187C3"; echo "run 300"; for k in 1 2 3; do echo "tap 0080 4 200"; done; echo "keep s"
    for ((d=w; d<255; d+=8)); do printf "back s\npoke 10C4 %X 0\npoke 1124 %X 0\ntap 0080 4 170\ntap 0080 4 90\nshot $D/2_%02X.png\n" $d $d $d; done; } > $D/2_$w.txt
  ./build/lab.exe build/lab2/1.sfc $D/1_$w.txt generated/smt1.leaders > $D/1_$w.log 2>&1 &
  ./build/lab2.exe build/lab2/2.sfc $D/2_$w.txt generated/smt2.leaders > $D/2_$w.log 2>&1 &
done; wait
grep -l "STOPPED\|xception" $D/*.log
$D/pack.exe $D runtime/demons.bin; ls -l runtime/demons.bin
