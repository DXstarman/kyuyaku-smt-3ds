# usage: cmp.sh rom frames [script]   Runs the reference and the generated code side by side and compares logs.
cd "$(dirname "$0")/../.."
t=build/cmp_$2_${3:-idle}; [ "$3" = script ] && export PADTEST=1
./build/ref.exe "$1" $2 $t.ref generated/smt1.leaders $t.dyn & ./build/rec.exe "$1" $2 $t.rec generated/smt1.leaders & wait
grep -v ^END $t.ref > $t.a; grep -v ^END $t.rec > $t.b
if cmp -s $t.a $t.b && grep -q '^END limit' $t.ref && grep -q '^END limit' $t.rec; then echo "MATCH $2 frames ${3:-idle}, $(wc -l < $t.dyn) entry points"; else echo "FAIL $2 ${3:-idle}"; diff $t.a $t.b | head -4; tail -qn1 $t.ref $t.rec; fi
