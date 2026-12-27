#!/bin/sh
# Fetches the newest Moonlight HA and Momiji APKs into /config/www/android-apps.
# Prints the versions held as JSON. Only downloads when there's a newer version.
DIR=/config/www/android-apps
UA="home-assistant-android-apps"
mkdir -p "$DIR" || exit 1

fetch() { # app, version, url
    if [ -s "$DIR/$1.apk" ] && [ "$(cat "$DIR/$1.version" 2>/dev/null)" = "$2" ]; then
        return 0
    fi
    curl -fsSL -A "$UA" -m 45 -o "$DIR/$1.part" "$3" || { rm -f "$DIR/$1.part"; return 1; }
    # An APK is a zip file, so it starts with PK
    [ "$(head -c 2 "$DIR/$1.part")" = "PK" ] || { rm -f "$DIR/$1.part"; return 1; }
    mv "$DIR/$1.part" "$DIR/$1.apk" && printf '%s' "$2" > "$DIR/$1.version"
}

REPO=https://github.com/davey1343/moonlight-android/releases
TAG=$(curl -fsS -A "$UA" -m 10 -o /dev/null -w '%{redirect_url}' "$REPO/latest" | sed -n 's#.*/releases/tag/\(ha-[0-9][0-9]*\)$#\1#p')
[ -n "$TAG" ] && fetch moonlight "$TAG" "$REPO/download/$TAG/moonlight-ha.apk"

PKG=io.github.yazanj082.momiji
CODE=$(curl -fsS -A "$UA" -m 10 "https://f-droid.org/api/v1/packages/$PKG" | sed -n 's/.*"suggestedVersionCode": *\([0-9][0-9]*\).*/\1/p')
[ -n "$CODE" ] && fetch momiji "$CODE" "https://f-droid.org/repo/${PKG}_$CODE.apk"

printf '{"moonlight":"%s","momiji":"%s"}\n' "$(cat "$DIR/moonlight.version" 2>/dev/null)" "$(cat "$DIR/momiji.version" 2>/dev/null)"
