#!/bin/bash
set -euo pipefail
cache=$1
work=$2
deb="$cache/inter.deb"
if [[ ! -s $deb ]]; then
    curl -fLsS --retry 2 https://deb.debian.org/debian/pool/main/f/fonts-inter/fonts-inter_4.1+ds-1_all.deb -o "$deb.tmp"
    mv "$deb.tmp" "$deb"
fi
echo "a4dbb3dc2f8b012a881cd2be5b39e14b779a69dc9c1688eb15a8ea13f33fcb96  $deb" | sha256sum -c
dpkg-deb -x "$deb" "$work/inter"
fonts="$work/root/usr/local/share/fonts/inter"
mkdir -p "$fonts"
cp "$work/inter/usr/share/fonts/opentype/inter/"Inter-{Regular,Medium,SemiBold,Bold,Italic}.otf "$fonts/"
cp "$work/inter/usr/share/doc/fonts-inter/copyright" "$fonts/COPYRIGHT"
