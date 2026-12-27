// Tyre-to-panel clearance on the baked triangles in vehicle space (cm).
// node unreal/Tests/TyreClearance.mjs <Coachwork output> <stock wheels> [--width-mm 175] [--tyre lanos] [--drop-mm 69.7]
// For a custom wheel, use <PosadkaData/meshes> --wheel-build wheels.txt --trace views.txt.
// The first trace frame sets the steering, camber and height throughout the stroke.
// Report clearance at the requested drop and first contact anywhere along the vertical stroke.
// Exit 0: clear. Exit 1: touching/intersecting. Exit 2: invalid input.
import assert from 'node:assert/strict';
import {readFileSync, readdirSync} from 'node:fs';
import {join} from 'node:path';

const contact2 = 1e-14; // (10^-7 cm)^2, below the precision of the baked mesh
const sub = (a,b) => [a[0]-b[0], a[1]-b[1], a[2]-b[2]];
const along = (a,t,b) => [a[0]+t*b[0], a[1]+t*b[1], a[2]+t*b[2]];
const dot = (a,b) => a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
const cross = (a,b) => [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]];
const clamp = t => Math.max(0,Math.min(1,t));

function consider(best, a, b) {
    const d = sub(a,b), d2 = dot(d,d);
    if (d2 < best.d2) {
        best.d2 = d2;
        best.body = a;
        best.tyre = b;
    }
}

// For each vertex check its orthogonal projection onto the opposite face.
// Also test the whole outgoing edge for a transverse cut through that face.
function face(best, vertices, opposite, reverse) {
    const [a,b,c] = opposite, u = sub(b,a), v = sub(c,a);
    const n = cross(u,v), n2 = dot(n,n);
    if (n2 === 0) return; // point or segment, covered by the edge tests
    function inside(p) {
        const q = sub(p,a);
        const s = dot(cross(q,v),n), t = dot(cross(u,q),n);
        return s >= 0 && t >= 0 && s+t <= n2;
    }
    for (let i=0; i<3; ++i) {
        const p = vertices[i], q = vertices[(i+1)%3];
        const h = dot(sub(p,a),n), k = dot(sub(q,a),n);
        if ((h<0 && k>0) || (h>0 && k<0)) {
            const cut = along(p,h/(h-k),sub(q,p));
            if (inside(cut)) {
                consider(best,cut,cut);
                return;
            }
        }
        if (h*h >= best.d2*n2 || !inside(p)) continue;
        const projection = along(p,-h/n2,n);
        if (reverse) consider(best,projection,p);
        else consider(best,p,projection);
    }
}

// Closest points on two finite segments. Includes parallel and zero-length edges.
function edges(best,a,b,c,d) {
    const u = sub(b,a), v = sub(d,c), w = sub(a,c);
    const uu = dot(u,u), vv = dot(v,v), uv = dot(u,v), uw = dot(u,w), vw = dot(v,w);
    const n = cross(u,v), det = dot(n,n);
    let s = det ? clamp(dot(cross(v,w),n)/det) : 0;
    let t = vv ? (vw+uv*s)/vv : 0;
    if (t<0 || t>1 || !vv) {
        t = clamp(t);
        s = uu ? clamp((uv*t-uw)/uu) : 0;
    }
    consider(best,along(a,s,u),along(c,t,v));
}

function distance(a,b) {
    const best = {d2: Infinity};
    face(best,a,b,false);
    if (best.d2 === 0) return best;
    face(best,b,a,true);
    if (best.d2 === 0) return best;
    for (let i=0; i<3; ++i)
        for (let j=0; j<3; ++j)
            edges(best,a[i],a[(i+1)%3],b[j],b[(j+1)%3]);
    return best;
}

