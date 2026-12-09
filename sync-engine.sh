#!/bin/zsh
# The scoring engine (src/, ezscoring.hlp and CHANGELOG.md) has ONE source: the EZScoring Mac repo.
# This copies it here; never edit src/ in this repo.
#
#   ./sync-engine.sh           copy the engine from the Mac repo
#   ./sync-engine.sh --check   exit 1 if this copy differs from the Mac repo
#
# Set EZ_ENGINE_SRC to the Mac repo folder if it is not in the default place.

setopt NO_CLOBBER
here=${0:A:h}
mac=${EZ_ENGINE_SRC:-"$HOME/Application Support/EZScoring"}
[[ -d $mac/src ]] || { print "Mac repo not found: $mac"; exit 2 }

if [[ $1 == --check ]]; then
  diff -rq "$mac/src" $here/src && diff -q "$mac/ezscoring.hlp" $here/ezscoring.hlp \
    && diff -q "$mac/CHANGELOG.md" $here/CHANGELOG.md \
    && print "engine matches the Mac repo"
  exit $?
fi
rsync -a --delete "$mac/src/" $here/src/
cp -p "$mac/ezscoring.hlp" $here/ezscoring.hlp
cp -p "$mac/CHANGELOG.md" $here/CHANGELOG.md
print "engine copied from $mac"
