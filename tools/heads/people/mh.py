import gzip,struct,json,numpy as np
A='/home/claude/assets/npm/ara3d-data/package/assets/'
def pack(f):
    b=gzip.decompress(open(A+f,'rb').read());assert b[:4]==b'MHP1';n=struct.unpack('<I',b[4:8])[0];h=json.loads(b[8:8+n].decode().rstrip('\0 '));o=8+n;T={'Float32Array':'<f4','Uint32Array':'<u4','Uint16Array':'<u2','Int16Array':'<i2','Uint8Array':'u1'};return h['meta'],{a['name']:np.frombuffer(b,T[a['type']],a['length'],o+a['offset']) for a in h['arrays']}
