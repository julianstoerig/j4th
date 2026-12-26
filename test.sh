#!/bin/sh
fail=0
for in in tests/*.in; do
    ./j4th < "$in" | diff - "${in%.in}.out" >/dev/null || { echo "FAIL $in"; fail=1; }
done
[ $fail -eq 0 ] && echo "all passed"
exit $fail

