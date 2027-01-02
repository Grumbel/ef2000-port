#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

# Link ef2000-modern from the objects of .#ef2000-decomp-objects. Needs a C
# compiler, binutils, Python, SDL3, OpenGL headers and OpenSSL, and with
# OPENXR=1 the OpenXR loader for --vr. Run it from the repository root;
# repeated runs only compile what changed.

set -euo pipefail
if [ $# != 3 ]; then
	echo "usage: modern/build.sh GCC_OBJECTS BUILD_DIR OUTPUT" >&2
	exit 2
fi
objects=$1 build=$2 output=$3
cc=${CC:-cc}
objcopy=${OBJCOPY:-objcopy}
objdump=${OBJDUMP:-objdump}
version=${EF2000_VERSION:-}
if [ -z "$version" ] && [ -r VERSION ]; then
	version=$(head -n 1 VERSION)
fi
if [ -z "$version" ]; then
	version=0.0.0-dev
fi
cflags=(-std=c11 -O2 -g -Wall -Wextra -Werror -DEF_DECOMP_NATIVE=1 -DEF_DECOMP_SDL=1
	-DEF2000_MODERN_VERSION="\"$version\""
	-fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections
	-Wno-error=int-to-pointer-cast -Wno-error=parentheses
	-Idecomp/include -Iruntime -Idecomp/modern -Imodern)
if [ -n "${OPENXR:-}" ]; then
	cflags+=(-DEF_MODERN_OPENXR=1)
fi
libs=(${OPENXR:+-lopenxr_loader} -lSDL3 -lcrypto -lm -Wl,--gc-sections)
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists freetype2; then
	cflags+=(-DEF_MODERN_FREETYPE=1 $(pkg-config --cflags freetype2))
	libs+=($(pkg-config --libs freetype2))
fi
if [ -n "${EF_OVERLAY_FONT_PATH:-}" ]; then
	cflags+=("-DEF_OVERLAY_FONT_PATH=\"$EF_OVERLAY_FONT_PATH\"")
fi
if [ -n "${EF_OVERLAY_BOLD_FONT_PATH:-}" ]; then
	cflags+=("-DEF_OVERLAY_BOLD_FONT_PATH=\"$EF_OVERLAY_BOLD_FONT_PATH\"")
fi
if [ -n "${EF_OVERLAY_MONO_FONT_PATH:-}" ]; then
	cflags+=("-DEF_OVERLAY_MONO_FONT_PATH=\"$EF_OVERLAY_MONO_FONT_PATH\"")
fi

mkdir -p "$build/host" "$build/hooked"
python3 tools/link_hooks.py --objcopy "$objcopy" --objdump "$objdump" \
	modern/link_hooks.txt "$objects" "$build/hooked"

# The recovered modules of the standalone game, hooked where needed.
game=()
while IFS= read -r module; do
	case "$module" in '' | \#*) continue ;; esac
	name=$(basename "$module" .c).o
	if [ -e "$build/hooked/$name" ]; then
		game+=("$build/hooked/$name")
	else
		game+=("$objects/$name")
	fi
done < runtime/decomp_host_sources.txt

sources=(decomp/standalone/main.c decomp/modern/*.c modern/*.c
	runtime/decomp_{image,startup,files,did,wrappers,boundaries,sdl}.c)
newest_header=$(ls -t runtime/*.h modern/*.h decomp/modern/*.h decomp/include/*.h | head -n 1)
host=() jobs=()
for source in "${sources[@]}"; do
	if [ "$source" = modern/vr.c ] && [ -z "${OPENXR:-}" ]; then
		continue
	fi
	object=$build/host/${source//\//_}
	object=${object%.c}.o
	host+=("$object")
	if [ "$object" -nt "$source" ] && [ "$object" -nt "$newest_header" ]; then
		continue
	fi
	"$cc" "${cflags[@]}" -c "$source" -o "$object" &
	jobs+=($!)
done
for job in ${jobs[@]+"${jobs[@]}"}; do
	wait "$job"
done
# modern/main.c takes its own options and then calls the common main.
"$objcopy" --redefine-sym main=ef_decomp_main "$build/host/decomp_standalone_main.o"

# As in .#ef2000-decomp: link once without the indirect-call table and keep
# only the entries whose call closure resolves.
python3 tools/gen_native_callbacks.py --empty "$build/callbacks-empty.c"
"$cc" "${cflags[@]}" -c "$build/callbacks-empty.c" -o "$build/callbacks-empty.o"
"$cc" "${host[@]}" "${game[@]}" "$build/callbacks-empty.o" "${libs[@]}" -o "$build/baseline"
python3 tools/gen_native_callbacks.py "$build/callbacks.c" \
	--baseline "$build/baseline" "${host[@]}" "${game[@]}"
"$cc" "${cflags[@]}" -c "$build/callbacks.c" -o "$build/callbacks.o"
"$cc" "${host[@]}" "${game[@]}" "$build/callbacks.o" "${libs[@]}" -o "$output"

# Exercise the real interpreter with a synthetic stream and a test dispatcher,
# plus the gamepad mapping, key sequencer, and persistent settings tests.
if [ -n "${CHECK_SHAPE_SCALE:-}" ]; then
	"$cc" "${cflags[@]}" decomp/modern/tests/shape_scale.c "${host[@]}" "${game[@]}" \
		"$build/callbacks.o" "${libs[@]}" -Wl,--wrap=main,--wrap=guest_callptr0_x \
		-o "$build/shape-scale-test"
	"$build/shape-scale-test"
	"$cc" -std=c11 -O2 -Wall -Wextra -Werror -Imodern \
		modern/tests/test_gamepad.c modern/pad_keys.c modern/settings.c \
		-o "$build/gamepad-test"
	"$build/gamepad-test"
fi
