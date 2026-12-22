#!/usr/bin/env bash
# Сборка на заглушках UE и тесты. Настоящие UHT, UBT и NDK не запускаются.
set -euo pipefail
cd "$(dirname "$0")"
SRC=../Source/ZeroAsh
OUT=.out
rm -rf "$OUT"; mkdir -p "$OUT/gen"

# Пустые *.generated.h
find "$SRC" -name '*.h' | while read -r H; do echo '#pragma once' > "$OUT/gen/$(basename "${H%.h}").generated.h"; done

INC=(-I"$SRC" -Istubs -I"$OUT/gen" -I.)
WARN=(-Wall -Wextra -Wshadow -Werror -Wno-unused-parameter)

N=0
for CXX in "clang++ -std=c++17" "clang++ -std=c++20" "g++ -std=c++17" "g++ -std=c++20"; do
	while read -r F; do
		REL=${F#"$SRC"/}
		echo "#include \"$REL\"" > "$OUT/one.cpp"
		if [[ $F == *.cpp ]]; then cp "$F" "$OUT/one.cpp"; fi
		$CXX "${INC[@]}" "${WARN[@]}" -fsyntax-only "$OUT/one.cpp" || { echo "FAIL $REL [$CXX]"; exit 1; }
		N=$((N + 1))
	done < <(find "$SRC" -name '*.h' -o -name '*.cpp' | sort)
done
echo "compiled   $N (файл x компилятор x стандарт), предупреждений нет"

python3 -I lint.py

mapfile -t CPP < <(find "$SRC" -name '*.cpp' | sort)
for T in test_*.cpp; do
	g++ -std=c++20 -g -fsanitize=address,undefined "${INC[@]}" -DZERO_DATA_DIR='"../docs/data/"' "$T" "${CPP[@]}" -o "$OUT/${T%.cpp}"
	ASAN_OPTIONS=detect_leaks=0 "$OUT/${T%.cpp}"
done
