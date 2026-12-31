#!/bin/bash
# Installs the twenty-one fish screensavers for the current user. Needs no root
# access and changes no system settings. ./uninstall.sh removes everything.
#
#   Cinnamon      The fish appear whenever the Cinnamon screensaver starts.
#                 "Fish Screensaver" in the menu chooses the scene.
#   MATE, Xfce    The scenes are listed in Screensaver Preferences.
#   xscreensaver  The scenes are added to the list in ~/.xscreensaver.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
top=$(dirname "$here")
data=${XDG_DATA_HOME:-$HOME/.local/share}
config=${XDG_CONFIG_HOME:-$HOME/.config}
dest=$data/fish-screensaver
themes=$data/applications/screensavers

# file name | name in the screensaver lists | description
scenes="FishTank|Fish Tank|A planted freshwater aquarium with driftwood, air stones and six species of fish
KoiPond|Koi Pond|An overhead garden pond with koi, lily pads, blossoms and ripples
Pondside|Pondside|Koi seen from the edge of a garden pond, with a planted rock bank behind
Reef3D|Reef 3D|A tropical coral reef with a visiting submarine
OpenOcean|Open Ocean|A sardine bait ball under attack from tuna and sailfish
KelpForest|Kelp Forest|A Californian kelp forest with garibaldi, sheephead, bass, señoritas and jacks
DeepSea|Deep Sea|Anglerfish, viperfish, hatchetfish, lanternfish and glowing jellies
TroutStream|Trout Stream|Rainbow and brown trout and grayling holding in a clear stream
Shipwreck|Shipwreck|A wooden wreck with a goliath grouper, barracuda, spadefish and silversides
MantaReef|Manta Reef|Manta rays, reef sharks and clouds of small fish around a coral pinnacle
Mangrove|Mangrove|Archerfish, silver moonies, young snappers and a barracuda among mangrove roots
FloodedForest|Flooded Forest|Discus, angelfish, cardinal tetras and an arowana among drowned Amazon trees
Seamount|Seamount|Hammerhead sharks and a tornado of jacks over black volcanic rock
Cenote|Cenote|Cichlids, tetras and a tarpon in a sunbeam inside a flooded cavern
GardenEels|Garden Eels|Hundreds of garden eels swaying on a white sand slope, with a ray and goatfish
UnderIce|Under the Ice|Arctic char and cod below glowing sea ice, with an aurora at night
CichlidLake|Cichlid Lake|Brightly coloured cichlids among the boulders of Lake Malawi
SeagrassMeadow|Seagrass Meadow|Seahorses, pipefish, wrasse and a grazing turtle in sunlit seagrass
SunkenCity|Sunken City|Bream, wrasse, a grouper and a moray eel among drowned marble columns
CoralWall|Coral Wall|Anthias, lionfish and a humphead wrasse along a sheer reef wall
Jetty|Jetty|Seadragons, old wives and scad under an old timber jetty"

while IFS='|' read -r file name about; do
    if [ ! -x "$top/$file" ]; then
        echo "$top/$file is missing. Build it with: make -C \"$top/source\"" >&2
        exit 1
    fi
done <<< "$scenes"

mkdir -p "$dest" "$themes" "$config/autostart" "$data/applications"

# Copy beside the old files and rename, so a scene that is running keeps going.
put() {
    cp "$1" "$2.new"
    chmod 755 "$2.new"
    mv -f "$2.new" "$2"
}
while IFS='|' read -r file name about; do
    put "$top/$file" "$dest/$file"
done <<< "$scenes"
put "$here/fish-screensaver" "$dest/fish-screensaver"

# Cinnamon: the helper that shows the fish, started at login.
cat > "$config/autostart/fish-screensaver.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Fish Screensaver
Comment=Shows fish when the Cinnamon screensaver starts
Exec="$dest/fish-screensaver" daemon
OnlyShowIn=X-Cinnamon;
NoDisplay=true
X-GNOME-Autostart-enabled=true
EOF

cat > "$data/applications/fish-screensaver-settings.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Fish Screensaver
Comment=Choose the fish scene shown by the screensaver
Exec="$dest/fish-screensaver" settings
Icon=preferences-desktop-screensaver
Categories=Settings;DesktopSettings;
OnlyShowIn=X-Cinnamon;
EOF

# MATE and Xfce: screensaver themes. Both run the theme with
# XSCREENSAVER_WINDOW naming the window to draw in.
while IFS='|' read -r file name about; do
    lower=$(echo "$file" | tr '[:upper:]' '[:lower:]')
    cat > "$themes/fish-$lower.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=$name
Comment=$about
Exec="$dest/$file" --root --clock
TryExec=$dest/$file
StartupNotify=false
Terminal=false
Categories=Screensaver;
OnlyShowIn=MATE;XFCE;
EOF
done <<< "$scenes"

# xscreensaver: add the scenes to the top of the list, replacing earlier copies.
if [ -f "$HOME/.xscreensaver" ]; then
    cp "$HOME/.xscreensaver" "$HOME/.xscreensaver.before-fish"
    FISH_DEST="$dest" FISH_SCENES="$scenes" python3 - "$HOME/.xscreensaver" <<'EOF'
import os, sys
path, dest = sys.argv[1], os.environ['FISH_DEST']
lines = [l for l in open(path).read().split('\n') if dest + '/' not in l]
entries = []
for scene in os.environ['FISH_SCENES'].split('\n'):
    file, name, _ = scene.split('|')
    entries.append('  "%s"  %s/%s --root --clock  \\n\\' % (name, dest, file))
for i, line in enumerate(lines):
    if line.startswith('programs:'):
        lines[i+1:i+1] = entries
        break
else:
    sys.exit('No programs list in ' + path)
with open(path + '.new', 'w') as f:
    f.write('\n'.join(lines))
os.replace(path + '.new', path)
EOF
    xscreensaver_note="Added to the xscreensaver list (the old file is ~/.xscreensaver.before-fish)."
elif command -v xscreensaver >/dev/null; then
    xscreensaver_note="Open xscreensaver-settings once, close it, then run this again to add the scenes."
else
    xscreensaver_note=""
fi

# Start the Cinnamon helper now rather than at the next login.
if [ "${XDG_CURRENT_DESKTOP:-}" = X-Cinnamon ] && [ -n "${DISPLAY:-}" ]; then
    pkill -f -- "$dest/fish-screensaver daemon" 2>/dev/null || true
    setsid "$dest/fish-screensaver" daemon </dev/null >/dev/null 2>&1 &
fi

echo "Installed in $dest."
case "${XDG_CURRENT_DESKTOP:-}" in
X-Cinnamon)
    echo "The fish will appear whenever the Cinnamon screensaver starts."
    echo "Choose the scene with Fish Screensaver in the menu. Set the delay and locking"
    echo "in System Settings > Screensaver." ;;
MATE|XFCE)
    echo "Choose a scene in Screensaver Preferences." ;;
esac
[ -z "$xscreensaver_note" ] || echo "$xscreensaver_note"
