# Builds the app from your own ROM dumps, which must be in the folder "roms". Windows: double-click setup.cmd, which starts this.
# What it makes goes to "build", "generated", "runtime" and "sdcard". All of that holds parts of the games: keep it to yourself.
cd "$(dirname "$0")" || exit 1
export PATH=/usr/bin:$PATH
CSC=/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe; P=/opt/devkitpro
stop() { echo; echo "STOPPED: $1"; exit 1; }
net() { MSYS2_ARG_CONV_EXCL='/' "$CSC" /nologo /optimize+ "$@"; }

echo "1/8  Looking for the tools"
[ -x "$CSC" ] || stop "The C# compiler of Windows is missing ($CSC). It belongs to .NET Framework 4, which Windows 10 and 11 have."
for f in devkitARM/bin/arm-none-eabi-gcc.exe tools/bin/picasso.exe tools/bin/bin2s.exe tools/bin/smdhtool.exe tools/bin/3dsxtool.exe libctru/lib/libctru.a libctru/lib/libcitro2d.a libctru/lib/libcitro3d.a; do
  [ -e $P/$f ] || stop "devkitPro lacks $f. Run its installer again and tick \"3DS Development\", or type in its msys2 window: pacman -S 3ds-dev"
done
for c in awk sed grep sort sha1sum; do command -v $c > /dev/null || stop "devkitPro's msys2 lacks the command $c."; done

