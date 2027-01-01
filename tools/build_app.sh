# usage: build_app.sh   Links the runtime with build/arm/games.o into runtime/twinrun.3dsx.
# Uses relative paths directly, because make does not cope with spaces in folder names.
set -e
cd "$(dirname "$0")/.."
P=/opt/devkitpro; B=$P/devkitARM/bin/arm-none-eabi; F="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft"
$P/tools/bin/picasso -o build/arm/scene.shbin runtime/source/scene.v.pica
(cd build/arm; $P/tools/bin/bin2s scene.shbin > scene_shbin.s); $B-gcc $F -c build/arm/scene_shbin.s -o build/arm/scene_shbin.o
$B-gcc $F -O2 -Wall -mword-relocations -D__3DS__ -I$P/libctru/include -c runtime/source/game_app.c -o build/arm/game_app.o
$B-gcc $F -specs=3dsx.specs build/arm/game_app.o build/arm/games.o build/arm/scene_shbin.o -L$P/libctru/lib -lcitro2d -lcitro3d -lctru -lm -o runtime/twinrun.elf
$P/tools/bin/smdhtool --create "Kyuyaku Shin Megami Tensei" "Both games in one; requires your own ROM dumps" "TwinRun project" $P/libctru/default_icon.png runtime/twinrun.smdh
$P/tools/bin/3dsxtool runtime/twinrun.elf runtime/twinrun.3dsx --smdh=runtime/twinrun.smdh
ls -l runtime/twinrun.3dsx
