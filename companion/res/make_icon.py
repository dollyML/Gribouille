"""Crée l'icône provisoire du .exe. Le site remplace ensuite ses pixels par le visage du compagnon.

Chaque taille est un bitmap 32 bits non compressé, donc de longueur fixe, et commence par
un motif connu (0x47, 0x52, 0x49, taille) que web/src/exe/icon.ts recherche dans le .exe.
"""
import struct
import sys

SIZES = [256, 64, 48, 32, 16]


def bitmap(size: int) -> bytes:
    header = struct.pack("<IiiHHIIiiII", 40, size, size * 2, 1, 32, 0, 0, 0, 0, 0, 0)
    marker = bytes([0x47, 0x52, 0x49, size & 0xFF])
    pixels = marker * (size * size)
    mask = bytes((size + 31) // 32 * 4 * size)
    return header + pixels + mask


images = [bitmap(size) for size in SIZES]
offset = 6 + 16 * len(SIZES)
ico = struct.pack("<HHH", 0, 1, len(SIZES))
for size, image in zip(SIZES, images):
    ico += struct.pack("<BBBBHHII", size & 0xFF, size & 0xFF, 0, 0, 1, 32, len(image), offset)
    offset += len(image)
with open(sys.argv[1], "wb") as file:
    file.write(ico + b"".join(images))
