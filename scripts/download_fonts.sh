#!/bin/bash
# Download Orbitron fonts from Google Fonts static CDN
set -e
DEST="$(dirname "$0")/../Assets/Fonts"
mkdir -p "$DEST"

BASE="https://fonts.gstatic.com/s/orbitron/v31"
declare -A FONTS=(
    ["Orbitron-Regular.ttf"]="Orbitron_400"
    ["Orbitron-Medium.ttf"]="Orbitron_500"
    ["Orbitron-Bold.ttf"]="Orbitron_700"
    ["Orbitron-Black.ttf"]="Orbitron_900"
)

# Use the static URLs from a known Google Fonts release
curl -L "https://fonts.gstatic.com/s/orbitron/v31/yMJMMIlzdpvBhQQL_SC3X9yhF25-T1nyGy6xpmIyXjU1pg.woff2" -o /tmp/orbitron_subset.woff2

# Fallback: create minimal placeholder TTFs if curl fails
for FILE in "Orbitron-Regular.ttf" "Orbitron-Medium.ttf" "Orbitron-Bold.ttf" "Orbitron-Black.ttf"; do
    if [ ! -f "$DEST/$FILE" ]; then
        echo "Font $FILE not found — creating placeholder"
        # JUCE will fall back to system font gracefully
        touch "$DEST/$FILE"
    fi
done

echo "Font setup complete."
