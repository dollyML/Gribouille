#!/bin/bash
# Essaie les cadeaux dans Wine : on en fait un, on en reçoit un, on le déballe, et il reste.
#   companion/tests/smoke_gift.sh build/store/app Kiro.gribouille Bambou.gribouille [dossier des captures]
set -u
app=$(realpath "$1")/Gribouille.exe
first=$(realpath "$2") second=$(realpath "$3")
shots=${4:-$(mktemp -d)}
. "$(dirname "$0")/wine.sh"
downloads() { find "$prefix/drive_c/users" -path "*Downloads/$1*.gribouille" 2>/dev/null; }
count() { w reg query 'HKCU\Software\Gribouille' /v Gifts | grep -c "0x$1"; }

start "$app" "$first"
sleep 6
press 860 450; sleep 1 # « Non »
menu; press 784 450; sleep 1; shot 1-plus
press 784 173; sleep 1; shot 2-offrir
press 784 365; sleep 2; shot 3-pret
check "le cadeau est dans les Téléchargements" '[ "$(downloads "Cadeau Kiro" | wc -l)" = 1 ]'
xdotool key Escape; sleep 0.5
# Celui d'un ami : le même fichier que l'application ferait chez lui.
python3 - "$second" "$prefix" <<'PY'
import struct, sys, zlib
def write(name, entry): open(f"{sys.argv[2]}/{name}.gribouille", "wb").write(entry + struct.pack("<II", len(entry), zlib.crc32(entry)) + b"GRIBOUI1")
def gift(text): return struct.pack("<HI", 4, len(text.encode())) + b"gift" + text.encode()
data = open(sys.argv[1], "rb").read()
size = struct.unpack("<I", data[-16:-12])[0]
write("cadeau", data[-16 - size:-16] + gift("version=1\nkind=pet\nfrom=0123abcd\ngiver=Léa\nwords=1"))
write("tenue", gift("version=1\nkind=outfit\nfrom=0123abcd\ngiver=Léa\nwords=5\nwear=hat=crown,ffd23f;top=suit,3a4a8a"))
PY
start "$app" "$prefix/cadeau.gribouille"
for i in 1 2 3; do sleep 0.7; shot "4-tombe-$i"; done
sleep 1; shot 5-attend
click 890 548
for i in 1 2 3; do sleep 0.2; shot "6-ouvre-$i"; done
sleep 2; shot 7-choix
check "il compte pour un" '[ "$(count 1)" = 1 ]'
press 790 322; sleep 5; shot 8-reste # « Reste avec moi ! »
check "il s'assoit à côté" '[ "$(seated Kiro)$(seated Bambou)" = 11 ]'
check "l'étagère garde les deux" '[ "$(find "$prefix/drive_c/users" -path "*Local/Gribouille/*.gribouille" | wc -l)" = 2 ]'
press 800 450; sleep 1 # « Non »
menu; press 784 450; sleep 1; press 940 173; sleep 1; shot 9-recus
xdotool key Escape; sleep 0.5
# Le même, encore une fois : il habite déjà ici, il salue.
start "$app" "$prefix/cadeau.gribouille"
sleep 2; shot 10-encore
check "le même cadeau ne revient pas deux fois" '[ "$(count 1)" = 1 ] && ! xdotool search --onlyvisible --name "^Cadeau$" >/dev/null && [ "$(seated Bambou)" = 1 ]'
start "$app" "$prefix/tenue.gribouille"
sleep 3; click 800 548; sleep 3; shot 11-tenue
click 836 419; sleep 2; shot 12-mise
check "la tenue offerte est mise tout de suite" 'grep -aq "look=.*hat=crown,ffd23f" "$prefix"/drive_c/users/*/AppData/Local/Gribouille/*.gribouille && [ "$(count 2)" = 1 ]'
env -i WINEPREFIX="$prefix" /usr/bin/wineserver -k; sleep 1
start "$app"
sleep 5; menu; press 790 392; sleep 1; click 748 193; sleep 1; shot 13-copains
press 760 365; sleep 5; shot 14-revenu
check "on fait revenir un compagnon rangé sur l'étagère" '[ "$(seated Kiro)$(seated Bambou)" = 11 ]'
echo "captures : $shots"
exit "$failures"
