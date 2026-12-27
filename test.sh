#!/bin/sh
fail=0
for in in tests/*.in; do
    out="${in%.in}.out"
    ./j4th < "$in" | cmp -s - "$out" && continue
    fail=1
    echo "FAIL $in"
    ./j4th < "$in" | paste "$in" - "$out" | awk -F '\t' '
        $2 != $3 { print "  " $1; print "    got:  " $2; print "    want: " $3 }'
done
[ $fail -eq 0 ] && echo "all passed"
exit $fail