// Continuous separating-axis test. The tyre is stored at the final height.
// For a fixed axis the translated projection interval moves linearly, so the
// common interval of allowed heights cannot miss even a brief contact.
const vertical = [0,0,1];
function firstContact(a,b,drop) {
    let first = -drop, last = 0;
    function overlaps(n) {
        const p = dot(a[0],n), q = dot(a[1],n), r = dot(a[2],n);
        const u = dot(b[0],n), v = dot(b[1],n), w = dot(b[2],n);
        const lo = Math.min(p,q,r)-Math.max(u,v,w), hi = Math.max(p,q,r)-Math.min(u,v,w);
        if (n[2] === 0) return lo<=0 && hi>=0;
        first = Math.max(first,(n[2]>0 ? lo : hi)/n[2]);
        last = Math.min(last,(n[2]>0 ? hi : lo)/n[2]);
        return first <= last+1e-11;
    }
    const sides = t => [sub(t[1],t[0]),sub(t[2],t[1]),sub(t[0],t[2])];
    const ea = sides(a), eb = sides(b);
    const na = cross(ea[0],ea[1]), nb = cross(eb[0],eb[1]);
    if (!overlaps(na) || !overlaps(nb)) return;
    for (const u of ea) for (const v of eb) if (!overlaps(cross(u,v))) return;
    // Include edge normals for coplanar triangles. A degenerate segment
    // also needs the two axes perpendicular to it, to handle a moving point.
    for (const [sidesOfFace,n] of [[ea,na],[eb,nb]]) {
        for (const edge of sidesOfFace) {
            if (!overlaps(cross(n,edge))) return;
            if (dot(n,n) === 0) {
                const side = cross(edge,vertical);
                if (!overlaps(edge) || !overlaps(side) || !overlaps(cross(edge,side))) return;
            }
        }
    }
    if (!overlaps(vertical)) return;
    const hit = distance(a,b.map(p=>along(p,first,vertical)));
    if (hit.d2 <= contact2) return {...hit,drop:Math.max(0,drop+first)};
}

// Only discard a node when the distance between bounding boxes already exceeds
// the best exact distance. Even triangles spanning a complete wheel are visited.
function triangle(a,b,c,material,index) {
    return {
        points:[a,b,c], material, index,
        lo:[Math.min(a[0],b[0],c[0]), Math.min(a[1],b[1],c[1]), Math.min(a[2],b[2],c[2])],
        hi:[Math.max(a[0],b[0],c[0]), Math.max(a[1],b[1],c[1]), Math.max(a[2],b[2],c[2])]
    };
}

function tree(triangles) {
    const lo = [Infinity,Infinity,Infinity], hi = [-Infinity,-Infinity,-Infinity];
    for (const tri of triangles) {
        for (let i=0; i<3; ++i) {
            lo[i] = Math.min(lo[i],tri.lo[i]);
            hi[i] = Math.max(hi[i],tri.hi[i]);
        }
    }
    if (triangles.length <= 6) return {lo,hi,triangles};
    const spans = sub(hi,lo), k = spans.indexOf(Math.max(...spans));
    triangles.sort((a,b) => (a.lo[k]+a.hi[k])-(b.lo[k]+b.hi[k]));
    const mid = triangles.length >> 1;
    return {lo,hi,left:tree(triangles.slice(0,mid)),right:tree(triangles.slice(mid))};
}

function lowerBound(a,b,drop=0) {
    let d2 = 0;
    for (let i=0; i<3; ++i) {
        const d = Math.max(0, a.lo[i]-b.hi[i], b.lo[i]-a.hi[i]-(i===2 ? drop : 0));
        d2 += d*d;
    }
    return d2;
}

