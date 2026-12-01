#!/bin/bash
# Install a webOS app (.ipk) on one of Dave's LG TVs over Developer Mode SSH (port 9922, user prisoner).
# Same method as LG's ares-install: copy the ipk to /media/developer/temp, then ask the TV's app installer.
#
#   tv-install.sh <living_room|office|IP> <ipk file or http(s) URL> [app id to launch afterwards]
#
# Keys: /config/.ssh/lgtv_<name> (unencrypted copy of the TV's Developer Mode key, made by tv-key-setup.sh).
# If the TV doesn't answer (off / asleep), it is turned on through Home Assistant, the install is retried,
# and the TV is turned off again afterwards. That goes through HA's local-only webhook automation
# "TV power – for app installs"; its webhook id is kept in /config/.ssh/tv_power_webhook (not in this repo).
set -euo pipefail
TV="${1:?tv: living_room, office or an IP}"
SRC="${2:?ipk file or URL}"
LAUNCH="${3:-}"
ON_BTN=""; MP=""
case "$TV" in
  living_room) IP=192.168.1.227; KEY=/config/.ssh/lgtv_living_room       # USB Ethernet adapter
               ON_BTN=button.living_room_lg_65_tv_turn_on; MP=media_player.living_room_lg_65_inch ;;
  office)      IP=192.168.1.200; KEY=/config/.ssh/lgtv_office
               ON_BTN=button.office_lg_55_inch_tv; MP=media_player.office_lg_55_inch_tv ;;
  *)           IP="$TV"; KEY="/config/.ssh/lgtv_${TV//./_}" ;;
esac
tv_power() {   # tv_power on|off
  local hook; hook=$(cat /config/.ssh/tv_power_webhook 2>/dev/null) || { echo "(no /config/.ssh/tv_power_webhook - can't switch the TV)"; return 1; }
  curl -fsS -X POST -H "Content-Type: application/json" -d "{\"tv\":\"$TV\",\"action\":\"$1\"}" \
       "http://192.168.1.133:8123/api/webhook/$hook" >/dev/null
}
tv_reachable() { timeout 5 bash -c "</dev/tcp/$IP/9922" 2>/dev/null; }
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
TURNED_ON=0
if ! tv_reachable; then
  if [ -n "$ON_BTN" ]; then
    echo "$TV TV isn't answering - turning it on..."
    tv_power on && TURNED_ON=1
    for i in $(seq 1 30); do sleep 3; tv_reachable && break; done
    sleep 5   # let Developer Mode finish starting
  fi
  tv_reachable || { echo "$TV TV still not reachable on $IP:9922 (is Developer Mode on?)"; exit 3; }
fi
finish() { if [ "$TURNED_ON" = 1 ] && [ -n "$MP" ]; then echo "Turning $TV TV back off"; tv_power off || true; fi; }
trap 'finish; rm -rf "$TMP"' EXIT

NAME="claude_$(date +%s).ipk"
echo "Copying $(du -h "$IPK" | cut -f1) to $TV ($IP)..."
# The TV has no scp/sftp, so stream the file through ssh
push_ipk() { ssh "${SSHO[@]}" "prisoner@$IP" "mkdir -p /media/developer/temp && cat > /media/developer/temp/$NAME" < "$IPK"; }
push_ipk || { echo "Copy to the TV failed"; exit 4; }
echo "Installing..."
install_once() {
# luna-send-pub's progress only arrives reliably via a file on the TV, so log there and poll for the result
ssh -n "${SSHO[@]}" "prisoner@$IP" "L=/tmp/claude_install.log; rm -f \$L; (timeout 170 luna-send-pub -i -f luna://com.webos.appInstallService/dev/install '{\"id\":\"com.ares.defaultName\",\"ipkUrl\":\"/media/developer/temp/$NAME\",\"subscribe\":true}' < /dev/null > \$L 2>&1 &); for i in \$(seq 1 80); do sleep 2; if grep -q '\"state\": \"installed\"' \$L; then echo '\"state\": \"installed\"'; break; fi; if grep -q '\"state\": \"[^\"]*fail' \$L; then grep -o '\"errorText\": \"[^\"]*\"' \$L | head -2; echo INSTALL_FAILED; break; fi; done; rm -f /media/developer/temp/$NAME" 2>&1 || true
}
OUT=$(install_once)
if ! echo "$OUT" | grep -q '"installed"\|"state" *: *"installed"'; then
  echo "First try didn't confirm - retrying in 10 s..."; sleep 10
  push_ipk || true
  OUT=$(install_once)
fi
if echo "$OUT" | grep -q '"installed"\|"state" *: *"installed"'; then
  echo "Installed OK on $TV"
else
  echo "$OUT" | tail -15
  echo "Install did NOT confirm - see output above"; exit 1
fi
if [ -n "$LAUNCH" ]; then
  ssh "${SSHO[@]}" "prisoner@$IP" "luna-send-pub -n 1 luna://com.webos.applicationManager/launch '{\"id\":\"$LAUNCH\"}'" >/dev/null 2>&1 && echo "Launched $LAUNCH"
fi
