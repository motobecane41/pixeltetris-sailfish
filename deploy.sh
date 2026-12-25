#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
PHONE=${PHONE:-$(head -n 1 .phone 2>/dev/null || true)}
: "${PHONE:?Définir PHONE ou écrire l’adresse du téléphone dans .phone}"

sfdk -c target=SailfishOS-5.1.0.11-aarch64 build
rpm=
for file in RPMS/pixeltetris-[0-9]*.aarch64.rpm; do
    if [[ -f $file && ( -z $rpm || $file -nt $rpm ) ]]; then
        rpm=$file
    fi
done
: "${rpm:?RPM PixelTetris introuvable}"

scp "$rpm" "root@$PHONE:/root/"
ssh "root@$PHONE" "killall pixeltetris 2>/dev/null || true
    sleep 1
    pkcon -y install-local '/root/${rpm##*/}' && rpm -q pixeltetris"
ssh "defaultuser@$PHONE" 'gio launch /usr/share/applications/pixeltetris.desktop </dev/null >/dev/null 2>&1 || exit 1
    sleep 3
    pidof pixeltetris'
