#!/bin/bash
# Essaie dans Wine ce qu'il fait avec les fichiers : sa poche, alléger, ranger et défaire, les plus gros, les doublons, la corbeille.
#   companion/tests/smoke_files.sh Kiro.exe panier.exe [dossier des captures]
set -u
exe=$(realpath "$1") basket=$(realpath "$2")
shots=${3:-$(mktemp -d)}
. "$(dirname "$0")/wine.sh"
mine="$prefix/drive_c/users/$(whoami)"
loads="$mine/Downloads" bag="$mine/AppData/Local/Gribouille/poche.txt"
rm -rf "$loads"; mkdir -p "$loads/cours"
python3 - "$loads" <<'P'
import os, sys
from PIL import Image
to = sys.argv[1]
Image.effect_noise((3000, 2000), 60).convert('RGB').save(to + '/vacances.jpg', quality=95)
same = os.urandom(3 << 20)
for name in ('gros.zip', 'cours/gros copie.zip'): open(f'{to}/{name}', 'wb').write(same)
for name in ('rapport.pdf', 'notes.docx', 'musique.mp3', 'en cours.crdownload', 'Setup.exe'): open(f'{to}/{name}', 'w').write(name)
P
list() { (cd "$loads" && find . -type f | sort | tr '\n' ' '); }
drag() { xdotool mousemove "$1" "$2"; sleep 0.3; xdotool mousedown 1; sleep 0.3; for i in 1 2 3 4 5 6 7 8; do xdotool mousemove $(($1 + ($3 - $1) * i / 8)) $(($2 + ($4 - $2) * i / 8)); sleep 0.08; done; sleep 0.4; [ -n "${5:-}" ] && shot "$5"; xdotool mouseup 1; sleep 1; }

start "$exe"; sleep 6; press 820 450
start "$basket" 'C:\users\'"$(whoami)"'\Downloads\rapport.pdf' 'C:\recu.txt'; sleep 2
drag 150 380 $pet_x $pet_y 1-donne; shot 2-dans-la-poche
check "un fichier glissé sur lui entre dans sa poche" 'grep -q "rapport.pdf" "$bag"'
sleep 5; menu; shot 3-menu
press 860 212; shot 4-poche
drag 860 408 150 380 5-rendre; shot 6-rendu
check "on le reprend en le glissant ailleurs, et sa poche se vide" 'grep -q "rapport.pdf" "$prefix/drive_c/recu.txt" && [ ! -s "$bag" ] && [ -f "$loads/rapport.pdf" ]'
files() { sleep "${1:-0.5}"; menu; press 919 232; press 919 360; sleep 0.3; }
before=$(list)
files 3; shot 7-fichiers; press 860 368; shot 8-avant-de-ranger; press 860 409; sleep 3; shot 9-range
check "ranger met chaque téléchargement dans son dossier, sans toucher à ce qui n'est pas fini" '[ -f "$loads/Documents/rapport.pdf" ] && [ -f "$loads/Images/vacances.jpg" ] && [ -f "$loads/Installateurs/Setup.exe" ] && [ -f "$loads/en cours.crdownload" ] && [ -f "$loads/cours/gros copie.zip" ]'
press 784 450; sleep 3; shot 10-comme-avant
check "« Comme avant » défait tout, et enlève ses dossiers" '[ "$(list)" = "$before" ] && [ ! -d "$loads/Documents" ]'
files 3; press 860 409; shot 11-place; press 860 327; sleep 3; shot 12-gros; press 919 450
files; press 860 409; press 860 368; sleep 3; shot 13-doublons
press 860 309; sleep 3; shot 14-un-seul
check "un double part à la corbeille, et un seul reste" '[ "$(find "$loads" -name "gros*" | wc -l)" = 1 ]'
sleep 3; files; press 860 409; press 860 409; shot 15-corbeille; press 784 450; sleep 2; shot 16-videe
check "la corbeille se vide après un oui" '[ -z "$(find "$prefix/drive_c" -ipath "*recycle*" -type f ! -name "desktop.ini" -size +1M)" ]'
echo "captures : $shots"
exit $failures
