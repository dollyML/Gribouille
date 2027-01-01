"""Fabrique les deux polices du compagnon à partir de Shantell Sans, celle du site (licence OFL, voir fonts/OFL.txt).

Windows ne sait pas lire les polices à graisse variable de la même façon partout : on fige deux graisses.
    python3 companion/res/make_fonts.py web/node_modules/@fontsource-variable/shantell-sans/files companion/res/fonts
Il faut : pip install fonttools brotli. Le résultat est rangé dans le dépôt, pas besoin de relancer à chaque fois.
"""
import sys
import tempfile

from fontTools import subset
from fontTools.merge import Merger
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

FAMILY = "Shantell Gribouille"  # un nom à lui, pour ne jamais se mélanger avec une police déjà installée
source, target = sys.argv[1:3]
scratch = tempfile.mkdtemp()

for style, weight in (("Regular", 600), ("Bold", 750)):
    bold = style == "Bold"
    parts = []
    for letters in ("latin", "latin-ext"):
        font = TTFont(f"{source}/shantell-sans-{letters}-wght-normal.woff2")
        font.flavor = None
        instancer.instantiateVariableFont(font, {"wght": weight}).save(f"{scratch}/{letters}.ttf")
        parts.append(f"{scratch}/{letters}.ttf")
    font = Merger().merge(parts)

    options = subset.Options()
    options.layout_features = ["kern", "liga", "mark"]
    options.hinting = False
    cut = subset.Subsetter(options)
    cut.populate(unicodes=font.getBestCmap().keys())
    cut.subset(font)

    names = font["name"]
    for name in list(names.names):
        if name.nameID not in (0, 13, 14):
            names.removeNames(name.nameID)
    full = FAMILY + (" Bold" if bold else "")
    for number, text in ((1, FAMILY), (2, style), (3, f"{FAMILY} {weight}"), (4, full), (6, f"ShantellGribouille-{style}")):
        names.setName(text, number, 3, 1, 0x409)
    font["OS/2"].usWeightClass = 700 if bold else 400
    font["OS/2"].fsSelection = 0x20 if bold else 0x40
    font["head"].macStyle = 1 if bold else 0
    font.save(f"{target}/shantell-{style.lower()}.ttf")
