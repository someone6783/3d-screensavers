#!/bin/bash
# Removes what install.sh added. Your other screensaver settings are untouched.
set -eu

data=${XDG_DATA_HOME:-$HOME/.local/share}
config=${XDG_CONFIG_HOME:-$HOME/.config}
dest=$data/fish-screensaver
files="FishTank KoiPond Pondside Reef3D OpenOcean KelpForest DeepSea TroutStream Shipwreck MantaReef Mangrove FloodedForest Seamount Cenote GardenEels UnderIce CichlidLake SeagrassMeadow SunkenCity CoralWall Jetty"

pkill -f -- "$dest/fish-screensaver daemon" 2>/dev/null || true

rm -f "$config/autostart/fish-screensaver.desktop" \
      "$data/applications/fish-screensaver-settings.desktop" \
      "$config/fish-screensaver/screensaver.conf" \
      "$config/fish-screensaver/brightness-before.json"
for file in $files; do
    lower=$(echo "$file" | tr '[:upper:]' '[:lower:]')
    rm -f "$data/applications/screensavers/fish-$lower.desktop" "$dest/$file"
done
rm -f "$dest/fish-screensaver"
rmdir "$dest" "$data/applications/screensavers" "$config/fish-screensaver" 2>/dev/null || true

if [ -f "$HOME/.xscreensaver" ] && grep -q -F "$dest/" "$HOME/.xscreensaver"; then
    grep -v -F "$dest/" "$HOME/.xscreensaver" > "$HOME/.xscreensaver.new"
    mv -f "$HOME/.xscreensaver.new" "$HOME/.xscreensaver"
fi

echo "Removed the fish screensavers."