echo "2/8  Looking for your ROMs in the folder \"roms\""
mkdir -p roms ciatools build/lab2 build/title build/gba build/arm generated runtime sdcard/3ds/twinrun
# The files are known by their contents, so their names do not matter. A copier's 512 byte header is taken off.
take() {
  case $2 in
    3581a9a51354ad68662dca6a6856da2963f62562) cat > build/lab2/1.sfc < "$1"; echo "     Shin Megami Tensei: $3";;
    6dc67c659f36bea861f0fbfd251e06c5557ba855) cat > build/lab2/2.sfc < "$1"; echo "     Shin Megami Tensei II: $3";;
    4511d09b9e55a148a9aae8b081ff7caca0ae1c4a) cat > build/title/k.sfc < "$1"; echo "     Kyuuyaku Megami Tensei: $3";;
    8a4a52eb5538d52762337ca045e5c85e00f19ff0) cat > build/gba/2j.gba < "$1"; echo "     Shin Megami Tensei II, GBA: $3";;
    069dfb12d312d114a83e6b27c4c7d1f01f3d4e02) cat > build/gba/if.sfc < "$1"; echo "     Shin Megami Tensei if...: $3";;
    *) return 1;;
  esac
}
for f in roms/*; do
  [ -f "$f" ] || continue; n=${f#roms/}; [ "$n" = "PUT YOUR ROMS HERE.txt" ] && continue
  take "$f" "$(sha1sum < "$f" | cut -c1-40)" "$n" && continue
  if [ $(($(stat -c %s "$f") % 1024)) = 512 ]; then tail -c +513 "$f" > build/rom.tmp; take build/rom.tmp "$(sha1sum < build/rom.tmp | cut -c1-40)" "$n" && continue; fi
  case $n in *.zip|*.7z|*.rar) echo "     $n is packed: unpack it first";; *) echo "     $n is none of the files that are needed (SHA-1 $(sha1sum < "$f" | cut -c1-40))";; esac
done
[ -s build/lab2/1.sfc ] && [ -s build/lab2/2.sfc ] || stop "Both Shin Megami Tensei and Shin Megami Tensei II are needed, in exactly the versions README.md lists."

echo "3/8  Translating the games' programs into C"
net /out:build\\recomp.exe tools\\recomp\\recomp.cs || stop "The translator could not be built."
for g in 1 2; do ./build/recomp.exe build/lab2/$g.sfc tools/recomp/smt$g.rules generated/smt$g.inc generated/smt$g.leaders > build/recomp$g.log 2>&1 & done; wait
for g in 1 2; do grep -q "^generated" build/recomp$g.log || stop "Game $g could not be translated: see build/recomp$g.log"; done

echo "4/8  Building the app (a minute or so)"
bash tools/recomp/build_arm.sh > build/arm.log 2>&1 || stop "The games could not be compiled: see build/arm.log"
bash tools/build_app.sh > build/app.log 2>&1 || stop "The app could not be built: see build/app.log"

echo "5/8  Building the programs that play the games on this PC"
(bash tools/recomp/build.sh ref > build/pc1.log 2>&1) & for g in 1 2; do (GAME=$g bash tools/recomp/build.sh lab > build/pc$g.lab.log 2>&1) & done; (bash tools/recomp/build.sh rec > build/pc2.log 2>&1) & wait
for f in ref rec lab lab2; do [ -x build/$f.exe ] || stop "build/$f.exe could not be built: see build/pc*.log"; done

echo "6/8  Making the pictures and sounds"
part() { # name, script, files it makes
  local n=$1 s=$2 f; shift 2; for f in "$@"; do rm -f "runtime/$f"; done
  bash "$s" > "build/$1.log" 2>&1
  grep -q "Permission denied" "build/$1.log" && { echo "     $n: LEFT OUT. Windows did not let its tool run, see \"Windows Defender\" in README.md. The app works without."; return 1; }
  for f in "$@"; do [ -s "runtime/$f" ] || { echo "     $n: FAILED, see build/$1.log. The app works without."; return 1; }; done; echo "     $n: done"
}
part "Portraits of the demons" tools/demons/make.sh demons.bin && part "Wild Wasteland pictures" tools/wild/art/make.sh wild.bin
if [ -s build/title/k.sfc ]; then part "Opening and title screen" tools/title/make.sh title.bin title.snd; else echo "     Opening and title screen: plain ones (no Kyuuyaku Megami Tensei ROM)"; fi
if [ -s build/gba/2j.gba ]; then part "Demons of the GBA version" tools/gba/make.sh gba.bin; else echo "     Demons of the GBA version: left out (no ROM)"; fi
if [ -s build/gba/if.sfc ]; then part "Demons of Shin Megami Tensei if..." tools/smtif/make.sh if.bin; else echo "     Demons of Shin Megami Tensei if...: left out (no ROM)"; fi

echo "7/8  Making the .cia for the HOME Menu"
rm -f runtime/KyuyakuSMT.cia sdcard/cias/KyuyakuSMT.cia; bash tools/cia/make.sh > build/cia.log 2>&1; r=$?
if [ -s runtime/KyuyakuSMT.cia ]; then echo "     KyuyakuSMT.cia: done"; elif [ $r = 3 ]; then echo "     Left out: makerom and bannertool are not in the folder \"ciatools\", see README.md. The .3dsx works without."; else echo "     FAILED, see build/cia.log. The .3dsx works without."; fi

echo "8/8  Filling the folder \"sdcard\""
S=sdcard/3ds/twinrun
for f in twinrun.3dsx demons.bin wild.bin title.bin title.snd gba.bin if.bin; do if [ -s runtime/$f ]; then cp runtime/$f $S/ || stop "$S/$f could not be written."; fi; done
cp build/lab2/1.sfc $S/game1.sfc && cp build/lab2/2.sfc $S/game2.sfc || stop "The ROMs could not be copied."
if [ -s runtime/KyuyakuSMT.cia ]; then mkdir -p sdcard/cias; cp runtime/KyuyakuSMT.cia sdcard/cias/ || stop "sdcard/cias could not be written."; fi
echo; echo "DONE. Copy the \"3ds\" folder inside \"sdcard\" onto your SD card and start the app from the Homebrew Launcher."
[ -s sdcard/cias/KyuyakuSMT.cia ] && echo "For an icon on the HOME Menu copy the \"cias\" folder too, and install KyuyakuSMT.cia with FBI. It still needs the \"3ds\" folder."
echo "These folders hold your ROMs and parts of them. They are for your own console: do not share them."
