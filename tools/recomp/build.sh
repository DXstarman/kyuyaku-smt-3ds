# usage: [GAME=2] build.sh ref | rec | lab [output name]   Joins the shared core with a front end and compiles the PC checker.
# GAME=1 (default) uses generated/smt1.inc. With GAME=2 the default output name gets a 2 at the end.
set -e
cd "$(dirname "$0")/../.."
CSC=/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe
export MSYS2_ARG_CONV_EXCL='/'
G=${GAME:-1}; [ $G = 1 ] && n=$1 || n=$1$G; [ $1 = ref ] && n=ref
gen=generated/smt$G.inc
out=${2:-$n}; case $1 in ref) front=tools/recomp/interp.cs;; lab) front="$gen tools/recomp/lab.cs";; *) front="$gen tools/recomp/recmain.cs";; esac
{ echo 'using System; using u8 = System.Byte; using u16 = System.UInt16; static class P {'; cat tools/recomp/host.cs tools/recomp/wild_text.cs core/core.inc core/video.inc core/story.inc core/shared.inc core/extra.inc core/modern.inc core/book.inc core/hall.inc core/audio.inc core/interp.inc core/fuse.inc core/skill.inc core/result.inc core/debug.inc core/memory.inc core/pages.inc core/wild.inc core/wrap.inc core/scene.inc core/sharp.inc $front; echo '}'; } > build/$out.cs
$CSC /nologo /optimize+ /nowarn:0162,0164,0168,0219,0414,0649 /out:build\\$out.exe build\\$out.cs
