cd "$(dirname "$0")"; clang --target=wasm32 -msimd128 -O3 -ffast-math -fno-builtin -nostdlib -Wl,--no-entry -Wl,--import-memory -Wl,--strip-all -Wl,-z,stack-size=1024 -o c.wasm c.c && python3 - <<'P'
import base64,re
W=base64.b64encode(open('c.wasm','rb').read()).decode();p='../../js/beams.js';s=open(p).read()
if 'const S64' not in s:
    s=s.replace("let MOD = null; try {","const S64 = '';\nlet MOD = null, SIMD = 0; try { MOD = new WebAssembly.Module(Uint8Array.from(atob(S64), c => c.charCodeAt(0))); SIMD = 1; } catch { } if (!MOD) try {",1)
    s=s.replace("export const WASM = !!MOD;","export const WASM = !!MOD, FAST = SIMD; // FAST: есть четвёрки чисел, на них считаются и балки, и опоры (исходник: c.c — та же математика)",1)
s=re.sub(r"const S64 = '[^']*'","const S64 = '"+W+"'",s);open(p,'w').write(s)
P
ls -l c.wasm
