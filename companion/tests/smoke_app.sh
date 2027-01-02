#!/bin/bash
# Essaie l'application du Store dans Wine, avec deux fichiers faits par le site.
#   companion/tests/smoke_app.sh build/store/app Kiro.gribouille Bambou.gribouille [dossier des captures]
# Ce que Wine ne sait pas faire (le paquet, la tâche de démarrage) est essayé sur un vrai Windows : store/essai.ps1.
set -u
app=$(realpath "$1")/Gribouille.exe
wakeup=$(realpath "$1")/GribouilleReveil.exe
first=$(realpath "$2") second=$(realpath "$3")
shots=${4:-$(mktemp -d)}
one=$(basename "$first" .gribouille) two=$(basename "$second" .gribouille)
. "$(dirname "$0")/wine.sh"
kept() { find "$prefix/drive_c/users" -path '*Local/Gribouille/*.gribouille' | wc -l; }

w "$wakeup"
check "au démarrage de Windows, sans compagnon, rien ne s'affiche" '[ "$(seated Gribouille)" = 0 ]'
# L'application vient d'être mise à jour : elle avait rangé un compagnon de la première génération, qui revenait avec Windows.
home=$(dirname "$(find "$prefix/drive_c/users" -path '*AppData/Local' -type d | grep -v Public | head -1)/x")
mkdir -p "$home/Gribouille"
python3 - "$home/Gribouille/ancien.gribouille" <<'PY'
import struct, sys, zlib
text = b"id=ancien\nname=Ancien\ncell=10,10,1\nsleep=1,1"
entry = struct.pack("<HI", 8, len(text)) + b"manifest" + text
open(sys.argv[1], "wb").write(entry + struct.pack("<II", len(entry), zlib.crc32(entry)) + b"GRIBOUI1")
PY
w reg add 'HKCU\Software\Gribouille' /v Last /d ancien /f >/dev/null
start "$app" "$home/Gribouille/ancien.gribouille"
for i in $(seq 15); do xdotool search --onlyvisible --name "^Gribouille$" >/dev/null && break; sleep 1; done; sleep 1; shot 0-ancien-fichier
check "un compagnon de la première génération donne un message" 'xdotool search --onlyvisible --name "^Gribouille$" >/dev/null && [ "$(seated Gribouille)" = 0 ]'
env -i WINEPREFIX="$prefix" /usr/bin/wineserver -k; sleep 1
start "$app"
sleep 5; shot 1-mascotte
check "gardé d'avant la mise à jour, il laisse la place à la mascotte" '[ "$(seated Gribouille)" = 1 ]'
check "ouverte seule, l'application montre la mascotte" '[ "$(seated Gribouille)" = 1 ]'
cp "$first" "$prefix/essai.gribouille"
start "$app" "$prefix/essai.gribouille"
sleep 7; shot 2-premier
check "le premier compagnon prend la place de la mascotte" '[ "$(seated Gribouille)$(seated "$one")" = 01 ]'
rm "$prefix/essai.gribouille"
press 930 450 # « Oui »
check "« Oui » le fait revenir avec Windows, depuis la copie rangée" 'autostart | grep -q "Local.*gribouille"'
start "$app" "$second"
sleep 5; shot 3-deux
check "un deuxième s'assoit à côté" '[ "$(seated "$one")$(seated "$two")" = 11 ]'
check "l'étagère garde les deux" '[ "$(kept)" = 2 ]'
env -i WINEPREFIX="$prefix" /usr/bin/wineserver -k; sleep 1
start "$wakeup"
sleep 5; shot 4-reveil
check "au démarrage, seul celui qui a dit oui revient, même sans le fichier téléchargé" '[ "$(seated "$one")$(seated "$two")" = 10 ]'
start "$app"
sleep 5; shot 5-menu-demarrer
check "le menu Démarrer remontre aussi le dernier ouvert" '[ "$(seated "$one")$(seated "$two")" = 11 ]'
env -i WINEPREFIX="$prefix" /usr/bin/wineserver -k; sleep 1
start "$app"
sleep 6; shot 6-ensemble
check "ouverts au même instant, les deux s'assoient côte à côte" '[ "$(seated "$one")$(seated "$two")$(spots "$one|$two")" = 112 ]'
head -c "$(($(stat -c %s "$second") / 2))" "$second" > "$prefix/coupe.gribouille"
start "$app" "$prefix/coupe.gribouille"
sleep 3; shot 7-abime
check "un fichier coupé donne un message" 'xdotool search --onlyvisible --name "^Gribouille$" >/dev/null'
echo "captures : $shots"
exit $failures
