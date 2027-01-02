#!/bin/bash
# Essaie dans Wine ses services : la veille, rester éveillé, et fermer poliment une application trouvée par sa loupe.
#   companion/tests/smoke_help.sh Kiro.exe [dossier des captures]
set -u
exe=$(realpath "$1")
shots=${2:-$(mktemp -d)}
. "$(dirname "$0")/wine.sh"
bubbles() { xdotool search --onlyvisible --name '^Gribouille$' 2>/dev/null | wc -l; }
notes() { xdotool search --onlyvisible --name 'note.txt' 2>/dev/null | wc -l; }
place() { xdotool search --onlyvisible --name "^$1" getwindowgeometry --shell 2>/dev/null | sed -n 's/^\(X\|Y\|WIDTH\|HEIGHT\)=//p' | tr '\n' ' '; }
# Le Bloc-notes de Wine habite le dossier de Windows, où il ne regarde pas : en voici deux qui habitent ailleurs.
mkdir -p "$prefix/drive_c/essai/cahier" "$prefix/drive_c/essai/carnet"
cp "$prefix/drive_c/windows/system32/notepad.exe" "$prefix/drive_c/essai/cahier/Cahier.exe"
cp "$prefix/drive_c/windows/system32/notepad.exe" "$prefix/drive_c/essai/carnet/Carnet.exe"
printf 'avant' > "$prefix/drive_c/note.txt"; printf 'avant' > "$prefix/drive_c/liste.txt"
start "$exe"; sleep 6; press 820 450

help() { menu; press 919 232; sleep 0.3; }
start 'C:\essai\cahier\Cahier.exe' 'C:\note.txt'; sleep 2; start 'C:\essai\carnet\Carnet.exe' 'C:\liste.txt'; sleep 2
shot 1-avant; before="$(place note.txt)/$(place liste.txt)"
help; shot 2-ton-pc
press 860 410; shot 3-fenetres
press 765 372; sleep 0.25; shot 4-glisse; sleep 2; shot 5-rangees
check "deux fenêtres se rangent côte à côte" '[ "$(place note.txt)/$(place liste.txt)" != "$before" ]'
help; press 860 410; shot 6-comme-avant; press 860 410; sleep 2; echo "      $before puis $(place note.txt)/$(place liste.txt)"
check "« Comme avant » les remet où elles étaient" '[ "$(place note.txt)/$(place liste.txt)" = "$before" ]'

help; press 860 290; sleep 0.5; shot 7-scan
press 860 280; shot 8-application
press 784 450; sleep 1.5; shot 9-fermee
check "fermer une application la ferme vraiment" '[ "$(place note.txt | wc -w)$(place liste.txt | wc -w)" != 44 ]'

help; press 919 350; shot 10-veiller; press 860 410; sleep 0.5; shot 11-veille
help; shot 12-allume; press 784 350; shot 13-dormir; press 784 372; sleep 0.5; shot 14-dodo
help; press 784 350; shot 15-reste
check "il est toujours là" '[ "$(seated "$(basename "$exe" .exe)")" = 1 ]'
echo "captures : $shots"
exit $failures