function inspect(result, panel, body, node) {
    if (lowerBound(body,node) > Math.max(result.d2,contact2) &&
        (!result.drop || lowerBound(body,node,result.drop)>0)) return;
    if (!node.triangles) {
        let {left,right} = node;
        if (lowerBound(body,right) < lowerBound(body,left)) [left,right] = [right,left];
        inspect(result,panel,body,left);
        inspect(result,panel,body,right);
        return;
    }
    for (const tyre of node.triangles) {
        if (result.drop && lowerBound(body,tyre,result.drop)===0) {
            const first = firstContact(body.points,tyre.points,result.drop);
            if (first && (!result.first || first.drop < result.first.drop))
                result.first = {...first,panel,material:body.material,bodyIndex:body.index,tyreIndex:tyre.index};
        }
        if (lowerBound(body,tyre) > Math.max(result.d2,contact2)) continue;
        const hit = distance(body.points,tyre.points);
        if (hit.d2 < result.d2 || hit.d2 <= contact2) {
            const sample = {...hit, panel, material:body.material, bodyIndex:body.index, tyreIndex:tyre.index};
            if (hit.d2 < result.d2) {
                result.d2 = hit.d2;
                result.closest = sample;
            }
            if (hit.d2 <= contact2) {
                const key = panel+'/'+body.material;
                if (!result.hits.has(key)) result.hits.set(key,{sample,count:0});
                result.hits.get(key).count++;
            }
        }
    }
}

function mesh(file,visit,offset=[0,0,0],scale=[1,1,1]) {
    const data = readFileSync(file);
    function check(ok) {
        if (!ok) throw Error('Invalid P35M mesh: '+file);
    }
    check(data.length >= 12 && data.toString('latin1',0,4) === 'P35M' && data.readUInt32LE(4) === 1);
    const sections = data.readUInt32LE(8);
    let pos = 12, count = 0;
    for (let i=0; i<sections; ++i) {
        check(pos+12 <= data.length);
        const material = data.readUInt32LE(pos), n = data.readUInt32LE(pos+4), k = data.readUInt32LE(pos+8);
        pos += 12;
        check(k%3 === 0 && pos+36*n+4*k <= data.length);
        const vertices = new Array(n);
        for (let j=0; j<n; ++j,pos+=36) {
            const p = [data.readFloatLE(pos)*scale[0]+offset[0],
                       data.readFloatLE(pos+4)*scale[1]+offset[1],
                       data.readFloatLE(pos+8)*scale[2]+offset[2]];
            check(p.every(Number.isFinite));
            vertices[j] = p;
        }
        for (let j=0; j<k; j+=3,pos+=12) {
            const a = data.readUInt32LE(pos), b = data.readUInt32LE(pos+4), c = data.readUInt32LE(pos+8);
            check(a<n && b<n && c<n);
            visit(triangle(vertices[a],vertices[b],vertices[c],material,j/3));
        }
        count += k/3;
    }
    check(pos === data.length && count > 0);
    return count;
}

const xyz = point => '(' + point.map(x => x.toFixed(5)).join(', ') + ')';
const details = s => 'panel '+s.panel+' MI'+s.material+' #'+s.bodyIndex+' '+xyz(s.body)+' / tyre #'+s.tyreIndex+' '+xyz(s.tyre);

// Same order as APosadkaCar::HubAngle. The wheel is already scaled.
// Camber and steering rotate the wheel around its hub, never the hub itself.
function mounting([x,y,z], [side,lift,camber,turn], drop) {
    const ct=Math.cos(turn), st=Math.sin(turn), cc=Math.cos(camber), sc=Math.sin(camber);
    return ([u,v,w]) => {
        const out = cc*v-sc*w;
        return [x+u*ct-out*st, y+side+u*st+out*ct, z+lift+drop+v*sc+w*cc];
    };
}

function assembly(recipe,trace) {
    const rows = path => readFileSync(path,'utf8').trim().split(/\r?\n/).filter(x=>x.trim()).map(x=>x.trim().split(/\s+/));
    const frames = rows(trace), parts = rows(recipe);
    const values = frames[0]?.map(Number);
    if (values?.length!==26 || !values.every(Number.isFinite) || values[9]!==0)
        throw Error('Expected 26 finite numbers and zero body pitch in first Ride frame');
    if (parts.length!==4) throw Error('Expected four wheel assemblies');
    for (let i=0;i<4;++i) {
        const [shift,...names] = parts[i];
        if (!Number.isFinite(+shift) || Math.abs(+shift)>20 || names.length!==4 ||
            !['rims','tyre','disc','caliper'].every((slot,k)=>
                names[k].startsWith('mod_'+slot+'_') && /^[a-z0-9_]+$/.test(names[k]) && names[k].endsWith(i%2?'_r':'_l')))
            throw Error('Invalid wheel assembly on line '+(i+1));
    }
    return {parts,drop:values[8],pose:values.slice(10)};
}

