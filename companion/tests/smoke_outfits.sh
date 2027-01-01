#!/bin/bash
# Essaie dans Wine ce que l'atelier demande à un compagnon déjà assis : se changer sur place, et sa garde-robe.
#   companion/tests/smoke_outfits.sh build/store/app Kiro.gribouille [dossier des captures]
# La fenêtre de l'atelier, elle, demande un vrai Windows : store/essai.ps1.
set -u
app=$(realpath "$1")/Gribouille.exe
first=$(realpath "$2")
shots=${3:-$(mktemp -d)}
. "$(dirname "$0")/wine.sh"

cp "$first" "$prefix/essai.gribouille"
start "$app" "$prefix/essai.gribouille"
sleep 7
press 860 450 # « Non »
folder=$(dirname "$(find "$prefix/drive_c/users" -path '*Local/Gribouille/*.gribouille' | head -1)")
# Le même compagnon, comme l'atelier le renvoie : un autre nom, et une casquette.
python3 - "$first" "$prefix/change.gribouille" <<'PY'
import re, struct, sys, zlib
data = open(sys.argv[1], "rb").read()
size = struct.unpack("<I", data[-16:-12])[0]
entry = data[-16 - size:-16]
name, length = struct.unpack("<HI", entry[:6])
text = entry[6 + name:6 + name + length].replace(b"name=Kiro", b"name=Kirito")
text = re.sub(rb"hat=[^;\n]*", b"hat=cap,ffd23f", text)
entry = struct.pack("<HI", name, len(text)) + entry[6:6 + name] + text
open(sys.argv[2], "wb").write(entry + struct.pack("<II", len(entry), zlib.crc32(entry)) + b"GRIBOUI1")
PY
sleep 2; shot 1-avant
start "$app" "$prefix/change.gribouille"
sleep 2; shot 2-change
check "l'atelier le change sur place, sans en faire venir un deuxième" '[ "$(seated Kiro)$(seated Kirito)" = 01 ]'
check "un seul fichier sur l'étagère" '[ "$(ls "$folder"/*.gribouille | wc -l)" = 1 ]'
printf 'top=hoodie,e5243b;bottom=jeans,4a63a8;shoes=sneakers,ffffff\nhat=crown,ffd23f;top=suit,3a4a8a;bottom=jeans,2c2c34;shoes=boots,2c2c34\n' > "$folder/garde-robe.txt"
sleep 4; menu; press 784 450; shot 3-plus
press 940 369; sleep 1; shot 4-tenues
press 800 370; sleep 1.5; shot 5-tenue-mise
check "cliquer une tenue la lui met" 'grep -aq "look=.*top=hoodie,e5243b" "$folder"/*.gribouille'
check "celle qu'il quitte est rangée dans la garde-robe" 'grep -q "hat=cap,ffd23f" "$folder/garde-robe.txt"'
echo "captures : $shots"
exit "$failures"
