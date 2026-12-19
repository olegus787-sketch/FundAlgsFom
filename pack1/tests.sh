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
test "$(run lab1 25 -h)" = '25 50 75 100'
test "$(run lab1 49 /p)" = 'Составное.'
test "$(run lab1 -47 -s)" = '- 2 F'
test "$(run lab1 11 -a)" = 66
test "$(run lab1 0 -f)" = 1
run lab1 3 -e > "$tmp/out"
grep -Fxq ' 5 | 5 25 125' "$tmp/out"
reject lab1 21 -f
reject lab1 18446744073709551616 -a
echo '01 OK'
run lab2 0.00001 > "$tmp/out"
awk 'BEGIN {split("2.718281828 3.141592654 0.693147181 1.414213562 0.577215665",a)}
NR>1 {for(i=NF-2;i<=NF;i++) if (($i-a[NR-1])^2>1e-10) exit 1}
END {if(NR!=6)exit 1}' "$tmp/out"
echo '02 OK'
test "$(run lab3 /t 0.00001 3 4 5)" = 'right triangle'
test "$(run lab3 -m 12 3)" = '12 is a multiple of 3'
run lab3 -q 0.00001 1 -3 2 > "$tmp/out"
test "$(grep -c '^a =' "$tmp/out")" = 6
reject lab3 -q 0.001 1e308 1e308 1e308
echo '03 OK'
cp examples/text.txt "$tmp/text"
run lab4 -d "$tmp/text"
printf 'Lab !\nA B?\n' > "$tmp/ref"
cmp "$tmp/out_text" "$tmp/ref"
run lab4 /ni "$tmp/text" "$tmp/out"
test "$(paste -sd, "$tmp/out")" = 3,2
run lab4 -ns "$tmp/text" "$tmp/out"
test "$(paste -sd, "$tmp/out")" = 1,1
run lab4 -na "$tmp/text" "$tmp/out"
grep -q '^4C616220123210A' "$tmp/out"
ln "$tmp/text" "$tmp/alias"
reject lab4 -nd "$tmp/text" "$tmp/alias"
cmp "$tmp/text" examples/text.txt
echo '04 OK'
run lab5 0.00001 0.5 > "$tmp/out"
awk 'BEGIN{split("1.64872127 0.87758256 2.90049 -0.10557281 0.82246703 0.85562439 1 0.78343051",a)}
/ = / && !/^eps/ {if(($NF-a[++k])^2>1e-10)exit 1}
END{if(k!=8)exit 1}' "$tmp/out"
echo '05 OK'
run lab6 > "$tmp/out"
grep -Fq 'Капрекар(45): 1' "$tmp/out"
grep -Fq '2^(-3): 0.125' "$tmp/out"
echo '06 OK'
run lab7 -r examples/words.txt examples/short.txt "$tmp/out"
test "$(cat "$tmp/out")" = 'ONE cat TWO dog THREE FOUR FIVE SIX SEVEN EIGHT NINE TEN ELEVEN'
run lab7 -a examples/words.txt "$tmp/out"
test "$(cat "$tmp/out")" = 'ONE two THREE four 106111126105 six SEVEN eight NINE 131012111232 ELEVEN'
echo '07 OK'
run lab8 examples/bases.txt "$tmp/out"
printf '0 2 0\n102 3 11\nff 16 255\n-A 11 -10\nZ 36 35\n' > "$tmp/ref"
cmp "$tmp/out" "$tmp/ref"
echo '08 OK'
run lab9 -5 8 > "$tmp/out"
grep -q '^C (' "$tmp/out"
echo '09 OK'
run lab10 < examples/console.txt > "$tmp/out"
grep -Fxq '16 | F | 7' "$tmp/out"
printf '10 9223372036854775807 1 Stop\n' | reject lab10
echo '10 OK'