function run(folder,wheels,...args) {
    if (!folder || !wheels) throw Error('Expected <panels> <wheels> [--width-mm W] [--tyre name] [--drop-mm D] or --self-test');
    const meta = JSON.parse(readFileSync(join(folder,'lineup.json'),'utf8'));
    const {hubs,scale} = meta;
    let width = meta.widthScale, drop = 0, build;
    let type = meta.tyre || meta.cover || (meta.compact ? 'm150' :
        meta.niva && meta.expedition ? 'niva_trail' : meta.base === 1 ? 'steel' : 'alloy');
    if (args.includes('--wheel-build') || args.includes('--trace')) {
        if (args.length!==4 || !args[1] || !args[3] || !['--wheel-build','--trace'].every(k=>args[0]===k || args[2]===k))
            throw Error('Supply --wheel-build wheels.txt and --trace views.txt together without stock options');
        build = assembly(args[args.indexOf('--wheel-build')+1], args[args.indexOf('--trace')+1]);
        drop = build.drop;
    } else for (let i=0; i<args.length; i+=2) {
        if (args[i] === '--width-mm') width = Number(args[i+1])/178.5;
        else if (args[i] === '--drop-mm') drop = Number(args[i+1])/10;
        else if (args[i] === '--tyre') type = args[i+1];
        else throw Error('Unknown option '+args[i]);
    }
    if (typeof type !== 'string' || !/^[a-z0-9_]+$/.test(type)) throw Error('Invalid tyre name');
    if (![scale,width].every(v => Number.isFinite(v) && v > 0)) throw Error('Invalid tyre scale or width');
    if (!Number.isFinite(drop) || drop<0) throw Error('Invalid drop in mm');
    if (!Array.isArray(hubs) || hubs.length !== 4 || !hubs.every((p,i) =>
        Array.isArray(p) && p.length === 3 && p.every(Number.isFinite) && (i%2 ? p[1]>0 : p[1]<0)))
        throw Error('Expected FL, FR, RL, RR hubs in lineup.json');
    const prefixes = readdirSync(folder).filter(x => x.endsWith('_0.p35'));
    if (prefixes.length !== 1) throw Error('Expected one panel set in '+folder);
    const prefix = prefixes[0].slice(0,-'0.p35'.length);
    const corners = hubs.flatMap((hub,i) => {
        const pose = build ? build.pose.slice(4*i,4*i+4) : [0,0,0,0];
        const project = mounting(hub,pose,drop);
        const names = build ? build.parts[i].slice(1,3) : ['stock_'+type+'_tyre_'+(i%2 ? 'r' : 'l')];
        return names.map(key=>{
            const tris = [], name = ['FL','FR','RL','RR'][i]+(build ? ' '+key : '');
            mesh(join(wheels,key+'.p35'), t=>{
                tris.push(triangle(...t.points.map(project),t.material,t.index));
            },[0,0,0],[scale,width,scale]);
            return {name,root:tree(tris),d2:Infinity,hits:new Map(),drop};
        });
    });
    let count = 0;
    for (let panel=0; panel<15; panel++) {
        count += mesh(join(folder,prefix+panel+'.p35'), tri => {
            for (const wheel of corners) inspect(wheel,panel,tri,wheel.root);
        });
    }
    const label = build ? 'Custom wheels, first Ride frame' : 'stock_'+type+'_tyre, '+(178.5*width).toFixed(3)+' mm';
    console.log(label+', X/Z scale '+scale+
                ', drop '+Number((drop*10).toFixed(5))+' mm, 15 panels, '+count+' triangles. Coordinates in cm, XYZ.');
    for (const wheel of corners) {
        if (!wheel.closest) throw Error('No finite clearance for '+wheel.name);
        console.log(wheel.name+' '+(10*Math.sqrt(wheel.d2)).toFixed(5)+' mm, '+details(wheel.closest));
        if (wheel.first) console.log('  FIRST CONTACT at '+(10*wheel.first.drop).toFixed(5)+' mm, '+details(wheel.first));
        for (const {count:pairs,sample} of wheel.hits.values())
            console.log('  CONTACT '+pairs+' triangle pairs, '+details(sample));
        if (wheel.hits.size || wheel.first) process.exitCode = 1;
    }
}

