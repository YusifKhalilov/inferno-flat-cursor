#!/usr/bin/env bash
# Inferno Flat: uninstall. Removes the plugin, the Xcursor theme and the Hyprland
# config it added, and puts back the cursor (and cursor plugin) you had before.
#
#   ~/.local/share/inferno/uninstall.sh      (or `make uninstall` in a clone)
set -euo pipefail

NAME=inferno
THEME=InfernoFlat
TITLE="Inferno Flat"

DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
DEST="$DATA/$NAME"
ICONS="$DATA/icons"
HYPR="${XDG_CONFIG_HOME:-$HOME/.config}/hypr"
CONF="$HYPR/hyprland.lua"
STATE="$DEST/state"

say() { printf '\033[1;33m::\033[0m %s\n' "$*"; }
have() { command -v "$1" >/dev/null 2>&1; }
state() { [ -f "$STATE" ] && sed -n "s/^$1=//p" "$STATE" || true; }

live=0
[ -n "${HYPRLAND_INSTANCE_SIGNATURE:-}" ] && have hyprctl && live=1

# --- Hyprland --------------------------------------------------------------
# only if the installer set Hyprland up (a theme-only install never touches it);
# without a state file this is an older install: clean up after it too
hypr=0
{ [ ! -f "$STATE" ] || [ "$(state hypr)" = 1 ]; } && hypr=1
if [ "$hypr" = 1 ] && [ -f "$CONF" ]; then
  cp -a "$CONF" "$CONF.bak-$NAME-uninstall"
  # our require and the comment line the installer put above it
  sed -i -E "/^-- $TITLE: /d; /^(-- )?require\(\"hypr\.$NAME\"\)\$/d" "$CONF"
  # switch back on the cursor plugins the installer switched off
  for p in $(state disabled); do
    if [ -f "$HYPR/$p.lua" ]; then
      sed -i -E "s/^-- (require\(\"hypr\.$p\"\))/\1/" "$CONF"
      say "switched $p back on"
    fi
  done
fi
[ "$hypr" = 1 ] && rm -f "$HYPR/$NAME.lua"

if [ "$live" = 1 ] && hyprctl plugin list 2>/dev/null | grep -q "^Plugin $NAME "; then
  hyprctl plugin unload "$DEST/$NAME.so" >/dev/null 2>&1 || true
fi

# --- cursor theme ----------------------------------------------------------
prev="$(state prev_theme)"
prev="${prev:-Adwaita}"
[ "$prev" = "$THEME" ] && prev=Adwaita
if have gsettings && [ "$(gsettings get org.gnome.desktop.interface cursor-theme 2>/dev/null | tr -d "'")" = "$THEME" ]; then
  gsettings set org.gnome.desktop.interface cursor-theme "$prev" 2>/dev/null || true
fi
dflt="$HOME/.icons/default/index.theme"
if grep -q "^Inherits=$THEME\$" "$dflt" 2>/dev/null; then
  back="$(state default_icons_prev)"
  if [ -n "$back" ] && { [ -d "$ICONS/$back" ] || [ -d "$HOME/.icons/$back" ] || [ -d "/usr/share/icons/$back" ]; }; then
    printf '[Icon Theme]\nInherits=%s\n' "$back" >"$dflt"
  elif [ "$(state made_default_icons)" = 1 ] || [ -n "$back" ]; then
    rm -f "$dflt"
    rmdir "$HOME/.icons/default" "$HOME/.icons" 2>/dev/null || true
  fi
fi
if [ "$live" = 1 ]; then
  hyprctl setcursor "$prev" "${XCURSOR_SIZE:-24}" >/dev/null 2>&1 || true
  hyprctl reload >/dev/null 2>&1 || true # loads a cursor plugin switched back on
fi
rm -rf "${ICONS:?}/$THEME"

# --- files -----------------------------------------------------------------
rm -rf "${DEST:?}"
say "$TITLE is uninstalled; your cursor theme is $prev again."
say "apps started earlier keep the old cursor until they are restarted."
[ -f "$CONF.bak-$NAME-uninstall" ] && say "backup of your Hyprland config: $CONF.bak-$NAME-uninstall"
exit 0
