#!/bin/sh
# Writes the settings file for Moonlight HA on George's monitor: the Vibepollo address and token,
# the status link, the stream quality and the games to show. $1 is the list of games, one per line, in base64.
# ADB can only send files from the media folder, so the file is only there while it's being sent.
umask 077
OUT=/media/.monitor/vibepollo.ini
WEBHOOK=$(sed -n 's/^georges_moonlight_webhook: *"\{0,1\}\([a-z0-9_]*\)"\{0,1\} *$/\1/p' /config/secrets.yaml)
mkdir -p /media/.monitor || exit 1
{
    grep -E '^ *(url|token|default) *=' /config/.ssh/vibepollo.ini || exit 1
    [ -n "$WEBHOOK" ] && echo "report_url=http://192.168.1.133:8123/api/webhook/$WEBHOOK"
    echo "resolution=3840x2160"
    echo "fps=60"
    echo "bitrate_kbps=60000"
    echo "game_list=1"
    [ -n "$1" ] && printf '%s' "$1" | base64 -d | sed -n 's/^\(..*\)$/game=\1/p'
    true
} > "$OUT"
grep -q '^ *token *=' "$OUT"
