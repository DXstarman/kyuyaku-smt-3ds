# usage: bash tools/gba/make.sh [game2.gba]   Makes runtime/gba.bin (the demons only the GBA version of game 2 has) from the owner's ROMs.
# Copy it to sdmc:/3ds/twinrun/. Without it those demons do not exist and the option does nothing.
cd "$(dirname "$0")/../.."; export MSYS2_ARG_CONV_EXCL='/'; mkdir -p build/gba
/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe /nologo /optimize+ /r:System.Drawing.dll /out:build\\gba\\pack.exe tools\\gba\\pack.cs || exit 1
./build/gba/pack.exe "${1:-build/gba/2j.gba}" build/lab2/2.sfc runtime/gba.bin build/gba/preview.png 16A=Apsaras=0 16B=Skuld=0 16C=Elf=0 16D=Kushinada-hime=0 16E=Verdandi=0 16F=Ibaraki-doji=0 170=Pascal=0 171=Urd=0 \
  172=Yurlungur=0 173=Takuhi=0 174=Amon=0 175=Dullahan=0 176=Midgardsormr=0 177=Pascal=0 178=Sargatanas=0 179=Mephisto=0 17A=Asmodeus=0 17B=Satanachia=0 && ls -l runtime/gba.bin
