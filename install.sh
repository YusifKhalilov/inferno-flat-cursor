#!/usr/bin/env bash
# Inferno Flat: install.
#
#   ./install.sh                 build and install the live Hyprland cursor plugin and
#                                the animated Xcursor theme, and make it your cursor
#   ./install.sh --theme-only    only the animated Xcursor theme (any Linux desktop)
#   ./install.sh --no-activate   install, but keep your current cursor
#
# Without a clone:  bash <(curl -fsSL https://raw.githubusercontent.com/YusifKhalilov/inferno-flat-cursor/main/install.sh)
# Undo all of it:   ~/.local/share/inferno/uninstall.sh
#
# Everything goes to your home directory; nothing needs root.
set -euo pipefail

NAME=inferno
THEME=InfernoFlat
TITLE="Inferno Flat"
TAGLINE="a living flat flame is the mouse cursor"
REPO=YusifKhalilov/inferno-flat-cursor
PREVIEW=infpreview
# cursor plugins of the same family: only one may own the cursor at a time
CURSOR_PLUGINS=(spiritfire quantumlance neonpulse tactile goo inferno)

DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
DEST="$DATA/$NAME"
ICONS="$DATA/icons"
HYPR="${XDG_CONFIG_HOME:-$HOME/.config}/hypr"
CONF="$HYPR/hyprland.lua"
STATE="$DEST/state"

say() { printf '\033[1;33m::\033[0m %s\n' "$*"; }
die() { printf '\033[1;31merror:\033[0m %s\n' "$*" >&2; exit 1; }
have() { command -v "$1" >/dev/null 2>&1; }

mode=full
activate=1
for a in "$@"; do
  case "$a" in
    --theme-only) mode=theme ;;
    --no-activate) activate=0 ;;
    -h | --help)
      printf '%s\n' "usage: install.sh [--theme-only] [--no-activate]" \
        "  --theme-only   only the animated Xcursor theme (works on any desktop)" \
        "  --no-activate  install without switching your cursor to $TITLE"
      exit 0 ;;
    *) die "unknown option: $a (try --help)" ;;
  esac
done

# Run from curl or outside a clone: fetch the source, then run the real installer.
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" 2>/dev/null && pwd || true)"
if [ -z "$here" ] || [ ! -f "$here/engine/$NAME.cpp" ]; then
  have git || die "git is needed to fetch the source (Arch: sudo pacman -S git)"
  src="$DEST/src"
  mkdir -p "$DEST"
  if [ -d "$src/.git" ]; then
    say "updating the source in $src"
    git -C "$src" pull -q --ff-only
  else
    say "fetching https://github.com/$REPO"
    rm -rf "$src"
    git clone -q --depth 1 "https://github.com/$REPO" "$src"
  fi
  exec bash "$src/install.sh" "$@"
fi
cd "$here"

# --- what can we do here ---------------------------------------------------
if [ "$mode" = full ]; then
  if ! have hyprctl; then
    say "Hyprland is not installed: installing only the animated Xcursor theme"
    mode=theme
  elif [ ! -f "$CONF" ]; then
    say "no $CONF (the live plugin is set up through Hyprland's Lua config):"
    say "installing only the animated Xcursor theme. See the README for loading the plugin by hand."
    mode=theme
  fi
fi

missing=()
for c in g++ make python3; do have "$c" || missing+=("$c"); done
have pkg-config || missing+=(pkgconf)
if have pkg-config; then
  pkg-config --exists zlib || missing+=(zlib)
  if [ "$mode" = full ]; then
    pkg-config --exists hyprland pixman-1 libdrm || missing+=("hyprland headers (pkg-config hyprland)")
  fi
