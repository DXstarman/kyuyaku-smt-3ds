# usage: bash tools/wild/art/make.sh   Makes runtime/wild.bin (the pictures of the Wild Wasteland option). Copy it to sdmc:/3ds/twinrun/.
# Without it the option shows its texts only. Most pictures are drawn by the programs in this folder; eight figures come from the owner's ROMs.
# Needs both labs and what tools/demons/make.sh leaves in build/demons.
cd "$(dirname "$0")/../../.."; export MSYS2_ARG_CONV_EXCL='/'; W=build/wildart; mkdir -p $W/sn build/vision build/vis2/art
CSC=/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe
$CSC /nologo /optimize+ /r:System.Drawing.dll /out:build\\wildart\\cut.exe tools\\vision\\cut.cs || exit 1
$CSC /nologo /optimize+ /r:System.Drawing.dll /out:build\\wildart\\draw.exe tools\\wild\\art\\draw.cs tools\\wild\\art\\people.cs tools\\wild\\art\\nahobino.cs tools\\wild\\art\\tv.cs || exit 1
lab1() { STORY=1 ./build/lab.exe build/lab2/1.sfc $W/$1.txt generated/smt1.leaders > $W/$1.log 2>&1; }
# game 1: the cafe's script with somebody else in the room
# first on to the morning after the dream, where the rooms stand still
{ echo "import build/demons/one.st"; echo "enc 2"; for i in $(seq 1 60); do echo "tap 0080 6 60"; done; for i in $(seq 1 30); do echo "tap 8000 6 50"; done; echo "export $W/home.st"; } > $W/home.txt; lab1 home
start1() { printf "import $W/home.st\nenc 2\nrompoke 195646 50\nrompoke 195648 05\n"; }
{ start1; a=$((0x19564A)); for v in CF CF CF CF CF; do printf "rompoke %X $v\n" $a; a=$((a+1)); done; printf "talk 2CE\nrun 220\nlayer 1 $W/l05.png\n"; } > $W/l05.txt; lab1 l05 &
for p in 4B 4E BC; do { start1; a=$((0x19564A)); for v in D6 00 $p 78 10; do printf "rompoke %X $v\n" $a; a=$((a+1)); done; printf "talk 2CE\nrun 260\nshot $W/s$p.png\n"; } > $W/s$p.txt; lab1 s$p & done
# game 2: one of its scripts, with two rooms, empty and with each figure
one() { echo "back s"; a=$((0x10C61B)); for v in 11 7E 0F $2 $3 07 07 31 0A 01 00; do printf "rompoke %X $v\n" $a; a=$((a+1)); done; printf "script C61B\nrun 240\nshot $W/sn/$1.png\n"; }
for r in 19 02; do { echo "import build/demons/two.st"; echo "enc 2"; echo "keep s"; one e$r $r ""; for p in 0F 7D B3; do one w${r}_$p $r "0D 00 $p 70 20"; done; for p in 4C 56; do one w${r}_1$p $r "0D 10 $p 70 20"; done; } > $W/r$r.txt
  STORY=1 ./build/lab2.exe build/lab2/2.sfc $W/r$r.txt generated/smt2.leaders > $W/r$r.log 2>&1 & done; wait
for p in 4B 4E BC; do $W/cut.exe $W/s$p.png $W/l05.png build/vision/p$p.png; done
for p in 0F 7D B3 14C 156; do $W/cut.exe man $W/sn/w19_$p.png $W/sn/e19.png $W/sn/w02_$p.png $W/sn/e02.png build/vis2/art/p$p.png; done
$W/draw.exe $W $W/s4B.png $W/sn/e19.png runtime/wild.bin | tail -2; ls -l runtime/wild.bin
