# SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later WITH GPL-3.0-linking-exception

# Run the unmodified original game in DOSBox-X. Built by flake.nix.

usage() {
  cat <<'EOF'
Usage: ef2000-dosbox [OPTION]... [GAME_DIR] [-- DOSBOX_ARG...]

Run the original _EF2000.EXE from GAME_DIR in DOSBox-X. GAME_DIR stays
unchanged: saves and settings go to an overlay directory.

GAME_DIR defaults to $EF2000_GAME_DIR, then to the ef2000 flake input.

  --config           run the game's own setup (CONF.EXE) instead
  --shell            stay at the DOS prompt in the game directory
  --cd IMAGE         mount a CD image as D: (may be repeated)
  --state-dir DIR    overlay directory
                     (default: $XDG_STATE_HOME/ef2000/dosbox)
  -h, --help         show this help
EOF
}

die() { echo "ef2000-dosbox: $*" >&2; exit 1; }

game=${EF2000_GAME_DIR:-}
state=${XDG_STATE_HOME:-$HOME/.local/state}/ef2000/dosbox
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
# As in EF2000.BAT and CONFIG.BAT.
commands+=(-c "c:" -c "set DID=." -c "set quick_flag=1")
case $program in
  game) commands+=(-c "_ef2000.exe gui" -c "exit") ;;
  config) commands+=(-c "conf.exe" -c "exit") ;;
esac

exec dosbox-x -conf "@conf@" "${commands[@]}" "$@"
