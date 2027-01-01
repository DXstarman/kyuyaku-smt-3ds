# usage: bash tools/smtif/make.sh [if.sfc]   Makes runtime/if.bin (demons only SMT if... has) from the owner's ROMs.
# Copy it to sdmc:/3ds/twinrun/. Without it those demons do not exist and the option does nothing.
# number:id in SMT if...=Name=a demon of its class in game 2[=the one that lends its drops], all in hex. A number once given out never changes. A minus in front: in game 1 only.
cd "$(dirname "$0")/../.."; export MSYS2_ARG_CONV_EXCL='/'; mkdir -p build/smtif
/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe /nologo /optimize+ /r:System.Drawing.dll /out:build\\smtif\\pack.exe tools\\smtif\\pack.cs tools\\smtif\\read.cs tools\\smtif\\school.cs || exit 1
./build/smtif/pack.exe "${1:-build/gba/if.sfc}" build/lab2/2.sfc runtime/if.bin build/smtif/preview.png 0:6F=Ifrit=71=71 '1:17=Norn=16' 2:1B=Hathor=16 3:26=Belobog=25 4:27=Thoth=25 5:2D=Sebek=28 6:4F=Vesta=4B '7:5E=Holy Ghost=59' \
  8:88=Muspell=82 9:9C=Willy=8C A:A5=Buer=9B B:A6=Caim=9B C:B8=Shikome=AB 'D:D9=Stomach Flower=D6' '-E:DB=Zombie Teacher=D8' '-F:DC=Zombie Girl=D8' '-10:DD=Zombie Boy=D8' \
  '11:E0=Angra Mainyu=DE' '12:E2=Aka Manah=DE' '13:E7=Azi Dahaka=E5' '14:ED=Stomach Insect=E9' 15:F5=Kuchisake=F1 16:F6=Hanako=F1 && ls -l runtime/if.bin