function selfTest() {
    const project = mounting([50,70,28],[2,1,Math.PI/2,Math.PI/2],4);
    assert.deepEqual(project([1,2,3]).map(Math.round),[53,73,35]);
    const flat = [[0,0,0],[4,0,0],[0,4,0]];
    function check(a,b,expected) {
        for (const [first,second] of [[a,b],[b,a]]) {
            const hit = distance(first,second), delta = sub(hit.body,hit.tyre);
            assert.ok(Math.abs(hit.d2-expected**2) < 1e-10);
            assert.equal(dot(delta,delta),hit.d2);
        }
    }
    check(flat,[[1,1,-5],[1,1,5],[10,10,0]],0); // edge through face
    check(flat,[[1,1,0],[1,2,0],[2,1,0]],0); // coplanar containment
    check(flat,[[1,-2,0],[1,6,0],[2,6,0]],0); // coplanar crossing
    check(flat,[[4,0,0],[5,1,1],[5,2,2]],0); // single vertex
    check(flat,[[1,1,2],[1,2,3],[2,1,4]],2); // nearest face interior
    check(flat,[[2,-1,3],[2,1,3],[2,0,4]],3);
    check([[-4,0,0],[4,0,0],[0,0,-1]],[[0,-4,2],[0,4,2],[0,0,3]],2); // skew edges
    check([[0,0,0],[0,0,0],[0,0,0]],[[1,1,0],[1,-1,0],[1,1,0]],1);
    check(flat,[[0,-2,0],[4,-2,0],[4,-6,0]],2); // parallel edges
    const moving = [[1,1,2],[1,2,2],[2,1,2]];
    assert.equal(firstContact(flat,moving,5).drop,3); // no contact at either endpoint
    assert.equal(firstContact(flat,moving,1),undefined);
    assert.equal(firstContact(flat,[[3,3,2],[3,4,2],[4,3,2]],5),undefined);
    assert.equal(firstContact(flat,[[1,1,1],[1,1,-1],[2,1,3]],4).drop,1);
    assert.equal(firstContact([[0,0,0],[2,0,2],[1,0,1]],Array(3).fill([1,0,2]),4).drop,3);
    const tris = Array.from({length:40},(_,i) => triangle(...flat.map(p=>along(p,i,[6,0,0])),1,i));
    const root = tree(tris), result = {d2:Infinity,hits:new Map()};
    inspect(result,8,triangle([211,1,1],[211,2,4],[212,1,2],21,0),root);
    assert.equal(result.closest.tyreIndex,35);
    assert.equal(result.d2,1);
    inspect(result,9,triangle([211,1,-10],[211,1,10],[410,1,10],21,1),root);
    assert.equal(result.d2,0);
    assert.equal(result.hits.get('9/21').count,5);
    const swept = {d2:Infinity,hits:new Map(),drop:5};
    inspect(swept,12,triangle(...flat,1,0),tree([triangle(...moving,1,1)]));
    assert.equal(swept.d2,4);
    assert.equal(swept.hits.size,0);
    assert.equal(swept.first.drop,3);
    console.log('TyreClearance self-test OK');
}

try {
    if (process.argv.length === 3 && process.argv[2] === '--self-test') selfTest();
    else run(...process.argv.slice(2));
} catch (error) {
    console.error(error.message);
    process.exitCode = 2;
}
