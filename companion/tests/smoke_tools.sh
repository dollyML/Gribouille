#!/bin/bash
# Essaie dans Wine ses outils de tous les jours : la pipette, le clavier qu'on nettoie, ta journée, le micro.
#   companion/tests/smoke_tools.sh Kiro.exe [dossier des captures]
set -u
exe=$(realpath "$1")
shots=${2:-$(mktemp -d)}
. "$(dirname "$0")/wine.sh"
data="$prefix/drive_c/users/$(whoami)/AppData/Local/Gribouille"
mkdir -p "$prefix/drive_c/essai"; cp "$prefix/drive_c/windows/system32/notepad.exe" "$prefix/drive_c/essai/Cahier.exe"
printf '' > "$prefix/drive_c/note.txt"
start "$exe"; sleep 6; press 820 450
help() { menu; press 919 232; sleep 0.3; }
tools() { help; press 919 409; sleep 0.3; }
help; shot 1-ton-pc; press 784 409; sleep 0.5; shot 2-micro; sleep 3
tools; shot 3-outils
color() { convert "$1" -crop "1x1+$2+$3" -depth 8 txt:- | grep -o '#[0-9A-F]\{6\}' | head -1; }
pick() { xdotool search --onlyvisible --class pipette; }
press 774 370; sleep 0.5; xdotool mousemove 300 200; sleep 0.6; shot 4-pipette
xdotool click 1; sleep 1; shot 5-couleur
clean timeout 20 wine C:\\essai\\Cahier.exe 'C:\note.txt' & sleep 3; xdotool mousemove 300 300 click 1; sleep 0.5; xdotool key ctrl+v; sleep 0.5; xdotool key ctrl+s; sleep 1
check "la pipette copie la couleur choisie" 'grep -q "$(color "$shots/3-outils.png" 300 200)" "$prefix/drive_c/note.txt"'
tools; press 860 370; shot 6-nettoyer; press 860 409; sleep 1; shot 7-bloque
xdotool type 'rien'; sleep 0.5; press 860 450; sleep 0.5; shot 8-debloque; xdotool mousemove 300 300 click 1; sleep 0.3; xdotool type 'oui'; sleep 0.5; xdotool key ctrl+s; sleep 1; cat "$prefix/drive_c/note.txt"; echo
check "le clavier bloqué n'écrit rien, puis il remarche" 'grep -q oui "$prefix/drive_c/note.txt" && ! grep -q rien "$prefix/drive_c/note.txt"'
sleep 2; tools; press 945 370; shot 9-journee; press 860 409; sleep 0.5; shot 10-compte; xdotool key Escape; sleep 0.5; xdotool mousemove 300 300 click 1; sleep 12
tools; press 945 370; shot 11-journee
echo "captures : $shots"
exit $failures
