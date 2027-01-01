import sys,struct,zlib
out,name,idd,nature,look=sys.argv[1:6]; base=open(sys.argv[6],'rb').read() if len(sys.argv)>6 else b''
m=f"version=2\nid={idd}\nname={name}\nlang={sys.argv[7] if len(sys.argv)>7 else 'fr'}\nnature={nature}\nlook={look}".encode()
e=struct.pack('<HI',8,len(m))+b'manifest'+m
open(out,'wb').write(base+e+struct.pack('<II',len(e),zlib.crc32(e))+b'GRIBOUI1')