fi
if [ ${#missing[@]} -gt 0 ]; then
  die "missing: ${missing[*]}
  Arch / Omarchy:  sudo pacman -S --needed base-devel pkgconf python zlib git$([ "$mode" = full ] && echo ' hyprland')"
fi

# --- build -----------------------------------------------------------------
say "building the engine"
make -s
if [ "$mode" = full ]; then
  say "building the Hyprland plugin against Hyprland $(hyprctl version -j 2>/dev/null | python3 -c 'import json,sys; print(json.load(sys.stdin).get("tag","?"))' 2>/dev/null || echo '?')"
  make -s -C plugin
fi

mkdir -p "$DEST"
touch "$STATE"
install -m 755 uninstall.sh "$DEST/uninstall.sh"

if [ "$mode" = full ]; then
  # atomic replace: never overwrite a .so a running compositor has mapped
  install -m 755 "plugin/$NAME.so" "$DEST/$NAME.so.new"
  mv -f "$DEST/$NAME.so.new" "$DEST/$NAME.so"
fi

# the Xcursor theme: one seamless 3 s loop per shape at 20 fps, sizes 24 / 32 / 48
say "rendering the animated Xcursor theme $THEME (24 shapes, 3 sizes)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for s in 24 32 48; do
  "./build/$PREVIEW" export "$tmp/$s" --size "$s" --frames 60 --fps 20
done
python3 theme/build-xcursor.py "$tmp/$THEME" "$tmp/24:24" "$tmp/32:32" "$tmp/48:48" >/dev/null
mkdir -p "$ICONS"
rm -rf "$ICONS/$THEME.old"
[ -d "$ICONS/$THEME" ] && mv "$ICONS/$THEME" "$ICONS/$THEME.old"
cp -a "$tmp/$THEME" "$ICONS/$THEME"
rm -rf "$ICONS/$THEME.old"
grep -q '^theme_installed=' "$STATE" || echo "theme_installed=1" >>"$STATE"

if [ "$mode" = full ]; then
  mkdir -p "$HYPR"
  install -m 644 "config/$NAME.lua" "$HYPR/$NAME.lua"
  grep -q '^hypr=1$' "$STATE" || echo "hypr=1" >>"$STATE"
fi

say "installed: $ICONS/$THEME$([ "$mode" = full ] && echo ", $DEST/$NAME.so, $HYPR/$NAME.lua")"

if [ "$activate" = 0 ]; then
  say "not activated (--no-activate)."
  [ "$mode" = full ] && say "to switch: add  require(\"hypr.$NAME\")  to $CONF"
  exit 0
fi

# --- activate --------------------------------------------------------------
size="${XCURSOR_SIZE:-24}"
if have gsettings; then
  prev="$(gsettings get org.gnome.desktop.interface cursor-theme 2>/dev/null | tr -d "'" || true)"
  if [ -n "$prev" ] && [ "$prev" != "$THEME" ] && ! grep -q '^prev_theme=' "$STATE"; then
    echo "prev_theme=$prev" >>"$STATE"
  fi
  gsettings set org.gnome.desktop.interface cursor-theme "$THEME" 2>/dev/null || true
fi
# plain X11 / other toolkits read ~/.icons/default. Made if missing; taken over if
# it is one an installer like this one made (exactly "[Icon Theme]" + "Inherits=X")
dflt="$HOME/.icons/default/index.theme"
if [ ! -e "$dflt" ]; then
  mkdir -p "$HOME/.icons/default"
  printf '[Icon Theme]\nInherits=%s\n' "$THEME" >"$dflt"
  grep -q '^made_default_icons=' "$STATE" || echo "made_default_icons=1" >>"$STATE"
elif [ "$(wc -l <"$dflt")" = 2 ] && head -1 "$dflt" | grep -qx '\[Icon Theme\]' && grep -q '^Inherits=' "$dflt"; then
  old="$(sed -n 's/^Inherits=//p' "$dflt")"
  if [ "$old" != "$THEME" ]; then
    grep -q '^default_icons_prev=' "$STATE" || echo "default_icons_prev=$old" >>"$STATE"
    printf '[Icon Theme]\nInherits=%s\n' "$THEME" >"$dflt"
  fi
fi

if [ "$mode" = full ]; then
  [ -f "$DEST/hyprland.lua.before-install" ] || cp -a "$CONF" "$DEST/hyprland.lua.before-install"
  # switch off the other cursor plugins (uninstall.sh switches them back on)
  for p in "${CURSOR_PLUGINS[@]}"; do
    [ "$p" = "$NAME" ] && continue
    if grep -q "^require(\"hypr\.$p\")" "$CONF"; then
      sed -i -E "s/^(require\(\"hypr\.$p\"\))/-- \1/" "$CONF"
      grep -q "^disabled=$p\$" "$STATE" || echo "disabled=$p" >>"$STATE"
    fi
  done
  if ! grep -q "^require(\"hypr\.$NAME\")" "$CONF"; then
    if grep -q "^-- require(\"hypr\.$NAME\")" "$CONF"; then
      sed -i "s/^-- require(\"hypr\.$NAME\")/require(\"hypr.$NAME\")/" "$CONF"
    else
      printf '\n%s\n%s\n' "-- $TITLE: $TAGLINE (undo: ~/.local/share/$NAME/uninstall.sh)" "require(\"hypr.$NAME\")" >>"$CONF"
    fi
  fi

  if [ -n "${HYPRLAND_INSTANCE_SIGNATURE:-}" ]; then
    for p in "${CURSOR_PLUGINS[@]}"; do
      [ "$p" = "$NAME" ] && continue
      if hyprctl plugin list 2>/dev/null | grep -q "^Plugin $p "; then
        hyprctl plugin unload "$DATA/$p/$p.so" >/dev/null 2>&1 || true
      fi
    done
    hyprctl setcursor "$THEME" "$size" >/dev/null 2>&1 || true
    if hyprctl plugin list 2>/dev/null | grep -q "^Plugin $NAME "; then
      # a new build: swap it in (a config reload only loads plugins it newly asks for)
      hyprctl plugin unload "$DEST/$NAME.so" >/dev/null
      hyprctl plugin load "$DEST/$NAME.so" >/dev/null
    else
      hyprctl reload >/dev/null
    fi
    sleep 0.5
    errs="$(hyprctl configerrors 2>/dev/null || true)"
    if [ -n "$errs" ] && ! printf '%s' "$errs" | grep -qi '^no errors'; then
      printf 'hyprctl configerrors:\n%s\n' "$errs" >&2
    fi
    if hyprctl plugin list 2>/dev/null | grep -q "^Plugin $NAME "; then
      say "$TITLE is live. Try: hyprctl $NAME status"
    else
      say "the plugin did not load: see 'hyprctl configerrors' and the README's troubleshooting"
    fi
  else
    say "activated in $CONF: it starts with your next Hyprland session"
  fi
else
  have hyprctl && [ -n "${HYPRLAND_INSTANCE_SIGNATURE:-}" ] && hyprctl setcursor "$THEME" "$size" >/dev/null 2>&1 || true
  say "$THEME is your cursor theme (GNOME/GTK setting and ~/.icons/default)."
  say "KDE / others: pick $THEME in the cursor settings. Apps started earlier switch when restarted."
fi
say "undo with: $DEST/uninstall.sh"
