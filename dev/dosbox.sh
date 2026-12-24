# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

# Run the game in DOSBox-X: the unmodified original, or with a builder the
# executable that it links from the recovered C. Built by flake.nix.

name=@name@
builder=@builder@

usage() {
  if [ -n "$builder" ]; then
    what="the recovered C, compiled by OpenWatcom,"
  else
    what="the original _EF2000.EXE"
  fi
  cat <<EOF
Usage: $name [OPTION]... [GAME_DIR] [-- DOSBOX_ARG...]

Run $what with the game data
from GAME_DIR in DOSBox-X. GAME_DIR stays unchanged: saves and settings go to
an overlay directory.

GAME_DIR defaults to \$EF2000_GAME_DIR, then to the ef2000 flake input.

  --config           run the game's own setup (CONF.EXE) instead
  --shell            stay at the DOS prompt in the game directory
  --cd IMAGE         mount a CD image as D: (may be repeated)
  --state-dir DIR    overlay directory
                     (default: \$XDG_STATE_HOME/ef2000/@state@)
  -h, --help         show this help
EOF
}

die() { echo "$name: $*" >&2; exit 1; }

game=${EF2000_GAME_DIR:-}
state=${XDG_STATE_HOME:-$HOME/.local/state}/ef2000/@state@
program=game
images=()
while [ $# -gt 0 ]; do
  case $1 in
    -h|--help) usage; exit 0 ;;
    --config) program=config ;;
    --shell) program=shell ;;
    --cd|--state-dir)
      [ $# -ge 2 ] || die "$1 needs an argument"
      if [ "$1" = --cd ]; then images+=("$2"); else state=$2; fi
      shift ;;
    --) shift; break ;;
    -*) die "unknown option $1 (DOSBox-X options go after --)" ;;
    *) game=$1 ;;
  esac
  shift
done

if [ -z "$game" ] && [ -e "@flakeGame@/_EF2000.EXE" ]; then
  game=@flakeGame@
fi
[ -n "$game" ] || die "no game directory given; see --help"
[ -f "$game/_EF2000.EXE" ] || die "no _EF2000.EXE in $game"
game=$(realpath "$game")
mkdir -p "$state"
state=$(realpath "$state")

# Linking takes a few seconds: keep the executable until its inputs change.
executable=_ef2000.exe
if [ -n "$builder" ]; then
  cache=${XDG_CACHE_HOME:-$HOME/.cache}/ef2000/@state@
  mkdir -p "$cache"
  key="$builder $(sha256sum < "$game/_EF2000.EXE")"
  if [ ! -f "$cache/EF2000C.EXE" ] || [ "$(cat "$cache/key" 2>/dev/null)" != "$key" ]; then
    rm -f "$cache/key"
    "$builder" "$game/_EF2000.EXE" -o "$cache/EF2000C.EXE"
    printf '%s\n' "$key" > "$cache/key"
  fi
  executable='e:\ef2000c.exe'
fi

commands=(-c "@echo off"
  -c "mount c \"$game\""
  -c "mount c \"$state\" -t overlay")
if [ ${#images[@]} -gt 0 ]; then
  mount="imgmount d"
  for image in "${images[@]}"; do
    [ -f "$image" ] || die "no CD image $image"
    mount+=" \"$(realpath "$image")\""
  done
  commands+=(-c "$mount -t iso")
fi
[ -z "$builder" ] || commands+=(-c "mount e \"$(realpath "$cache")\"")
# As in EF2000.BAT and CONFIG.BAT.
commands+=(-c "c:" -c "set DID=." -c "set quick_flag=1")
case $program in
  game) commands+=(-c "$executable gui" -c "exit") ;;
  config) commands+=(-c "conf.exe" -c "exit") ;;
esac

exec dosbox-x -conf "@conf@" "${commands[@]}" "$@"
