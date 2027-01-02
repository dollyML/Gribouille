#!/bin/bash
# Essaie dans Wine deux compagnons ensemble : l'un invite l'autre depuis son menu, ils jouent, et on en attrape un au milieu.
#   companion/tests/smoke_duo.sh build/store/app Kiro.gribouille Bambou.gribouille [dossier des captures]
set -u
app=$(realpath "$1")/Gribouille.exe
first=$(realpath "$2") second=$(realpath "$3")
shots=${4:-$(mktemp -d)}
one=$(basename "$first" .gribouille) two=$(basename "$second" .gribouille)
. "$(dirname "$0")/wine.sh"

start "$app" "$first"
sleep 6
press 860 450 # « Non »
sleep 1; menu; shot 1-menu-seul
press 790 392; sleep 1; shot 2-jouer-seul
click 748 193; sleep 1; shot 3-sans-copain
xdotool key Escape; sleep 1
start "$app" "$second"
sleep 6; press 800 450 # « Non »
sleep 1; shot 3-repondu; menu; shot 4-menu-deux
press 860 194; sleep 1; shot 5-page-copain
press 860 235 # « Musique »
for i in 1 2 3 4 5 6 7 8; do sleep 1; shot "6-ensemble-$i"; done
sleep 18; menu; press 940 450 # « Au revoir »
sleep 4; w reg query "HKCU\Software\Gribouille" /s > "$shots/registre.txt"
check "la danse finie, ils sont un peu plus amis" 'w reg query "HKCU\Software\Gribouille" /s | grep -q "j=[0-9]*,15;"'
check "celui qui reste n'attend plus l'autre" '[ "$(seated "$one")$(seated "$two")" = 01 ]'
echo "captures : $shots"
exit "$failures"
