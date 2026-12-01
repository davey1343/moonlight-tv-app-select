#!/bin/bash
# Install a webOS app (.ipk) on one of Dave's LG TVs over Developer Mode SSH (port 9922, user prisoner).
# Same method as LG's ares-install: copy the ipk to /media/developer/temp, then ask the TV's app installer.
#
#   tv-install.sh <living_room|office|IP> <ipk file or http(s) URL> [app id to launch afterwards]
#
# Keys: /config/.ssh/lgtv_<name> (unencrypted copy of the TV's Developer Mode key, made by tv-key-setup.sh).
set -euo pipefail
TV="${1:?tv: living_room, office or an IP}"
SRC="${2:?ipk file or URL}"
LAUNCH="${3:-}"
case "$TV" in
  living_room) IP=192.168.1.227; KEY=/config/.ssh/lgtv_living_room ;;   # USB Ethernet adapter
  office)      IP=192.168.1.200; KEY=/config/.ssh/lgtv_office ;;
  *)           IP="$TV"; KEY="/config/.ssh/lgtv_${TV//./_}" ;;
esac
[ -f "$KEY" ] || { echo "No key $KEY - run tv-key-setup.sh $TV first"; exit 2; }
COMMON=(-i "$KEY" -o StrictHostKeyChecking=accept-new -o UserKnownHostsFile=/config/.ssh/known_hosts_lgtv
        -o HostKeyAlgorithms=+ssh-rsa -o PubkeyAcceptedAlgorithms=+ssh-rsa -o ConnectTimeout=8)
SSHO=(-p 9922 "${COMMON[@]}")
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
if [[ "$SRC" == http* ]]; then
  curl -fsSL -o "$TMP/app.ipk" "$SRC"
  case "$(head -c 2 "$TMP/app.ipk")" in PK) (cd "$TMP" && unzip -q -o app.ipk && mv "$(ls *.ipk | grep -v '^app.ipk$' | head -1)" app.ipk) ;; esac
  IPK="$TMP/app.ipk"
else
  IPK="$SRC"
fi
NAME="claude_$(date +%s).ipk"
echo "Copying $(du -h "$IPK" | cut -f1) to $TV ($IP)..."
# webOS runs dropbear (no SFTP), so use the legacy scp protocol (-O)
scp -O -P 9922 "${COMMON[@]}" "$IPK" "prisoner@$IP:/media/developer/temp/$NAME"
echo "Installing..."
OUT=$(ssh "${SSHO[@]}" "prisoner@$IP" "timeout 180 luna-send-pub -i -f luna://com.webos.appInstallService/dev/install '{\"id\":\"com.ares.defaultName\",\"ipkUrl\":\"/media/developer/temp/$NAME\",\"subscribe\":true}' | while read -r l; do echo \"\$l\"; case \"\$l\" in *installed*|*failed*|*FAILED*) break;; esac; done; rm -f /media/developer/temp/$NAME" 2>&1 || true)
if echo "$OUT" | grep -q '"installed"\|"state" *: *"installed"'; then
  echo "Installed OK on $TV"
else
  echo "$OUT" | tail -15
  echo "Install did NOT confirm - see output above"; exit 1
fi
if [ -n "$LAUNCH" ]; then
  ssh "${SSHO[@]}" "prisoner@$IP" "luna-send-pub -n 1 luna://com.webos.applicationManager/launch '{\"id\":\"$LAUNCH\"}'" >/dev/null 2>&1 && echo "Launched $LAUNCH"
fi
