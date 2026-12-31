#!/bin/bash
# Essaie un vrai compagnon .exe dans Wine, avec de vrais clics de souris.
#   companion/tests/smoke.sh Kiro.exe [dossier des captures]
set -u
exe=$(realpath "$1")
shots=${2:-$(mktemp -d)}
name=$(basename "$exe" .exe)
. "$(dirname "$0")/wine.sh"

start "$exe"
sleep 6; shot 1-question
check "il s'affiche" '[ "$(seated "$name")" = 1 ]'
click 875 373 # entre les deux boutons : rien ne doit se passer
click 820 373 # « Non »
shot 2-non
check "« Non » ne l'ajoute pas au démarrage" '! autostart >/dev/null'
click 922 540; shot 3-fache
sleep 2; caress; sleep 1; shot 4-caresse
w "$exe"; sleep 1; shot 5-resalut
check "l'ouvrir deux fois n'en crée qu'un" '[ "$(seated "$name")" = 1 ]'
sleep 2; click 922 540 3; shot 6-menu
click 910 344; shot 7-demarrage
check "la case l'ajoute au démarrage" 'autostart >/dev/null'
click 910 344
check "la même case l'en retire" '! autostart >/dev/null'
xdotool mousemove 400 100; sleep 0.2
click 922 540 3
click 875 287; sleep 3
shot 8-parti
check "« Au revoir » le fait partir" '[ "$(seated "$name")" = 0 ]'
echo "captures : $shots"
exit $failures
