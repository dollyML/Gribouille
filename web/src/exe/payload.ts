// Écrit les données que companion/src/core/payload.cpp relit. Voir payload.h pour le format.

const MAGIC = 'GRIBOUI1';

const CRC_TABLE = Uint32Array.from({ length: 256 }, (_, i) => {
  let c = i;
  for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
  return c;
});

export function crc32(bytes: Uint8Array): number {
  let c = 0xffffffff;
  for (const byte of bytes) c = CRC_TABLE[(c ^ byte) & 0xff]! ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}

export type Entries = Map<string, Uint8Array>;

/** Relit un fichier de compagnon. Lève une erreur s'il est abîmé. */
export function readPayload(file: Uint8Array): Entries {
  const view = new DataView(file.buffer, file.byteOffset, file.byteLength);
  const end = file.length - 16;
  const size = end >= 0 && new TextDecoder().decode(file.subarray(end + 8)) === MAGIC ? view.getUint32(end, true) : Infinity;
  if (size > end || crc32(file.subarray(end - size, end)) !== view.getUint32(end + 4, true)) throw new Error('fichier abîmé');
  const entries: Entries = new Map();
  for (let at = end - size; at < end; ) {
    const name = at + 6;
    const data = name + view.getUint16(at, true);
    const next = data + view.getUint32(at + 2, true);
    entries.set(new TextDecoder().decode(file.subarray(name, data)), file.slice(data, next));
    at = next;
  }
  return entries;
}

/** Colle les entrées à la fin du .exe de base. */
export function appendPayload(exe: Uint8Array, entries: Entries): Uint8Array<ArrayBuffer> {
  const names = [...entries].map(([name, data]) => ({ name: new TextEncoder().encode(name), data }));
  const size = names.reduce((sum, { name, data }) => sum + 6 + name.length + data.length, 0);
  const out = new Uint8Array(exe.length + size + 16);
  const view = new DataView(out.buffer);
  out.set(exe);
  let at = exe.length;
  for (const { name, data } of names) {
    view.setUint16(at, name.length, true);
    view.setUint32(at + 2, data.length, true);
    out.set(name, at + 6);
    out.set(data, at + 6 + name.length);
    at += 6 + name.length + data.length;
  }
  view.setUint32(at, size, true);
  view.setUint32(at + 4, crc32(out.subarray(exe.length, at)), true);
  out.set(new TextEncoder().encode(MAGIC), at + 8);
  return out;
}
