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
caress() { local i x; for i in 1 2 3 4; do for x in 895 910 925 940 925 910; do xdotool mousemove $x 540; sleep 0.03; done; done; }
# Le nombre de compagnons assis qui portent ce nom.
seated() { xdotool search --onlyvisible --name "^$1\$" 2>/dev/null | while read -r id; do xdotool getwindowgeometry "$id" | grep -q 140x150 && echo x; done | wc -l; }
autostart() { w reg query 'HKCU\Software\Microsoft\Windows\CurrentVersion\Run' | grep Gribouille; }

w wineboot -i
w reg add 'HKCU\Software\Wine\Explorer' /v Desktop /d shell /f >/dev/null
w reg add 'HKCU\Software\Wine\Explorer\Desktops' /v shell /d 1000x600 /f >/dev/null
w reg add 'HKCU\Control Panel\Colors' /v Background /d '40 90 150' /f >/dev/null
