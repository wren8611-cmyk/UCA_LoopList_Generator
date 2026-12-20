#!/usr/bin/env bash
# Rebuilds the loop lists written by the legacy gen_lst at commit e698fc9.
#
# Usage: progs/make_legacy_reference.sh <outdir>
#
# Commands used: git (rev-parse, worktree add, worktree remove), dirname, mktemp,
# mkdir, rm, ls, cp, wc, tr, the C++ compiler, and the built legacy gen_lst.
# Environment variables:
#   CXX        C++ compiler with OpenMP support (default: g++)
#   BOOST_INC  directory that contains boost/ (passed as -I; needed when the compiler
#              does not find the boost headers on its default include path)
#
# The legacy program runs inside a temporary detached worktree; the worktree and
# its temporary directory are removed on exit, also when a step fails.
set -euo pipefail

if [ "$#" -ne 1 ]; then
    echo "usage: $0 <outdir>" >&2
    exit 2
fi
outdir=$1
if [ -d "$outdir" ] && [ -n "$(ls -A "$outdir")" ]; then
    echo "$0: $outdir is a non-empty directory" >&2
    exit 1
fi

repo=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
tmp=$(mktemp -d)
worktree=$tmp/legacy

cleanup() {
    if [ -d "$worktree" ]; then
        git -C "$repo" worktree remove --force "$worktree"
    fi
    rm -rf "$tmp"
}
trap cleanup EXIT

git -C "$repo" worktree add --detach "$worktree" e698fc9

(
    cd "$worktree"
    ${CXX:-g++} -std=c++17 -O3 -fopenmp ${BOOST_INC:+-I"$BOOST_INC"} progs/gen_lst.cxx -o gen_lst_legacy
    mkdir -p uca_lst
    ./gen_lst_legacy
)

mkdir -p "$outdir"
cp "$worktree"/uca_lst/lst_* "$outdir"/
n_files=$(ls -A "$outdir" | wc -l | tr -d ' ')
echo "copied $n_files files to $outdir"
if [ "$n_files" -ne 52 ]; then
    echo "$0: expected 52 files, got $n_files" >&2
    exit 1
fi
