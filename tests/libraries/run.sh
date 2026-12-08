#!/usr/bin/env bash
# Tests for the native libraries under ShardScript.Framework.
#
# They are kept out of tests/semantic and tests/async because those run with no
# -l flags: a script here needs the framework libraries loaded next to shard.
#
#   ./tests/libraries/run.sh [build-dir]
#
# Every script runs twice. The second run passes --gc-stress, so a reconcile
# fires before every single allocation and any native code that holds a fresh
# object in a C++ local across an allocating call fails immediately. The two runs
# must print the same program output; the [stats] counters differ by design, so
# they are stripped before the comparison.
#
# The stress run is the detector that matters. AddressSanitizer cannot see this
# class of bug: the collector recycles reclaimed blocks inside its own slab, so
# the memory stays mapped and every access is legal as far as the allocator is
# concerned. The corruption shows up as wrong values, not as a fault.

set -uo pipefail

cd "$(git rev-parse --show-toplevel)"

if [ $# -ge 1 ]; then
	build="$1"
else
	case "$(uname -s)" in
		MINGW*|MSYS*|CYGWIN*|Windows_NT)
			candidates=(
				out/build/windows/x64-clang-debug
				out/build/windows/x64-clang-release
				out/build/windows/x64-debug
				out/build/windows/x64-release
			)
			;;
		*)
			candidates=(
				out/build/linux/x64-debug
				out/build/linux/x64-clang-debug
				out/build/linux/x64-release
				out/build/linux/x64-clang-release
			)
			;;
	esac
	build="${candidates[0]}"
	for candidate in "${candidates[@]}"; do
		if [ -x "$candidate/bin/shard.exe" ] || [ -x "$candidate/bin/shard" ]; then
			build="$candidate"
			break
		fi
	done
fi

bin="$build/bin"

if [ ! -d "$bin" ]; then
	echo "no output directory at $bin (build it first, or pass a build dir)" >&2
	exit 1
fi

abs_bin="$(cd "$bin" && pwd)"

if [ -x "$bin/shard.exe" ]; then
	shard_bin="$bin/shard.exe"
	lib_ext="dll"
	use_win_paths=1
elif [ -x "$bin/shard" ]; then
	shard_bin="$bin/shard"
	lib_ext="so"
	use_win_paths=0
else
	echo "no interpreter at $bin/shard[.exe] (build it first, or pass a build dir)" >&2
	exit 1
fi

libraries=()
for name in Mathlib Streams Collections Linq FileSystem; do
	lib_file="$abs_bin/lib$name.$lib_ext"
	if [ -f "$lib_file" ]; then
		if [ "$use_win_paths" -eq 1 ] && command -v cygpath >/dev/null 2>&1; then
			libraries+=(-l "$(cygpath -w "$lib_file")")
		else
			libraries+=(-l "$lib_file")
		fi
	fi
done

# program output only: the allocation counters are expected to differ
program_output()
{
	printf '%s\n' "$1" | grep -v '^\[stats\]'
}

# exit code 139 is a teardown fault, which no longer happens; keep the output
# anyway so a crash mid-run is still visible as missing lines
run_script()
{
	local script="$1"
	shift
	"$shard_bin" "${libraries[@]}" "$@" "$script" 2>&1
}

failed=0
for script in tests/libraries/*.shard; do
	name="$(basename "$script")"

	normal="$(run_script "$script" --stats)"
	read -r -a stats <<< "$(printf '%s\n' "$normal" | grep '^\[stats\]' | head -1 | tr '\n' ' ')"

	pinned="$(run_script "$script" --gc-stress)"

	if diff -q <(program_output "$normal") <(program_output "$pinned") > /dev/null; then
		printf '%-28s ok    %s\n' "$name" "${stats[*]:-}"
	else
		printf '%-28s FAIL  output changes when the collector reconciles per allocation\n' "$name"
		diff <(program_output "$normal") <(program_output "$pinned") | head -20 | sed 's/^/    /'
		failed=1
	fi
done

exit $failed
