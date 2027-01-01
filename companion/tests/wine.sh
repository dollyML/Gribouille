# Commun aux essais dans Wine : un écran virtuel, un Windows tout neuf, et quelques raccourcis.
# Il faut : wine, xvfb, xdotool, imagemagick.
screen=${SCREEN:-78}
export DISPLAY=:$screen
prefix=$(mktemp -d)
mkdir -p "$shots"
clean() { env -i HOME="$HOME" PATH=/usr/bin:/bin DISPLAY=$DISPLAY WINEPREFIX="$prefix" WINEDEBUG=-all ${LANG:+LANG=$LANG} "$@" 2>/dev/null; }
w() { clean timeout 60 wine "$@"; }
start() { clean wine "$@" & }
Xvfb $DISPLAY -screen 0 1000x600x24 >/dev/null 2>&1 &
xvfb=$!
trap 'env -i WINEPREFIX="$prefix" /usr/bin/wineserver -k 2>/dev/null; kill $xvfb; rm -rf "$prefix"' EXIT

failures=0
check() { if eval "$2"; then echo "ok    $1"; else echo "RATÉ  $1"; failures=$((failures + 1)); fi; }
shot() { import -window root "$shots/$1.png"; }
click() { xdotool mousemove "$1" "$2"; sleep 0.2; xdotool click "${3:-1}"; sleep 0.5; }
# Le compagnon est assis au bord droit, en bas : sa place ne dépend que de la taille de l'écran.
pet_x=957 pet_y=545
caress() { local i x; for i in 1 2 3 4; do for x in -22 -10 0 12 22 10 0 -10; do xdotool mousemove $((pet_x + x)) 530; sleep 0.04; done; done; }
menu() { click $pet_x $pet_y 3; }
# Un bouton de sa bulle, là où il est quand le compagnon est assis : le bas de la bulle est alors à 494. Debout, elle est plus haute.
# xdotool compte deux fois la distance au bord de l'écran.
press() {
    local X=0 Y=0 WIDTH=0 HEIGHT=494
    eval "$(xdotool search --onlyvisible --name '^Gribouille$' getwindowgeometry --shell 2>/dev/null | head -5)"
    click "$1" $(($2 + Y / 2 + HEIGHT - 494))
}
# Le nombre de compagnons assis qui portent ce nom.
seated() { xdotool search --onlyvisible --name "^$1\$" 2>/dev/null | while read -r id; do xdotool getwindowgeometry "$id" | grep -q 147x148 && echo x; done | wc -l; }
# Les places occupées par les compagnons qui portent un de ces noms : « Kiro|Bambou ».
spots() { xdotool search --onlyvisible --name "^($1)\$" 2>/dev/null | while read -r id; do xdotool getwindowgeometry "$id" | grep -B1 147x148 | grep Position; done | sort -u | wc -l; }
autostart() { w reg query 'HKCU\Software\Microsoft\Windows\CurrentVersion\Run' | grep Gribouille; }

w wineboot -i
w reg add 'HKCU\Software\Wine\Explorer' /v Desktop /d shell /f >/dev/null
w reg add 'HKCU\Software\Wine\Explorer\Desktops' /v shell /d 1000x600 /f >/dev/null
w reg add 'HKCU\Control Panel\Colors' /v Background /d '40 90 150' /f >/dev/null
