#!/bin/sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
run() {
    if [ "${CHECK_MEMORY:-0}" = 1 ]; then
        valgrind --quiet --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --error-exitcode=97 "./$@"
    else
        "./$@"
    fi
}
reject() {
    if run "$@" > /dev/null 2>"$tmp/error"; then exit 1; else rc=$?; fi
    if [ "$rc" -gt 5 ]; then cat "$tmp/error"; exit 1; fi
}
test "$(run lab1 -l abc)" = 3
test "$(run lab1 -r abc)" = cba
test "$(run lab1 -n 'A1!b2.')" = '12Ab!.'
test "$(run lab1 -u abcd)" = aBcD
test "$(run lab1 -c hello 0)" = hello
test "$(run lab1 -c a 17 b c | fold -w1 | sort | tr -d '\n')" = abc
reject lab1 -c x -1
reject lab1 -c x 4294967296
echo '01 OK'
run lab2 examples/employees.txt -a "$tmp/out"
test "$(cut -d' ' -f1 "$tmp/out" | paste -sd,)" = 1,5,2,3,4
run lab2 examples/employees.txt /d "$tmp/out"
test "$(cut -d' ' -f1 "$tmp/out" | paste -sd,)" = 4,3,2,5,1
cp examples/employees.txt "$tmp/in"
ln "$tmp/in" "$tmp/alias"
reject lab2 "$tmp/in" -a "$tmp/alias"
cmp "$tmp/in" examples/employees.txt
printf '1 Bad9 Name 0\n' > "$tmp/in"
reject lab2 "$tmp/in" -a "$tmp/out"
echo '02 OK'
run lab3 aba examples/text.txt examples/second.txt > "$tmp/out"
printf 'examples/text.txt 1 1\nexamples/text.txt 1 3\nexamples/text.txt 2 1\nexamples/second.txt 1 3\n' > "$tmp/ref"
cmp "$tmp/out" "$tmp/ref"
test "$(run lab3 'a
a' examples/text.txt)" = 'examples/text.txt 1 5'
reject lab3 '' examples/text.txt
echo '03 OK'
run lab4 < examples/backup.txt > "$tmp/out"
printf 'TOTAL_SIZE 7\nTOTAL_IMPORTANCE 13\nFILES 2\ndocs\nmusic\n' > "$tmp/ref"
cmp "$tmp/out" "$tmp/ref"
printf '1 0\nx 1 1\n' | run lab4 > "$tmp/out"
grep -qx 'FILES 0' "$tmp/out"
printf '2 1\nx 1 1\nx 1 2\n' | reject lab4
echo '04 OK'
run lab5 > "$tmp/out"
grep -qx 'MCMXCIV 010011 ff FF 255 255' "$tmp/out"
run lab6 > "$tmp/out"
grep -qx '1994 10 255 255' "$tmp/out"
grep -qx '14 4 5 31' "$tmp/out"
run format_test
echo '05 06 OK'
run lab7 > "$tmp/out"
grep -Fxq 'inf (-5,0) (0,5)' "$tmp/out"
grep -Fxq 'p (3,4) (-5,0) (0,5)' "$tmp/out"
grep -Fxq 'A (-5,0)' "$tmp/out"
echo '07 OK'
test "$(run lab8)" = '1000000000000000000000000'
echo '08 OK'
run lab9 > "$tmp/out"
printf '0.5 yes\n0.2 no\n0.125 yes\n0.1 no\n' > "$tmp/ref"
cmp "$tmp/out" "$tmp/ref"
echo '09 OK'
run lab10 > "$tmp/out"
printf 'g0 = 49\ng1 = 62\ng2 = 27\ng3 = 4\n' > "$tmp/ref"
cmp "$tmp/out" "$tmp/ref"
echo '10 OK'
