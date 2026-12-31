#!/bin/bash
# Essaie un vrai compagnon dans Wine, avec de vrais clics de souris.
#   companion/tests/smoke.sh compagnon.exe [dossier des captures]
# Il faut : wine, xvfb, xdotool, imagemagick.
set -u
exe=$(realpath "$1")
shots=${2:-$(mktemp -d)}
mkdir -p "$shots"
prefix=$(mktemp -d)
export DISPLAY=:78
w() { env -i HOME="$HOME" PATH=/usr/bin:/bin DISPLAY=$DISPLAY WINEPREFIX="$prefix" WINEDEBUG=-all timeout 90 wine "$@" 2>/dev/null; }
Xvfb $DISPLAY -screen 0 1000x600x24 >/dev/null 2>&1 &
xvfb=$!
trap 'env -i WINEPREFIX="$prefix" /usr/bin/wineserver -k 2>/dev/null; kill $xvfb; rm -rf "$prefix"' EXIT

failures=0
check() { if eval "$2"; then echo "ok    $1"; else echo "RATÉ  $1"; failures=$((failures + 1)); fi; }
shot() { import -window root "$shots/$1.png"; }
click() { xdotool mousemove "$1" "$2"; sleep 0.2; xdotool click "${3:-1}"; sleep 0.5; }
running() { pgrep -f "Z:.*$(basename "$exe")|^$exe" >/dev/null; }
autostart() { w reg query 'HKCU\Software\Microsoft\Windows\CurrentVersion\Run' | grep -q Gribouille; }

w wineboot -i
w reg add 'HKCU\Software\Wine\Explorer' /v Desktop /d shell /f >/dev/null
w reg add 'HKCU\Software\Wine\Explorer\Desktops' /v shell /d 1000x600 /f >/dev/null
w reg add 'HKCU\Control Panel\Colors' /v Background /d '40 90 150' /f >/dev/null
env -i HOME="$HOME" PATH=/usr/bin:/bin DISPLAY=$DISPLAY WINEPREFIX="$prefix" WINEDEBUG=-all wine "$exe" 2>/dev/null &
pet=$!
sleep 6
shot 1-question
check "il s'affiche" 'xdotool search --name "Gribouille" >/dev/null'
click 875 373 # entre les deux boutons : rien ne doit se passer
click 820 373 # « Non »
shot 2-non
check "« Non » ne l'ajoute pas au démarrage" '! autostart'
click 922 540; shot 3-fache
w "$exe" & sleep 2
check "l'ouvrir deux fois n'en crée qu'un" '[ "$(xdotool search --class "$(basename "$exe")" | xargs -rn1 xdotool getwindowname | grep -vc "Gribouille\|IME\|^$")" -le 1 ]'
click 922 540 3; shot 4-menu
click 910 380; shot 5-demarrage
check "la case l'ajoute au démarrage" autostart
click 910 380
check "la même case l'en retire" '! autostart'
xdotool mousemove 400 100; sleep 0.2
click 922 540 3
click 875 325; sleep 3
shot 6-parti
check "« Au revoir » ferme le programme" '! kill -0 $pet 2>/dev/null'
echo "captures : $shots"
exit $failures
