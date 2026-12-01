#!/bin/bash
# One-off per TV, run by Dave in the HA Terminal:  bash /config/scripts/tv-key-setup.sh living_room   (or office)
# Before running: on the TV open the Developer Mode app and turn ON "Key Server". Note the passphrase it shows.
# This downloads the TV's Developer Mode key and removes its passphrase (you type it - nobody else sees it),
# so Home Assistant can install apps on that TV without asking. Turn Key Server off again afterwards.
set -euo pipefail
TV="${1:?living_room or office}"
case "$TV" in
  living_room) IP=192.168.1.227 ;;
  office)      IP=192.168.1.200 ;;
  *)           IP="$TV" ;;
esac
KEY="/config/.ssh/lgtv_${TV//./_}"
mkdir -p /config/.ssh && chmod 700 /config/.ssh
curl -fsS -o "$KEY" "http://$IP:9991/webos_rsa" || { echo "Couldn't reach the key server on $IP:9991 - is Key Server ON in the Developer Mode app?"; exit 1; }
chmod 600 "$KEY"
echo "Type the passphrase shown in the TV's Developer Mode app, then press Enter twice for no new passphrase:"
ssh-keygen -p -f "$KEY" -N ""
echo "Testing..."
ssh -i "$KEY" -p 9922 -o StrictHostKeyChecking=accept-new -o UserKnownHostsFile=/config/.ssh/known_hosts_lgtv \
    -o HostKeyAlgorithms=+ssh-rsa -o PubkeyAcceptedAlgorithms=+ssh-rsa "prisoner@$IP" "echo connected to \$(hostname 2>/dev/null || echo TV)"
echo "Done. You can turn Key Server off on the TV now."
