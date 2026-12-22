#!/usr/bin/env bash
# Сборка на заглушках UE и тесты. Настоящие UHT, UBT и NDK не запускаются.
set -euo pipefail
cd "$(dirname "$0")"
SRC=../Source/ZeroAsh
OUT=.out
JOBS=$(nproc)
rm -rf "$OUT"; mkdir -p "$OUT/obj"
python3 -I gen_stubs.py "$SRC" "$OUT/gen"

export INC="-I$SRC -Istubs -I$OUT/gen -I."
export WARN="-Wall -Wextra -Wshadow -Werror -Wno-unused-parameter"
export SRC OUT

# Каждый файл отдельно: так ловятся забытые #include.
check_one() {
	local CXX=$1 FILE=$2 LANG_FLAGS=""
	[[ $FILE == *.h ]] && LANG_FLAGS="-Wno-pragma-once-outside-header"
	[[ $FILE == *.h && $CXX == g++* ]] && LANG_FLAGS="-w"
	$CXX $INC $WARN $LANG_FLAGS -x c++ -fsyntax-only "$FILE" || { echo "FAIL ${FILE#"$SRC"/} [$CXX]"; return 1; }
}
build_one() {
	g++ -std=c++20 -g -fsanitize=address,undefined $INC -DZERO_DATA_DIR='"../docs/data/"' -c "$1" -o "$OUT/obj/$(basename "${1%.cpp}").o"
}
export -f check_one build_one

FILES=$(find "$SRC" -name '*.h' -o -name '*.cpp' | sort)
for CXX in "clang++ -std=c++17" "clang++ -std=c++20" "g++ -std=c++17" "g++ -std=c++20"; do
	for F in $FILES; do printf '%s\0%s\0' "$CXX" "$F"; done
done | xargs -0 -n 2 -P "$JOBS" bash -c 'check_one "$0" "$1"'
echo "compiled   $(echo "$FILES" | wc -l) файлов x 4 варианта (clang, g++; C++17, C++20), предупреждений нет"

python3 -I lint.py
python3 -I stealth_windows.py > "$OUT/stealth.txt" || { cat "$OUT/stealth.txt"; exit 1; }
tail -n 2 "$OUT/stealth.txt" | grep "^stealth"

{ find "$SRC" -name '*.cpp'; ls test_*.cpp; } | xargs -P "$JOBS" -I{} bash -c 'build_one {}'
MODULE=$(find "$SRC" -name '*.cpp' | while read -r F; do echo "$OUT/obj/$(basename "${F%.cpp}").o"; done)
for T in test_*.cpp; do
	N=${T%.cpp}
	g++ -fsanitize=address,undefined "$OUT/obj/$N.o" $MODULE -o "$OUT/$N"
	ASAN_OPTIONS=detect_leaks=0 "$OUT/$N"
done
