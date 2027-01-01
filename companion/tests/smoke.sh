#!/bin/bash
# Essaie un vrai compagnon .exe dans Wine, avec de vrais clics de souris.
#   companion/tests/smoke.sh Kiro.exe [dossier des captures]
set -u
exe=$(realpath "$1")
shots=${2:-$(mktemp -d)}
name=$(basename "$exe" .exe)
. "$(dirname "$0")/wine.sh"
key='HKCU\Software\Gribouille'
setting() { w reg query "$key" /v "$1" | grep -o '0x[0-9a-f]*'; }
friendship() { w reg query "$key" /s /v Memory | grep -o 'f=[0-9]*' | cut -c3-; }

start "$exe"
sleep 6; shot 1-question
check "il s'affiche" '[ "$(seated "$name")" = 1 ]'
press 875 420 # au-dessus des boutons : rien ne doit se passer
press 820 450 # « Non »
shot 2-astuce
check "« Non » ne l'ajoute pas au démarrage" '! autostart >/dev/null'
click $pet_x $pet_y; shot 3-fache
sleep 2; caress; sleep 0.5; shot 4-caresse
w "$exe"; sleep 1; shot 5-resalut
check "l'ouvrir deux fois n'en crée qu'un" '[ "$(seated "$name")" = 1 ]'
sleep 2; menu; press 790 390; sleep 0.3; press 855 410; sleep 0.3; shot 5-musique
press 835 411; sleep 0.5
check "le son ne vient que si on le demande" '[ "$(setting Sound)" = 0x1 ]'
press 855 318; sleep 3; shot 5-violon
check "il garde son violon" 'w reg query "$key" /s /v Memory | grep -q "i=4"'
# On écrivait : son menu refermé, le clavier revient à notre texte tout de suite, sans recliquer dedans.
printf 'avant' > "$prefix/drive_c/note.txt"
start notepad 'C:\note.txt'; sleep 2; click 300 200; xdotool key ctrl+End
menu; press 790 310; xdotool type --delay 50 ' et apres'; sleep 0.3; xdotool key ctrl+s; sleep 0.5; shot 6-clavier
check "son menu refermé, on continue d'écrire" 'grep -q "avant et apres" "$prefix/drive_c/note.txt"'
click 557 16; sleep 2
menu; shot 6-menu
press 919 311; sleep 0.3; shot 7-collations
press 760 314; sleep 2; shot 8-miam # un cookie
# « Étudier », 25 minutes : la page se ferme, et il le dit dans une petite bulle.
talking() { local WIDTH=999; eval "$(xdotool search --onlyvisible --name '^Gribouille$' getwindowgeometry --shell 2>/dev/null)"; [ "$WIDTH" -lt 200 ]; }
sleep 3; menu; press 790 450; press 919 232; press 855 409; sleep 0.3; shot 9-etudier
check "on étudie ensemble : il s'y met tout de suite" talking
sleep 3; menu; press 790 450; sleep 0.3; shot 9-plus
press 855 370; sleep 0.3; shot 9-reglages # avec ou sans la ligne de la couverture
press 800 208; shot 10-demarrage
check "la case l'ajoute au démarrage" 'autostart >/dev/null'
press 800 208
check "la même case l'en retire" '! autostart >/dev/null'
press 800 244 # sans vêtements du jour : pas de couverture à tirer, quelle que soit l'heure de l'essai
check "les vêtements du jour s'éteignent" '[ "$(setting Seasonal)" = 0x0 ]'
press 910 316; shot 11-grand
check "la taille est retenue" '[ "$(setting Size)" = 0x2 ]'
press 785 316
check "petit aussi" '[ "$(setting Size)" = 0x0 ]'
xdotool key Escape; sleep 0.3
sleep 1
# Lancé, il revient tout seul à sa place. Posé doucement, il s'installe là.
place() { echo $(($(xdotool search --onlyvisible --name "^$name$" getwindowgeometry --shell | sed -n 's/^X=//p') / 2)); }
settled() { local far=$(($(place) - home)); [ ${far#-} -le 6 ]; }
home=910 # sa place en petit : il y va à pied après avoir changé de taille
for _ in $(seq 30); do settled && break; sleep 1; done
drag() { xdotool mousemove 966 556 mousedown 1; for x in $1; do xdotool mousemove "$x" "$2"; sleep "$3"; done; }
drag '940 900 850 790 720' 420 0.03; shot 12-lance
xdotool mouseup 1; sleep 0.25; shot 13-vole
for _ in $(seq 40); do sleep 1; settled && break; done; sleep 1; shot 14-rentre
check "il rentre à sa place" settled
check "lancé, il ne déménage pas" '! w reg query "$key" /s /v Offset | grep -q 0x'
drag '950 930 900 850 800 750 700 650 620 600 600 600 600 600 600 600 600' 540 0.08
xdotool mouseup 1; sleep 3; shot 15-pose
check "sa nouvelle place est retenue" 'w reg query "$key" /s /v Offset | grep -q 0x'
env -i WINEPREFIX="$prefix" /usr/bin/wineserver -k 2>/dev/null; sleep 1
start "$exe"; sleep 6; shot 16-revenu
check "il revient sans reposer la question" '[ "$(xdotool search --onlyvisible --name "^Gribouille$" | wc -l)" = 0 ]'
echo "captures : $shots"
exit $failures
