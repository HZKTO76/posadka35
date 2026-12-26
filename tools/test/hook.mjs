export async function resolve(s, c, n) { if (s === 'three') return { url: new URL('./three.mjs', import.meta.url).href, shortCircuit: true, format: 'module' }; return n(s, c); }
export async function load(u, c, n) { if (u.includes('/js/')) return n(u, { ...c, format: 'module' }); return n(u, c); }
