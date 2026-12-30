"""Импорт PNG и сборка материалов «Посадки 35» в Unreal Editor 5.6.

Запуск из UnrealEditor-Cmd с -run=pythonscript -script=".../make_materials.py".
В проекте должны быть включены PythonScriptPlugin и EditorScriptingUtilities.
"""
import hashlib
import json
import math
from pathlib import Path
import re
import struct

import unreal as ue


TEXTURES = "/Game/Posadka/Textures"
MATERIALS = "/Game/Posadka/Materials"
HERO = "/Game/Posadka/Hero"
UTUG = "/Game/Posadka/Utug"
KASPER = "/Game/Posadka/Kasper"
KASPER_MELANGE = KASPER + "/Melange"
KASPER_RAMEN = KASPER + "/Ramen"
KASPER_OUTFITS = {"melange": KASPER_MELANGE, "ramen": KASPER_RAMEN}
WARDROBE = {f"{actor}_{slot}": f"/Game/Posadka/Wardrobe/{actor}_{slot}"
            for actor in ("hero", "utug") for slot in (1, 2, 3)}
HERO_MAPS = {
    "Body": ("body", "body_n"),
    "Face": ("face", "face_n", "face_r"),
    "Hair": (), "Detail": (), "Eye": (),
}
STAMP = "Posadka35Generated"
WEATHER = "/Game/Posadka/MPC_Weather"
WEATHER_SCALARS = ("RoadWetness", "RainAmount", "RainSeconds")
# UV1.y хранит общую яркость в линейном HDR. Вершины процедурной сетки
# передают RGB и непрозрачность в четырёх байтах. Глубина смягчает пересечения.
RAIN_PARTICLE = """
float2 d = abs(UV0*2.0-1.0);
float radius2 = dot(d,d);
float shape;
float soft = saturate(SoftDepth);
if (Meta.x < 0.5)
{
    float profile = d.x / max(0.05,1.0-0.88*d.y);
    shape = (1.0-smoothstep(0.08,1.0,profile))*(1.0-smoothstep(0.32,1.0,d.y));
    soft = saturate(soft*2.0);
}
else if (Meta.x < 1.5)
{
    float fog = saturate(1.0-radius2);
    shape = fog*fog*fog;
}
else
{
    shape = (1.0-smoothstep(0.32,1.0,radius2))*(1.0-0.30*saturate(radius2));
    soft = saturate(soft*6.0);
}
return float4(Pigment.rgb*clamp(Meta.y,1.0,16000.0),saturate(Coverage)*shape*soft);
"""
# Обе сетки меняют положение удара после угасания волны. За 1024 секунды
# набегает целое число циклов, в том числе в момент сброса игровых часов.
ROAD_RINGS = """
#if PIXELSHADER && !RAYTRACINGSHADER
float active = saturate(Amount)*slope*(0.12*film+0.88*pool)*(1.0-smoothstep(0.004,0.024,pixel));
[branch] if (active > 0.001)
{
    float2 waves = float2(0,0);
    [unroll] for (uint passIndex=0; passIndex<2; ++passIndex)
    {
        float scaleM = passIndex==0 ? 0.62 : 0.49;
        float2 grid = (passIndex==0 ? p : q+float2(2.31,-1.77))/scaleM;
        uint2 cell = asuint(int2(floor(grid)));
        uint seed = cell.x*0x8da6b343u ^ cell.y*0xd8163841u;
        seed = (seed ^ (seed>>16u))*0x7feb352du;
        float cycle = Seconds*(passIndex==0 ? 1.5 : 1.0);
        float clock = frac(cycle)+(seed&65535u)/65536.0;
        float age = frac(clock);
        uint tick = uint(floor(cycle)+floor(clock)) % (passIndex==0 ? 1536u : 1024u);
        uint h = (seed ^ (tick*0x9e3779b9u))*0x846ca68bu;
        h ^= h>>16u;
        float2 jitter = float2(h&255u,(h>>8u)&255u)/255.0-0.5;
        float2 offset = frac(grid)-0.5-0.38*jitter;
        float r = max(length(offset),0.0001);
        float t = age*(1.0+0.25*float((h>>16u)&255u)/255.0);
        float life = smoothstep(0.0,0.09,t)*(1.0-smoothstep(0.32,0.96,t));
        float dx = (r-0.25*t)*scaleM;
        float envelope = saturate(1.0-abs(dx)/0.031);
        float wave = sin(245.0*dx)*envelope*envelope*life;
        float2 radial = offset/r;
        if (passIndex!=0) radial = float2(0.8*radial.x+0.6*radial.y,0.8*radial.y-0.6*radial.x);
        waves += radial*wave;
    }
    RippleWS = float3(waves*(active*0.115),0.0);
}
#endif
"""
# Капли прилипают к лаку автомобиля в его локальных координатах. На двери
# форма вытягивается вниз. Не влияют на выбор зоны винила и координаты саржи.
RAIN_BEADS = """
#if PIXELSHADER && !RAYTRACINGSHADER
[branch] if (Amount <= 0.0) return float3(0,0,0);
float sizeCM = max(length(ddx(LocalCM)),length(ddy(LocalCM)));
float visible = saturate(Amount)*(1.0-smoothstep(0.038,0.26,sizeCM));
[branch] if (visible <= 0.0) return float3(0,0,0);
float3 n = normalize(LocalNormal);
float3 axis = abs(n);
bool top = axis.z >= max(axis.x,axis.y);
bool endFace = axis.x > axis.y;
float2 p = top ? LocalCM.xy : (endFace ? LocalCM.yz : LocalCM.xz);
float2 grid = p*float2(1.6,top ? 1.6 : 1.05);
grid += 0.38*sin(grid.yx*float2(0.73,0.59));
uint2 cell = asuint(int2(floor(grid)));
uint seed = cell.x*0x8da6b343u ^ cell.y*0xd8163841u;
seed = (seed ^ (seed>>16u))*0x7feb352du;
uint h = (seed ^ (seed>>15u))*0x846ca68bu;
float radius = 0.065+0.15*float((h>>16u)&255u)/255.0;
float2 jitter = float2(h&255u,(h>>8u)&255u)/255.0-0.5;
float2 center = 0.5+jitter*(0.90-2.0*radius);
float phase = frac(Seconds*(0.125+0.0625*float((h>>24u)&3u)));
float age = frac(phase+float(seed&255u)/255.0);
float life = smoothstep(0.0,0.08,age)*(1.0-smoothstep(0.78,1.0,age));
life *= smoothstep(0.25,0.47,float(h>>26u)/63.0);
if (!top) center.y -= 0.085*(age*age-0.5);
float2 offset = (frac(grid)-center)/radius;
float dist = dot(offset,offset);
float blur = clamp(sizeCM/radius,0.12,0.85);
float edge = 1.0-smoothstep(1.0-blur,1.0+blur,dist);
float2 bead = offset*(0.56*edge*life*visible);
float3 bump = top ? float3(bead,0.0) : (endFace ? float3(0.0,bead) : float3(bead.x,0.0,bead.y));
return bump-n*dot(bump,n);
#else
return float3(0,0,0);
#endif
"""
# У старого экспорта нет roadSurface. Принимаем только проверенные пары PNG
# исходных asphc/asphn и dirtc/dirtn, использованные исключительно в секциях города.
LEGACY_ROADS = {
    ("t_1f5094035656a0a4", "n_857d569dbe409fde"): "road",
    ("t_563dc398b6bc947b", "n_268945728feb75c5"): "dirt",
}
# Четыре масштаба непрерывного шума без дополнительных текстур.
SURFACE_NOISE = """
float2 p = WorldCM.xy * 0.01;
float2 q = float2(0.8*p.x - 0.6*p.y, 0.6*p.x + 0.8*p.y);
float4 u = float4(p.x, q.x, p.y, q.y) * scales;
float4 v = float4(p.y, q.y, -p.x, -q.x) * scales;
uint4 x = asuint(int4(floor(u)));
uint4 y = asuint(int4(floor(v)));
float4 fx = frac(u), fy = frac(v);
fx = fx*fx*(3.0 - 2.0*fx);
fy = fy*fy*(3.0 - 2.0*fy);

// Four noise scales in parallel, no extra textures or repeated road UV.
float4 corner[4];
[unroll] for (uint i=0; i<4; ++i)
{
    uint4 h = ((x + (i & 1u))*0x8da6b343u) ^ ((y + (i >> 1u))*0xd8163841u);
    h = (h ^ (h >> 16u))*0x7feb352du;
    h = (h ^ (h >> 15u))*0x846ca68bu;
    corner[i] = float4(h >> 8u) * (1.0 / 16777216.0);
}
float4 noise4 = lerp(lerp(corner[0],corner[1],fx),lerp(corner[2],corner[3],fx),fy);
float edge = 0.0, slope = 1.0;
#if PIXELSHADER
    // Suppress subpixel islands and specular shimmer on the horizon.
    float pixel = length(fwidth(p));
    noise4 = lerp(noise4, 0.5, smoothstep(0.18, 0.82, scales * pixel));
    edge = min(pixel*0.12, 0.075);
    float3 face = cross(ddx(WorldCM), ddy(WorldCM));
    float up = abs(face.z)*rsqrt(max(dot(face,face), 1.e-12));
    slope = smoothstep(0.955,0.997,up);
#endif
"""
# Каналы: множитель альбедо, шероховатость, степень сглаживания нормали.
# Дополнительный выход RippleWS содержит наклон воды в мировых координатах.
# Сетка мировых координат непрерывна на границах участков и перекрёстках.
ROAD_FILM = """
RippleWS = float3(0,0,0);
float rain = saturate(Wetness);
float4 scales = 1.0 / float4(4.25, 1.35, 0.32, 0.071);
""" + SURFACE_NOISE + """
// The asphalt texture is sRGB 61/60/58 at the mean, or 0.046 in linear
// light. Use the actual filtered aggregate and normal, not a second UV tile.
float stripe = saturate(PigmentGain-1.0);
float luma = dot(StoneColor.rgb,float3(.2126,.7152,.0722));
float mineral = smoothstep(0.029,0.067,luma);
float grit = smoothstep(0.013,0.142,length(StoneNormal.xy));
float aggregateVar = dot(noise4-0.5,float4(0.34,0.23,0.15,0.08));
float pores = (grit-0.45)*0.12+(mineral-0.50)*0.11;
float asphalt = 1.0-Dirt;
float textureGain = 1.0 + aggregateVar*lerp(1.0,0.53,Dirt) + asphalt*pores;
// The stripe loses pigment at exposed stones, without opening geometry.
float worn = stripe*smoothstep(0.55,0.92,0.61*grit+0.39*noise4.w);
PigmentGain *= lerp(textureGain,1.0+aggregateVar*0.30,stripe)*(1.0-0.42*worn);
float dry = lerp(0.714+pores+0.22*aggregateVar,0.824+0.12*aggregateVar,stripe);
SourceRough = lerp(SourceRough,clamp(dry*SourceRough/(1.0-0.2*stripe),0.52,0.92),asphalt);
[branch] if (rain <= 0.0) return float3(PigmentGain, SourceRough, 0.0);
float gate = smoothstep(0.13, 0.98, rain);
float level = dot(noise4,float4(0.52,0.32,0.12,0.04)) - 0.17*(1.0-gate);
float film = gate*smoothstep(0.31,0.58,level);
float pool = slope*gate*smoothstep(0.56-edge,0.625+edge,level)*lerp(1.0,0.70,Dirt);
float value = lerp(1.0,lerp(0.72,0.55,Dirt),rain)*(1.0-0.16*film)*(1.0-0.31*pool);
float roadRough = lerp(SourceRough,lerp(0.54+0.48*pores,0.66,Dirt),rain);
roadRough = lerp(roadRough,lerp(0.305,0.46,Dirt),film);
roadRough = lerp(roadRough,lerp(0.115,0.21,Dirt),pool);
float relief = (1.0-0.19*rain)*(1.0-0.50*film)*(1.0-0.94*pool);
// The pale binder absorbs less light than wet bitumen. Keep the same
// normal and puddle roughness on both sides of a stripe.
value *= 1.0 + 0.72*rain*stripe;
""" + ROAD_RINGS + """
return float3(value*PigmentGain, roadRough, 1.0-relief);
"""
# В wheelfinish.js одна карта 2048×512 используется и для цвета, и
# для рельефа высотой 1,75 мм. UV0 хранит обхват и поперечный профиль.
# Используем физическую длину производных в сантиметрах, чтобы более
# узкая боковина большого диска не меняла высоту клейма пресс-формы.
# CPD 8–19 — до четырёх троек (глубина замятия в см, его угол и полуугол).
# Используем огибающую по максимуму как в RimDamage::At. Для всех вмятин
# достаточно одного полярного угла в локальных осях, включая стык ±π.
RIM_PROFILE = r"""
    float gap = abs(phase-RimAngle);
    float dent = clamp(RimDentCM,0.,1.8)*(1.-smoothstep(0.,clamp(RimArc,.42,.8),min(gap,6.283185307-gap)));
    [branch] if (any(depths.yzw > 0.))
    {
        float3 gaps = abs(phase-float3(RimAngle2,RimAngle3,RimAngle4));
        float3 arcs = clamp(float3(RimArc2,RimArc3,RimArc4),.42,.8);
        float3 extra = clamp(depths.yzw,0.,1.8)*(1.-smoothstep(0.,arcs,min(gaps,6.283185307-gaps)));
        dent = max(max(dent,extra.x),max(extra.y,extra.z));
    }
"""

# Основной металл и фурнитура получают одни CPD. Для цельного колеса
# альфа 255 сохраняет обычный изгиб. В третьей секции раздельного диска
# код крепления одинаков у всех вершин одной жёсткой детали.
RIM_START = r"""
float4 depths = float4(RimDentCM,RimDentCM2,RimDentCM3,RimDentCM4);
[branch] if (!any(depths > 0.) || FlangeCM < 1.) return float3(0.,0.,0.);
float2 ray;
float phase, bend;
"""
RIM_POLAR = r"""
ray = LocalCM.xz/max(.001,radius);
phase = atan2(LocalCM.z,LocalCM.x);
"""
RIM_SHEET = r"""
[branch] if (LocalCM.y*TearSide <= 5.4) return float3(0.,0.,0.);
float radius = length(LocalCM.xz);
[branch] if (radius <= FlangeCM-4.5) return float3(0.,0.,0.);
""" + RIM_POLAR + r"""
bend = smoothstep(5.4,7.2,LocalCM.y*TearSide)*smoothstep(-4.5,-.5,radius-FlangeCM);
"""
RIM_CONTACT = RIM_START + RIM_SHEET + RIM_PROFILE + r"""
return -float3(ray.x,0.,ray.y)*(dent*bend);
"""

WHEEL_CONTACT = RIM_START + r"""
// P35RimFittings.h. The valve and each screw follow their own seat,
// even when the corresponding vertices straddle the angular seam.
float anchor = round(saturate(AnchorAlpha)*255.);
[branch] if (anchor == 255. || anchor == 30.)
{
    float radius = length(LocalCM.xz);
    if (anchor == 255. && (LocalCM.y*TearSide <= 5.4 || radius <= FlangeCM-4.5))
        return float3(0.,0.,0.);
    if (radius <= 8.) return float3(0.,0.,0.);
""" + RIM_POLAR + r"""
    if (anchor == 30.)
    {
        // Flexible plastic spreads the load farther than metal. Combine
        // sectors smoothly so that overlapping dents do not crease vents.
        float4 gap = abs(phase-float4(RimAngle,RimAngle2,RimAngle3,RimAngle4));
        float4 u = saturate(min(gap,6.283185307-gap)/1.40);
        float4 tail = 1.-u;
        float4 weight = tail*tail*tail*(1.+3.*u);
        float4 free = 1.-weight*saturate(depths/1.8);
        float load = 1.8*(1.-(free.x*free.y)*(free.z*free.w));
        float flex = smoothstep(8.,16.3,radius)*2.*load/(1.+.48*load);
        return -float3(ray.x,0.,ray.y)*flex;
    }
    bend = smoothstep(5.4,7.2,LocalCM.y*TearSide)*smoothstep(-4.5,-.5,radius-FlangeCM);
}
else
{
    if (anchor < 1. || anchor > 30.) return float3(0.,0.,0.);
    const float pi = 3.141592654;
    if (anchor == 2. || anchor == 29.)
    {
        float gap = anchor == 29. ? pi/8. : .52;
        phase = TearSide > 0. ? gap-pi : -gap;
        bend = .915;
    }
    else if (anchor >= 3. && anchor <= 26.)
    {
        phase = (anchor <= 15. ? anchor-3. : anchor-27.)*(pi/12.);
        bend = .82;
    }
    else
    {
        phase = TearSide > 0. ? 2. : pi-2.;
        bend = 1.06;
    }
    ray = float2(cos(phase),sin(phase));
}
""" + RIM_PROFILE + r"""
float radial = dent*bend;
float axial = 0.;
if (anchor == 1. || anchor == 27. || anchor == 28.)
{
    // Keep the stem clear of the folded inner lip without lifting its
    // foot off the seat. Limits in local cm, fitted to the three profiles.
    float extra = min(dent,.34)*(1.-smoothstep(.90,1.55,dent));
    radial = min(radial+extra,anchor == 27. ? 1.55 : 1.76);
    axial = anchor == 27. ? .85*dent : (anchor == 28. ? .68*dent :
            .53*dent+.50*smoothstep(1.55,1.75,dent));
}
return -float3(ray.x*radial,TearSide*axial,ray.y*radial);
"""

# На фурнитуре остаются исходные шероховатость и нормаль MI_1.
FITTING_FINISH = """
if (AnchorAlpha < .5)
{
    MouldSlope = float3(0.,0.,0.);
    return SourceRough;
}
"""

# CPD 0 — просадка в см сетки, 1 — раскрытие разрыва, 2 — atan2(Z,X)
# в радианах до вращения, 3 — знак Y боковины, 4 — радиус фланца в см сетки.
# CPD 5 — доля схода борта со знаком Y, 6 — середина дуги, 7 — её полуугол.
# CPD 28 и 29 — размер и угол второй прорези только у сменной сетки.
# Углы в радианах. У обода отдельный WPO без просадки, складки и схода борта.
# Локальное направление вниз вращается против спиц вместе с локальными осями.
TYRE_CONTACT = r"""
float4 depths = float4(RimDentCM,RimDentCM2,RimDentCM3,RimDentCM4);
bool bent = any(depths > 0.);
float2 arch = float2(ArchX,ArchZ);
bool pressed = any(arch != 0.);
[branch] if (DropCM <= 0.0 && TearAmount <= 0. && BeadShift == 0. && !bent && !pressed) return float3(0.,0.,0.);
// On a grade the carcass must start bending towards the road normal
// as the puncture opens. On reinforced heels blend over the first quarter of
// contact; Seat still applies the pressure-dependent load throughout.
// Unloaded, detached and modular tyres receive a zero footprint weight.
struct RoadContact
{
    float3 N;
    float Height, Weight;
    bool Trail;
    bool Heel;
    float StampBand;
    bool IsLug(float r, float y, float u)
    {
        return Trail && r > 26.01 && abs(y) < 8.45 && u > -12.95;
    }
    float3 Axis(float3 upAxis, float heel)
    {
        [branch] if (Weight <= 0.) return upAxis;
        float2 road = N.xz;
        [branch] if (Weight >= 1. || (heel > .5 && Weight >= .25)) return float3(road.x,0.,road.y);
        float2 up = upAxis.xz*rsqrt(max(1.e-6,dot(upAxis.xz,upAxis.xz)));
        road *= rsqrt(max(1.e-6,dot(road,road)));
        float blend = heel > .5 ? lerp(Weight,1.,smoothstep(0.,.25,Weight)) : Weight;
        float2 axis = lerp(up,road,blend);
        return float3(axis.x,0.,axis.y);
    }
    float3 Seat(float3 vertexCM, float3 offset, float drop, float lip, float sideSign,
                float band, float2 firstDown)
    {
        // CPD 20..22 are the scaled coefficients of the road plane in tyre space.
        // CPD 23 is hub height above that plane in world cm. The default weight
        // of zero also covers the stock tyre in the garage and detached rubber.
        // The separate tread blocks still follow a collapsed casing in
        // the air. Preserve a slight taper on their bevels until rampIn
        // takes over. The free tread must not depend on a stale road.
        float3 q = vertexCM+offset;
        float radiusCM = length(vertexCM.xz);
        bool lug = IsLug(radiusCM,vertexCM.y,band);
        float radial = Weight > 0. ? length(N.xz) : 0.;
        float depth = Weight > 0. ? (28.48-drop)*radial+10.23*abs(N.y)-Height : 0.;
        [branch] if (lug && depth < .2)
        {
            float support = smoothstep(25.48-drop,28.48-drop,dot(q.xz,firstDown));
            // No shift on the section through the axle used by PosadkaTyreSeat.
            float bottomCM = dot(vertexCM.xz,firstDown);
            float taper = .00375*smoothstep(0.,3.,drop)*smoothstep(0.,.4,radiusCM-bottomCM)
                          *max(0.,28.48-bottomCM);
            offset -= taper*support*(1.-smoothstep(0.,.2,depth))*float3(firstDown.x,0.,firstDown.y);
        }
        [branch] if (radial <= .5 || depth <= (Heel && Trail ? 0. : .4) || depth >= 2.1) return offset;
        float2 down = -N.xz/radial;
        float gain = Weight*smoothstep(.4,.58,depth)*(1.-smoothstep(1.6,2.1,depth));
        // P35NivaTyre: the grooves have UV0.x = -13. The two lug rows are
        // separate meshes above the cord, inside the last shoulder ring.
        // Load each tall block across its width. Clamping its individual
        // corners to a tilted plane would roll the thin bevel through itself.
        [branch] if (lug)
        {
            bool outer = abs(vertexCM.y) > 4.;
            bool high = vertexCM.y*N.y > 0.;
            float edge = high ? (outer ? 4. : 0.) : (outer ? 9.70 : 3.65);
            float floorCM = 28.48-drop;
            float rowDepth = floorCM*radial-Height-sign(vertexCM.y)*edge*N.y;
            // Retain a positive slope between the top and root of a flattened lug.
            float relief = .008*max(0.,28.48-dot(vertexCM.xz,firstDown));
            float support = smoothstep(floorCM-3.,floorCM,dot(q.xz,firstDown));
            float lift = (max(0.,rowDepth-.39)+relief)*support/radial;
            // Keep the lug bevel from folding at first touch. Bring in
            // half the slope before the full tread starts taking load,
            // then hand it over as gain rises. No lift on a free wheel.
            float rampIn = Heel ? .5*Weight*smoothstep(0.,.2,depth)*(1.-smoothstep(.4,.58,depth)) : 0.;
            float shift = lift*gain + relief*rampIn*support/radial;
            return offset-shift*float3(down.x,0.,down.y);
        }
        if (depth <= .4) return offset;
        float penetration = -Height-dot(N,q);
        // A small wheel needs a longer ramp through the sidewall. Broaden
        // the contact transition in world space on the larger off-road rim.
        float reach = 4.3-.9*smoothstep(.95,.98,radial);
        float wall = smoothstep(.15,reach,length(q.xz)-lip);
        // Keep the loaded sidewall rounded without pulling the far side
        // towards the rim when the axle leans away from the road.
        float width = (Trail ? 1.30-1.15*smoothstep(0.,.40,N.y*vertexCM.y)
                             : .50+.03*smoothstep(1.,1.15,radial))*wall;
        float ramp = saturate(1.-abs(penetration)/max(.00001,width));
        // Preserve a slope across embossed ribs and round the start of the patch.
        float load = max(0.,penetration)+.25*width*ramp*ramp;
        // On the loaded side of a cambered stock carcass, retain a
        // small slope across the shoulder as the footprint flattens.
        // Trail lugs already use a separate seating profile above.
        float shoulder = (Heel && !Trail) ? smoothstep(.65,1.,-N.y*vertexCM.y) : 0.;
        shoulder += 0.28*StampBand;
        float relief = (.01+.004*shoulder)*wall*max(0.,28.48-dot(vertexCM.xz,down));
        float lift = (load/depth)*(depth-(Trail ? .395 : .397)+relief)/radial;
        // Keep the outer bead wire seated against the lip even on shallow R14s.
        float spare = max(0.,radiusCM-lip-.225);
        lift -= smoothstep(5.,7.,sideSign*vertexCM.y)*max(0.,lift-spare);
        return offset-lift*gain*float3(down.x,0.,down.y);
    }
};
RoadContact road;
road.N = float3(PatchX,PatchY,PatchZ);
road.Height = PatchHeight;
road.Weight = PatchWeight;
road.Trail = PatchTrail > .5;
road.Heel = PatchHeel > .5;
// The raised face of a fully parted MT tyre can fold across the flat
// contact. Use the same band for the ink and the supporting rubber.
float wallY = abs(LocalCM.y)-InkCM;
// The tread-to-shoulder height difference is in world cm. Blend back
// to the existing cambered seat when it takes the load on one side.
float flatSupport = 1.-smoothstep(.4,.65,10.23*abs(road.N.y));
// Use the weaker support of the two openings, independently of hit order.
// The local creases below still have their own individual amplitudes.
float widest = max(TearAmount,SecondTearAmount);
float splitRoad = (Stamped > .5 && !road.Trail && FlangeCM > 18. && FlangeCM < 20.)
                ? smoothstep(.65,1.,widest) : 0.;
road.StampBand = (road.Heel && road.Trail) ?
    smoothstep(8.24,8.68,wallY)*smoothstep(.9,1.,widest)*flatSupport : 0.;
float2 vertical = road.Axis(UpAxis,PatchHeel).xz;
float2 down = -vertical*rsqrt(max(1.e-6,dot(vertical,vertical)));
float bottom = dot(LocalCM.xz,down);
float floorCM = 28.48 - DropCM;
// Stop widening on first contact. Different lateral offsets along a
// flattened patch can invert the cut edge and the tread at the shoulder.
float wall = smoothstep(floorCM-3.5,floorCM,bottom);
float side = smoothstep(4.,8.3,wallY);
// Preserve a small slope on the compressed shoulder (under 0.05 mm).
// Otherwise strips of constant Y project to a single line at the floor.
// The central tread still lies exactly on the contact plane.
float relief = .0005*smoothstep(7.,8.3,wallY)*max(0.,27.25-bottom);
float2 p = LocalCM.xz;
float radius = length(p);
bool lugVertex = road.IsLug(radius,LocalCM.y,TreadUV.x);
// The lettering spans the middle rings. Keep a small radial
// slope through the strokes after the casing flattens. Cap it at
// 0.24 mm on the free wall (0.48 mm under load). Rebound fades the seat below.
if ((road.Heel && !lugVertex && PatchWeight > 0.) || splitRoad > 0.)
{
    // Round both ends over 3.5 mm. The slope reaches zero at each
    // plateau, even as a short bevel passes through the contact.
    float ramp = 25.55-bottom;
    float edge = saturate(1.-abs(abs(ramp-2.)-2.)/0.35);
    float bevel = clamp(ramp,0.,4.) + sign(2.-ramp)*0.0875*edge*edge;
    // A partially torn carcass still carries the shoulder. As the
    // split opens, hand over to the inclined seat or the MT stamp band.
    // On MT the split wall can fold flat even above the loaded
    // shoulder. Retain up to 0.06 mm of slope through the rubber and
    // exposed cut layers. Opposite wall and separate lugs stay put.
    float splitWall = .25*saturate(sign(LocalCM.y)*TearSide)*smoothstep(.2,.4,10.23*abs(road.N.y));
    // On the uphill wall of a split R13 the inclined plane no longer
    // supports the thin cut. Carry the free-wall slope into the bend.
    float highSide = saturate(sign(road.N.y*LocalCM.y));
    // Before the lower wall leaves the flat patch its stamped layers
    // can round onto the same line. Ease in a second bevel slope over
    // the last millimetre of bank before the shoulder starts unloading.
    float bank = smoothstep(.3,.4,10.23*abs(road.N.y));
    float roadSupport = max(flatSupport*(1.+bank*splitRoad),highSide*splitRoad);
    float support = lerp(1.,road.Trail ? splitWall : roadSupport,smoothstep(.65,1.,widest));
    // Without a road plane a torn road tyre still rests on its folded
    // wall. Keep the thin edges of the cut apart while contact fades.
    float load = road.Heel ? smoothstep(0.,.25,PatchWeight) : 0.;
    relief += .006*lerp(splitRoad,support,load)*smoothstep(7.,8.3,wallY)*bevel;
}
float bulge = sign(LocalCM.y)*min(1.28,.31*DropCM)*wall*side;
// Round the bend on approach to the road. The quartic lift fades
// to zero at both ends of the band. Leave the bead and the section
// through the axle used by PosadkaTyreSeat at their original height.
float gapCM = bottom-floorCM+relief;
// A partial R13 split still carries its tread. The 28.48 cm mesh
// extends 4 mm beyond the nominal rolling radius. Move the chord
// before rounding the shoulder, leaving the sidewall bulge, bead
// and the fully parted casing on their original paths.
if (road.Heel && !road.Trail && PatchWeight > 0. && widest > 0. && widest < 1.)
{
    float radiusScale = max(.5,length(road.N.xz));
    float extra = max(0.,28.48-DropCM-road.Height/radiusScale);
    // Keep 4.4 mm above the flange including the bevel and a margin
    // for the transition. Round the limit over half a millimetre.
    float limit = max(0.,min(.50,floorCM-FlangeCM-.44));
    float gain = smoothstep(.05,.25,PatchWeight)*smoothstep(0.,.06,DropCM)
               * (1.-smoothstep(.65,1.,widest));
    float ease = saturate(1.-abs(extra-limit)/.05);
    gapCM += gain*max(0.,min(extra,limit)-.0125*ease*ease)
              * smoothstep(0.,.05,extra)*smoothstep(0.,.08,limit);
}

float widthCM = max(.0001,min(3.5,.9*DropCM));
float rolling = saturate(1.-abs(gapCM)/widthCM);
rolling *= rolling;
float riseCM = max(0.,radius-bottom);
float freeWall = smoothstep(.4,1.4,radius-FlangeCM)*(riseCM/(riseCM+.5));
// Keep a longer flat contact in the centre than at the shoulder.
float tread = .5+.5*smoothstep(1.5,6.,wallY);
float push = max(0.,gapCM)+.125*widthCM*freeWall*tread*rolling*rolling;
// Blend the slope across the stamped shoulder. Away from the centre
// freeWall already covers that fraction of the slope change.
// The independent tread blocks already have their own bending profile.
if (road.StampBand > 0. && PatchWeight > 0. && !lugVertex)
{
    float band = road.StampBand*smoothstep(22.,24.,radius)*smoothstep(0.,.25,PatchWeight);
    float width = min(widthCM,.65);
    float u = saturate(1.-abs(gapCM)/width);
    u *= u;
    push += .125*width*(1.-freeWall)*u*u*band;
}
// A perfectly flat chord can round opposing tread edges onto the same
// line in float32. Retain a 0.2% slope away from the radial support.
// Fade out before the fully parted casing rolls onto its outer edge.
// Keep the section through the axle at its original height.
if (PatchHeel > .5)
    push += .002*(1.-smoothstep(.65,1.,widest))*smoothstep(0.,3.,riseCM)
          * max(0.,28.48-bottom)*smoothstep(0.,2.,gapCM);
// Across the Samara tread a fully split casing can lose its last
// radial slope during the transition from free fall to the road.
// Keep only a small taper, away from the axis and the stamped wall.
if (PatchHeel > .5 && PatchTrail <= .5 && PatchWeight > 0. &&
    widest >= 1. && radius > 27.5 && wallY < 7.25)
{
    float treadFloor = floorCM*length(road.N.xz);
    float depth = treadFloor+10.23*abs(road.N.y)-road.Height;
    // The lower shoulder can be under load while the opposite
    // grooves are still several millimetres clear of the slope.
    float freeTread = smoothstep(.4,.8,road.Height+road.N.y*(LocalCM.y+bulge)-treadFloor);
    float edge = smoothstep(0.,.03,PatchWeight)*max(1.-smoothstep(0.,.4,depth),freeTread);
    push += .001*edge*smoothstep(0.,2.4,riseCM)
          * max(0.,28.48-bottom)*smoothstep(0.,2.,gapCM);
}
// The continuous R13 road tread folds its two channel walls onto
// each other when the projecting edge becomes parallel to gravity.
// Approximate the crown through RoadTyre rows (0,28.48), (6.13,28.36).
// Retain a quarter of the recess at full separation. Work in rest
// coordinates so duplicated vertices at material seams move together.
// Fade before the outer seat (Y=7.35) and the separate MT lug rows.
[branch] if (splitRoad > 0.)
{
    float recess = max(0.,28.48-.0032*wallY*wallY-radius);
    float band = smoothstep(26.8,27.55,radius)*(1.-smoothstep(6.13,7.35,wallY));
    push += .25*recess*band*smoothstep(0.,2.,bottom-floorCM)*splitRoad;
}
// On a punctured stock R13 the three raised mould ribs used to
// collapse to almost the same plane as the tread. Roll the rubber
// under them together with the stamp. Blend the straight sidewall
// into a parabola over 7.8 mm on each side of the bend. Keep the
// tread centre, rim seat and fully torn or unseated tyre unchanged.
// PosadkaTyres::Seat evaluates the same profile for the parked car.
float release = max(widest,abs(BeadShift));
[branch] if (Stamped > .5 && FlangeCM > 18. && FlangeCM < 20. && release < .25 && DropCM > .75)
{
    float chord = clamp(27.25-bottom,0.,7.);
    float gap = gapCM+.015*chord*chord;
    float k = saturate(1.-abs(gap)/.78);
    float curved = max(0.,gap)+.195*k*k;
    float gain = smoothstep(7.25,8.3,wallY)*smoothstep(.75,4.,DropCM)*(1.-smoothstep(0.,.25,release));
    // The bases of long letters span several shell chords. In the
    // widening zone, embed their roots up to another 0.85 mm. Keep
    // the crest and the shell fixed. U = -12.79 in Sidewall::Stroke.
    if (abs(TreadUV.x+12.79) < .005 && radius > 20. && radius < 22.7)
        bulge -= sign(LocalCM.y)*.085*smoothstep(.15,1.,riseCM)*smoothstep(floorCM-4.,floorCM-2.,bottom)*gain;
    push += gain*max(0.,curved-push);
}
// Hold the outer bead wire against the deformable side of the barrel.
if (FlangeCM >= 1. && LocalCM.y*TearSide > 0.) bulge *= smoothstep(-.14,.1,radius-FlangeCM);
float3 seat = DropCM > 0. ? float3(-down.x*push,bulge,-down.y*push) : float3(0.,0.,0.);

// CPD27 releases the loaded profile without moving the bend through
// individual tread blocks. The split and the slipping bead remain present.
// A wheel already touching the road always uses the loaded profile.
float rebound = PatchWeight > 0. ? 0. : saturate(PatchRebound);
seat *= 1.-rebound;
floorCM += DropCM*rebound;

// The tear and the unseated bead can be on different sides of the tyre.
float face = sign(LocalCM.y);
float retreat = face*BeadShift > 0. ? 2.5*clamp(BeadShift,-1.,1.)*smoothstep(5.,7.,wallY) : 0.;
float2 axis = float2(cos(TearAngle),sin(TearAngle));
// The two support sectors are disjoint (75 degrees minimum).
// Evaluate just one crease per vertex. The seat and bead move only once.
float opening = TearAmount;
[branch] if (SecondTearAmount > 0.)
{
    float2 other = float2(cos(SecondTearAngle),sin(SecondTearAngle));
    if (dot(p,other) >= .82*radius)
    {
        axis = other;
        opening = SecondTearAmount;
    }
}
float load = saturate(opening)*smoothstep(5.,8.,wallY);
if (face*TearSide <= 0. || dot(p,axis) < .82*radius || radius <= FlangeCM) load = 0.;
// The unprinted heel sits 2 mm below the lip. End before the closest
// stamp support, leaving the tread and the contact plane untouched.
bool heelBand = FlangeCM >= 1. && bent && radius < FlangeCM+.26 && LocalCM.y*TearSide > 5.4;
bool folds = FlangeCM >= 1. && (load > 0. || retreat != 0.);
bool embossed = folds && Stamped > .5 && abs(LocalCM.y) >= 8.;
float phase = 0.;
[branch] if (heelBand || embossed) phase = atan2(p.y,p.x);
float2 buckle = float2(0.,0.);
[branch] if (heelBand)
{
""" + RIM_PROFILE + r"""
    float heel = 1.-smoothstep(-.12,.26,radius-FlangeCM);
    buckle = -p*(dent*heel/max(.001,radius));
    if (retreat == 0.) seat.xz += buckle*smoothstep(5.4,7.2,wallY);
}

[branch] if (folds)
{
    // Test the arc in wheel space without a seam at ±pi. A completely
    // unseated tyre has no remaining fastened interval on this side.
    const float halfTurn = 3.141592654;
    float arc = clamp(BeadArc,.45,halfTurn);
    // R14 has a shallow first shoulder (3.6 mm instead of 6 mm).
    // Spread the bend over a larger angle while keeping the same bead travel.
    bool shallow = Stamped > .5 && FlangeCM > 20. && FlangeCM < 21.;
    float innerArc = arc-(shallow ? min(.93*arc,.72) : min(.52*arc,.45));
    float4 sector = float4(cos(BeadAngle),sin(BeadAngle),cos(arc),cos(innerArc));
    // Release the last hold gradually within one mesh segment. Narrowing
    // the angular ramp any further folds the triangles at the antipode.
    float closure = smoothstep(halfTurn-halfTurn/24.,halfTurn,arc);
    struct TearShape
    {
        float4 Offset(float2 q, float2 cut, float lip, float faceY, float2 gravity, float ground,
                      bool shortWall, float4 arcMask, float closeArc)
        {
            // Stop before the tread footprint, bead and opposite shoulder.
            float r = length(q);
            float clearance = ground-dot(q,gravity);
            float h = saturate((r-lip)/max(1.,28.48-lip));
            float band = smoothstep(0.,.45,h)*(1.-smoothstep(.69,1.,h));
            float2 along = float2(-cut.y,cut.x);
            float s = dot(q,along)+1.65*(h-.55);
            float w = band*(1.-smoothstep(6.,9.,abs(s)))*smoothstep(6.8,10.,clearance);
            // A raised trailing edge, a depressed crease and a softer second ridge.
            float fold = 1.48*(1.-smoothstep(0.,3.9,abs(s-2.1)))
                       - .81*(1.-smoothstep(0.,3.1,abs(s+1.45)))
                       + .51*(1.-smoothstep(0.,3.5,abs(s+5.2)));
            float split = clamp(s*.43,-1.,1.)*(1.-smoothstep(2.,7.,abs(s)));
            float2 pull = .49*split*along-.55*cut*(1.-smoothstep(0.,5.,abs(s)));
            float3 delta = w*float3(pull.x,faceY*fold,pull.y);
            // The heel slips inwards on its seat. Keep the shoulder supported
            // by the belt and leave flattened triangles at the footprint alone.
            float lobe = smoothstep(arcMask.z,arcMask.w,dot(q,arcMask.xy)/max(.001,r));
            lobe = lerp(lobe,1.,closeArc);
            float heel = 3.6*(1.-smoothstep(-.2,.20,r-lip));
            float slide = lobe*(1.-smoothstep(shortWall ? .02 : .05,.79,h))
                              *smoothstep(1.5,4.6,clearance+heel);
            // Limit the inward fold across the first shoulder near the road.
            float support = shortWall ? 1. : 1.-smoothstep(4.6,8.,clearance);
            slide *= 1.-.36*smoothstep(-.17,.42,r-lip)*support;
            return float4(delta,slide);
        }
        float3 Displace(float4 motion, float tear, float retreatCM, float2 q,
                        float r, float lip, float clearance)
        {
            float3 delta = tear*motion.xyz;
            float slip = retreatCM*motion.w;
            delta.y -= slip;
            // Compensate the 48-segment chord (~0.4 mm) over the rim barrel.
            float lift = .05*smoothstep(0.,.30,abs(slip)/2.5)*(1.-smoothstep(-.18,.20,r-lip));
            delta.xz += q * (max(0.,min(lift,clearance-.25))/max(.001,r));
            return delta;
        }
    };
    TearShape crease;
    float4 motion = 0.;
    bool onStamp = false;
    // The raised stamps lie on the 48 faceted sidewall of the factory mesh.
    // Interpolate the displacement of the supporting triangle at each stamp.
    // Local Y is deliberately excluded so the ink follows the same sidewall.
    [branch] if (embossed)
    {
        float4 rings = FlangeCM < 21. ? float4(FlangeCM < 20. ? 19.7 : 20.728668,23.11,23.796,26.148)
                                       : float4(22.7,24.76,25.236,26.868);
        const float pitch = .1308996938995747;
        float a = floor(-face*phase/pitch)*pitch;
        // sin/cos may shorten the sector axis enough to select a different
        // supporting ring. Restore its length and rotate by one 7.5 degree
        // chord, using the same constants as the barycentric projection.
        float2 e0 = normalize(float2(cos(a),-face*sin(a)));
        float2 e1 = .99144486137*e0+.13052619222*face*float2(e0.y,-e0.x);
        float v = max(0.,dot(p,float2(face*e0.y,-face*e0.x))/.13052619222);
        float r = dot(p,e0)+v*(1.-.99144486137);
        if (r >= rings.x-.001 && r <= rings.w+.001)
        {
            float2 edge = r < rings.y ? rings.xy : (r < rings.z ? rings.yz : rings.zw);
            float t = saturate((r-edge.x)/(edge.y-edge.x));
            float lo = min(1.-t,v/edge.x);
            float hi = clamp((v-(1.-t)*edge.x)/edge.y,0.,t);
            // P35TyreFlex subdivides each supporting triangle twice.
            // Reproduce that grid in barycentric coordinates for raised letters.
            float2 o = hi>0. ? e1*edge.x : e0*edge.x;
            float2 du = ((hi>0. ? e0*edge.y : e1*edge.x)-o)*.25;
            float2 dv = ((hi>0. ? e1 : e0)*edge.y-o)*.25;
            float2 grid = 4.*(hi>0. ? float2(t-hi,hi) : float2(lo,t));
            float2 cell = floor(grid);
            float2 f = frac(grid);
            if (f.x+f.y > 1.)
            {
                cell += 1.;
                f = 1.-f;
                o += cell.x*du+cell.y*dv;
                du = -du;
                dv = -dv;
            }
            else o += cell.x*du+cell.y*dv;
            float4 baseDelta = crease.Offset(o,axis,FlangeCM,face,down,floorCM,shallow,sector,closure);
            float4 b = crease.Offset(o+du,axis,FlangeCM,face,down,floorCM,shallow,sector,closure);
            float4 c = crease.Offset(o+dv,axis,FlangeCM,face,down,floorCM,shallow,sector,closure);
            motion = (1.-f.x-f.y)*baseDelta+f.x*b+f.y*c;
            onStamp = true;
        }
    }
    [branch] if (!onStamp)
    {
        motion = crease.Offset(p,axis,FlangeCM,face,down,floorCM,shallow,sector,closure);
        // A slipped heel follows the barrel at its actual axial position.
        // The embossed part of the wall above lies entirely outside this band.
        if (retreat != 0.) seat.xz += buckle*smoothstep(5.4,7.2,wallY-abs(retreat*motion.w));
    }
    seat += crease.Displace(motion,load,retreat,p,radius,FlangeCM,floorCM-bottom);
}
float3 result = road.Seat(LocalCM,seat,DropCM*(1.-rebound),FlangeCM,TearSide,TreadUV.x,down);
// Split tread compression. Keep the nominal 4 mm of rolling allowance
// from swallowing the channels while the tyre still has travel. Map the
// folded surface as one piece, including the cut lips and the MT blocks.
// Clearance and travel are in local centimetres.
float travelCM = floorCM-FlangeCM;
[branch] if (road.Heel && Stamped > .5 && PatchWeight > 0. && widest > .9 &&
             FlangeCM > 18. && FlangeCM < 20. && travelCM > .3 && DropCM > 0.)
{
    float radial = length(road.N.xz);
    float2 contactDown = -road.N.xz/max(.5,radial);
    float gap = clamp(floorCM-road.Height/max(.5,radial),0.,.4);
    float loadTread = smoothstep(.05,.25,PatchWeight)*smoothstep(.9,1.,widest)
                    * smoothstep(0.,.06,DropCM);
    // Pin the bead and the first 3 mm above it. Retain a quarter of
    // the allowance to keep a contact patch between adjacent vertices.
    float reach = dot(LocalCM.xz+result.xz,contactDown);
    float band = saturate((reach-FlangeCM-.3)/(travelCM-.3));
    float stroke = .75*gap*loadTread*band;
    [branch] if (travelCM < 2.9)
    {
        // At full crush only 4.5 mm remain above the protected strip.
        // Limit strain and ease in from zero slope at the bead. Pulling
        // the entire 3 mm through this strip would invert the cut lips.
        // The folded shoulder can project onto the bead in a banked
        // landing. Use its undeformed radius to keep the seated wire
        // fixed while allowing the outside rubber to move closer in.
        float allowanceCM = .20*smoothstep(.30,.60,radius-FlangeCM);
        float clearance = reach-FlangeCM-.3+allowanceCM;
        float spanCM = travelCM-.3+allowanceCM;
        float folded = saturate(clearance/spanCM);
        float taper = 1.;
        if (road.Trail)
        {
            // Only the wide MT needs extra reach on its lower shoulder.
            // Blend half the bank depth over 3.5 mm above the bead.
            float camber = clamp(-(LocalCM.y+result.y)*road.N.y/max(.5,radial),0.,.3);
            float shoulderBias = .5*camber*saturate(clearance/.35);
            folded = saturate((clearance+shoulderBias)/spanCM);
            // Keep a radial slope through the thin exposed MT layers.
            // In a banked landing a flat lip can collapse in float32.
            float splitFace = saturate(sign(LocalCM.y)*TearSide)*smoothstep(.2,.4,10.23*abs(road.N.y));
            taper -= .15*splitFace*smoothstep(7.,8.3,wallY)*smoothstep(21.55,25.55,dot(LocalCM.xz,contactDown));
        }
        // With a displaced MT bead two corners of the lip can already
        // be pinned. Approach them more gently from the moving side.
        float profile = road.Trail ? sqrt(folded) : sqrt(sqrt(folded));
        float shortStroke = min(.75*gap,.45*(travelCM-.3))*loadTread*folded*profile*taper;
        stroke = lerp(shortStroke,stroke,smoothstep(.9,2.9,travelCM));
    }
    // With strong camber the hub can be clear while one shoulder still
    // crosses the road. Measure that wall after seating, in world cm.
    // Spread the lift across the fold to avoid shearing the MT bevels.
    float yCM = LocalCM.y+result.y;
    // Use one tilt weight for the whole bank so adjacent MT blocks
    // and the thin layers behind them load together.
    float bankLoad = smoothstep(.85,1.25,-10.23*road.N.y*sign(yCM));
    float overlapCM = -(road.Height+dot(road.N,LocalCM+result))-radial*stroke;
    float rimGuard = smoothstep(.30,.60,radius-FlangeCM)*smoothstep(6.,9.,abs(yCM));
    float crush = 1.-smoothstep(.9,2.9,travelCM);
    float liftCM = .22*min(.45,max(0.,overlapCM))*smoothstep(0.,.15,overlapCM);
    stroke += liftCM*crush*bankLoad*rimGuard*loadTread/max(.5,radial);
    result.xz -= contactDown*stroke;
}
// CPD 30/31 point towards the pinch in rotating tyre space, in local cm.
// Work on the already torn surface. The same map bends the cut lips,
// threads and mould marks. No displacement below the bead or at the road.
[branch] if (pressed)
{
    float2 normal = arch*rsqrt(max(1.e-12,dot(arch,arch)));
    float span = max(1.,28.48-FlangeCM-.5);
    float2 q = LocalCM.xz+result.xz;
    float t = saturate((dot(q,normal)-FlangeCM-.5)/span);
    float free = smoothstep(1.,5.,floorCM-bottom)*smoothstep(.10,.60,t);
    // Peak travel <= 40% of the span. The quadratic ramp leaves at
    // least 20% of the original tread depth, even against a locked wheel.
    result.xz -= arch*(free*t*t);
    result.y += (LocalCM.y+result.y)*(.042*free*16.*t*t*(1.-t)*(1.-t)*length(arch)/(.4*span));
}
return result;
"""

# Зерно матрицы на неокрашенном пластике и вулканизованной резине.
# P35M хранит roughness/metallic в UV0, потому высоту задаём в локальных
# сантиметрах. Вдали остаётся только усреднённый отклик микрограней.
MOULD_FINISH = """
MouldSlope = float3(0.,0.,0.);
float3 c = Pigment.rgb;
float peak = max(c.r,max(c.g,c.b));
float chroma = peak-min(c.r,min(c.g,c.b));
float mask = (1.-smoothstep(.06,.16,SourceMetal))*(1.-smoothstep(.022,.06,chroma));
mask *= (1.-smoothstep(.075,.155,peak))*smoothstep(.30,.48,SourceRough);
mask *= float(all(UV0 <= -11.999) && all(UV0 >= -13.001));
#if P35_TYRE
    mask *= smoothstep(18.2,19.2,length(LocalCM.xz));
    float smoothRough = clamp(SourceRough,.60,.96);
    float cell = .104;
#else
    // Окрашенные накладки, полированные вставки и ткань остаются как были.
    mask *= (1.-smoothstep(.76,.88,SourceRough))*smoothstep(49.,64.,abs(LocalCM.y)+max(0.,abs(LocalCM.x)-94.));
    float smoothRough = clamp(.195+.63*SourceRough,.46,.70);
    float cell = .068;
#endif
float rough = lerp(SourceRough,smoothRough,mask);
#if PIXELSHADER && !RAYTRACINGSHADER
    float footprint = max(length(ddx(LocalCM)),length(ddy(LocalCM)));
    float fine = 1.-smoothstep(.34,1.06,footprint/cell);
    [branch] if (mask>.001 && fine>.001) {
        // Трёхмерное поле высоты с аналитическим градиентом. На швах UV
        // значение и обе производные не меняются, в отличие от тайла UV0.
        float3 p = LocalCM/cell;
        float3 f = frac(p);
        float3 t = f*f*(3.-2.*f);
        float3 d = 6.*f*(1.-f);
        uint3 k = uint3(int3(floor(p)));
        uint h = k.x*1597334677u+k.y*3812015801u+k.z*2798796415u;
        uint4 a = h+uint4(0u,1597334677u,3812015801u,1114383182u);
        uint4 b = a+2798796415u;
        a ^= a>>16; a *= 2246822519u; a ^= a>>13;
        b ^= b>>16; b *= 2246822519u; b ^= b>>13;
        float4 low = float4(a & 65535u)/65535.;
        float4 high = float4(b & 65535u)/65535.;
        float4 xy = lerp(low,high,t.z);
        float2 row = lerp(xy.xz,xy.yw,t.x);
        float4 dz = high-low;
        float3 slope = d*float3(lerp(xy.y-xy.x,xy.w-xy.z,t.y),row.y-row.x,
                                lerp(lerp(dz.x,dz.y,t.x),lerp(dz.z,dz.w,t.x),t.y));
        float3 n = normalize(Axis);
        MouldSlope = -.155*mask*fine*(slope-n*dot(n,slope));
        rough += mask*fine*.125*(lerp(row.x,row.y,t.y)-.5);
    }
#endif
return saturate(rough);
"""

TYRE_SKIN = """
RubberSlope = float3(0.0,0.0,0.0);
float across = abs(TreadUV.y-.5);
float shoulder = smoothstep(.22,.31,across);
float trackRough = lerp(.88,.70,SemiSlick);
float sideRough = lerp(.805,.865,SemiSlick);
float grooves = 1.0-smoothstep(.035,.26,Tone.r);
float rubber = lerp(trackRough,sideRough,shoulder);
rubber += .056*(.43-Tone.r) + grooves*lerp(.095,.012,SemiSlick);
#if PIXELSHADER && !RAYTRACINGSHADER
    float3 dx = ddx(LocalCM), dy = ddy(LocalCM);
    float2 tx = ddx(TreadUV), ty = ddy(TreadUV);
    float3 face = cross(dx,dy);
    float area2 = dot(face,face);
    float pitch = max(length(dx),length(dy));
    float detail = 1.0 - smoothstep(.28,.92,pitch);
    [branch] if (detail > 0.0 && area2 > 1.e-15) {
        // Centre the finite differences. A footprint of at least one
        // texel per side avoids unstable slopes on magnified lettering.
        float2 size = float2(2048.,512.);
        float2 steps = clamp(1.0/max(float2(length(tx*size),length(ty*size)),.01),.5,12.0);
        float2 sx = tx*steps.x, sy = ty*steps.y;
        #define P35_HEIGHT(uv) Texture2DSampleGrad(TreadHeight,TreadHeightSampler,uv,tx,ty).r
        float2 diff = float2(P35_HEIGHT(TreadUV+sx)-P35_HEIGHT(TreadUV-sx),
                             P35_HEIGHT(TreadUV+sy)-P35_HEIGHT(TreadUV-sy));
        #undef P35_HEIGHT
        float2 delta = (.175*.5)*diff/steps;
        float3 gradient = (delta.x*cross(dy,face)+delta.y*cross(face,dx))/area2;
        RubberSlope = -detail*gradient*rsqrt(1.0+2.4*dot(gradient,gradient));
    }
#endif
return clamp(SourceRough*rubber,.63,1.0);
"""
# Три линейных атласа из workshop.js (floorMaterial, aggregate, wear)
# и shopmetal.js (shopMetal). Материалы гаража используют собственную
# папку: общие MI_1 у города и машин не меняются. Каналы RGB по порядку:
#   Concrete — шероховатость, потёртости и следы масла, неоднородность.
#   Mineral — нормаль XY, контраст каменной крошки из A исходной карты.
#   Steel — высота, шероховатость и металлическое покрытие.
# Линейные данные рельефа и износа, отдельно от входов с декодированием sRGB.
WORKSHOP_MAPS = {"Concrete": ("g_concrete", 2048, 2048), "Mineral": ("g_mineral", 512, 512),
                 "Steel": ("g_steel", 512, 256), "SlabNR": ("g_slab_nr", 2048, 2048),
                 "PlasterNR": ("g_plaster_nr", 1024, 1024), "EnamelNR": ("g_enamel_nr", 1024, 1024),
                 "BrickNR": ("g_brick_nr", 1024, 1024)}
WORKSHOP_ALBEDO = {"Labels": ("g_labels", 1024, 1024), "Slab": ("g_slab", 2048, 2048),
                    "Plaster": ("g_plaster", 1024, 1024), "Enamel": ("g_enamel", 1024, 1024),
                    "Brick": ("g_brick", 1024, 1024)}
WORKSHOP_INPUTS = {**WORKSHOP_MAPS, **WORKSHOP_ALBEDO}

# Скан в sRGB и пара к нему в линейном пространстве. RG задаёт XY
# нормали OpenGL, B хранит шероховатость. Альфа в сканах не используется.
WORKSHOP_COLORS = ("g_slab", "g_plaster", "g_brick", "g_enamel")
WORKSHOP_SCANS = WORKSHOP_COLORS + tuple(k + "_nr" for k in WORKSHOP_COLORS)
WORKSHOP_SRGB = {key for key, _, _ in WORKSHOP_ALBEDO.values()} | {"g_wall", "g_poster"}

WORKSHOP_SIZES = {key: (w, h) for key, w, h in WORKSHOP_INPUTS.values()}
WORKSHOP_SIZES.update(g_wall=(2048, 2048), g_wall_n=(2048, 2048), g_poster=(2048, 1024))

# Свет на двух границах воздух/стекло. Слой клея у триплекса близок по
# коэффициенту преломления к стеклу. Внутренний луч проходит больший путь
# в толще материала, кромки поглощают больше света. Трещины накладываем
# затем, они сохраняют своё покрытие при любом угле обзора.
WINDSCREEN = """
float base = saturate(BaseOpacity);
// Только стёкла заводского кузова и рассеиватели автомобильных фар.
// Более тонкое боковое стекло без межслойной плёнки и с зелёным торцом.
bool nativePane = Windscreen>.5 && all(UV0>=float2(2.,0.)) && all(UV0<=float2(3.,1.));
bool polycarbonate = VehicleLens>.5;
float side = smoothstep(.58,.85,abs(LocalNormal.y));
if (nativePane) base = lerp(LocalNormal.x>0. ? .205 : .305,.28,side);
float eta = polycarbonate ? 1.586 : 1.52;
float f0 = ((eta-1.)/(eta+1.))*((eta-1.)/(eta+1.));
float coatMask = polycarbonate ? 1. : Windscreen;
PaneRoughness = nativePane ? lerp(.048,.058,side) : (polycarbonate ? .072 : SourceRough);
float cosine = saturate(abs(dot(UnitView,UnitNormal)));
float inside = sqrt(1.0-(1.0-cosine*cosine)/(eta*eta));
float f = f0+(1.0-f0)*pow(1.0-cosine,5.0);
float transmit = pow(1.0-base,1.0/inside)*(1.0-f)/(1.0+f);
// Default Lit stores a dielectric's F0 in 0..0.08. The rear face is
// attenuated twice by the existing absorptive tint on its round trip.
float second = (1.0-base)*(1.0-f0);
PaneSpecular = lerp(.5, saturate(f0*(1.0+second*second)/.08),coatMask);
// The native MI_2 panes are tagged at bake time. Imported UVs are untouched.
float2 uv = UV0 - float2(2.,0.);
bool rear = LocalCM.x < -55. && LocalNormal.x < -.35;
bool front = LocalCM.x > 8. && LocalNormal.x > .35;
bool pane = (rear || front) && abs(LocalNormal.y)<.3 && LocalCM.z>80.
    && all(uv>=0.) && all(uv<=1.) && Windscreen>.5;
// Signed distance to a rounded aperture. The lower strip covers the
// urethane and the foot of the windscreen wipers.
float2 q = abs((uv-float2(.5,.49))*float2(1.8,1.))-float2(.793,.38);
float edge = length(max(q,0.))+min(max(q.x,q.y),0.)-.07;
float pixel = max(.0006,fwidth(edge));
float ink = smoothstep(-.56*pixel,.56*pixel,edge);
float2 dots = frac(uv*float2(228.,126.))-.5;
float dotMask = 1.-smoothstep(.15,.39,length(dots));
ink = max(ink, smoothstep(-.023,0.,edge)*lerp(dotMask,.22,smoothstep(.001,.006,pixel)));
// Printed copper traces and narrow bus bars. Integrate thin wires
// across the pixel footprint to prevent shimmer at driving distance.
float2 gap = float2(abs(abs(uv.x-.5)-.466),abs(frac((uv.y-.49)*14.)-.5)/14.);
float2 span = max(float2(.0016,.00125),fwidth(uv));
float2 lines = saturate((.5*span + float2(.0016,.00063)-gap)/span)
             - saturate((.5*span - float2(.0016,.00063)-gap)/span);
float wire = (pane && rear) ? .87*max(lines.x,lines.y*step(abs(uv.x-.5),.466))
    *(1.-smoothstep(.40,.41,abs(uv.y-.49))) : 0.;
ink = pane ? ink : 0.;
float3 shade = nativePane ? GlassColor.rgb+float3(.0015,.007,.0055)*(1.+.3*side)/inside : GlassColor.rgb;
// У бесцветного поликарбоната почти нет диффузного рассеяния.
// Оставляем янтарный пигмент поворотника и отражение обеих поверхностей.
if (polycarbonate) shade *= lerp(.065,1.,smoothstep(.13,.47,shade.r-shade.b));
PrintedColor = lerp(lerp(shade,float3(.0021,.0024,.0027),ink),float3(.19,.071,.027),wire);
return lerp(lerp(base,1.-transmit,coatMask),.995,max(ink,wire));
"""

# Общий масштаб для всех участков Харовска. RG карты Mineral кодируют
# наклон, B — неоднородность. Градиент в мировом пространстве не зависит
# от направления UV, в том числе на одноцветных опорах и ограждениях.
STREET = """
float3 p = float3(WorldCM)*.01;
float3 axis = normalize(Axis);
float3 w = axis*axis;
w *= w;
w /= max(dot(w,float3(1.,1.,1.)),.00001);
float3 q = p*1.65;
float3 mx = Texture2DSample(Mineral,MineralSampler,q.yz).rgb-.5;
float3 my = Texture2DSample(Mineral,MineralSampler,q.xz).rgb-.5;
float3 mz = Texture2DSample(Mineral,MineralSampler,q.xy).rgb-.5;
float3 slope = w.x*float3(0.,mx.rg) + w.y*float3(my.r,0.,my.g) + w.z*float3(mz.rg,0.);
float grain = dot(w,float3(mx.b,my.b,mz.b));
// Отдельный рассеиватель. Крупный блик на стекле и мелкая призматическая
// насечка видны днём, при отдалении камеры остаётся усреднённый материал.
[branch] if (StreetLens>.5)
{
    float2 cells = p.xy*92.;
    float2 visible = float2(0.,0.);
#if PIXELSHADER && !RAYTRACINGSHADER
    visible = 1.-smoothstep(.12,.47,fwidth(cells));
#endif
    float2 ribs = sin(frac(cells)*6.2831853)*visible;
    float3 facet = float3(ribs*.081,0.)+slope*.078;
    SlopeWS = facet-axis*dot(axis,facet);
    Finish = float2(clamp(.21+.09*grain-.054*Wetness,.105,.36),0.);
    return float3(.39,.425,.445)*(1.+.128*grain+.032*(ribs.x+ribs.y));
}
// Вертикальные потёки и пятна выветривания имеют разные размеры.
// Вершины соседних кварталов с одной позицией дают одинаковый рисунок.
float2 streakUV = float2(dot(p.xy,float2(.61,.79))*1.27,p.z*.145);
float streak = Texture2DSample(Concrete,ConcreteSampler,streakUV).b;
float patch = Texture2DSample(Concrete,ConcreteSampler,p.xy*.092+p.z*float2(.071,-.056)).b;
float down = saturate(-axis.z);
float wall = 1.-abs(axis.z);
float dust = smoothstep(.47,.78,patch*.58+streak*.42)*(1.-down);
float runoff = smoothstep(.54,.81,streak)*wall;
float bare = 1.-saturate(HasNormal);
float oxide = smoothstep(.23,.34,SourceMetal)*(1.-smoothstep(.42,.58,SourceMetal))
            * smoothstep(.68,.84,SourceRough)*bare;
float rust = oxide*smoothstep(.29,.68,.54*patch+.46*streak+grain*.38);
float wet = saturate(Wetness)*(1.-down)*(.32+.63*saturate(axis.z)+.28*runoff);
float rough = SourceRough + (.115*bare+.046)*grain + .072*dust;
float metal = SourceMetal*(1.-.83*rust)*(1.-.25*dust);
float3 c = Pigment.rgb*(1.+grain*(.18+.19*bare)-.18*dust-.08*runoff);
c = lerp(c,c*float3(1.09,.61,.34)+float3(.033,.009,.002),rust*.83);
rough = lerp(rough,.92,rust);
Finish = float2(clamp(lerp(rough,.16+.21*rough,wet),.085,.99),saturate(metal));
SlopeWS = (slope-axis*dot(axis,slope))*(.15+.34*bare+.32*rust)*(1.-.54*wet);
return max(c,0.)*(1.-wet*(.28-.2*metal));
"""

WORKSHOP = """
float3 albedo = Pigment.rgb;
float rough = SourceRough;
float metal = SourceMetal;
float3 n = OriginalNormal;
float3 p = .01 * LocalCM;
float3 face = abs(Axis);
float2 uv = face.z > max(face.x,face.y) ? p.xy : float2(face.x>face.y ? p.y : p.x,-p.z);
float steelMask = 0.;
float2 turn = float2(.8*uv.x-.6*uv.y,.6*uv.x+.8*uv.y);
float pixel = 0.0;
#if PIXELSHADER && !RAYTRACINGSHADER
    pixel = max(length(ddx(p)),length(ddy(p)));
#endif
float nearDetail = 1.0-smoothstep(.002,.012,pixel);
#define P35_GRIT(U) Texture2DSample(Mineral,MineralSampler,U).rgb
#define P35_BAY(U) Texture2DSample(Concrete,ConcreteSampler,U).rgb
#define P35_SHEET(U) Texture2DSample(Steel,SteelSampler,U).rgb
// Slot 1. The 20 m slab map is unique. Aggregate repeats every 2.5 m,
// not at the scale of the entire building. Two grain sizes share a mip chain.
[branch] if (GarageRole>0.5 && GarageRole<1.5)
{
    // UV0 spans 20 m. Preserve the non-repeating cracks, tyre tracks and
    // stains below. Their mask also flattens the grain inside oil films.
    float2 slabUV = Texcoord * (20./3.);
    float3 slabRGB = Texture2DSample(Slab,SlabSampler,slabUV).rgb;
    float3 slabNR = Texture2DSample(SlabNR,SlabNRSampler,slabUV).rgb;
    float2 st = Texcoord * 8.;
    float3 large = P35_GRIT(st);
    float3 fine = P35_GRIT(float2(.8*st.x-.6*st.y,.6*st.x+.8*st.y)*3.55);
    float3 finish = P35_BAY(Texcoord);
    float pores = ((large.b-.5)*.88+(fine.b-.5)*1.26)*lerp(.62,1.,nearDetail);
    float seep = P35_BAY(turn*.23+.146).b;
    float polished = smoothstep(.42,.70, .55*seep+.45*finish.b+.16*(.64-finish.r));
    float oil = smoothstep(.046,.34,finish.g);
    float wear = saturate(.63*polished+.89*oil);
    float fissure = 1.-smoothstep(.023,.077,albedo.r);
    float2 edge = abs(frac((Texcoord*20.-10.-float2(-9.58,-6.86))/4.1+.5)-.5)*4.1;
    float joint = (1.-smoothstep(.004,.028,min(edge.x,edge.y)))*(.45+.55*fissure);
    float stain = saturate(.17*fissure+.63*oil+.45*joint+.15*polished);
    albedo *= lerp(float3(.82,.83,.87),float3(.32,.27,.21),stain);
    float3 aggregate = clamp(slabRGB / float3(.093,.094,.090),.24,2.55);
    albedo *= lerp(aggregate,1.,.38*wear) * max(.43,1.+.52*pores) * (.79+.4*finish.b);
    rough = clamp(.085+.91*finish.r-.16*pores-.39*wear+.12*joint,.235,.94);
    // Worn yellow bay corners, 74 mm enamel on the slab. Keep the centre
    // open along the wheel tracks. No coplanar decal over the floor.
    float2 q = abs(p.xy);
    float band = min(max(abs(q.y-1.63), abs(q.x-2.02)-.94),
                     max(abs(q.x-2.96), abs(q.y-1.37)-.26));
    float feather = clamp(pixel*.55,.004,.034);
    float coverage = 1.-smoothstep(.037-feather,.037+feather,band);
    float flakes = smoothstep(.36,.59,.49*finish.b+.31*seep+.2*slabNR.b);
    float paint = coverage*flakes*(1.-.84*oil)*.83;
    albedo = lerp(albedo,albedo*float3(2.65,1.65,.36),paint);
    rough = lerp(rough,.49+.11*pores,paint);
    float2 b = fine.rg*2.-1.;
    float2 rock = large.rg*2.-1.+.68*float2(.8*b.x+.6*b.y,-.6*b.x+.8*b.y);
    // Dents in the expansion joints and broken edges affect grazing highlights.
    float2 e = float2(1./2048.,0.);
    float2 lip = float2(P35_BAY(Texcoord+e.xy).r-P35_BAY(Texcoord-e.xy).r,
                        P35_BAY(Texcoord+e.yx).r-P35_BAY(Texcoord-e.yx).r);
    float2 chip = slabNR.rg*2.-1.;
    float2 slope = chip*rsqrt(max(.12,1.-dot(chip,chip)))+rock*lerp(.18,.28,nearDetail);
    n = float3((slope*(1.-.53*wear)-lip*(.24+.48*joint))*float2(1.,-1.),1.);
    rough = clamp(rough+.85*(slabNR.b-.541)-.08*polished,.17,.96);
}
// Slot 2. Baked brick and painted plaster. The foot of the wall gets
// dark damp patches; the top has much finer streaks down the mortar.
else if (GarageRole>1.5 && GarageRole<2.5)
{
    // Walls use a world-scale projection in the local space of SM_garage.
    // Keep mortar in one coordinate system across all wall segments.
    bool masonry = SourceRough < .87;
    float2 wallUV = uv*.5;
    float3 surfNR;
    if (masonry)
    {
        // Replace painted-in mortar completely. A second bond would ghost
        // through the relief under oblique light.
        float3 brick = Texture2DSample(Brick,BrickSampler,wallUV).rgb;
        albedo = Tint.rgb * lerp(brick, dot(brick,float3(.31,.59,.10)).xxx,.42)*1.36;
        surfNR = Texture2DSample(BrickNR,BrickNRSampler,wallUV).rgb;
        n = float3(0.,0.,1.);
    }
    else
    {
        float3 plaster = Texture2DSample(Plaster,PlasterSampler,wallUV).rgb;
        surfNR = Texture2DSample(PlasterNR,PlasterNRSampler,wallUV).rgb;
        albedo *= clamp(plaster/float3(.407,.367,.351),.21,1.85);
        n = float3(n.xy*.39,1.);
    }
    float3 sand = P35_GRIT(uv*.99);
    float smudge = P35_BAY(uv*.23).b;
    float streak = P35_BAY(uv*float2(.67,.085)).b;
    float skirt = 1.-smoothstep(.02,.39+.60*smudge,max(0.,p.z));
    float leak = saturate(skirt*(.72+.57*streak)+.36*smoothstep(.5,.79,streak));
    float grit = (sand.b-.5)*.38;
    albedo *= lerp(float3(.92,.95,.98),float3(.45,.40,.32),leak)*(.75+.44*smudge+grit);
    float2 bevel = surfNR.xy*2.-1.;
    float flipU = face.x>face.y ? -sign(Axis.x) : sign(Axis.y);
    n.xy += float2(flipU,-1.) * bevel * rsqrt(max(.10,1.-dot(bevel,bevel)))+(sand.rg-.5)*.27;
    rough = clamp(surfNR.b-.105*leak-.21*grit,.48,.985);
}
// Slot 3. Door and cabinet atlas. Rust is dielectric; bare steel glints at chips.
// The carton cell shares the atlas but has a paper finish.
else if (GarageRole>2.5 && GarageRole<3.5)
{
    float3 sheet = P35_SHEET(Texcoord);
    float2 e = float2(1./512.,0.);
    float2 f = float2(0.,1./256.);
    float2 dent = float2(P35_SHEET(Texcoord+e).r-P35_SHEET(Texcoord-e).r,
                         P35_SHEET(Texcoord+f).r-P35_SHEET(Texcoord-f).r);
    float3 dust = P35_GRIT(uv*.92);
    float streak = P35_BAY(uv*float2(.77,.10)).b;
    float soot = saturate(.38*(1.-smoothstep(0.,1.,p.z))+.53*smoothstep(.53,.81,streak));
    albedo *= (.98-.46*soot+.25*(dust.b-.5));
    rough = clamp(sheet.g+.10*soot+.15*(.5-dust.b),.22,.985);
    metal = saturate(sheet.b*(1.-.64*soot));
    // The box in the bottom strip is uncoated cardboard.
    steelMask = (Texcoord.y>.78125 && Texcoord.x>.4375 && Texcoord.x<.546875) ? 0. : 1.;
    n.xy += dent*float2(-.76,.76)+.22*(dust.rg-.5);
}
// Slot 4. Hardware keeps the per-vertex PBR pair, even on untextured props.
// Broad rubbed patches shift reflections without turning paint into chrome.
else if (GarageRole>3.5 && GarageRole<4.5)
{
    float3 dust = P35_GRIT(uv*1.28);
    float wipe = P35_BAY(turn*.36).b;
    float scratch = smoothstep(.66,.9,P35_GRIT(uv*float2(.17,3.8)).b)*nearDetail;
    float grime = (.27+.61*(1.-smoothstep(.0,.78,p.z)))*smoothstep(.31,.71,wipe);
    float steel = smoothstep(.05,.65,metal);
    steelMask = smoothstep(.31,.55,metal)*smoothstep(.22,.48,rough);
    // Dust collects on upward faces. Edges that get handled retain glints.
    float settled = smoothstep(.65,.96,Axis.z)*(.16+.36*grime)*smoothstep(.26,.68,wipe);
    albedo = lerp(albedo,float3(.184,.157,.117),settled);
    rough = lerp(rough,.87,settled);
    metal *= 1.-settled;
    albedo *= 1.-.32*grime+.21*(dust.b-.5)+.12*steel*scratch;
    rough = clamp(rough+.18*grime-.19*steel*scratch+.12*(.5-dust.b),.105,.98);
    metal *= 1.-.43*grime;
    n.xy += (dust.rg-.5)*lerp(.2,.51,steel) + float2(.0,.055*scratch);
    // Только два стола исходного garage.p35. В локальной системе каждого
    // начало продольной шкалы в середине, глубина возрастает от стены.
    bool northBench = p.y > 8.72 && abs(p.x+3.49)<2.421;
    bool eastBench = p.x > 8.72 && abs(p.y-5.67)<2.421;
    if (northBench || eastBench)
    {
        float along = northBench ? -p.x-3.49 : p.y-5.67;
        float depth = 10.-(northBench ? p.y : p.x);
        if (abs(p.z-.995)<.002 && face.z>.99 && depth>.169 && depth<1.271)
        {
            // Стружка и смазка возле тисков, след снятого диска и затёртый передний кант.
            float oilFilm = smoothstep(.32,.65,wipe+.19*(dust.b-.5));
            float vise = smoothstep(1.62,2.,abs(along));
            float ring = 1.-smoothstep(.005,.019+min(.02,pixel),
                         abs(length(float2(along-.70,depth-.82))-.134));
            float cut = smoothstep(1.22,1.27,depth);
            float residue = saturate(oilFilm*(.61+.28*vise)+.62*ring);
            albedo *= lerp(float3(.86,.83,.79),float3(.18,.12,.08),residue);
            rough = clamp(rough-.18*residue-.21*cut,.19,.86);
            metal = saturate((metal+.42*cut)*(1.-residue));
        }
        if (abs(depth-.32)<.002 && p.z>1.04 && p.z<2.42 && face.z<.01)
        {
            // Перфорация заднего экрана. На дистанции заменяем решётку
            // средней площадью отверстий, чтобы сетка не рябила на облёте.
            float2 cell = frac(float2(along,p.z)*25.+.5)-.5;
            float rim = length(cell);
            float hole = 1.-smoothstep(.074,.15,rim);
            albedo *= 1.-.82*lerp(.04,hole,nearDetail);
            n.xy += cell*(3.5*nearDetail*(1.-smoothstep(.11,.18,rim)));
        }
    }
}
// Separate the paper, pile, enamel signs and painted skirting in g_wall.
// Atlas coordinates include a gutter, so cuts fall outside the visible print.
else if (GarageRole>4.5)
{
    bool poster = GarageRole>5.5;
    // Garage labels share the opaque poster section. Only Mark() writes U > 1.
    if (poster && Texcoord.x>1.)
        albedo = Tint.rgb * Texture2DSample(Labels,LabelsSampler,Texcoord-float2(1.,0.)).rgb;
    bool paper = poster || (Texcoord.x<.5 && Texcoord.y<.328125);
    bool pile = !poster && Texcoord.x<.5 && Texcoord.y>.328125 && Texcoord.y<.65625;
    float3 thread = P35_GRIT(uv*1.9);
    float patina = P35_BAY(uv*.38).b;
    if (pile)
    {
        // Across the 3.28 m carpet, a knot every 3.6 mm. Fade the periodic
        // component before a single pixel spans a pair of threads.
        float resolve = 1.-smoothstep(.00065,.00175,pixel);
        float2 wave = sin(6.2831853*uv*float2(278.,325.));
        float nap = (thread.b-.5)*nearDetail;
        n.xy += .115*wave*resolve+.31*(thread.rg-.5);
        albedo *= 1.+.31*nap+.078*wave.x*wave.y*resolve;
        rough = clamp(.94+.14*nap+.09*(patina-.5),.83,.99);
    }
    else if (paper)
    {
        // Absorbent fibres, with a smoother finish in heavily inked areas.
        float ink = 1.-smoothstep(.055,.42,dot(albedo,float3(.21,.72,.07)));
        rough = clamp((poster ? .66 : .80)-.085*ink+.19*(thread.b-.5),.49,.92);
        n.xy += (thread.rg-.5)*.19;
    }
    else if (Texcoord.y>.835)
    {
        float dirt = (1.-smoothstep(.0,.72,p.z))*smoothstep(.21,.73,patina);
        float3 fleck = Texture2DSample(Plaster,PlasterSampler,uv*.5).rgb;
        float3 finish = Texture2DSample(PlasterNR,PlasterNRSampler,uv*.5).rgb;
        albedo *= lerp(1.,clamp(fleck/float3(.407,.367,.351),.24,1.65),.78)*(1.-.35*dirt);
        rough = clamp(finish.b-.24+.12*dirt,.35,.96);
        n.xy += (finish.rg-.5)*float2(1.56,-1.56);
    }
    else
    {
        rough = clamp(.38+.20*patina+.22*(thread.b-.5),.24,.71);
        n.xy += (thread.rg-.5)*.15;
    }
}
// Local scratches in the paint and oxide beneath. Do not let corrosion
// grey out cardboard labels, polished wrenches, rubber hoses or paper.
if (steelMask>.001)
{
    float2 metalUV = uv*.5;
    float3 enamel = Texture2DSample(Enamel,EnamelSampler,metalUV).rgb;
    float3 relief = Texture2DSample(EnamelNR,EnamelNRSampler,metalUV).rgb;
    float corrosion = steelMask*smoothstep(.110,.160,enamel.r-enamel.b);
    corrosion *= lerp(.77,1.,1.-smoothstep(.08,1.12,p.z));
    float3 modulation = clamp(enamel/float3(.1854,.157,.0941),.34,1.84);
    albedo *= lerp(1.,modulation,.63*steelMask);
    albedo = lerp(albedo,float3(.15,.055,.014),.55*corrosion);
    rough = clamp(rough+steelMask*(relief.b-.820)+.21*corrosion,.14,.97);
    metal *= 1.-corrosion;
    n.xy += (relief.xy*2.-1.)*float2(1.,-1.)*1.85*steelMask;
}
#undef P35_BAY
#undef P35_GRIT
#undef P35_SHEET
Finish = float2(rough,metal);
NormalTS = normalize(n);
return saturate(albedo);
"""


def workshop_role(row):
    """Опознаём материалы мастерской независимо от нумерации после экспорта."""
    if row["emission"] > 0.:
        return 0
    if not row["base"]:
        return 4
    if row["normal"]:
        if row["metallic"] > .3:
            return 4
        return 1 if row["roughness"] == .9 else 2
    if row["metallic"] == 1 and row["roughness"] == 1:
        return 3
    if row["metallic"] == 0.:
        return {.78: 5, .73: 6}.get(row["roughness"], 0)
    return 0


TREE_CELLS = "t_tree_cells"
GROUND_MAPS = {"base": "BaseMap", "normal": "NormalMap",
               "yardBase": "YardMap", "yardNormal": "YardNormal",
               "mudBase": "MudMap", "mudNormal": "MudNormal"}
PITCH_MAPS = {key: "Pitch" + key for key in ("GrassBase", "GrassNormal", "TrackBase", "TrackNormal", "Layout")}
KUBENA_MAPS = {"flow": "KubenaFlow", "depth": "KubenaDepth"}
BALLAST_MAPS = {key: "Ballast" + key for key in ("Base", "Normal")}
PLATFORM_MAPS = {key: "Platform" + key for key in ("Base", "Normal", "Runs")}
LANDSCAPE_MAPS = {"Ballast": BALLAST_MAPS, "Platform": PLATFORM_MAPS, "Kubena": KUBENA_MAPS, "Pitch": PITCH_MAPS, "Ground": GROUND_MAPS, "Meadow": {}, "Canopy": {"base": "BaseMap"},
                  "Spruce": {"base": "BaseMap"}}
SPRUCE_MODELS = ("nature_8", "nature_9", "nature_10")

# Входы и маски ground3 из js/mats.js. Второй повёрнутый слой на каждый
# материал скрывает повтор текстуры. Соседние участки используют общие UV0.
GROUND = """
float4 scales = 1.0 / float4(16.0, 3.75, 0.71, 0.113);
""" + SURFACE_NOISE + """
float4 f = noise4 - 0.5;
float3 mask = saturate(Region.rgb);
float2 uv = UV0 - float2(0.0,1.0);
// P35M has inverted V. Conjugate the original ground3 rotation by the Y flip.
float2x2 spin = float2x2(0.788,0.616,-0.616,0.788);
float2 turned = mul(spin,uv)*0.83;
float2 shift = float2(0.37,-0.11);
float mixA = smoothstep(0.28,0.72,0.5 + 0.52*f.y + 0.48*f.z);
float mixB = smoothstep(0.31,0.69,0.5 - 0.68*f.y + 0.32*f.x);
#if PIXELSHADER && !RAYTRACINGSHADER
    #define P35_FETCH(T,S,U) Texture2DSample(T,S,U)
#else
    #define P35_FETCH(T,S,U) Texture2DSampleLevel(T,S,U,1.0)
#endif
#define P35_PAIR(T,R,K) lerp(P35_FETCH(T,BaseMapSampler,uv*(R)).rgb, P35_FETCH(T,BaseMapSampler,turned*(R)+shift).rgb,K)
float3 grass = P35_PAIR(BaseMap,1.0,mixA);
float3 yard = P35_PAIR(YardMap,0.27/0.42,mixB);
float3 soil = P35_PAIR(MudMap,0.36/0.42,mixA);
#undef P35_PAIR

// Fine colour variation from the actual texels breaks up the edges of dry patches.
float shade = mask.g;
float sand = mask.b;
float soilHeight = dot(soil,float3(0.33,0.45,0.22));
float hay = smoothstep(0.35,0.65,0.5 + 0.52*f.x + 0.35*f.z + 0.13*f.w
                       + (yard.g-0.23)*0.32 - 0.19*shade);
float mud = smoothstep(0.42,0.60,mask.r + 0.73*f.y + 0.29*f.z + 0.14*f.w + (soilHeight-0.105)*0.75);
float3 turf = lerp(grass*float3(0.60,0.84,0.67),yard*float3(0.44,0.43,0.44),hay);
turf = lerp(dot(turf,float3(0.30,0.59,0.11)),turf,0.78);
turf *= 1.0 + 0.15*f.x + 0.31*f.z + 0.28*f.w;
float3 earth = soil*float3(0.58,0.54,0.50);
float3 beach = float3(0.27,0.23,0.165)*(0.60+1.60*soil.r);
float3 albedo = lerp(lerp(turf,earth,mud),beach,sand) * (1.0-0.20*shade);

// RGBA8 point samples, no sRGB/BC or mips. Each 9 m cell references pairs of texels.
// Both sides of a cell border include all roots within reach, at identical positions.
#define P35_SITE(I) uint4(0.5 + 255.0 * Texture2DSampleLevel(TreeData,TreeDataSampler,(float2((I)&1023u,(I)>>10u)+0.5)/float2(1024,512),0.0))
float forest = 0.0, collar = 0.0;
float2 cell = floor((p+2160.0)/9.0);
if(all(cell>=0.0) && all(cell<512.0))
{
    uint address = uint(cell.x) + 512u*uint(cell.y);
    uint4 head = P35_SITE(address);
    uint first = 262144u + 2u*(head.r + 256u*head.g + 65536u*head.b);
    uint count = min(6u,head.a>0u ? head.a-1u : 0u);
    float scatter = 0.38*f.z + 0.24*f.w + 0.31*(soilHeight-0.105) + 0.17*(yard.g-0.23);
    [loop] for(uint k=0u; k<count; ++k)
    {
        uint record = first + 2u*k;
        uint4 coord = P35_SITE(record);
        uint4 info = P35_SITE(record+1u);
        float2 center = (cell*36000.0 + float2(coord.rb+256u*coord.ga)-14000.0)*0.00025-2160.0;
        float height = (float(info.r+256u*info.g)-32768.0)*0.001;
        float reach = 1.0-smoothstep(0.20,0.40,abs(WorldCM.z*0.01-height));
        float distanceInTree = length(p-center) / max(0.45,0.01*info.b);
        float radius = (info.a>=8u ? 1.38 : 1.04) + clamp(scatter,-0.36,0.26);
        forest = max(forest,reach*(1.0-smoothstep(0.19,radius,distanceInTree)));
        collar = max(collar,reach*(1.0-smoothstep(0.23,0.55,distanceInTree)));
    }
}
#undef P35_SITE
float litter = forest * (1.0-sand);
float3 needles = yard * float3(0.44,0.285,0.165);
float fleck = smoothstep(0.13,0.34,yard.g + 0.15*f.w - 0.09*f.y);
float3 floorColor = lerp(soil*float3(0.51,0.398,0.282),needles,0.19+0.38*fleck);
floorColor *= (0.90+0.17*f.z+0.21*f.w)*(1.0-0.14*shade);
albedo = lerp(albedo,floorColor,litter)*(1.0-0.32*collar*(1.0-sand));

// Moist soil darkens before water fills the lower spots. No pools on slopes.
float rain = saturate(Wetness);
float bare = max(lerp(mud,1.0,sand),0.86*litter);
float damp = saturate(rain*(0.93 + 0.37*f.y + 0.25*f.z + 0.12*shade));
float basin = 0.49 + 0.55*f.y - 0.34*f.z + 0.11*f.w + (0.11-soilHeight)*0.55;
float pool = slope*mud*(1.0-sand)*smoothstep(0.40,1.0,rain)*
             smoothstep(0.60-edge,0.68+edge,basin);
pool *= 1.0-litter;
albedo *= (1.0 - lerp(0.16,0.40,bare)*damp)*(1.0-0.49*pool);
float dryRough = clamp(min(SourceRough,0.955) + 0.05*f.w,0.85,0.98);
GroundRoughness = lerp(lerp(dryRough,lerp(0.77,0.59,bare),damp),0.15,pool);

// TC_NORMALMAP, BC5 on PC. G has already been flipped at import. Blend
// tangent slopes, taking the second sample back into the original tangent basis.
float2 relief[3];
#define P35_RELIEF(I,T,R,K) { \
    float2 na = P35_FETCH(T,NormalMapSampler,uv*(R)).rg*2.0-1.0; \
    float2 nb = P35_FETCH(T,NormalMapSampler,turned*(R)+shift).rg*2.0-1.0; \
    na *= rsqrt(max(0.09,1.0-dot(na,na))); \
    nb *= rsqrt(max(0.09,1.0-dot(nb,nb))); \
    relief[I] = lerp(na,mul(nb,spin),K); }
P35_RELIEF(0,NormalMap,1.0,mixA)
P35_RELIEF(1,YardNormal,0.27/0.42,mixB)
P35_RELIEF(2,MudNormal,0.36/0.42,mixA)
#undef P35_RELIEF
#undef P35_FETCH
float2 detail = lerp(lerp(relief[0]*1.12,relief[1],hay),relief[2]*0.90,mud);
detail = lerp(detail,relief[2]*0.55,sand);
detail = lerp(detail,relief[2]*0.88 + relief[1]*0.43,litter);
GroundNormal = normalize(float3(detail*(1.0-0.13*damp)*(1.0-0.96*pool),1.0));
return albedo;
"""

WIND_FIELD = """
float2 p = WorldCM.xy*0.01;
float gust = sin(dot(p,float2(0.68,-0.32))-Seconds*1.55);
float ripple = sin(dot(p,float2(1.84,2.06))-Seconds*3.75);
"""

MEADOW_WIND = WIND_FIELD + """
float heightM = clamp(UV0.y,0.0,1.8);
float bend = (0.61*gust+0.23*ripple+0.16)*min(7.5,9.0*heightM)*smoothstep(0.0,0.28,heightM);
return float3(0.86*bend,0.47*bend,-0.012*bend*bend);
"""

MEADOW_TINT = """
float rain = saturate(Wetness);
float tip = smoothstep(0.0,0.28,UV0.y);
float3 albedo = Pigment.rgb*(0.77+0.23*tip)*(1.0-0.26*rain);
return float4(albedo,clamp(SourceRough*(1.0-0.27*rain),0.38,1.0));
"""

# Для карт веток V идёт от кончика к основанию. Порог отсечения совпадает
# с twig в js/mats.js и с порогом сохранения площади листвы в mip-уровнях.
CANOPY_CUT = 0.30
CANOPY_WIND = WIND_FIELD + """
float tip = saturate(1.0-UV0.y);
float flex = tip*tip;
float bend = flex*(4.7*gust+1.25*ripple+1.05);
return float3(0.86*bend,0.47*bend,flex*ripple*0.85-0.007*bend*bend);
"""

CANOPY_TINT = """
// Two smooth, oblique colour bands over whole groups of branches.
float2 field = frac(float2(dot(WorldCM.xy,float2(0.00039,0.00023)),
                           dot(WorldCM.yz,float2(-0.00021,0.00053))));
float2 b = field*(1.0-field)*4.0;
float warm = dot(b,float2(0.57,0.43));
float tip = saturate(1.0-UV0.y);
float3 tint = lerp(float3(0.88,0.93,1.05),float3(1.10,1.04,0.94),warm);
float wet = saturate(Wetness)*(1.0-0.25*tip);
float3 albedo = Pigment.rgb*tint*(0.95+0.08*tip)*(1.0-0.24*wet);
float rough = clamp(SourceRough*0.88-0.32*wet,0.36,0.92);
return float4(albedo,rough);
"""

# Массивы P35M у елей используют ту же ориентацию UV, что и MI57.
# Жёсткие основания удерживаем на древесине, наружный край колеблется
# слабее берёзовой ветки. Расстояние в сантиметрах, время в секундах.
SPRUCE_CUT = 0.33
SPRUCE_WIND = WIND_FIELD + """
float tip = saturate(1.0-UV0.y);
float flex = tip*tip*tip;
float bend = flex*(1.75*gust+0.42*ripple+0.55);
return float3(0.86*bend,0.47*bend,flex*ripple*0.32-0.012*bend*bend);
"""

SPRUCE_TINT = """
float tip = saturate(1.0-UV0.y);
float2 field = frac(float2(dot(WorldCM.xy,float2(0.00046,-0.00025)),
                           dot(WorldCM.yz,float2(0.00037,0.00062))));
float2 band = field*(1.0-field)*4.0;
float sun = dot(band,float2(0.55,0.45));
float3 tint = lerp(float3(0.87,0.96,1.05),float3(1.08,1.06,0.92),sun);
float wet = saturate(Wetness)*(0.62+0.38*tip);
float3 albedo = Pigment.rgb*tint*(0.92+0.15*tip)*(1.0-0.18*wet);
float rough = clamp(0.83*SourceRough-0.31*wet-0.06*tip,0.38,0.94);
return float4(albedo,rough);
"""
SPRUCE_TRANSMISSION = (0.31, 0.45, 0.25)
SPRUCE_MAX_WPO = 4.0

# Только три SM_nature с уровнями Spruce. Текстуры берём из исходного MI61.
# A=1 у ствола. На ветке A хранит ширину развёртки, U идёт по всей окружности.
SPRUCE_BARK = """
float stem = step(0.90, Pigment.a);
float t = UV0.x;
float width = Pigment.a;
float2 phase = frac(float2(dot(WorldCM,float3(0.0067,0.0091,0.0031)),
                           dot(WorldCM,float3(-0.013,0.0042,0.016))));
float2 ridge = 4.0*phase*(1.0-phase);
ridge = ridge*ridge*(3.0-2.0*ridge);
float2 warp = (ridge-0.5)*float2(0.055,0.028);
float2 first = lerp(float2(0.16+t*width, UV0.y), float2(1.5*t,UV0.y)+warp, stem);
float2 second = lerp(float2(0.16+(t-1.0)*width, UV0.y), UV0*float2(3.5,2.67)+float2(0.37,0.61)-warp, stem);
float3 a = Texture2DSample(BaseMap,BaseMapSampler,first).rgb;
float3 b = Texture2DSample(BaseMap,BaseMapSampler,second).rgb;
float2 n = 2.0*Texture2DSample(NormalMap,NormalMapSampler,first).rg-1.0;
float2 m = 2.0*Texture2DSample(NormalMap,NormalMapSampler,second).rg-1.0;
// Neither coordinate wraps at the blend. Both sides of a limb seam sample the same phase.
float join = smoothstep(0.18,0.82,t);
float3 detail = a*(0.79+1.00*b);
float3 bark = lerp(lerp(a,b,join),detail,stem);
float2 slope = lerp(lerp(n,m,join),n+0.48*m,stem);
float light = saturate(dot(bark,float3(0.2126,0.7152,0.0722)));
float groove = 1.0-smoothstep(0.025,0.18,light);
// Moist recesses at the foot. Evaluating the field in world space breaks repeats between trees.
float field = dot(ridge,float2(0.61,0.39));
float low = stem*smoothstep(0.10,0.97,UV0.y);
float patchiness = smoothstep(0.39,0.98,field+0.24*groove-0.42*light);
float moss = low*patchiness;
float wet = saturate(Wetness)*saturate(0.69+0.17*field+0.14*groove);
float3 shade = lerp(float3(0.90,0.88,0.89),float3(1.08,1.03,0.94),field);
float3 base = bark*Pigment.rgb*shade*lerp(float3(1.0,1.0,1.0),float3(0.61,0.88,0.44),moss);
base *= (1.0-0.11*groove)*(1.0-0.29*wet);
float rough = clamp(SourceRough-0.10+0.08*groove+0.06*moss-0.28*wet,0.42,0.96);
float2 xy = slope*(1.0-0.10*wet);
BarkNormal = normalize(float3(xy,sqrt(max(0.08,1.0-dot(xy,xy)))));
return float4(saturate(base),rough);
"""

PIGMENT = {"Paint": "PaintColor", "RimFace": "RimColor", "RimLip": "RimColor"}
TYPES = ("Surface", "Glass", "Cutout", *PIGMENT, "Carbon")
CRASH_TYPES = ("Surface", "Glass", "Cutout", "Paint", "Carbon")
# Цельные кузова из PosadkaFleet::SplitIndex после отделения руля в PosadkaBake.
STOCK_BODIES = ("klassik", "klin", "torp", "partner", "granit", "dps")
COATED = (*PIGMENT, "Carbon")
WHEEL_MODELS = ("mod_disc_", "mod_caliper_", "mod_tyre_", "mod_rims_")
COATING = ("ClearCoat", "ClearCoatRoughness")
# Добавочные складки в см. Ломаный рельеф затухает на границах локальных
# участков, основной изгиб и направление гребней определяет физическое поле.
FOLD_PHASE = """
    float3 p = LocalCM;
    float t = dot(p,float3(.017,.003,.006)) + .16*sin(.063*p.y+.018*p.z) + .07*sin(.043*p.x+.074*p.z);
    float u = dot(p,float3(-.005,.014,.009)) + .13*sin(.055*p.x-.028*p.z);
    float2 offset = frac(float2(t,u))-.5;
    float2 lobes = saturate(1.0-4.0*abs(offset));
    float2 envelope = smoothstep(-.36,.75,sin(float2(.082*p.x-.037*p.y+.064*p.z,.043*p.z+.052*p.y-.078*p.x)));
    float2 lift = float2(.86,-.52)*envelope;
"""
FOLD_SLOPE = """
    float2 slope = -8.0*sign(offset)*lobes*lift;
    float3 dt = float3(.017,.003,.006) + float3(0.0,.01008,.00288)*cos(.063*p.y+.018*p.z)
              + float3(.00301,0.0,.00518)*cos(.043*p.x+.074*p.z);
    float3 du = float3(-.005,.014,.009) + float3(.00715,0.0,-.00364)*cos(.055*p.x-.028*p.z);
"""
WRAP_PARAMS = {"FilmAtlas": "WrapAtlas", "FilmRight": "WrapRight", "FilmBack": "WrapBack",
               "FilmLeft": "WrapLeft", "FilmFront": "WrapFront"}
STICKER_SIZES = {"t_clear": (4, 4), "t_stamps": (2048, 1024)}
# Поле 32×16×16 уложено в четыре полосы одной текстуры 32×1024.
# По X и Y фильтрует GPU. Обе строки на верхней границе Z относятся
# к срезу 15 своей полосы, чтобы не захватывать соседние данные.
CRASH_GRID = """
const float3 extent = float3(450.0, 200.0, 170.0);
float3 q = saturate((LocalCM - float3(-225.0, -100.0, 0.0)) / extent) * float3(31.0, 15.0, 15.0);
float z0 = floor(q.z);
float z1 = min(z0 + 1.0, 15.0);
float2 uv = (q.xy + 0.5) / float2(32.0, 1024.0);
#define P35_SLICE(B, Z) Texture2DSampleLevel(Field, FieldSampler, uv + float2(0.0, (16.0*(Z) + 256.0*(B))/1024.0), 0.0)
#define P35_BAND(B) lerp(P35_SLICE(B, z0), P35_SLICE(B, z1), q.z - z0)
float4 shift = P35_BAND(0);
float damage = smoothstep(0.12, 0.85, shift.a);
#if !P35_GLASS
    // Shared across all body sections. Do not use UVs, tangent basis
    // or material indices here: neighbouring panels must stay together.
""" + FOLD_PHASE + """
    float3 V = float3(0.35*sign(p.x)*smoothstep(162.0, 208.0, abs(p.x)),
                      sign(p.y)*smoothstep(40.0, 80.0, abs(p.y)),
                      0.35 + 0.65*smoothstep(40.0, 80.0, p.z));
#endif
"""
CRASH_END = """
#undef P35_BAND
#undef P35_SLICE
#undef P35_GLASS
"""
# Две опоры на высоте четвёртого среза поля. Кратчайший поворот от оси X
# к линии опор сохраняет длину блока даже при сближении лонжеронов.
MOTOR = """
#if P35_MOTOR
[branch] if (Panel < 0.5)
{
    float2 rearUV = float2((108.0 + 225.0)*31.0/450.0 + 0.5, 72.0) / float2(32.0,1024.0);
    float2 frontUV = float2((151.0 + 225.0)*31.0/450.0 + 0.5, 72.0) / float2(32.0,1024.0);
    float3 rear = Texture2DSampleLevel(Field, FieldSampler, rearUV, 0.0).xyz;
    float3 front = Texture2DSampleLevel(Field, FieldSampler, frontUV, 0.0).xyz;
    float3 limit = float3(10.0,10.0,7.0);
    float3 axis = normalize(float3(43.0,0.0,0.0) + clamp(front-rear,-limit,limit));
    float3 turn = float3(0.0,-axis.z,axis.y);
    float3 v = P35_VECTOR;
    float3 delta = cross(turn,v);
    delta += cross(turn,delta) / (1.0+axis.x);
    return P35_RESULT;
}
#endif
#undef P35_MOTOR
"""
MOTOR_SHIFT = MOTOR.replace("P35_VECTOR", "LocalCM-float3(129.5,0.0,680.0/15.0)").replace(
    "P35_RESULT", "delta + (rear+front)*0.5")
MOTOR_NORMAL = MOTOR.replace("P35_VECTOR", "LocalNormal").replace("P35_RESULT", "float4(delta,0.0)")
CRASH_SHIFT = """
[branch] if (Enabled <= 0.5) return float3(0.0, 0.0, 0.0);
""" + MOTOR_SHIFT + CRASH_GRID + """
#if !P35_GLASS
    shift.rgb += V * (damage * dot(lift,lobes*lobes));
#endif
return shift.rgb;
""" + CRASH_END
# След касательного удара. Альфа двух полос даёт давление и высоту
# контакта. Так царапины тоньше размера ячейки и следуют за исходным листом.
CRASH_SCRAPE = """
#if RAYTRACINGSHADER
    float pixelHeight = .10;
#else
    float pixelHeight = max(.04,fwidth(LocalCM.z));
#endif
[branch] if (Enabled <= 0.5 || PaintMask <= 0.0) return float3(0.0,0.0,0.0);
""" + CRASH_GRID + """
float Pressure = P35_BAND(1).a;
float Moment = P35_BAND(2).a;
float loadMask = smoothstep(.025,.91,Pressure);
if (loadMask <= 0.0) return float3(0.0,0.0,0.0);
float centre = 170.0*Moment/max(Pressure,.001);
float alongCM = LocalCM.x + .73*LocalCM.y;
float rake = .28*sin(.097*alongCM+.031*centre) + .12*sin(.38*alongCM) + .078*sin(1.17*alongCM);
float lineZ = LocalCM.z-centre-rake;
float3 distZ = float3(lineZ,lineZ-2.15-.44*sin(.072*alongCM),lineZ+3.63-.21*cos(.084*alongCM));
float3 pits = .50+.26*sin(alongCM*float3(.137,.235,.069)+float3(.07,.31,.23)*centre)
                  +.24*sin(alongCM*float3(.381,.577,.276)+2.8*rake);
float3 edges = float3(.68,.22,.33)*(.53+.57*loadMask)*(.61+.86*pits);
float3 threads = saturate(.5+(edges-abs(distZ))/pixelHeight)*min(2.0*edges/pixelHeight,1.0);
float3 broken = smoothstep(.18,.64,pits+.16*loadMask);
threads *= broken;
float cut = max(threads.x,max(.72*threads.y,.89*threads.z));
float rub = 1.0-smoothstep(1.7,8.6,abs(lineZ));
float3 ridge = 1.0-smoothstep(.45*edges,2.45*edges+pixelHeight,abs(distZ));
float lip = dot(sign(distZ)*ridge*broken,float3(.48,.18,.25))*min(1.0,.91/pixelHeight);
return loadMask*float3(rub*.57+cut*.42,cut*1.17+rub*.165,lip);
#undef P35_MOTOR
""" + CRASH_END
# Поправка к нормали вместо полной замены исключает погрешности
# повторного преобразования базиса в неповреждённых областях.
CRASH_NORMAL = """
[branch] if (Enabled <= 0.5) return float4(0.0, 0.0, 0.0, 0.0);
""" + MOTOR_NORMAL + CRASH_GRID + """
float3 N = LocalNormal;
#if P35_PAINT
    N.z -= Scrape.z*saturate(1.0-abs(N.z));
#endif
#if !P35_GLASS
""" + FOLD_SLOPE + """
    N -= dot(N, V)*damage*(dt*slope.x+du*slope.y);
#endif
float3 moved = P35_BAND(1).rgb * N.x
             + P35_BAND(2).rgb * N.y
             + P35_BAND(3).rgb * N.z;
if (dot(moved, moved) < 1.e-10) moved = LocalNormal;
return float4(moved - LocalNormal, damage);
""" + CRASH_END
# На крупном треугольнике удар может прийтись между вершинами.
# Используем силу смятия из той же выборки, что и для нормали пикселя.
# RGB = матирование, утрата эмали, открытая сталь. Считаем изгиб по
# изменению поправки к нормали на сантиметр поверхности. Стекло дополнительно
# определяет центр трещин по полю деформации на двух высотах.
CRASH_WEAR = """
#if RAYTRACINGSHADER
    float pixel = .10;
    float bend = .0;
#else
    float3 dx = ddx(LocalCM), dy = ddy(LocalCM);
    float pixel = max(.035,sqrt(length(cross(dx,dy))));
    float bend = max(length(ddx(NormalDelta))/max(.01,length(dx)),length(ddy(NormalDelta))/max(.01,length(dy)));
#endif
#if P35_PAINT
    [branch] if (Damage <= 0.0 && Scrape.x <= 0.0) return float3(0.0,0.0,0.0);
#else
    [branch] if (Damage <= 0.0) return float3(0.0,0.0,0.0);
#endif
float3 p = LocalCM;
float3 n = abs(LocalNormal);
// The trilinear field is continuous, but its derivatives jump across cell
// faces. Use the smooth normal excursion for broad wear, curvature for accents.
float tilt = smoothstep(.16,1.06,length(NormalDelta));
float strain = .81*tilt+.19*smoothstep(.014,.080,bend);
float D = Damage;
#define P35_ZIG(T) (abs(frac(T)*2.0-1.0)-1.0)
#if P35_GLASS
    float incidence = saturate(abs(dot(normalize(LocalNormal+NormalDelta),normalize(LocalView))));
    // Damage centroid in the rest frame of this pane. Two exact field
    // slices at 102 and 124.67 cm avoid filtering across adjacent rows.
    bool side = n.y>max(n.x,n.z);
    float lane = side ? floor((p.x+27.0)/98.0)*98.0+22.0 : 0.0;
    float pane = side ? 72.0*sign(p.y) : (p.x>0.0 ? 63.0 : (n.x>.84 ? -193.0 : -127.0));
    float seed = frac(.618034*lane+.2927*pane);
    float3 paneMass = float3(0.0,0.0,0.0);
    for(int j=0;j<10;++j){
        float du = (float(j%5)-2.0)*(side ? 20.0 : 28.0);
        float sliceZ = j<5 ? 9.0 : 11.0;
        float paneZ = sliceZ*(170.0/15.0);
        float paneX = pane+(114.0-paneZ)*(side ? .30 : 1.35)*sign(pane);
        float2 sampleXY = side ? float2(lane+du,paneX) : float2(paneX,du);
        float pressure = Texture2DSampleLevel(Field,FieldSampler,
            (saturate((sampleXY+float2(225.0,100.0))/float2(450.0,200.0))*float2(31.0,15.0)
             +float2(.5,.5+16.0*sliceZ))/float2(32.0,1024.0),0.0).a;
        float weight = pressure*pressure;
        paneMass += float3(du,paneZ,1.0)*(weight*weight);
    }
    float2 focus = (paneMass.xy+float2(0.0,.00114))/(paneMass.z+.00001);
    float2 q = float2(side ? p.x-lane : p.y,p.z)-focus;
    q.y *= side ? 1.045 : (pane< -180.0 ? 1.1 : 1.68);
    seed = .46+.30*seed+.0065*focus.x+.003*(focus.y-114.0);
    q += float2(2.4,-1.6)*(seed-.5);
    float r = length(q);
    float activeCrush = smoothstep(.001,.26,D)*(1.0-smoothstep(26.0,49.0,r));
    if (activeCrush<=0.0) return float3(0.0,0.0,0.0);
    // Four asymmetrical fractures, with independent kinks on either side.
    // Offshoots leave an existing fissure at the fork, then taper out.
    float2 axis = float2(cos(4.1*seed),sin(4.1*seed));
    float x = dot(q,axis), y = dot(q,float2(-axis.y,axis.x));
    float4 along = float4(y,x,.785*x-.62*y,.51*x+.86*y);
    float4 span = abs(along);
    float4 bendAt = float4(6.1,9.8,4.5,12.7)+sign(along)*(seed-.5)*5.4;
    float4 offset = max(span-bendAt,0.0);
    float4 kink = offset*float4(-.28,.13,-.34,.21)+min(bendAt,span)*float4(.10,-.16,.21,.07);
    float4 jag = P35_ZIG(along*float4(.043,.061,.070,.081))-.23*P35_ZIG(along*.248)+.078*P35_ZIG(along*.719);
    float4 dist = float4(x,y,.62*x+.785*y,.86*x-.51*y)+kink+jag;
    float4 tips = float4(36.0,44.0,29.0,23.0)+sign(along)*(seed-.5)*22.0;
    float4 width = float4(.154,.120,.093,.075)*(1.0-.67*smoothstep(tips*.0,tips,span));
    float4 stroke = saturate(.5+(width-abs(dist))/pixel)*min(2.0*width/pixel,1.0);
    stroke *= 1.0-smoothstep(.53*tips,tips,span);
    float4 forkDist = abs(dist+offset*float4(.68,-.42,.47,-.59));
    float4 forkRay = saturate(.5+(.062-forkDist)/pixel)*min(.124/pixel,1.0);
    forkRay *= smoothstep(.0,.56,offset)*(1.0-smoothstep(2.5,13.0,offset));
    float rays = max(max(stroke.x,stroke.y),max(stroke.z,stroke.w));
    float forks = max(max(forkRay.x,forkRay.y),max(forkRay.z,forkRay.w));
    // Small angular chips within the crushed laminate. Fragments catch
    // the light independently, dark edges remain visible against the sky.
    float2 facet = q+float2(.29,-.23)*P35_ZIG(x*.39-y*.13);
    float3 planar = float3(facet.x,.43*facet.x+.9*facet.y,.63*facet.y-.77*facet.x);
    float3 fracture = abs(frac(planar*float3(.37,.51,.29)+seed)-.5)*float3(2.7,1.96,3.45);
    float edge = min(fracture.x,min(fracture.y,fracture.z));
    float speck = frac(dot(floor(planar*float3(.37,.51,.29)+seed),float3(.371,.587,.843))+seed);
    float crushed = 1.0-smoothstep(.86,6.9,r+speck);
    float chips = crushed*saturate(.5+(.11-edge)/pixel)*min(.22/pixel,1.0);
    float split = max(rays,max(.66*forks,chips));
    float catchLight = .32+.46*smoothstep(-.64,.82,sin(.47*x+.31*y+6.2*incidence+seed))+.22*(1.0-incidence);
    float core = 1.0-smoothstep(.21,1.21+pixel*.32,r+.31*speck);
    float frost = saturate(activeCrush*(.57*core+.24*crushed+.35*split+.12*strain*crushed));
    float glint = saturate(activeCrush*(split*catchLight+.50*core+.31*speck*crushed));
    float opacity = saturate(activeCrush*(.82*split+.62*core+.17*crushed));
    return float3(frost,glint,opacity);
#else
    // UV-independent wear in centimetres. The scratch follows a door, a bonnet or an end panel.
    bool top = n.z>max(n.x,n.y);
    bool side = n.y>n.x;
    float a = top || !side ? p.y : p.x;
    float b = top ? abs(p.x)+.27*abs(p.y)-.072*p.y : p.z;
    float2 tile = float2(a,b)*.62;
    float2 cell = floor(tile), f = frac(tile);
    f = f*f*(3.0-2.0*f);
    float4 hx = frac((cell.x+float4(0.0,1.0,0.0,1.0))*.1031);
    float4 hy = frac((cell.y+float4(0.0,0.0,1.0,1.0))*.0973);
    float4 h = hx*(hy+33.33)+hy*(hx+33.33);
    h = frac((hx+h)*(hy+h));
    float mottling = lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
    float grit = frac(52.982*frac(dot(floor(float2(a,b)*2.2),float2(.06711,.00584))));
    float grain = lerp(mottling,.5,.72*smoothstep(.75,3.2,pixel)) + (grit-.5)*.39*(1.0-smoothstep(.17,.82,pixel));
    float scratch = b-(top ? (p.x>0.0 ? 157.0 : 190.0) : 59.0-.046*a);
    scratch += .36*P35_ZIG(.054*a)-.12*P35_ZIG(.244*a);
    float3 d = float3(scratch,scratch-1.83+.022*a,top ? scratch+3.4-.017*a : b-36.4-.035*a);
    d += (grain-.5)*float3(.56,.37,.52);
    float3 widths = float3(.53,.17,.31)*(.54+grain);
    float3 lines = saturate(.5+(widths-abs(d))/pixel)*min(2.0*widths/pixel,1.0);
    float3 breaks = P35_ZIG(float3(.019,.037,.027)*a);
    lines *= smoothstep(-.58,.09,breaks+grain*.53);
    float score = max(lines.x,max(lines.y,lines.z));
    float rub = (1.0-smoothstep(1.0,6.0,abs(scratch)))*smoothstep(.29,.85,grain);
    // More brittle failure along ridges where the field rotates the surface rapidly.
    float flake = smoothstep(.81,1.02,grain+.18*strain+.08*D);
    float chip = flake*(.13+.87*strain);
    float loss = saturate(D*(.81*chip+1.33*score+.61*rub));
    loss = max(loss,saturate(Scrape.y*(.52+.79*grain)));
    float steel = smoothstep(.55,.98,loss+.09*grain);
    float matte = saturate(D*(.12+.18*strain+.13*grain)+loss+Scrape.x*(.68+.33*grain));
    return float3(matte,loss,steel);
#endif
#undef P35_ZIG
#undef P35_GLASS
#undef P35_MOTOR
"""
# Пять прямоугольников AT из js/tune3d.js. Изображение PNG, как и Canvas,
# отсчитывает строки сверху. У Texture2D в UE не требуется инверсия V.
# Порог крыши «Сарая» задаётся в метрах, TYPES.sarai.H - 0.065.
VINYL = """
float3 p = float3(-LocalCM.y, LocalCM.z, LocalCM.x) * 0.01;
float3 n = float3(-LocalNormal.y, LocalNormal.z, LocalNormal.x);
const float roofLip = 1.45 - 0.065;
const float4 emptyFilm = float4(0.0, 0.0, 0.0, 0.0);
#if RAYTRACINGSHADER
    float3 dx = 0.0, dy = 0.0;
#else
    float3 dx = ddx(p), dy = ddy(p);
#endif
// Vertex alpha protects seams and trim. Only the dark roof is an exception.
bool roof = p.y > 0.955;
bool darkRoof = roof && max(max(Shade.r, Shade.g), Shade.b) < 0.009;
float mask = darkRoof ? 1.0 : PaintMask * smoothstep(0.02, 0.56, Shade.r);
#if P35_STICKERS
    bool useStickers = StickerOn > 0.5;
#else
    const bool useStickers = false;
#endif
[branch] if ((Enabled <= 0.0 && !useStickers) || UV0.x < -0.5 || mask <= 0.0) return emptyFilm;
if (roof && p.y < roofLip && abs(p.x) > 0.5) return emptyFilm;

float4 tile;
float2 q, gx, gy;
const uint topZone = 0u, rightZone = 1u, backZone = 2u, leftZone = 3u, frontZone = 4u;
uint zone;
if (p.y >= roofLip || (n.y*n.y > 0.36*dot(n,n) && p.y > 0.62)) {
    if (n.y < -0.5) return emptyFilm;
    zone = topZone;
    tile = float4(0.0, 0.546875, 1.0, 0.25);
    float2 scale = float2(1.0/4.4, -1.0/1.8);
    q = p.zx * scale; gx = dx.zx * scale; gy = dy.zx * scale;
} else if (abs(n.x) > 0.9 * abs(n.z)) {
    if (p.y > 0.52 && n.x*p.x < 0.0) return emptyFilm;
    zone = p.x > 0.0 ? leftZone : rightZone;
    tile = float4(0.0, p.x > 0.0 ? 0.0 : 0.2734375, 1.0, 0.2734375);
    float2 scale = float2((p.x > 0.0 ? -1.0 : 1.0)/4.4, -1.0/1.4);
    q = (p.zy - float2(0.0, 0.8)) * scale; gx = dx.zy * scale; gy = dy.zy * scale;
} else {
    if (p.y > 0.52 && n.z*p.z < 0.0) return emptyFilm;
    zone = p.z > 0.0 ? frontZone : backZone;
    tile = float4(p.z > 0.0 ? 0.0 : 0.5, 0.796875, 0.5, 0.203125);
    float2 scale = float2((p.z > 0.0 ? 1.0 : -1.0)/1.8, -1.0/1.1);
    q = (p.xy - float2(0.0, 0.65)) * scale; gx = dx.xy * scale; gy = dy.xy * scale;
}
if (any(abs(q) > 0.5)) return emptyFilm;
// Use gradients on the selected panel only. Every tile boundary is
// aligned at mip 4 (128x128). At coarser mips tiles start sharing texels.
gx *= tile.zw; gy *= tile.zw;
float span = sqrt(dot(gx,gx) + dot(gy,gy));
float filterScale = min(0.92, (1.0/128.0) / max(span, 1.e-7));
float footprint = span * filterScale;
float guard = 0.5/2048.0 + 1.5*footprint;
// Stay inside whole 4x4 BC7 blocks even at mip 3 and 4.
float block = exp2(ceil(log2(max(1.0, footprint*2048.0)))) * (4.0/2048.0);
float2 lo = ceil(tile.xy / block) * block + guard;
float2 hi = floor((tile.xy + tile.zw) / block) * block - guard;
float2 uv = clamp(tile.xy + (q + 0.5)*tile.zw, lo, hi);
// All five atlases use the same sampler state and tile layout. Sample only
// the selected texture after the shared UV and filter calculations.
#if RAYTRACINGSHADER
    #define P35_SAMPLE(Tex, Samp) Texture2DSampleLevel(Tex, Samp, uv, 0.0)
#else
    #define P35_SAMPLE(Tex, Samp) Texture2DSampleGrad(Tex, Samp, uv, gx*filterScale, gy*filterScale)
#endif
#define P35_INK(Tex) P35_SAMPLE(Tex, FilmAtlasSampler)
float4 ink = emptyFilm;
[branch] if (Enabled > 0.0) {
    [branch] if (zone == topZone) ink = P35_INK(FilmAtlas);
    else [branch] if (zone == rightZone) ink = P35_INK(FilmRight);
    else [branch] if (zone == backZone) ink = P35_INK(FilmBack);
    else [branch] if (zone == leftZone) ink = P35_INK(FilmLeft);
    else ink = P35_INK(FilmFront);
    // Hardware decodes the straight-alpha preset to linear light.
    ink.a *= saturate(Enabled);
}
#undef P35_INK
#if P35_STICKERS
[branch] if (useStickers) {
    // Linear sampler, premultiplied sRGB bytes. Unpremultiply *after*
    // filtering to preserve the hue of thin strokes and transparent edges.
    float4 decal = P35_SAMPLE(Stickers, StickersSampler);
    if (decal.a > 0.0) {
        float3 s = saturate(decal.rgb / max(decal.a, 1.e-8));
        float3 rgb = lerp(s / 12.92, pow((s + 0.055) / 1.055, 2.4), step(0.04045, s));
        // Source over in linear light. Return straight RGB for the material
        // graph so its final lerp applies the combined coverage only once.
        float underneath = ink.a * (1.0 - decal.a);
        ink.a = decal.a + underneath;
        ink.rgb = (rgb * decal.a + ink.rgb * underneath) / max(ink.a, 1.e-8);
    }
}
#endif
#undef P35_STICKERS
#undef P35_SAMPLE
if (!roof) ink.rgb *= Shade;
ink.a *= mask;
return ink;
"""
# Рельеф лака в исходных локальных координатах кузова. RGB хранит
# долю пыли, шероховатость пигмента и лака. Отдельный выход — наклон.
COAT_RELIEF = """
FilmSlope = float3(0.,0.,0.);
float3 original = float3(0.,SourceRough,SourceGloss);
float3 p = LocalCM;
#if RAYTRACINGSHADER || !PIXELSHADER
    float cm = .55;
#else
    float cm = max(length(ddx(p)),length(ddy(p)));
#endif
if (PaintMask <= 0.) return original;
// Orange peel on the paint surface. Sample an isotropic lattice in
// centimetres. Its analytic gradient is independent of UVs and view.
float resolved = 1.-smoothstep(.065,.41,cm);
float3 grain = float3(0.,0.,0.);
if (resolved>0.){
    float3 g = p*2.48;
    float3 cell = floor(g), f = frac(g);
    float3 a = f*f*(3.-2.*f);
    float4 hashXY = dot(cell,float3(17.,59.,137.))+float4(0.,17.,59.,76.);
    float4 lower = frac(hashXY*.1031);
    float4 upper = frac((hashXY+137.)*.1031);
    lower *= lower+33.33; upper *= upper+33.33;
    lower = frac(lower*(lower+lower));
    upper = frac(upper*(upper+upper));
    float4 h = lerp(lower,upper,a.z);
    float4 dz = upper-lower;
    grain = 6.*f*(1.-f)*float3(lerp(h.y-h.x,h.w-h.z,a.y),
                            lerp(h.z-h.x,h.w-h.y,a.x),
                            lerp(lerp(dz.x,dz.y,a.x),lerp(dz.z,dz.w,a.x),a.y));
}
// Broader paint flow, visible even after the fine relief falls below a pixel.
float3 waves = sin(p.xyz*float3(.151,.087,.262)+p.yzx*float3(.079,.126,.091));
float3 flow = sin(.93*p+1.26*p.zxy+waves);
float wide = 1.-smoothstep(.45,2.2,cm);
float grainSize = .0095*resolved;
float3 ripple = grainSize*grain+.0027*flow*wide;
float3 unitN = normalize(LocalNormal);
FilmSlope = PaintMask*(ripple-unitN*dot(unitN,ripple));
// Thin, uneven spray near the sills, concentrated behind the wheels.
// A stationary clean car has no opaque mud or baked-in white highlights.
float fromWheel = min(abs(p.x-77.),abs(p.x+171.));
float trail = 1.-smoothstep(4.,60.,fromWheel);
float lowerBody = (1.-smoothstep(19.,69.,p.z))*(.37+.63*smoothstep(46.,78.,abs(p.y)));
float haze = clamp(.51+.22*waves.x+.16*waves.y+.11*waves.z+.08*wide*flow.y,0.,1.);
float spray = lowerBody*(.23+.77*haze)*(.53+.47*trail);
float dust = .052*spray;
float tintRough = clamp(SourceRough+.021*(haze-.5)+.082*spray,.045,1.);
// GGX alpha equals perceptual roughness squared. Replace unresolved
// normal variance in alpha squared, preserving a finite specular lobe.
float alpha = SourceGloss*SourceGloss;
float variance = .000034+.000136*(1.-resolved*resolved)+.000078*haze;
float gloss = min(1.,sqrt(sqrt(alpha*alpha+variance))+.116*spray);
return lerp(original,float3(dust,tintRough,gloss),PaintMask);
"""
# Локальные координаты в сантиметрах. Вкрапления остаются на кузове
# при движении. Меньше пикселя их вклад плавно переходит в средний
# отклик основного материала. Прямое свечение не используется.
FLAKES = """
#if RAYTRACINGSHADER
    return 0.0;
#else
    float3 p = LocalCM * 3.2;
    float pixelSize = max(length(ddx(p)), length(ddy(p)));
    float nearMask = 1.0 - smoothstep(0.42, 1.75, pixelSize);
    float3 h = frac((floor(p) + 0.5) * float3(0.1031, 0.1030, 0.0973));
    h += dot(h, h.yzx + 33.33);
    float fleck = smoothstep(0.73, 0.95, frac((h.x + h.y) * h.z));
    float dotMask = 1.0 - smoothstep(0.20, 0.62, length(frac(p) - 0.5));
    return 0.52 * saturate(Strength) * PaintMask * nearMask * dotMask * fleck;
#endif
"""
# Перламутровые частицы под лаком. Два отражения от плёнки толщиной 394 нм,
# показатель преломления 1,52. Фаза зависит от угла в плёнке. Меняется
# отражённый цвет пигмента, а не яркость источника света или винила.
PEARL = """
float amount = saturate(Strength) * PaintMask;
if (amount <= 0.0) return BaseRGB;
float nv = saturate(abs(dot(UnitNormal, UnitView)));
float inside = sqrt(1.0 - (1.0 - nv * nv) / (1.52 * 1.52));
float3 phase = (6.2831853 * 2.0 * 1.52 * 394.0 * inside) / float3(650.0, 530.0, 460.0);
float3 band = 0.5 - 0.5 * cos(phase);
float peak = max(BaseRGB.r, max(BaseRGB.g, BaseRGB.b));
float3 pearl = band * (0.085 + peak * 0.48);
return lerp(BaseRGB, pearl, amount * (0.17 + 0.23 * (1.0 - nv)));
"""

# Саржа 2/2. Параметры нижнего слоя меняются, верхняя нормаль и блик
# прозрачной смолы остаются непрерывными. Исходное положение до деформации
# фиксирует волокна на панели даже после удара. Шаг ленты в сантиметрах.
CARBON = """
const float pitchCM = 0.5;
const float average = 0.73;
#if PIXELSHADER && !RAYTRACINGSHADER
float3 n = normalize(LocalNormal);
float3 v = normalize(LocalView);
float cosNV = dot(n,v);
float3 lateral = v - n*cosNV;
// Refraction through 0.18 mm of resin (IOR 1.5), bounded even at grazing angles.
float3 p = (LocalCM - lateral*(0.018*rsqrt(1.25+cosNV*cosNV))) / pitchCM;
float3 pixel = max(fwidth(p),0.0001);
// Blend projections around the rounded shells of mirrors and bodywork.
float3 weight = n*n;
weight *= weight;
weight *= weight;
weight /= max(dot(weight,float3(1,1,1)),0.0001);
float value = average;
float rough = SourceRough;
[unroll] for (int axis=0; axis<3; ++axis)
{
    float2 coverage = axis==0 ? pixel.yz : (axis==1 ? pixel.xz : pixel.xy);
    float span = max(coverage.x,coverage.y);
    [branch] if (weight[axis] > 0.001 && span < 1.5)
    {
        float2 uv = axis==0 ? p.yz : (axis==1 ? p.xz : p.xy);
        float2 eye = axis==0 ? lateral.yz : (axis==1 ? lateral.xz : lateral.xy);
        // A one-cell offset per row makes diagonal ribs at 45 degrees.
        // Integrate the nearest boundary in each dimension, including corners.
        float2 cell = floor(uv);
        float2 f = frac(uv)-0.5;
        float2 nextCell = sign(f);
        float2 a = saturate((abs(f)-0.5)/coverage+0.5);
        float4 phase = cell.x+cell.y+float4(0,nextCell.x,nextCell.y,nextCell.x+nextCell.y);
        float4 top = 1.0-2.0*step(0.5,frac(phase*0.25));
        float2 pair = lerp(top.xz,top.yw,a.x);
        float tow = lerp(pair.x,pair.y,a.y);
        float detail = weight[axis]*(1.0-smoothstep(0.46,1.5,span));
        // A rounded tow with fine filaments. Filter these first, before the weave.
        float crown = lerp(f.x,f.y,0.5+0.5*tow);
        float rib = (0.333333-4.0*crown*crown)*(1.0-smoothstep(0.16,0.66,span));
        float filament = cos(37.699112*crown)*(1.0-smoothstep(0.025,0.11,span));
        float axial = eye.y*eye.y-eye.x*eye.x;
        float sheen = tow*(0.36+0.18*axial+0.07*(1.0-abs(cosNV)));
        value += detail*(sheen+0.32*rib+0.047*filament);
        rough -= detail*(0.26*sheen+0.065*rib);
    }
}
return float2(max(value,0.14),clamp(rough,0.055,1.0));
#else
return float2(average,SourceRough);
#endif
"""

# Смола белеет на перегибах. Линии совпадают с изломами смещения WPO
# (вершины локальных складок на полуцелых значениях t и u).
CARBON_WEAR = FOLD_PHASE + """
float2 fold = float2(t,u);
float ridge = 0.0;
#if PIXELSHADER && !RAYTRACINGSHADER
    float2 along = float2(p.y+0.63*p.z,p.x-0.47*p.z);
    float2 nick = abs(frac(along*0.37)*2.0-1.0);
    float2 chip = abs(frac(along*0.079)*2.0-1.0);
    fold += 0.007*(nick-0.5)+0.011*(chip-0.5);
    float2 halfWidth = max(0.005,0.55*fwidth(fold));
    float2 d = abs(frac(fold)-0.5);
    float2 mark = saturate(1.0-d/halfWidth)*(0.005/halfWidth);
    mark *= envelope*smoothstep(0.24,0.79,chip*0.74+nick*0.26);
    ridge = max(mark.x,mark.y);
#endif
return saturate(Damage)*float2(0.38+0.58*ridge,0.036+0.64*ridge);
"""
SCALARS = ("Roughness", "Metallic", "Opacity", "Emission")
ASSETS = ue.EditorAssetLibrary
GRAPH = ue.MaterialEditingLibrary


def coating_parameters(kind):
    return (*COATING, "FlakeStrength") if kind == "Paint" else COATING


def field_name(parameter):
    return parameter[0].lower() + parameter[1:]


def configure(obj, **properties):
    for name, value in properties.items():
        obj.set_editor_property(name, value)
    return obj


def generated(path, expected_type):
    if not ASSETS.does_asset_exist(path):
        return None
    asset = ASSETS.load_asset(path)
    if not isinstance(asset, expected_type) or not ASSETS.get_metadata_tag(asset, STAMP):
        raise RuntimeError(f"По пути {path} уже есть сторонний ассет")
    return asset


def save(asset, stamp):
    ASSETS.set_metadata_tag(asset, STAMP, stamp)
    if not ASSETS.save_loaded_asset(asset, False):
        raise RuntimeError(f"Не удалось сохранить {asset.get_path_name()}")


RIM_UI = {"t_rimcards": (2048, 1024), "t_rimmarks": (1024, 256)}


def import_textures(source, tools, hero=False, canopy=(), terrain=(), tyres=(), workshop=False, spruce=(), forest=False,
                    fence=False, pitch=False, kubena=False, platform=False, ballast=False, portrait=HERO):
    folder = portrait + "/Textures" if hero else TEXTURES
    if ballast:
        files = [source / (name + ".png") for name in BALLAST_MAPS.values()]
    elif platform:
        files = [source / (name + ".png") for name in PLATFORM_MAPS.values()]
    elif kubena:
        files = [source / (name + ".png") for name in KUBENA_MAPS.values()]
    elif pitch:
        files = [source / (name + ".png") for name in PITCH_MAPS.values()]
    elif fence:
        files = [source / (name + ".png") for name in ("FenceBase", "FenceNormal")]
    elif hero:
        groups = [HERO_MAPS["Body"]] if portrait in (*KASPER_OUTFITS.values(), *WARDROBE.values()) else HERO_MAPS.values()
        files = [source / (name + ".png") for names in groups for name in names]
    else:
        files = sorted(p for p in source.glob("*") if p.is_file() and p.suffix.lower() == ".png")
    if workshop:
        required = set(WORKSHOP_SIZES)
        present = {file.stem for file in files}
        if required - present:
            raise FileNotFoundError(f"Нет карт мастерской {sorted(required - present)}")
        files = [file for file in files if file.stem in required]
    if not files:
        raise FileNotFoundError(f"Нет PNG для импорта в {source}")
    if not hero and not workshop and not fence and not pitch and not kubena and not platform and not ballast:
        # Карточки сделаны по геометрии после Bake и поставляются вместе с проектом.
        files.extend(source.parent.parent / "Python/Workshop" / (key + ".png") for key in RIM_UI)
    if forest:
        files.append(source.parent.parent / "Python/Forest" / (TREE_CELLS + ".png"))
    atlases = {p.stem for p in files if re.fullmatch(r"t_wrap_[0-9]+", p.stem)}
    if atlases and "t_wrap_00" not in atlases:
        raise FileNotFoundError("Нет пустого атласа t_wrap_00.png")
    if any(p.stem == "t_stamps" for p in files) and not any(p.stem == "t_clear" for p in files):
        raise FileNotFoundError("Нет прозрачной текстуры t_clear.png для наклеек")
    library = {}
    pending = []
    bad_maps = []
    names = set()
    for file in files:
        name = file.stem
        if not re.fullmatch(r"\w+", name) or name.casefold() in names:
            raise ValueError(f"Недопустимое или повторное имя текстуры {name}")
        names.add(name.casefold())
        texture = generated(f"{folder}/{name}", ue.Texture2D)
        ui = name in RIM_UI or name == "t_brands" or name.startswith("t_wrapcard_")
        preset = "ui-v1-" if ui else "wrap-bc7-v1-" if name in atlases else "png-v1-"
        if name in STICKER_SIZES:
            preset = "sticker-v1-"
        if name in terrain:
            preset = "terrain-bc7-v1-"
        if name in tyres:
            preset = "tyre-bc7-v1-"
        if name in canopy:
            preset = f"canopy-bc7-v1-{CANOPY_CUT}-"
        if name in spruce:
            preset = f"spruce-bc7-v1-{SPRUCE_CUT}-"
        data = file.read_bytes()
        if kubena:
            w, channels = (2048, 2) if name == "KubenaDepth" else (1024, 6)
            if (len(data) < 26 or data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or
                    struct.unpack_from(">IIBB", data, 16) != (w, 1024, 8, channels)):
                raise ValueError(f"{name} — ожидается PNG {w}×1024, тип {channels}")
            preset = "kubena-bc7-v1-"
        if platform or ballast:
            w, h = (2048, 256) if name == "PlatformRuns" else (1024, 1024)
            channels = 6 if name.endswith("Base") else 2
            if (len(data) < 26 or data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or
                    struct.unpack_from(">IIBB", data, 16) != (w, h, 8, channels)):
                raise ValueError(f"{name} — ожидается PNG {w}×{h}, тип {channels}")
            preset = "ballast-bc-v1-" if ballast else "platform-bc-v1-"
        if pitch:
            w, h = (4096, 2048) if name == "PitchLayout" else (1024, 1024)
            channels = 2 if name.endswith("Normal") else 6
            if (len(data) < 26 or data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or
                    struct.unpack_from(">IIBB", data, 16) != (w, h, 8, channels)):
                raise ValueError(f"{name} — ожидается PNG {w}×{h}, тип {channels}")
            preset = "pitch-bc-v1-"
        if fence:
            channels = 6 if name == "FenceBase" else 2
            if (len(data) < 26 or data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or
                    struct.unpack_from(">IIBB", data, 16) != (2048, 1024, 8, channels)):
                raise ValueError(f"{name} — ожидается PNG 2048×1024, тип {channels}")
            preset = "fence-bc-v1-"
        if hero:
            preset = "hero-v1-"
            if (data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or len(data) < 26 or
                    data[24] != 8 or data[25] not in (2, 6) or not all(struct.unpack_from(">II", data, 16))):
                raise ValueError(f"{file} — ожидается PNG RGB8 или RGBA8")
        size = (2048, 2048) if name in atlases else STICKER_SIZES.get(name)
        if name in RIM_UI:
            size = RIM_UI[name]
        if name in spruce:
            size = (640, 1024)
        if name == TREE_CELLS:
            size = (1024, 512)
            world = (source.parent / "runtime/world.json").read_bytes()
            if not forest or b"P35Forest\0"+hashlib.sha256(world).hexdigest().encode("ascii") not in data[:122]:
                raise ValueError("Обновите таблицу корней с помощью Tests/ForestCells.py --write")
            preset = "tree-cells-v1-"
        if size and (len(data) < 26 or data[:8] != b"\x89PNG\r\n\x1a\n" or
                     struct.unpack_from(">IIBB", data, 16) != (*size, 8, 6)):
            raise ValueError(f"{name} — ожидается PNG {size[0]}×{size[1]} с RGBA8")
        if workshop:
            w, h = WORKSHOP_SIZES[name]
            channels = 2 if name in WORKSHOP_SCANS else 6
            if (len(data) < 26 or data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or
                    struct.unpack_from(">IIBB", data, 16) != (w, h, 8, channels)):
                bad_maps.append(f"{name} — неверный формат PNG {w}×{h}, тип {channels}")
                continue
            preset = "garage-data-v1-"
        stamp = preset + hashlib.sha256(data).hexdigest()
        if texture and ASSETS.get_metadata_tag(texture, STAMP) == stamp:
            library[name] = texture
            continue
        task = configure(
            ue.AssetImportTask(), filename=str(file), destination_path=folder,
            destination_name=name, automated=True, save=False,
            replace_existing=True, replace_existing_settings=True,
        )
        pending.append((name, stamp, task, ui))

    if bad_maps:
        raise ValueError("\n".join(bad_maps))
    if pending:
        tools.import_asset_tasks([task for _, _, task, _ in pending])
    for name, stamp, task, ui in pending:
        # Interchange сам выбирает имя по файлу. Проверяем фактический путь
        # и результаты задачи, чтобы сбой импорта не скрылся за старым ассетом.
        expected = f"{folder}/{name}.{name}"
        imported = [obj for obj in task.get_objects() if isinstance(obj, ue.Texture2D)
                    and obj.get_path_name() == expected]
        if len(imported) != 1:
            raise RuntimeError(f"Не удалось импортировать {expected}")
        texture = imported[0]
        normal = name.endswith("_n") if hero or workshop else name.startswith("n_")
        if pitch or platform or ballast:
            normal = name.endswith("Normal")
        if fence:
            normal = name == "FenceNormal"
        compression = ue.TextureCompressionSettings
        # Исходные нормали имеют ось Y вверх. Инверсия G выполняется один
        # раз при сжатии в UE. Исходный PNG остаётся без изменений.
        color_format = compression.TC_BC7 if hero or name in terrain else compression.TC_DEFAULT
        configure(texture, virtual_texture_streaming=False,
                  compression_settings=compression.TC_NORMALMAP if normal else color_format,
                  srgb=not normal and not (hero and name == "face_r"),
                  flip_green_channel=normal, compression_no_alpha=False)
        if hero:
            groups = ue.TextureGroup
            group = groups.TEXTUREGROUP_CHARACTER_NORMAL_MAP if normal else groups.TEXTUREGROUP_CHARACTER
            if name == "face_r":
                group = groups.TEXTUREGROUP_CHARACTER_SPECULAR
            # UV0 приходит с уже перевёрнутым V. Поля вокруг атласа одежды
            # сместили бы UV, поэтому для mip-уровней NPOT меняем только разрешение.
            configure(texture, lod_group=group,
                      power_of_two_mode=ue.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP)
        elif kubena:
            mode = ue.TextureAddress.TA_CLAMP if name == "KubenaDepth" else ue.TextureAddress.TA_WRAP
            configure(texture, srgb=False, flip_green_channel=False, compression_settings=compression.TC_BC7,
                      address_x=mode, address_y=mode, mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      do_scale_mips_for_alpha_coverage=False, lod_bias=0)
        elif pitch or platform or ballast:
            # Ground maps are already DirectX. RGBA layout is linear, no gamma or alpha coverage.
            mode = ue.TextureAddress.TA_CLAMP if name == "PitchLayout" else ue.TextureAddress.TA_WRAP
            configure(texture, srgb=name.endswith("Base"), flip_green_channel=False,
                      compression_settings=compression.TC_NORMALMAP if normal else compression.TC_BC7,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      address_x=mode, address_y=ue.TextureAddress.TA_CLAMP if name == "PlatformRuns" else mode,
                      do_scale_mips_for_alpha_coverage=False, lod_bias=0)
        elif fence:
            # RGB в sRGB, линейная шероховатость в A. Высота панели занимает
            # весь V, за нижнюю кромку не должны попадать тексели карниза.
            configure(texture, compression_settings=compression.TC_NORMALMAP if normal else compression.TC_BC7,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      address_x=ue.TextureAddress.TA_WRAP, address_y=ue.TextureAddress.TA_CLAMP,
                      do_scale_mips_for_alpha_coverage=False, lod_bias=0)
        elif workshop:
            border = ue.TextureAddress.TA_WRAP if name in WORKSHOP_SCANS + ("g_mineral", "g_concrete") else ue.TextureAddress.TA_CLAMP
            configure(texture, srgb=name in WORKSHOP_SRGB,
                      compression_settings=compression.TC_NORMALMAP if normal else compression.TC_BC7,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      address_x=border, address_y=border, lod_bias=0)
        elif name in tyres:
            # Вдоль окружности повтор, поперёк края карты не смешиваем.
            configure(texture, compression_settings=compression.TC_BC7,
                      lod_group=ue.TextureGroup.TEXTUREGROUP_VEHICLE,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      address_x=ue.TextureAddress.TA_WRAP, address_y=ue.TextureAddress.TA_CLAMP)
        elif name == TREE_CELLS:
            # Номера записей и координаты. Любая фильтрация меняет адреса.
            configure(texture, compression_settings=compression.TC_EDITOR_ICON,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                      srgb=False, compression_no_alpha=False, never_stream=True, lod_bias=0,
                      address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP,
                      filter=ue.TextureFilter.TF_NEAREST)
        elif name in canopy or name in spruce:
            # Ель 640×1024. Растяжение до 1024² сохраняет UV по всей ширине
            # без полос заполнения и позволяет построить цепочку mip.
            cut = CANOPY_CUT
            if name in spruce:
                configure(texture, power_of_two_mode=ue.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
                cut = SPRUCE_CUT
            # Без сохранения покрытия тонкие ветки исчезают вдали, а слишком
            # плотная альфа собирает листья в сплошную стену.
            configure(texture, compression_settings=compression.TC_BC7,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP,
                      do_scale_mips_for_alpha_coverage=True,
                      alpha_coverage_thresholds=ue.Vector4(0.0, 0.0, 0.0, cut))
        elif name in atlases:
            # Простое усреднение 2×2 не смешивает соседние области до mip 4.
            # Фиксированная резидентность сохраняет исходную сетку и отступы BC7.
            configure(texture, compression_settings=compression.TC_BC7,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP,
                      do_scale_mips_for_alpha_coverage=False, never_stream=True, lod_bias=0)
        elif name in STICKER_SIZES:
            # Образцы HUD читаются в sRGB. Пустая текстура заменяется
            # динамическим атласом BGRA8, для него sRGB снимается вручную.
            clear = name == "t_clear"
            mip = ue.TextureMipGenSettings
            configure(texture, compression_settings=compression.TC_EDITOR_ICON,
                      lod_group=ue.TextureGroup.TEXTUREGROUP_UI,
                      mip_gen_settings=mip.TMGS_NO_MIPMAPS if clear else mip.TMGS_SIMPLE_AVERAGE,
                      srgb=not clear, compression_no_alpha=False, do_scale_mips_for_alpha_coverage=False,
                      never_stream=True, address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP,
                      filter=ue.TextureFilter.TF_TRILINEAR)
        elif name in RIM_UI:
            # У каждого диска есть прозрачное поле. Уменьшаем тонкие спицы
            # с фильтрацией, иначе в окне 720p они слипаются или пропадают.
            configure(texture, compression_settings=compression.TC_EDITOR_ICON,
                      lod_group=ue.TextureGroup.TEXTUREGROUP_UI,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                      srgb=True, compression_no_alpha=False, never_stream=True,
                      address_x=ue.TextureAddress.TA_CLAMP, address_y=ue.TextureAddress.TA_CLAMP,
                      filter=ue.TextureFilter.TF_TRILINEAR)
        elif ui:
            # У атласа торговых марок тонкие линии, соседние ячейки не
            # должны смешиваться при генерации уменьшенных копий.
            configure(texture, compression_settings=compression.TC_EDITOR_ICON,
                      lod_group=ue.TextureGroup.TEXTUREGROUP_UI,
                      mip_gen_settings=ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        save(texture, stamp)
        library[name] = texture
    ue.log(f"Текстур {len(files)}, импортировано {len(pending)}")
    return library


def weather_collection(tools):
    collection = generated(WEATHER, ue.MaterialParameterCollection)
    if not collection:
        folder, name = WEATHER.rsplit("/", 1)
        collection = tools.create_asset(name, folder, ue.MaterialParameterCollection,
                                        ue.MaterialParameterCollectionFactoryNew())
        if not collection:
            raise RuntimeError(f"Не удалось создать {WEATHER}")
    # Не заменяем структуру каждый раз: MaterialExpressionCollectionParameter
    # хранит ссылку на GUID параметра, сгенерированный редактором.
    parameters = list(collection.get_editor_property("scalar_parameters"))
    changed = False
    existing = {str(p.get_editor_property("parameter_name")): p for p in parameters}
    for key in WEATHER_SCALARS:
        item = existing.get(key)
        if item is None:
            parameters.append(configure(ue.CollectionScalarParameter(), parameter_name=key, default_value=0.0))
            changed = True
        elif item.get_editor_property("default_value") != 0.0:
            configure(item, default_value=0.0)
            changed = True
    if not changed:
        return collection, False
    configure(collection, scalar_parameters=parameters)
    save(collection, "weather-v2-rain")
    return collection, True


def graph_helpers(material):
    name = material.get_name()

    def node(cls, x, y, **properties):
        obj = GRAPH.create_material_expression(material, cls, x, y)
        if not obj:
            raise RuntimeError(f"{name} — не создан узел {cls}")
        return configure(obj, **properties)

    def connect(src, dst, input_pin, output_pin=""):
        if not GRAPH.connect_material_expressions(src, output_pin, dst, input_pin):
            raise RuntimeError(f"{name} — нет соединения {src}.{output_pin} → {dst}.{input_pin}")

    def output(src, prop, output_pin=""):
        if not GRAPH.connect_material_property(src, output_pin, prop):
            raise RuntimeError(f"{name} — не подключён выход {prop}")

    def multiply(a, b, x, y):
        result = node(ue.MaterialExpressionMultiply, x, y)
        connect(a, result, "A")
        connect(b, result, "B")
        return result

    return node, connect, output, multiply


def build_rain(tools):
    name = "M_Rain"
    path = f"{MATERIALS}/{name}"
    stamp = "rain-v1-" + hashlib.sha256(RAIN_PARTICLE.encode()).hexdigest()
    material = generated(path, ue.Material)
    if material:
        if ASSETS.get_metadata_tag(material, STAMP) == stamp:
            return
        GRAPH.delete_all_material_expressions(material)
    else:
        material = tools.create_asset(name, MATERIALS, ue.Material, ue.MaterialFactoryNew())
        if not material:
            raise RuntimeError(f"Не удалось создать {path}")
    configure(material, blend_mode=ue.BlendMode.BLEND_TRANSLUCENT,
              shading_model=ue.MaterialShadingModel.MSM_UNLIT, two_sided=True,
              disable_depth_test=False, enable_responsive_aa=True)
    node, connect, output, _ = graph_helpers(material)
    vertex = node(ue.MaterialExpressionVertexColor, -1200, -80)
    pins = dict(UV0=node(ue.MaterialExpressionTextureCoordinate, -1200, -500, coordinate_index=0),
                Meta=node(ue.MaterialExpressionTextureCoordinate, -1200, -300, coordinate_index=1),
                Pigment=vertex, Coverage=vertex,
                SoftDepth=node(ue.MaterialExpressionDepthFade, -1200, 200,
                               fade_distance_default=8.0, opacity_default=1.0))
    particle = node(ue.MaterialExpressionCustom, -820, -270, description="Rain, spray and droplets",
                    code=RAIN_PARTICLE, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT4,
                    inputs=[configure(ue.CustomInput(), input_name=k) for k in pins])
    for key, value in pins.items():
        connect(value, particle, key, "A" if key == "Coverage" else "")
    for rgb, target in [(True, ue.MaterialProperty.MP_EMISSIVE_COLOR), (False, ue.MaterialProperty.MP_OPACITY)]:
        channel = node(ue.MaterialExpressionComponentMask, -340, -240 if rgb else 40,
                       r=rgb, g=rgb, b=rgb, a=not rgb)
        connect(particle, channel, "")
        output(channel, target)
    GRAPH.recompile_material(material)
    save(material, stamp)


def build_hero(kind, tools, textures, portrait=HERO):
    name = "M_" + kind
    path = portrait + "/" + name
    tear_film = portrait == KASPER and kind == "Eye"
    version = "kasper-metal-v1-" if portrait == KASPER and kind == "Detail" else "hero-v3-"
    if tear_film:
        version = "kasper-tear-film-v1-"
    stamp = version + kind + "".join(ASSETS.get_metadata_tag(textures[key], STAMP)
                                          for key in HERO_MAPS[kind])
    material = generated(path, ue.Material)
    if material:
        if ASSETS.get_metadata_tag(material, STAMP) == stamp:
            return
        GRAPH.delete_all_material_expressions(material)
    else:
        material = tools.create_asset(name, portrait, ue.Material, ue.MaterialFactoryNew())
        if not material:
            raise RuntimeError(f"Не удалось создать {path}")

    # Все секции LOD0 непрозрачны, включая геометрические пряди волос.
    shading = ue.MaterialShadingModel
    configure(material, blend_mode=ue.BlendMode.BLEND_OPAQUE, two_sided=kind in ("Body", "Hair"),
              shading_model=shading.MSM_PREINTEGRATED_SKIN if kind == "Face" else shading.MSM_DEFAULT_LIT)
    node, connect, output, multiply = graph_helpers(material)
    prop, sampler = ue.MaterialProperty, ue.MaterialSamplerType

    def sample(key, mode, y):
        return node(ue.MaterialExpressionTextureSample, -1080, y,
                    texture=textures[key], sampler_type=mode, const_coordinate=0)

    vertex = node(ue.MaterialExpressionVertexColor, -1080, -640)
    if kind == "Body":
        # Цвет ткани каждого персонажа уже задан в его собственном атласе.
        output(sample("body", sampler.SAMPLERTYPE_COLOR, -380), prop.MP_BASE_COLOR)
        output(sample("body_n", sampler.SAMPLERTYPE_NORMAL, 0), prop.MP_NORMAL)
        output(vertex, prop.MP_ROUGHNESS, "R")
    elif kind == "Face":
        # Вершинное затенение уже в линейном RGB. Не умножаем его повторно
        # в Ambient Occlusion, чтобы сохранить детали у глаз и по линии волос.
        base = multiply(sample("face", sampler.SAMPLERTYPE_COLOR, -380), vertex, -720, -380)
        output(base, prop.MP_BASE_COLOR)
        response = sample("face_r", sampler.SAMPLERTYPE_LINEAR_COLOR, 0)
        # Сухая кожа из face.js. Объединяем два блика с весами .62 и .20.
        # F0 диэлектрика .04 соответствует Specular .5 у UE.
        rough = node(ue.MaterialExpressionAdd, -700, -50, const_b=0.07)
        connect(response, rough, "A", "R")
        limit = node(ue.MaterialExpressionSaturate, -455, -50)
        connect(rough, limit, "")
        output(limit, prop.MP_ROUGHNESS)
        specular = node(ue.MaterialExpressionMultiply, -700, 120, const_b=0.41)
        connect(response, specular, "A", "G")
        # Ослабляем отражение от кожи головы под корнями прядей.
        scalp = node(ue.MaterialExpressionMultiply, -430, 120)
        connect(specular, scalp, "A")
        connect(vertex, scalp, "B", "A")
        output(scalp, prop.MP_SPECULAR)
        normal = node(ue.MaterialExpressionCustom, -700, 350, description="Face tangent normal",
                      code="return normalize(float3(SkinNormal.xy * 1.15, 1.0));",
                      output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                      inputs=[configure(ue.CustomInput(), input_name="SkinNormal")])
        connect(sample("face_n", sampler.SAMPLERTYPE_NORMAL, 360), normal, "SkinNormal")
        output(normal, prop.MP_NORMAL)
        # Для Preintegrated Skin канал Opacity регулирует рассеяние под кожей.
        warm = node(ue.MaterialExpressionConstant3Vector, -720, -720,
                    constant=ue.LinearColor(0.48, 0.22, 0.13, 1.0))
        output(multiply(base, warm, -400, -520), prop.MP_SUBSURFACE_COLOR)
        output(node(ue.MaterialExpressionConstant, -380, 220, r=0.76), prop.MP_OPACITY)
    else:
        output(vertex, prop.MP_BASE_COLOR)
        output(vertex, prop.MP_ROUGHNESS, "A")
        if kind == "Hair":
            output(node(ue.MaterialExpressionConstant, -630, 100, r=0.17), prop.MP_SPECULAR)
        if tear_film:
            # Граница воздуха и слёзной плёнки. В UE для диэлектрика F0 = 0.08 × Specular.
            ior = 1.336
            f0 = ((ior - 1.) / (ior + 1.)) ** 2
            output(node(ue.MaterialExpressionConstant, -630, 100, r=f0 / .08), prop.MP_SPECULAR)
        if portrait == KASPER and kind == "Detail":
            # Only the chain, gold-coloured frame and screws carry U=-1.
            uv = node(ue.MaterialExpressionTextureCoordinate, -980, 360, coordinate_index=0)
            tag = node(ue.MaterialExpressionComponentMask, -780, 360, r=True, g=False, b=False, a=False)
            connect(uv, tag, "")
            negative = node(ue.MaterialExpressionMultiply, -580, 360, const_b=-1.0)
            connect(tag, negative, "A")
            metal = node(ue.MaterialExpressionSaturate, -380, 360)
            connect(negative, metal, "")
            output(metal, prop.MP_METALLIC)
    GRAPH.recompile_material(material)
    save(material, stamp)


def build_landscape(kind, tools, weather, refresh, defaults):
    """RGB содержит маски почвы либо цвет листьев и травы."""
    name = "M_" + kind
    path = f"{MATERIALS}/{name}"
    bark = kind == "SpruceBark"
    spruce = kind == "Spruce"
    canopy = kind == "Canopy" or spruce
    vegetation = kind == "Meadow" or canopy
    cut = SPRUCE_CUT if spruce else CANOPY_CUT
    transmission = SPRUCE_TRANSMISSION if spruce else (0.46, 0.54, 0.30)
    max_wpo = SPRUCE_MAX_WPO if spruce else 9.0
    tint_code, wind_code = (CANOPY_TINT, CANOPY_WIND) if canopy else (MEADOW_TINT, MEADOW_WIND)
    if spruce:
        tint_code, wind_code = SPRUCE_TINT, SPRUCE_WIND
    source = tint_code + wind_code if vegetation else SPRUCE_BARK if bark else GROUND
    if canopy:
        source += str(cut)
    if spruce:
        source += str((transmission, max_wpo))
    source += "".join(texture.get_name() for texture in defaults.values())
    stamp = "landscape-v2-" + hashlib.sha256(source.encode()).hexdigest()
    material = generated(path, ue.Material)
    if material:
        if not refresh and ASSETS.get_metadata_tag(material, STAMP) == stamp:
            return material
        GRAPH.delete_all_material_expressions(material)
    else:
        material = tools.create_asset(name, MATERIALS, ue.Material, ue.MaterialFactoryNew())
        if not material:
            raise RuntimeError(f"Не удалось создать {path}")
    node, connect, output, multiply = graph_helpers(material)
    prop, channels = ue.MaterialProperty, ue.CustomMaterialOutputType

    def custom(label, code, pins, y, width, **extra):
        result = node(ue.MaterialExpressionCustom, -750, y, description=label, code=code,
                      inputs=[configure(ue.CustomInput(), input_name=k) for k in pins],
                      output_type=width, **extra)
        for pin, value in pins.items():
            connect(value, result, pin)
        return result

    uv = node(ue.MaterialExpressionTextureCoordinate, -1420, -460, coordinate_index=0)
    masks = node(ue.MaterialExpressionVertexColor, -1420, -240)
    wet = node(ue.MaterialExpressionCollectionParameter, -1420, 20,
               collection=weather, parameter_name="RoadWetness")
    world = node(ue.MaterialExpressionWorldPosition, -1420, 240)
    rough = node(ue.MaterialExpressionScalarParameter, -1420, -680, parameter_name="Roughness",
                 default_value=0.86 if vegetation else 0.96)
    if vegetation:
        # У травы обе стороны уже есть в tufts.mjs с собственными нормалями.
        # Ветки берёз и кустарника — односторонние карты с маской в PNG.
        configure(material, blend_mode=ue.BlendMode.BLEND_MASKED, two_sided=canopy,
                  shading_model=ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE,
                  used_with_instanced_static_meshes=True, dither_opacity_mask=not canopy,
                  max_world_position_offset_displacement=max_wpo)
        wind = custom(kind + " wind", wind_code,
                      dict(UV0=uv, WorldCM=world, Seconds=node(ue.MaterialExpressionTime, -1420, 450)),
                      310, channels.CMOT_FLOAT3)
        output(wind, prop.MP_WORLD_POSITION_OFFSET)
        pins = dict(UV0=uv, Pigment=masks, Wetness=wet, SourceRough=rough)
        if canopy:
            configure(material, opacity_mask_clip_value=cut)
            leaves = node(ue.MaterialExpressionTextureSampleParameter2D, -1820, -1120,
                          parameter_name="BaseMap", texture=defaults["base"],
                          sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR, const_coordinate=0)
            pins["Pigment"] = multiply(masks, leaves, -1060, -460)
            pins["WorldCM"] = world
            opacity = node(ue.MaterialExpressionScalarParameter, -1420, -860,
                           parameter_name="Opacity", default_value=1.0)
            cut = node(ue.MaterialExpressionMultiply, -1060, -860)
            connect(leaves, cut, "A", "A")
            connect(opacity, cut, "B")
            output(cut, prop.MP_OPACITY_MASK)
        else:
            # ISM передаёт от единицы до нуля между StartCull и EndCull.
            output(node(ue.MaterialExpressionPerInstanceFadeAmount, -400, 600), prop.MP_OPACITY_MASK)
        color = custom("Wet " + kind, tint_code, pins, -480, channels.CMOT_FLOAT4)
        rgb = node(ue.MaterialExpressionComponentMask, -440, -490, r=True, g=True, b=True, a=False)
        alpha = node(ue.MaterialExpressionComponentMask, -440, -330, r=False, g=False, b=False, a=True)
        connect(color, rgb, "")
        connect(color, alpha, "")
        output(rgb, prop.MP_BASE_COLOR)
        output(alpha, prop.MP_ROUGHNESS)
        pigment = node(ue.MaterialExpressionConstant3Vector, -730, 50,
                       constant=ue.LinearColor(*transmission, 1.0))
        output(multiply(rgb, pigment, -340, 50), prop.MP_SUBSURFACE_COLOR)
    elif bark:
        configure(material, blend_mode=ue.BlendMode.BLEND_OPAQUE, two_sided=False,
                  tangent_space_normal=True, used_with_instanced_static_meshes=True)
        # Альфа хранит ширину развёртки на ветвях. Передаём её явно.
        vertex_rgb = node(ue.MaterialExpressionComponentMask, -1230, -240, r=True, g=True, b=True, a=False)
        connect(masks, vertex_rgb, "")
        rgba = node(ue.MaterialExpressionAppendVector, -1060, -240)
        connect(vertex_rgb, rgba, "A")
        connect(masks, rgba, "B", "A")
        pins = dict(UV0=uv, Pigment=rgba, Wetness=wet, WorldCM=world, SourceRough=rough)
        sampler = ue.MaterialSamplerType
        for i, (field, key) in enumerate((("base", "BaseMap"), ("normal", "NormalMap"))):
            pins[key] = node(ue.MaterialExpressionTextureObjectParameter, -1850, -1100+i*320,
                             parameter_name=key, texture=defaults[field],
                             sampler_type=sampler.SAMPLERTYPE_NORMAL if i else sampler.SAMPLERTYPE_COLOR)
        finish = custom("Spruce bark", SPRUCE_BARK, pins, -470, channels.CMOT_FLOAT4,
                        additional_outputs=[configure(ue.CustomOutput(), output_name="BarkNormal",
                                                      output_type=channels.CMOT_FLOAT3)])
        rgb = node(ue.MaterialExpressionComponentMask, -440, -490, r=True, g=True, b=True, a=False)
        alpha = node(ue.MaterialExpressionComponentMask, -440, -330, r=False, g=False, b=False, a=True)
        connect(finish, rgb, "")
        connect(finish, alpha, "")
        output(rgb, prop.MP_BASE_COLOR)
        output(alpha, prop.MP_ROUGHNESS)
        output(finish, prop.MP_NORMAL, "BarkNormal")
    else:
        configure(material, blend_mode=ue.BlendMode.BLEND_OPAQUE, two_sided=False, tangent_space_normal=True)
        pins = dict(UV0=uv, Region=masks, WorldCM=world, Wetness=wet, SourceRough=rough)
        sampler = ue.MaterialSamplerType
        for i, (field, key) in enumerate(GROUND_MAPS.items()):
            normal = field.lower().endswith("normal")
            pins[key] = node(ue.MaterialExpressionTextureObjectParameter, -1850, -850+i*335,
                             parameter_name=key, texture=defaults[field],
                             sampler_type=sampler.SAMPLERTYPE_NORMAL if normal else sampler.SAMPLERTYPE_COLOR)
        pins["TreeData"] = node(ue.MaterialExpressionTextureObjectParameter, -1850, 1200,
                                parameter_name="TreeData", texture=defaults["trees"],
                                sampler_type=sampler.SAMPLERTYPE_LINEAR_COLOR)
        # Один расчёт весов нужен сразу цвету, шероховатости и нормали.
        layers = custom("Grass, dry turf and soil", GROUND, pins, -300, channels.CMOT_FLOAT3,
                        additional_outputs=[
                            configure(ue.CustomOutput(), output_name="GroundRoughness", output_type=channels.CMOT_FLOAT1),
                            configure(ue.CustomOutput(), output_name="GroundNormal", output_type=channels.CMOT_FLOAT3)])
        output(layers, prop.MP_BASE_COLOR)
        output(layers, prop.MP_ROUGHNESS, "GroundRoughness")
        output(layers, prop.MP_NORMAL, "GroundNormal")

    GRAPH.recompile_material(material)
    save(material, stamp)
    return material


def build_material(kind, tools, color_texture, normal_texture, wrap_texture, clear_texture, crash=False,
                   weather=None, refresh=False, workshop=None, split_wheel=False):
    name = ("M_Crash" if crash else "M_") + kind
    glass, cutout = kind == "Glass", kind in ("Cutout", "TyrePrint")
    paint = kind == "Paint"
    carbon = kind == "Carbon"
    coated = kind in COATED
    color_param = PIGMENT.get(kind)
    # BuildTile создаёт компоненты растительности уже в игре. В карте Entry
    # нет экземпляров, по которым cook мог бы определить нужные шейдеры.
    instanced = name in ("M_Surface", "M_Cutout")
    path = f"{MATERIALS}/{name}"
    version = "graph-v2-ism" if instanced else "graph-v1"
    if kind == "Surface":
        version += "-rm1"
    if kind == "Street":
        version = "street-v1-" + hashlib.sha256(STREET.encode()).hexdigest()
    if kind == "Garage":
        version = "garage-v2-" + hashlib.sha256(WORKSHOP.encode()).hexdigest()
    moulded = kind in ("StockTyre", "StockWheel") or (crash and kind == "Surface")
    if moulded:
        version += "-mould-" + hashlib.sha256(MOULD_FINISH.encode()).hexdigest()
    metal_rim = not crash and (kind in ("RimFace", "RimLip") or (kind == "StockWheel" and split_wheel))
    tagged_wheel = metal_rim and kind == "StockWheel"
    rim_code = WHEEL_CONTACT if tagged_wheel else RIM_CONTACT
    hardware_finish = FITTING_FINISH if tagged_wheel else ""
    if metal_rim:
        version += "-rim-" + hashlib.sha256((rim_code + hardware_finish).encode()).hexdigest()
    if kind == "Tyre":
        version = "tyre-v1-" + hashlib.sha256(TYRE_SKIN.encode()).hexdigest()
    if kind in ("Tyre", "StockTyre", "TyrePrint"):
        version += "-contact-" + hashlib.sha256(TYRE_CONTACT.encode()).hexdigest()
    if kind == "Road":
        version = "road-v5-" + hashlib.sha256(ROAD_FILM.encode()).hexdigest()
    if carbon:
        code = CARBON + (CARBON_WEAR if crash else "")
        version = "carbon-v1-" + hashlib.sha256(code.encode()).hexdigest()
    if paint and wrap_texture:
        version = "graph-v5-stickers" if clear_texture else "graph-v4-wrap-zones"
    if color_param:
        version += "-pearl1-" + hashlib.sha256((PEARL + (FLAKES + COAT_RELIEF if paint else "")).encode()).hexdigest()
    if glass:
        version += "-glass-film-" + hashlib.sha256(WINDSCREEN.encode()).hexdigest()
    if paint or carbon or glass:
        version += "-rain-v1-" + hashlib.sha256(RAIN_BEADS.encode()).hexdigest()
    if crash:
        code = CRASH_SHIFT + CRASH_NORMAL + (CRASH_WEAR if paint or glass else "") + (CRASH_SCRAPE if paint else "")
        version = "crash-v2-" + hashlib.sha256(code.encode()).hexdigest() + "-" + version
    stamp = f"{version}-{color_texture.get_name()}-{normal_texture.get_name()}"
    material = generated(path, ue.Material)
    if material:
        if not refresh and ASSETS.get_metadata_tag(material, STAMP) == stamp:
            return material
        GRAPH.delete_all_material_expressions(material)
    else:
        material = tools.create_asset(name, MATERIALS, ue.Material, ue.MaterialFactoryNew())
        if not material:
            raise RuntimeError(f"Не удалось создать {path}")
    blend = ue.BlendMode
    mode = blend.BLEND_TRANSLUCENT if glass else blend.BLEND_MASKED if cutout else blend.BLEND_OPAQUE
    configure(material, blend_mode=mode, two_sided=glass or cutout or coated)
    if instanced:
        configure(material, used_with_instanced_static_meshes=True)
    if coated:
        configure(material, shading_model=ue.MaterialShadingModel.MSM_CLEAR_COAT)
    if glass:
        configure(material, translucency_lighting_mode=ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    if cutout:
        configure(material, opacity_mask_clip_value=0.33)

    node, connect, output, multiply = graph_helpers(material)

    def scalar(key, default, x, y):
        return node(ue.MaterialExpressionScalarParameter, x, y, parameter_name=key, default_value=default)

    def sample(key, texture, sampler, y):
        return node(ue.MaterialExpressionTextureSampleParameter2D, -1360, y,
                    parameter_name=key, texture=texture, sampler_type=sampler, const_coordinate=0)

    def mapped(texture, enabled, y, pin="", neutral=None):
        result = node(ue.MaterialExpressionLinearInterpolate, -910, y, const_a=1.0)
        if neutral is not None:
            connect(neutral, result, "A")
        connect(texture, result, "B", pin)
        connect(enabled, result, "Alpha")
        return result

    prop, sampler = ue.MaterialProperty, ue.MaterialSamplerType
    src, dst = ue.MaterialVectorCoordTransformSource, ue.MaterialVectorCoordTransform

    def transform(vector, origin, target, x, y):
        result = node(ue.MaterialExpressionTransform, x, y,
                      transform_source_type=origin, transform_type=target)
        connect(vector, result, "")
        return result

    def precipitation(x, y):
        return dict(Amount=node(ue.MaterialExpressionCollectionParameter, x, y,
                                collection=weather, parameter_name="RainAmount"),
                    Seconds=node(ue.MaterialExpressionCollectionParameter, x, y + 165,
                                 collection=weather, parameter_name="RainSeconds"))

    def water_normal(normal, ripple, y, pin=""):
        # Наклон воды дан в мировых осях. Сначала переводим его в базис
        # конкретного меша, чтобы кольца совпадали на дороге и на разметке.
        tangent = node(ue.MaterialExpressionTransform, 420, y,
                       transform_source_type=src.TRANSFORMSOURCE_WORLD, transform_type=dst.TRANSFORM_TANGENT)
        connect(ripple, tangent, "", pin)
        result = node(ue.MaterialExpressionAdd, 740, y)
        connect(normal, result, "A")
        connect(tangent, result, "B")
        return result

    vertex = node(ue.MaterialExpressionVertexColor, -910, -680)
    if carbon:
        rgb = vertex
    else:
        base = sample("BaseMap", color_texture, sampler.SAMPLERTYPE_COLOR, -470)
        use_map = scalar("UseMap", 0.0, -1360, -120)
        rgb = multiply(vertex, mapped(base, use_map, -420), -600, -400)
    metal = scalar("Metallic", 0.35 if carbon else 0.0, -280, -280)
    rough = scalar("Roughness", 0.42 if carbon else 0.09 if glass else 0.75, -280, -100)
    if color_param:
        # Отдельный пигмент позволяет перекрасить даже чёрный кузов.
        # Alpha вершин защищает вставки внутри общей сетки оболочки.
        def masked(value, neutral, y):
            result = node(ue.MaterialExpressionLinearInterpolate, -400, y, const_a=neutral)
            connect(value, result, "B")
            connect(vertex, result, "Alpha", "A")
            return result

        pigment = node(ue.MaterialExpressionVectorParameter, -1360, -975,
                       parameter_name=color_param, default_value=ue.LinearColor(1, 1, 1, 1))
        # Маска нужна только для кузова. На дисках фурнитура уже
        # отделена геометрией, поэтому цвет и лак однородны по секции.
        if paint:
            pigment = masked(pigment, 1.0, -990)
            metal = masked(metal, 0.12, -1130)
            rough = masked(rough, 0.4, -1290)
        rgb = multiply(rgb, pigment, -160, -910)
    if coated:
        # Двухслойный BRDF UE сам рассчитывает угловую зависимость
        # отражений лака и ослабление света, дошедшего до пигмента.
        coat = scalar("ClearCoat", 1.0, -1030, 885)
        if paint:
            masked_coat = node(ue.MaterialExpressionMultiply, -700, 910)
            connect(coat, masked_coat, "A")
            connect(vertex, masked_coat, "B", "A")
            coat = masked_coat
        coat_rough = scalar("ClearCoatRoughness", 0.065 if carbon else 0.06, -700, 1070)

    flat = node(ue.MaterialExpressionConstant3Vector, -1360, 110,
                constant=ue.LinearColor(0.0, 0.0, 1.0, 1.0))
    tangent_normal = flat
    if not carbon:
        normal = sample("NormalMap", normal_texture, sampler.SAMPLERTYPE_NORMAL, 350)
        use_normal = scalar("UseNormal", 0.0, -1360, 710)
        tangent_normal = mapped(normal, use_normal, 510, neutral=flat)
    if kind in ("Surface", "Garage", "StockTyre", "StockWheel", "Street"):
        # P35M оставляет UV0 свободным на деталях vertMat без карт. Числа
        # -12…-13 кодируют два физических параметра, включая нуль для резины.
        # Обычные UV, старые модели и поверхности с картами проходят без изменений.
        uv = node(ue.MaterialExpressionTextureCoordinate, -820, -60, coordinate_index=0)
        channels = dict(VertexUV=uv, HasBase=use_map, HasNormal=use_normal,
                        SourceRough=rough, SourceMetal=metal)
        decode = node(ue.MaterialExpressionCustom, -30, -500,
                      description="Vertex roughness and metalness",
                      code="""float2 pairValue = -12.0 - VertexUV;
if (HasBase + HasNormal < 0.5 && all(pairValue >= -0.001) && all(pairValue <= 1.001))
    return clamp(pairValue, float2(0.045,0.0), float2(1.0,1.0));
return float2(SourceRough, SourceMetal);""",
                      output_type=ue.CustomMaterialOutputType.CMOT_FLOAT2,
                      inputs=[configure(ue.CustomInput(), input_name=pin) for pin in channels])
        for pin, value in channels.items():
            connect(value, decode, pin)
        rough = node(ue.MaterialExpressionComponentMask, 235, -430, r=True, g=False, b=False, a=False)
        metal = node(ue.MaterialExpressionComponentMask, 235, -305, r=False, g=True, b=False, a=False)
        connect(decode, rough, "")
        connect(decode, metal, "")
    if kind == "Street":
        # У выключенного фонаря виден холодный рассеиватель. Цвет включённой
        # лампы и мощность задаются отдельно в вершинах и PosadkaMode.
        street_emitter = rgb
        axis = transform(flat, src.TRANSFORMSOURCE_TANGENT, dst.TRANSFORM_WORLD, -1720, 1240)
        pins = dict(WorldCM=node(ue.MaterialExpressionWorldPosition, -1030, 1070), Axis=axis,
                    Pigment=rgb, SourceRough=rough, SourceMetal=metal, HasNormal=use_normal,
                    StreetLens=scalar("StreetLens", 0., -1030, 1420),
                    Wetness=node(ue.MaterialExpressionCollectionParameter, -1030, 1230,
                                 collection=weather, parameter_name="RoadWetness"))
        for number, key in enumerate(("Mineral", "Concrete")):
            pins[key] = node(ue.MaterialExpressionTextureObjectParameter, -1370, 1770 + number*255,
                             parameter_name="Street" + key, texture=workshop[WORKSHOP_MAPS[key][0]],
                             sampler_type=sampler.SAMPLERTYPE_LINEAR_COLOR)
        channels = ue.CustomMaterialOutputType
        layer = node(ue.MaterialExpressionCustom, 510, 680, description="Street weathering", code=STREET,
                     output_type=channels.CMOT_FLOAT3,
                     additional_outputs=[configure(ue.CustomOutput(), output_name="Finish", output_type=channels.CMOT_FLOAT2),
                                         configure(ue.CustomOutput(), output_name="SlopeWS", output_type=channels.CMOT_FLOAT3)],
                     inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for pin, value in pins.items():
            connect(value, layer, pin)
        rgb = layer
        rough = node(ue.MaterialExpressionComponentMask, 875, 560, r=True, g=False, b=False, a=False)
        metal = node(ue.MaterialExpressionComponentMask, 875, 710, r=False, g=True, b=False, a=False)
        connect(layer, rough, "", "Finish")
        connect(layer, metal, "", "Finish")
        relief = water_normal(tangent_normal, layer, 1110, "SlopeWS")
        tangent_normal = node(ue.MaterialExpressionNormalize, 975, 1110)
        connect(relief, tangent_normal, "")
    if kind == "Garage":
        position = node(ue.MaterialExpressionLocalPosition, -1950, 1440,
                        local_origin=ue.LocalPositionOrigin.PRIMITIVE,
                        included_offsets=ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
        axis = transform(flat, src.TRANSFORMSOURCE_TANGENT, dst.TRANSFORM_WORLD, -1720, 1240)
        axis = transform(axis, src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_LOCAL, -1440, 1240)
        pins = dict(Pigment=rgb, Tint=vertex, Texcoord=uv, LocalCM=position, Axis=axis, OriginalNormal=tangent_normal,
                    SourceRough=rough, SourceMetal=metal, GarageRole=scalar("GarageRole", 0., -1360, 1530))
        for number, (key, (asset, _, _)) in enumerate(WORKSHOP_INPUTS.items()):
            pins[key] = node(ue.MaterialExpressionTextureObjectParameter, -1370, 1770 + number*255,
                             parameter_name="Workshop" + key, texture=workshop[asset],
                             sampler_type=(sampler.SAMPLERTYPE_COLOR if asset in WORKSHOP_SRGB
                                           else sampler.SAMPLERTYPE_LINEAR_COLOR))
        channels = ue.CustomMaterialOutputType
        layer = node(ue.MaterialExpressionCustom, 510, 680, description="Workshop finish", code=WORKSHOP,
                     output_type=channels.CMOT_FLOAT3,
                     additional_outputs=[configure(ue.CustomOutput(), output_name="Finish", output_type=channels.CMOT_FLOAT2),
                                         configure(ue.CustomOutput(), output_name="NormalTS", output_type=channels.CMOT_FLOAT3)],
                     inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for pin, value in pins.items():
            connect(value, layer, pin)
        rgb = layer
        rough = node(ue.MaterialExpressionComponentMask, 875, 560, r=True, g=False, b=False, a=False)
        metal = node(ue.MaterialExpressionComponentMask, 875, 710, r=False, g=True, b=False, a=False)
        connect(layer, rough, "", "Finish")
        connect(layer, metal, "", "Finish")
        tangent_normal = node(ue.MaterialExpressionComponentMask, 875, 870, r=True, g=True, b=True, a=False)
        connect(layer, tangent_normal, "", "NormalTS")
    if kind == "Tyre":
        # Тот же sRGB-ресурс, что у BaseMap. Считываем высоту после
        # линейного декодирования. Наложенные белые надписи — другой MI.
        height = node(ue.MaterialExpressionTextureObjectParameter, -1360, 1210,
                      parameter_name="TreadHeight", texture=color_texture,
                      sampler_type=sampler.SAMPLERTYPE_COLOR)
        position = node(ue.MaterialExpressionLocalPosition, -1360, 1470,
                        local_origin=ue.LocalPositionOrigin.PRIMITIVE,
                        included_offsets=ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
        pins = dict(LocalCM=position, TreadHeight=height, Tone=base, SourceRough=rough,
                    TreadUV=node(ue.MaterialExpressionTextureCoordinate, -1360, 1000, coordinate_index=0),
                    SemiSlick=scalar("SemiSlick", 0., -1360, 1600))
        channels = ue.CustomMaterialOutputType
        rubber = node(ue.MaterialExpressionCustom, -780, 1190, description="Tyre rubber and mould recesses",
                      code=TYRE_SKIN, output_type=channels.CMOT_FLOAT1,
                      additional_outputs=[configure(ue.CustomOutput(), output_name="RubberSlope",
                                                    output_type=channels.CMOT_FLOAT3)],
                      inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for pin, value in pins.items():
            connect(value, rubber, pin)
        rough = rubber
        slope = node(ue.MaterialExpressionTransform, -270, 1200,
                     transform_source_type=src.TRANSFORMSOURCE_LOCAL, transform_type=dst.TRANSFORM_WORLD)
        connect(rubber, slope, "", "RubberSlope")
        tangent_normal = water_normal(tangent_normal, slope, 1200)
    if metal_rim or kind in ("Tyre", "StockTyre", "TyrePrint"):
        # Верхняя оценка для фурнитуры с масштабом Нивы — 2,60 см.
        limit = 2.7 if tagged_wheel else 2.5 if metal_rim else 12.0
        configure(material, max_world_position_offset_displacement=limit)
        pins = dict(LocalCM=node(ue.MaterialExpressionLocalPosition, -1730, 2370,
                                 local_origin=ue.LocalPositionOrigin.PRIMITIVE,
                                 included_offsets=ue.PositionIncludedOffsets.EXCLUDE_OFFSETS))
        if not metal_rim:
            pins["UpAxis"] = transform(flat, src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_LOCAL, -1730, 2470)
            pins["Stamped"] = node(ue.MaterialExpressionConstant, -1730, 2570, r=float(kind == "StockTyre"))
            # Печать в модульном комплекте выступает над боковиной на 0,85 мм.
            pins["InkCM"] = node(ue.MaterialExpressionConstant, -1970, 2570, r=.085 if kind == "TyrePrint" else 0.)
        for index, key in enumerate(("DropCM", "TearAmount", "TearAngle", "TearSide", "FlangeCM",
                                     "BeadShift", "BeadAngle", "BeadArc", "RimDentCM", "RimAngle", "RimArc",
                                     "RimDentCM2", "RimAngle2", "RimArc2", "RimDentCM3", "RimAngle3", "RimArc3",
                                     "RimDentCM4", "RimAngle4", "RimArc4")):
            if metal_rim and index < 8 and index not in (3, 4):
                continue
            pins[key] = node(ue.MaterialExpressionScalarParameter, -1730, 2660+index*170,
                             parameter_name=key, default_value=0., use_custom_primitive_data=True,
                             primitive_data_index=index)
        if tagged_wheel:
            pins["AnchorAlpha"] = vertex
        if not metal_rim:
            stock = kind == "StockTyre"
            if not stock:
                no_plane = node(ue.MaterialExpressionConstant, -1900, 6160, r=0.)
            pins["TreadUV"] = uv if stock else no_plane
            patch = ("PatchX", "PatchY", "PatchZ", "PatchHeight", "PatchWeight", "PatchTrail", "PatchHeel", "PatchRebound")
            for index, key in enumerate(patch, 20):
                pins[key] = (node(ue.MaterialExpressionScalarParameter, -1730, 2660+index*170,
                                  parameter_name=key, default_value=0., use_custom_primitive_data=True,
                                  primitive_data_index=index) if stock else no_plane)
            for index, key in enumerate(("SecondTearAmount", "SecondTearAngle", "ArchX", "ArchZ"), 28):
                pins[key] = node(ue.MaterialExpressionScalarParameter, -1730, 2660+index*170,
                                 parameter_name=key, default_value=0., use_custom_primitive_data=True,
                                 primitive_data_index=index)
        contact = node(ue.MaterialExpressionCustom, -1180, 2430,
                       description="Bent wheel lip" if metal_rim else "Tyre contact patch",
                       code=rim_code if metal_rim else TYRE_CONTACT,
                       output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                       inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for key, value in pins.items():
            connect(value, contact, key, "A" if key == "AnchorAlpha" else "")
        output(transform(contact, src.TRANSFORMSOURCE_LOCAL, dst.TRANSFORM_WORLD, -700, 2430),
               prop.MP_WORLD_POSITION_OFFSET)
    if kind == "Road":
        # Только дорожные MI получают этот граф. M_Surface, M_CrashSurface
        # и их экземпляры не зависят от погоды и не тратят время на шум.
        world = node(ue.MaterialExpressionWorldPosition, -1030, 1070)
        wet = node(ue.MaterialExpressionCollectionParameter, -1030, 1230,
                   collection=weather, parameter_name="RoadWetness")
        pins = dict(WorldCM=world, Wetness=wet, SourceRough=rough,
                    StoneColor=base, StoneNormal=tangent_normal,
                    Dirt=scalar("DirtRoad", 0.0, -1030, 1390),
                    PigmentGain=scalar("PigmentGain", 1.0, -1030, 1550), **precipitation(-1030, 1720))
        film = node(ue.MaterialExpressionCustom, -540, 1130,
                    description="Road film and puddles", code=ROAD_FILM,
                    output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                    additional_outputs=[configure(ue.CustomOutput(), output_name="RippleWS",
                                                  output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)],
                    inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for pin, value in pins.items():
            connect(value, film, pin)

        def component(i):
            mask = node(ue.MaterialExpressionComponentMask, -120, 1020+i*145,
                        r=i == 0, g=i == 1, b=i == 2, a=False)
            connect(film, mask, "")
            return mask

        rgb = multiply(rgb, component(0), 190, -650)
        rough = component(1)
        relief = node(ue.MaterialExpressionLinearInterpolate, 210, 810)
        connect(tangent_normal, relief, "A")
        connect(flat, relief, "B")
        connect(component(2), relief, "Alpha")
        tangent_normal = water_normal(relief, film, 1020, "RippleWS")
    if crash or carbon or paint or glass:
        # Поле, частицы и плёнка используют одну позу покоя. PixelNormalWS
        # здесь уже включала бы вмятину и меняла бы зону проекции винила.
        position = node(ue.MaterialExpressionLocalPosition, -1900, 1670,
                        local_origin=ue.LocalPositionOrigin.PRIMITIVE,
                        included_offsets=ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
        rest_world = transform(tangent_normal, src.TRANSFORMSOURCE_TANGENT, dst.TRANSFORM_WORLD, -650, 560)
        rest_local = transform(rest_world, src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_LOCAL, -380, 560)
    if crash:
        field = node(ue.MaterialExpressionTextureObjectParameter, -1900, 1850,
                     parameter_name="CrashField", texture=clear_texture,
                     sampler_type=sampler.SAMPLERTYPE_LINEAR_COLOR)
        enabled = scalar("CrashEnabled", 0.0, -1900, 2200)

        def deformation(label, code, channels, y, **extra):
            pins = dict(LocalCM=position, **extra)
            motor = kind == "Surface"
            if motor:
                pins["Panel"] = vertex
            result = node(ue.MaterialExpressionCustom, -1120, y, description=label,
                          code=f"#define P35_GLASS {int(glass)}\n#define P35_MOTOR {int(motor)}\n#define P35_PAINT {int(paint)}\n"
                               + code + "\n#undef P35_PAINT\n", output_type=channels,
                          inputs=[configure(ue.CustomInput(), input_name=pin) for pin in pins])
            for pin, value in pins.items():
                connect(value, result, pin, "A" if pin in ("Panel", "PaintMask") else "")
            return result

        channels = ue.CustomMaterialOutputType
        shift = deformation("Body displacement", CRASH_SHIFT, channels.CMOT_FLOAT3, 1550,
                            Field=field, Enabled=enabled)
        offset = transform(shift, src.TRANSFORMSOURCE_LOCAL, dst.TRANSFORM_WORLD, -420, 1550)
        output(offset, prop.MP_WORLD_POSITION_OFFSET)

        scrape_inputs = {}
        if paint:
            scrape_inputs["Scrape"] = deformation("Sliding contact", CRASH_SCRAPE, channels.CMOT_FLOAT3,
                                                   1920, Field=field, Enabled=enabled, PaintMask=vertex)
        impact = deformation("Body normal correction", CRASH_NORMAL, channels.CMOT_FLOAT4, 2140,
                             Field=field, Enabled=enabled, LocalNormal=rest_local, **scrape_inputs)
        delta = node(ue.MaterialExpressionComponentMask, -870, 2140, r=True, g=True, b=True, a=False)
        connect(impact, delta, "")
        world_delta = transform(delta, src.TRANSFORMSOURCE_LOCAL, dst.TRANSFORM_WORLD, -730, 2140)
        tangent_delta = transform(world_delta, src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_TANGENT, -420, 2140)
        result = node(ue.MaterialExpressionAdd, -130, 2140)
        connect(tangent_normal, result, "A")
        connect(tangent_delta, result, "B")
        tangent_normal = result
    if moulded:
        # Микрорельеф накладываем после поля удара, до подключения нормали.
        # Положение до WPO сохраняет привязку зерна к самой детали.
        micro_pos = node(ue.MaterialExpressionLocalPosition, -1740, 4200,
                         local_origin=ue.LocalPositionOrigin.PRIMITIVE,
                         included_offsets=ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
        axis_ws = transform(flat, src.TRANSFORMSOURCE_TANGENT, dst.TRANSFORM_WORLD, -1710, 4350)
        axis_local = transform(axis_ws, src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_LOCAL, -1420, 4350)
        pins = dict(LocalCM=micro_pos, Pigment=rgb, Axis=axis_local, UV0=uv,
                    SourceMetal=metal, SourceRough=rough)
        channels = ue.CustomMaterialOutputType
        if tagged_wheel:
            pins["AnchorAlpha"] = vertex
        mould = node(ue.MaterialExpressionCustom, -970, 4260, description="Mould grain",
                     code=f"#define P35_TYRE {int(not crash)}\n" + hardware_finish + MOULD_FINISH + "\n#undef P35_TYRE",
                     output_type=channels.CMOT_FLOAT1,
                     additional_outputs=[configure(ue.CustomOutput(), output_name="MouldSlope",
                                                   output_type=channels.CMOT_FLOAT3)],
                     inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for key, value in pins.items():
            connect(value, mould, key, "A" if key == "AnchorAlpha" else "")
        grain = node(ue.MaterialExpressionTransform, -270, 4260,
                     transform_source_type=src.TRANSFORMSOURCE_LOCAL, transform_type=dst.TRANSFORM_WORLD)
        connect(mould, grain, "", "MouldSlope")
        tangent_normal = water_normal(tangent_normal, grain, 4260)
        rough = mould
    if paint:
        # Вставки в той же секции защищены маской. Рельеф наносится на
        # смятый кузов до капель, а винил перекрывает пигмент и ширину блика.
        channels = ue.CustomMaterialOutputType
        pins = dict(LocalCM=position, LocalNormal=rest_local, PaintMask=vertex,
                    SourceRough=rough, SourceGloss=coat_rough)
        film = node(ue.MaterialExpressionCustom, -1370, 3320, description="Paint surface relief",
                    code=COAT_RELIEF, output_type=channels.CMOT_FLOAT3,
                    additional_outputs=[configure(ue.CustomOutput(), output_name="FilmSlope",
                                                  output_type=channels.CMOT_FLOAT3)],
                    inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for key, value in pins.items():
            connect(value, film, key, "A" if key == "PaintMask" else "")

        def film_component(index):
            mask = node(ue.MaterialExpressionComponentMask, -930, 3320+index*145,
                        r=index == 0, g=index == 1, b=index == 2, a=False)
            connect(film, mask, "")
            return mask

        veil = node(ue.MaterialExpressionLinearInterpolate, -420, -1440)
        connect(rgb, veil, "A")
        dust = node(ue.MaterialExpressionConstant3Vector, -710, -1520,
                    constant=ue.LinearColor(.155, .137, .111, 1.))
        connect(dust, veil, "B")
        connect(film_component(0), veil, "Alpha")
        rgb, rough, coat_rough = veil, film_component(1), film_component(2)
        slope = node(ue.MaterialExpressionTransform, -430, 3320,
                     transform_source_type=src.TRANSFORMSOURCE_LOCAL, transform_type=dst.TRANSFORM_WORLD)
        connect(film, slope, "", "FilmSlope")
        tangent_normal = water_normal(tangent_normal, slope, 3320)
    if paint or carbon or glass:
        pins = dict(LocalCM=position, LocalNormal=rest_local, **precipitation(-1560, 3000))
        beads = node(ue.MaterialExpressionCustom, -1000, 2980, description="Water beads on clear coat or glass",
                     code=RAIN_BEADS, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                     inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for key, value in pins.items():
            connect(value, beads, key)
        bead_ws = transform(beads, src.TRANSFORMSOURCE_LOCAL, dst.TRANSFORM_WORLD, 70, 2980)
        tangent_normal = water_normal(tangent_normal, bead_ws, 2980)
    output(tangent_normal, prop.MP_NORMAL)

    if carbon:
        view = transform(node(ue.MaterialExpressionCameraVectorWS, -1410, -1150),
                         src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_LOCAL, -1080, -1150)
        pins = dict(LocalCM=position, LocalNormal=rest_local, LocalView=view, SourceRough=rough)
        twill = node(ue.MaterialExpressionCustom, -580, -1220, description="Carbon twill 2/2", code=CARBON,
                     output_type=ue.CustomMaterialOutputType.CMOT_FLOAT2,
                     inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for key, value in pins.items():
            connect(value, twill, key)
        tone = node(ue.MaterialExpressionComponentMask, -120, -1130, r=True, g=False, b=False, a=False)
        rough = node(ue.MaterialExpressionComponentMask, -120, -970, r=False, g=True, b=False, a=False)
        connect(twill, tone, "")
        connect(twill, rough, "")
        rgb = multiply(rgb, tone, 160, -850)

    if color_param:
        pearl = node(ue.MaterialExpressionCustom, -420, -1740, description="Pearl pigment",
                     code=PEARL, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                     inputs=[configure(ue.CustomInput(), input_name=pin)
                             for pin in ("BaseRGB", "UnitNormal", "UnitView", "PaintMask", "Strength")])
        connect(rgb, pearl, "BaseRGB")
        connect(node(ue.MaterialExpressionPixelNormalWS, -770, -1790), pearl, "UnitNormal")
        connect(node(ue.MaterialExpressionCameraVectorWS, -770, -1930), pearl, "UnitView")
        if paint:
            connect(vertex, pearl, "PaintMask", "A")
        else:
            connect(node(ue.MaterialExpressionConstant, -770, -1610, r=1.0), pearl, "PaintMask")
        connect(scalar("PearlStrength", 0.0, -770, -2060), pearl, "Strength")
        rgb = pearl
    if paint:
        flakes = node(ue.MaterialExpressionCustom, -1020, -1490, description="Metal flakes",
                      code=FLAKES, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT1,
                      inputs=[configure(ue.CustomInput(), input_name=pin)
                              for pin in ("LocalCM", "Strength", "PaintMask")])
        connect(position, flakes, "LocalCM")
        connect(scalar("FlakeStrength", 0.12, -1390, -1260), flakes, "Strength")
        connect(vertex, flakes, "PaintMask", "A")

        def particle(base_value, shine, y):
            result = node(ue.MaterialExpressionLinearInterpolate, 95, y, const_b=shine)
            connect(base_value, result, "A")
            connect(flakes, result, "Alpha")
            return result

        rgb = particle(rgb, 0.51, -850)
        metal = particle(metal, 1.0, -1030)
        rough = particle(rough, 0.085, -1210)
        if wrap_texture:
            # Винил выбирает зону до добавления капель и деформации.
            unit = node(ue.MaterialExpressionNormalize, -1810, -2130)
            connect(rest_local, unit, "")
            facing = multiply(unit, node(ue.MaterialExpressionTwoSidedSign, -1810, -1970), -1490, -2130)
            pins = [*WRAP_PARAMS, "Enabled", "LocalCM", "LocalNormal", "UV0", "Shade", "PaintMask"]
            if clear_texture:
                pins.extend(("Stickers", "StickerOn"))
            film = node(ue.MaterialExpressionCustom, -1020, -2230, description="Body vinyl",
                        code=f"#define P35_STICKERS {int(bool(clear_texture))}\n" + VINYL,
                        output_type=ue.CustomMaterialOutputType.CMOT_FLOAT4,
                        inputs=[configure(ue.CustomInput(), input_name=pin) for pin in pins])
            for index, (pin, parameter) in enumerate(WRAP_PARAMS.items()):
                atlas = node(ue.MaterialExpressionTextureObjectParameter, -1490, -3900 + 300*index,
                             parameter_name=parameter, texture=wrap_texture,
                             sampler_type=sampler.SAMPLERTYPE_COLOR)
                connect(atlas, film, pin)
            connect(scalar("WrapEnabled", 0.0, -1490, -2360), film, "Enabled")
            if clear_texture:
                decals = node(ue.MaterialExpressionTextureObjectParameter, -1930, -3060,
                              parameter_name="StickerAtlas", texture=clear_texture,
                              sampler_type=sampler.SAMPLERTYPE_LINEAR_COLOR)
                connect(decals, film, "Stickers")
                connect(scalar("StickerEnabled", 0.0, -1930, -2730), film, "StickerOn")
            connect(position, film, "LocalCM")
            connect(facing, film, "LocalNormal")
            uv0 = node(ue.MaterialExpressionTextureCoordinate, -1490, -1840, coordinate_index=0,
                       u_tiling=1.0, v_tiling=1.0, un_mirror_u=False, un_mirror_v=False)
            connect(uv0, film, "UV0")
            connect(vertex, film, "Shade")
            connect(vertex, film, "PaintMask", "A")
            ink = node(ue.MaterialExpressionComponentMask, -530, -2260, r=True, g=True, b=True, a=False)
            coverage = node(ue.MaterialExpressionComponentMask, -530, -2050, r=False, g=False, b=False, a=True)
            connect(film, ink, "")
            connect(film, coverage, "")

            def laminate(substrate, y, target=None, constant=0.0):
                blend = node(ue.MaterialExpressionLinearInterpolate, 370, y, const_b=constant)
                connect(substrate, blend, "A")
                if target is not None:
                    connect(target, blend, "B")
                connect(coverage, blend, "Alpha")
                return blend

            # Винил лежит поверх частиц эмали. Укрывистость и все четыре
            # параметра покрытия меняются синхронно при плавной примерке.
            rgb = laminate(rgb, -850, target=ink)
            film_metal = node(ue.MaterialExpressionMultiply, 95, -1510, const_b=0.30)
            connect(metal, film_metal, "A")
            metal = laminate(metal, -1030, target=film_metal)
            rough = laminate(rough, -1210, constant=0.36)
            coat = laminate(coat, 910, constant=0.54)
            coat_rough = laminate(coat_rough, 1090, constant=0.198)

    opacity = scalar("Opacity", 0.35 if glass else 1.0, -600, 240)
    if glass:
        # Реальные отражения рассчитывает TLM_SURFACE_PER_PIXEL_LIGHTING.
        # У рассеивателей, городской оптики и окон зданий сохраняем исходный отклик.
        pins = dict(BaseOpacity=opacity, SourceRough=rough,
                    VehicleLens=scalar("VehicleLens", 0., -900, 3430), Windscreen=scalar("Windscreen", 0., -900, 3610),
                    LocalCM=position, LocalNormal=rest_local, GlassColor=rgb,
                    UV0=node(ue.MaterialExpressionTextureCoordinate, -900, 4100, coordinate_index=0),
                    UnitView=node(ue.MaterialExpressionCameraVectorWS, -900, 3790),
                    UnitNormal=node(ue.MaterialExpressionPixelNormalWS, -900, 3950))
        channels = ue.CustomMaterialOutputType
        opacity = node(ue.MaterialExpressionCustom, -460, 3730, description="Laminated windscreen",
                       code=WINDSCREEN, output_type=channels.CMOT_FLOAT1,
                       additional_outputs=[configure(ue.CustomOutput(), output_name="PaneRoughness",
                                                     output_type=channels.CMOT_FLOAT1),
                                           configure(ue.CustomOutput(), output_name="PaneSpecular",
                                                     output_type=channels.CMOT_FLOAT1),
                                           configure(ue.CustomOutput(), output_name="PrintedColor",
                                                     output_type=channels.CMOT_FLOAT3)],
                       inputs=[configure(ue.CustomInput(), input_name=key) for key in pins])
        for key, value in pins.items():
            connect(value, opacity, key)
        output(opacity, prop.MP_SPECULAR, "PaneSpecular")
        rough = node(ue.MaterialExpressionComponentMask, 40, 3930, r=True, g=False, b=False, a=False)
        connect(opacity, rough, "", "PaneRoughness")
        rgb = node(ue.MaterialExpressionComponentMask, 45, -760, r=True, g=True, b=True, a=False)
        connect(opacity, rgb, "", "PrintedColor")
    if not carbon:
        alpha = mapped(base, use_map, -140, pin="A")
        opacity = multiply(alpha, opacity, -280, 260)
    if crash and (glass or paint or carbon):
        damage = node(ue.MaterialExpressionComponentMask, -870, 2370, r=False, g=False, b=False, a=True)
        connect(impact, damage, "")
        if carbon:
            wear = deformation("Carbon resin abrasion", CARBON_WEAR, channels.CMOT_FLOAT2, 2590, Damage=damage)
        else:
            if glass:
                view = transform(node(ue.MaterialExpressionCameraVectorWS, -1790, 2520),
                                 src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_LOCAL, -1450, 2520)
                scrape_inputs = dict(Field=field, LocalView=view)
            wear = deformation("Fractured glass" if glass else "Paint abrasion", CRASH_WEAR, channels.CMOT_FLOAT3,
                               2590, LocalNormal=rest_local, Damage=damage, NormalDelta=delta, **scrape_inputs)
        if paint:
            masked_wear = node(ue.MaterialExpressionMultiply, -730, 2590)
            connect(wear, masked_wear, "A")
            connect(vertex, masked_wear, "B", "A")
            wear = masked_wear
        matte = node(ue.MaterialExpressionComponentMask, -420, 2520, r=True, g=False, b=False, a=False)
        tint = node(ue.MaterialExpressionComponentMask, -420, 2690, r=False, g=True, b=False, a=False)
        connect(wear, matte, "")
        connect(wear, tint, "")

        def damaged(substrate, amount, y, target=None, constant=1.0):
            layer = node(ue.MaterialExpressionLinearInterpolate, 650, y, const_b=constant)
            connect(substrate, layer, "A")
            connect(amount, layer, "Alpha")
            if target is not None:
                connect(target, layer, "B")
            return layer

        def pigment(color, x, y):
            return node(ue.MaterialExpressionConstant3Vector, x, y, constant=ue.LinearColor(*color, 1.0))

        if paint:
            # Слой грунта матовый, отблеск открытого металла возвращается
            # лишь на дне глубокого скола. Лак в этой зоне сходит целиком.
            steel = node(ue.MaterialExpressionComponentMask, -420, 2860, r=False, g=False, b=True, a=False)
            connect(wear, steel, "")

            def exposed(primer, bare, y):
                blend = node(ue.MaterialExpressionLinearInterpolate, 370, y, const_a=primer, const_b=bare)
                connect(steel, blend, "Alpha")
                return blend

            color = exposed(0.0, 1.0, -650)
            connect(pigment((0.145, 0.136, 0.121), 95, -700), color, "A")
            connect(pigment((0.515, 0.546, 0.57), 95, -540), color, "B")
            metal = damaged(metal, tint, -1030, exposed(0.04, 0.87, -1030))
            rough = damaged(rough, matte, -1210, exposed(0.83, 0.37, -1210))
            coat = damaged(coat, tint, 910, constant=0.0)
        else:
            color = pigment((0.51, 0.63, 0.67) if glass else (0.16, 0.17, 0.18), 280, -650)
            rough = damaged(rough, matte, -1210, constant=.64 if glass else 1.)
        rgb = damaged(rgb, tint, -850, color)
        if glass:
            obscured = node(ue.MaterialExpressionComponentMask, -420, 2860, r=False, g=False, b=True, a=False)
            connect(wear, obscured, "")
            opacity = damaged(opacity, obscured, 260)
        else:
            coat_rough = damaged(coat_rough, matte, 1090)
    if coated and not ue.PosadkaPaint.connect_coat(coat, coat_rough):
        raise RuntimeError("Не удалось подключить оба входа Clear Coat")
    output(rgb, prop.MP_BASE_COLOR)
    output(metal, prop.MP_METALLIC)
    output(rough, prop.MP_ROUGHNESS)
    emission = scalar("Emission", 0.0, -600, -60)
    if kind == "Garage":
        # В MI_Garage_29 координата V вне 0…1 задаёт относительную
        # яркость трубок. Эмиссия остальных секций гаража равна нулю.
        level = node(ue.MaterialExpressionComponentMask, -820, 370, r=False, g=True, b=False, a=False)
        connect(uv, level, "")
        gain = node(ue.MaterialExpressionMax, -580, 370, const_b=1.0)
        connect(level, gain, "A")
        emission = multiply(emission, gain, -415, 180)
    output(multiply(street_emitter if kind == "Street" else rgb, emission, -280, 80), prop.MP_EMISSIVE_COLOR)
    output(opacity, prop.MP_OPACITY_MASK if cutout else prop.MP_OPACITY)

    GRAPH.recompile_material(material)
    save(material, stamp)
    return material


def read_manifest(source):
    rows = json.loads((source / "materials.json").read_text(encoding="utf-8"))
    if not isinstance(rows, list):
        raise ValueError("В materials.json ожидается массив")
    for index, row in enumerate(rows):
        if not isinstance(row, dict) or row.get("type") not in TYPES:
            raise ValueError(f"MI_{index} — неизвестный тип материала")
        ground, meadow, canopy = flags = [row.get(k, False) for k in ("ground", "meadow", "canopy")]
        if (not all(isinstance(flag, bool) for flag in flags) or sum(flags) > 1 or
                any(flags) and "roadSurface" in row or
                (ground or meadow) and row["type"] != "Surface" or
                meadow and (row.get("base") or row.get("normal")) or
                canopy and (row["type"] != "Cutout" or not row.get("base") or row.get("normal"))):
            raise ValueError(f"MI_{index} — некорректные флаги ground/meadow/canopy")
        for field in (GROUND_MAPS if ground else ("base", "normal")):
            name = row.get(field)
            if (not isinstance(name, str) or ground and not name or
                    name and (name.startswith("n_") != field.lower().endswith("normal") or
                              not re.fullmatch(r"\w+", name) or
                              not (source / "textures" / f"{name}.png").is_file())):
                raise ValueError(f"MI_{index} — отсутствует или не подходит текстура {field}={name}")
        if "streetLens" in row and (not isinstance(row["streetLens"], bool) or row["streetLens"] and
                                    (row["type"] != "Surface" or row["base"] or row["normal"])):
            raise ValueError(f"MI_{index} — некорректный streetLens")
        if "roadSurface" in row and (row["roadSurface"] not in ("road", "dirt", "mark") or
                                     row["type"] != "Surface" or not row["base"] or not row["normal"]):
            raise ValueError(f"MI_{index} — некорректный roadSurface")
        if row["type"] == "Carbon" and (row["base"] or row["normal"]):
            raise ValueError(f"MI_{index} — у Carbon поля base и normal должны быть пустыми")
        if row["type"] in PIGMENT:
            field = field_name(PIGMENT[row["type"]])
            color = row.get(field)
            if not isinstance(color, list) or len(color) != 3 or any(
                    type(x) not in (int, float) or not 0 <= x <= 1 for x in color):
                raise ValueError(f"MI_{index} — ожидается линейный RGB в {field}")
        if row["type"] in COATED:
            for key in coating_parameters(row["type"]):
                value = row.get(field_name(key))
                if type(value) not in (int, float) or not 0 <= value <= 1:
                    raise ValueError(f"MI_{index} — недопустимый параметр {key}")
        for key in SCALARS:
            value = row.get(key.lower())
            if type(value) not in (float, int) or not math.isfinite(value):
                raise ValueError(f"MI_{index} — некорректный параметр {key}")
    return rows


def has_stock_rim(folder):
    """Профили WheelTrim::Prepare и TyreFlex::StockWheelSections до запекания."""
    for path in folder.glob("*_wheel_??.p35"):
        name = path.stem.partition("_wheel_")[0]
        if name not in ("klassik", "klin", "torp", "partner", "granit", "dps"):
            continue
        count, flange = (20472, 19.1) if name == "klassik" else (16872, 22.1)
        raw = path.read_bytes()
        if len(raw) != 24 + 40*count or raw[:24] != struct.pack("<4s5I", b"P35M", 1, 1, 1, count, count):
            continue
        inner, outer = 100., 0.
        for x, _, z, u, v in struct.iter_unpack("<3f12x2f4x", memoryview(raw)[24:24+36*count]):
            if u < -12.5 and abs(v+12.) < .01:
                inner = min(inner, math.hypot(x, z))
            else:
                outer = max(outer, math.hypot(x, z))
        if abs(inner+.2-flange) < .001 and abs(outer-flange) < .001:
            return True
    return False


def mesh_indices(path, rows):
    """Только заголовки секций P35M, без загрузки геометрии в память."""
    indices = set()
    size = path.stat().st_size
    with path.open("rb") as stream:
        header = stream.read(12)
        if len(header) != 12 or header[:8] != struct.pack("<4sI", b"P35M", 1):
            raise ValueError(f"{path.name} — неверный заголовок P35M")
        count, = struct.unpack_from("<I", header, 8)
        if not 1 <= count <= 65535:
            raise ValueError(f"{path.name} — неверное число секций P35M")
        for _ in range(count):
            section = stream.read(12)
            if len(section) != 12:
                raise ValueError(f"{path.name} — неполная секция P35M")
            index, vertices, index_count = struct.unpack("<III", section)
            if index >= len(rows):
                raise ValueError(f"{path.name} — недопустимый материал MI_{index}")
            length = vertices * 36 + index_count * 4
            if vertices < 3 or index_count < 3 or index_count % 3 or stream.tell() + length > size:
                raise ValueError(f"{path.name} — неверный размер секции P35M")
            indices.add(index)
            stream.seek(length, 1)
        if stream.tell() != size:
            raise ValueError(f"{path.name} — неверный размер P35M")
    return indices


def spruce_index(source, rows):
    """В исходном пакете хвоя — обычный Cutout. Опознаём по моделям, без номера MI."""
    ids = set()
    for model in SPRUCE_MODELS:
        path = source / "meshes" / (model + ".p35")
        if not path.exists():
            continue
        cutouts = [i for i in mesh_indices(path, rows) if rows[i]["type"] == "Cutout"]
        if len(cutouts) != 1:
            raise ValueError(f"{model} — ожидается одна секция хвои")
        ids.update(cutouts)
    if not ids:
        return None
    index = min(ids)
    row = rows[index]
    if (len(ids) != 1 or not row.get("base") or row.get("normal") or
            any(i != index and row["base"] in other.values() for i, other in enumerate(rows))):
        raise ValueError(f"MI_{index} — нужна отдельная текстура хвои для трёх елей")
    return index


def outdoor_indices(source, rows, street=None):
    marked = any("roadSurface" in row for row in rows)
    candidates, landscape = {}, {}
    spruce = spruce_index(source, rows)
    for index, row in enumerate(rows):
        special = next((kind for kind in ("Ground", "Meadow", "Canopy") if row.get(kind.lower())), None)
        if index == spruce:
            if special:
                raise ValueError(f"MI_{index} — хвоя помечена как {special}")
            special = "Spruce"
        if special:
            landscape[index] = special
            continue
        role = row.get("roadSurface") if marked else LEGACY_ROADS.get((row["base"], row["normal"]))
        if role and row["type"] == "Surface":
            candidates[index] = role
    if not candidates and not landscape and street is None:
        return {}, {}
    # В старом экспорте мог использоваться один MI для нескольких поверхностей.
    # Если он общий с гаражом, кузовом или иным объектом, оставляем его сухим.
    city, other, found = set(), set(), set()
    for path in (source / "meshes").glob("*.p35"):
        urban = path.stem.startswith(("city_", "detail_"))
        indices = mesh_indices(path, rows)
        (city if urban else other).update(indices)
        # Перепутанные секции надо остановить до создания ассетов. У грунта
        # в RGB записаны маски, у травы в UV — высота для деформации.
        for index in indices.intersection(landscape):
            kind = landscape[index]
            if kind == "Meadow":
                expected = re.fullmatch(r"tuft_[0-4]", path.stem)
            elif kind == "Spruce":
                expected = path.stem in SPRUCE_MODELS
            elif kind == "Canopy":
                expected = urban or path.stem.startswith("nature_")
            else:
                expected = urban
            if not expected:
                raise ValueError(f"{path.name} — неожиданный материал {landscape[index]} MI_{index}")
            found.add(index)
    if found != set(landscape):
        raise ValueError(f"Не найдены секции ландшафта для MI_{min(set(landscape)-found)}")
    if street is not None:
        # Не трогаем общие MI машин, гаража и растительности, самосветящиеся
        # приборы, зеркала и печатные атласы (у знаков нет карты рельефа).
        for i in city.difference(other, candidates, landscape):
            row = rows[i]
            if (row["type"] == "Surface" and row["roughness"] >= .35 and
                    row["emission"] == 0. and row["opacity"] == 1. and (not row["base"] or row["normal"])):
                street.add(i)
    return {i: role for i, role in candidates.items() if i in city and i not in other}, landscape


def tyre_indices(source, rows):
    """Профили из трёх базовых шин, без привязки к номерам MI и хешам PNG."""
    meshes = source / "meshes"
    result = {}
    # Все 11 позиций каталога используют три семейства шин из tyrecatalog.js.
    # Профиль 2 — полуслик. Имена модулей включают размер и борт.
    for path in meshes.glob("mod_tyre_*.p35"):
        profile = re.fullmatch(r"mod_tyre_([012])(?:_s[0-9]+)?_[lr]", path.stem)
        if not profile:
            continue
        for i in mesh_indices(path, rows):
            row = rows[i]
            if (row["type"] != "Surface" or not row["base"] or row["normal"] or
                    row["metallic"] != 0 or row["roughness"] != 1 or row["emission"] != 0):
                continue
            result[i] = profile[1] == "2"
    if not result:
        return {}
    # Весь автомобиль, фурнитура, гараж и город не должны получить
    # шейдер резины, даже если в пользовательском пакете MI общий.
    for path in meshes.glob("*.p35"):
        if path.stem.startswith("mod_tyre_") or re.fullmatch(r"\w+_wheel_[fr][lr]", path.stem):
            continue
        for index in mesh_indices(path, rows):
            result.pop(index, None)
    return result


def crash_indices(source, rows):
    """Индексы секций кузова по заголовкам P35M. Колёса двигает подвеска."""
    indices = set()
    for path in (source / "meshes").glob("*.p35"):
        model = path.stem
        module = model.startswith("mod_") and not model.startswith(WHEEL_MODELS)
        if model != "saray_base" and model not in STOCK_BODIES and not module:
            continue
        for index in mesh_indices(path, rows):
            if rows[index]["type"] not in CRASH_TYPES:
                raise ValueError(f"{path.name} — недопустимый материал кузова MI_{index}")
            indices.add(index)
    if indices and not (source / "textures" / "t_clear.png").is_file():
        raise FileNotFoundError("Нет линейной текстуры t_clear.png для поля деформации")
    return sorted(indices)


def build_instance(index, row, parent, textures, tools, crash=False, road=None, landscape=None, tyre=None, garage=None):
    name = f"MI_Crash_{index}" if crash else f"MI_{index}"
    if garage is not None:
        name = f"MI_Garage_{index}"
    source = ASSETS.get_metadata_tag(parent, STAMP) + json.dumps(row, sort_keys=True)
    if garage is not None:
        source += f"-garage-{garage}"
    if tyre is not None:
        source += f"-tyre-{int(tyre)}"
    stamp = "instance-v1-" + hashlib.sha256(source.encode()).hexdigest()
    instance = generated(f"{MATERIALS}/{name}", ue.MaterialInstanceConstant)
    if instance:
        if ASSETS.get_metadata_tag(instance, STAMP) == stamp:
            return
        # Если у прежнего MI была текстура, её переопределение надо снять.
        GRAPH.clear_all_material_instance_parameters(instance)
    else:
        instance = tools.create_asset(name, MATERIALS, ue.MaterialInstanceConstant,
                                      ue.MaterialInstanceConstantFactoryNew())
        if not instance:
            raise RuntimeError(f"Не удалось создать {name}")

    GRAPH.set_material_instance_parent(instance, parent)
    keys = ("Roughness",) if landscape else SCALARS
    if landscape in ("Canopy", "Spruce"):
        keys = ("Roughness", "Opacity")
    scalars = {key: float(row[key.lower()]) for key in keys}
    if row["type"] == "Glass" and landscape != "Kubena":
        scalars["VehicleLens"] = float(crash and index == 5)
        scalars["Windscreen"] = float(not row["base"] and not row["normal"] and row["opacity"] == .34)
    if parent.get_name() == "M_Street":
        scalars["StreetLens"] = float(bool(row.get("streetLens")))
    if garage is not None:
        scalars["GarageRole"] = float(garage)
    if tyre is not None:
        scalars["SemiSlick"] = float(tyre)
        if not GRAPH.set_material_instance_texture_parameter_value(instance, "TreadHeight", textures[row["base"]]):
            raise RuntimeError(f"{name} — ошибка подключения рельефа шины")
    if road:
        scalars["DirtRoad"] = float(road == "dirt")
        # Светлая краска сохраняет зерно и рельеф лежащего под ней асфальта.
        scalars["PigmentGain"] = 4.1 if road == "mark" else 1.0
    if row["type"] in PIGMENT:
        parameter = PIGMENT[row["type"]]
        pigment = ue.LinearColor(*row[field_name(parameter)], 1.0)
        if not GRAPH.set_material_instance_vector_parameter_value(instance, parameter, pigment):
            raise RuntimeError(f"{name} — ошибка задания {parameter}")
    if row["type"] in COATED:
        for key in coating_parameters(row["type"]):
            scalars[key] = float(row[field_name(key)])
    maps = LANDSCAPE_MAPS.get(landscape, {"base": "BaseMap", "normal": "NormalMap"})
    if row["type"] == "Carbon":
        maps = {}
    for field, parameter in maps.items():
        key = row[field]
        if not landscape:
            scalars["UseMap" if field == "base" else "UseNormal"] = 1.0 if key else 0.0
        if key and not GRAPH.set_material_instance_texture_parameter_value(instance, parameter, textures[key]):
            raise RuntimeError(f"{name} — ошибка подключения {parameter}={key}")
    for key, value in scalars.items():
        if not GRAPH.set_material_instance_scalar_parameter_value(instance, key, value):
            raise RuntimeError(f"{name} — ошибка задания {key}={value}")
    GRAPH.update_material_instance(instance)
    save(instance, stamp)


KUBENA = """
// UV.x points toward -Y, UV.y toward +X in UE. Keep phase continuous across the
// full river. Every displacement per period is an integer number of repeats.
float phase = frac(GameSeconds / 256.);
float2 p = UV0 * float2(1700.,1100.);
float4 depth = Texture2DSample(KubenaDepth,KubenaDepthSampler,UV0);
float4 swell = Texture2DSample(KubenaFlow,KubenaFlowSampler,p/12.+phase*float2(-10.,-4.));
float4 wave = Texture2DSample(KubenaFlow,KubenaFlowSampler,float2(-p.y,p.x)/3.7+phase*float2(11.,-27.));
float4 drop = Texture2DSample(KubenaFlow,KubenaFlowSampler,p/.94+phase*float2(87.,-95.));
float rain = saturate(Rain);
float2 small = wave.rg-.5;
float2 slope = (swell.rg-.5)+.41*float2(small.y,-small.x)+.95*rain*(drop.rg-.5);
slope *= .50*(.48+.52*depth.g);
RiverNormal = float3(slope,sqrt(saturate(1.-dot(slope,slope))));
RiverRough = clamp(SourceRough+.033+.032*wave.b+.032*(1.-depth.g)+rain*(.082+.045*drop.b),.06,.40);
RiverOpacity = lerp(.49,.945,depth.r);
return lerp(float3(.084,.069,.038),float3(.016,.038,.039),depth.r)*(.87+.26*swell.b);
"""


def build_kubena(source, rows, tools, weather, refresh):
    path = source / "meshes/detail_73.p35"
    if not path.exists():
        return
    if (167 not in mesh_indices(path, rows) or rows[167]["type"] != "Glass" or
            rows[167]["roughness"] != .05 or rows[167]["opacity"] != .93):
        raise ValueError("detail_73 — проверьте исходную воду MI_167")
    textures = import_textures(source.parent / "Python/Kubena", tools, kubena=True)
    row = dict(rows[167], **KUBENA_MAPS)
    name = "M_Kubena"
    stamp = "kubena-v1-" + hashlib.sha256(KUBENA.encode()).hexdigest()
    parent = generated(f"{MATERIALS}/{name}", ue.Material)
    if not parent or refresh or ASSETS.get_metadata_tag(parent, STAMP) != stamp:
        if parent:
            GRAPH.delete_all_material_expressions(parent)
        else:
            parent = tools.create_asset(name, MATERIALS, ue.Material, ue.MaterialFactoryNew())
            if not parent:
                raise RuntimeError(f"Не удалось создать {name}")
        configure(parent, blend_mode=ue.BlendMode.BLEND_TRANSLUCENT, two_sided=False, tangent_space_normal=True,
                  translucency_lighting_mode=ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        node, connect, output, _ = graph_helpers(parent)
        prop, channel = ue.MaterialProperty, ue.CustomMaterialOutputType
        pins = dict(UV0=node(ue.MaterialExpressionTextureCoordinate, -1300, -760, coordinate_index=0),
                    SourceRough=node(ue.MaterialExpressionScalarParameter, -1300, -560,
                                     parameter_name="Roughness", default_value=.05),
                    GameSeconds=node(ue.MaterialExpressionTime, -1300, -360),
                    Rain=node(ue.MaterialExpressionCollectionParameter, -1300, -150,
                              collection=weather, parameter_name="RainAmount"))
        for i, key in enumerate(KUBENA_MAPS.values()):
            pins[key] = node(ue.MaterialExpressionTextureObjectParameter, -1300, 110+i*320,
                             parameter_name=key, texture=textures[key],
                             sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        finish = node(ue.MaterialExpressionCustom, -610, -380, description="Kubena wind, shallow water and rain",
                      code=KUBENA, inputs=[configure(ue.CustomInput(), input_name=k) for k in pins],
                      output_type=channel.CMOT_FLOAT3,
                      additional_outputs=[configure(ue.CustomOutput(), output_name=k, output_type=width)
                                          for k, width in (("RiverRough", channel.CMOT_FLOAT1),
                                                           ("RiverOpacity", channel.CMOT_FLOAT1),
                                                           ("RiverNormal", channel.CMOT_FLOAT3))])
        for key, value in pins.items():
            connect(value, finish, key)
        output(finish, prop.MP_BASE_COLOR)
        output(finish, prop.MP_ROUGHNESS, "RiverRough")
        output(finish, prop.MP_NORMAL, "RiverNormal")
        output(finish, prop.MP_OPACITY, "RiverOpacity")
        # Water IOR 1.333, normal incidence F0 ~0.0204. UE dielectric specular = F0 / 0.08.
        output(node(ue.MaterialExpressionConstant, -490, 360, r=.255), prop.MP_SPECULAR)
        GRAPH.recompile_material(parent)
        save(parent, stamp)
    build_instance("Kubena", row, parent, textures, tools, landscape="Kubena")
    ue.log("POSADKA_KUBENA_OK instances=1")


PITCH = """
float2 detail = UV0*.5;
float4 field = Texture2DSample(PitchGrassBase,PitchGrassBaseSampler,detail);
float4 track = Texture2DSample(PitchTrackBase,PitchTrackBaseSampler,detail);
float2 turfN = Texture2DSample(PitchGrassNormal,PitchGrassNormalSampler,detail).rg*2.-1.;
float2 trackN = Texture2DSample(PitchTrackNormal,PitchTrackNormalSampler,detail).rg*2.-1.;
float4 marks = Texture2DSample(PitchLayout,PitchLayoutSampler,UV0/float2(160.,80.)+.5);
float paint = saturate(marks.r);
float lane = saturate(marks.g);
float soil = saturate(marks.b)*(1.-.62*lane);
float wet = saturate(Wetness);
float3 base = lerp(field.rgb,track.rgb,lane);
base = lerp(base,float3(.15,.099,.055),soil)*(.66+.68*marks.a);
base = lerp(base,float3(.67,.64,.525),paint);
float rough = lerp(lerp(field.a,track.a,lane),.73,paint)*SourceRough;
float pooling = saturate(.16+.51*lane+.68*soil+.17*(1.-marks.a));
PitchRough = clamp(lerp(rough,.12+.18*rough,wet*(.28+.72*pooling)),.12,.98);
float2 slope = lerp(turfN,trackN,lane)*(1.-.48*soil)*(1.-.27*wet*pooling);
PitchNormal = normalize(float3(slope,sqrt(max(.025,1.-dot(slope,slope)))));
return saturate(base*(1.-wet*(.15+.22*pooling)));
"""


def build_pitch(source, rows, tools, weather, refresh):
    path = source / "meshes/city_66.p35"
    if not path.exists():
        return
    if (1 not in mesh_indices(path, rows) or rows[1]["type"] != "Surface" or
            rows[1]["roughness"] != 1 or rows[1]["base"] or rows[1]["normal"]):
        raise ValueError("city_66 — проверьте исходное покрытие MI_1")
    textures = import_textures(source.parent / "Python/Pitch", tools, pitch=True)
    row = dict(rows[1], **PITCH_MAPS)
    name = "M_Pitch"
    stamp = "pitch-v1-" + hashlib.sha256(PITCH.encode()).hexdigest()
    parent = generated(f"{MATERIALS}/{name}", ue.Material)
    if not parent or refresh or ASSETS.get_metadata_tag(parent, STAMP) != stamp:
        if parent:
            GRAPH.delete_all_material_expressions(parent)
        else:
            parent = tools.create_asset(name, MATERIALS, ue.Material, ue.MaterialFactoryNew())
            if not parent:
                raise RuntimeError(f"Не удалось создать {name}")
        configure(parent, blend_mode=ue.BlendMode.BLEND_OPAQUE, two_sided=False, tangent_space_normal=True)
        node, connect, output, _ = graph_helpers(parent)
        sampler, prop = ue.MaterialSamplerType, ue.MaterialProperty
        channel = ue.CustomMaterialOutputType
        pins = dict(UV0=node(ue.MaterialExpressionTextureCoordinate, -1340, -1020, coordinate_index=0),
                    SourceRough=node(ue.MaterialExpressionScalarParameter, -1340, -810,
                                     parameter_name="Roughness", default_value=1.),
                    Wetness=node(ue.MaterialExpressionCollectionParameter, -1340, -590,
                                 collection=weather, parameter_name="RoadWetness"))
        for i, key in enumerate(PITCH_MAPS.values()):
            kind = sampler.SAMPLERTYPE_NORMAL if key.endswith("Normal") else sampler.SAMPLERTYPE_COLOR
            if key == "PitchLayout":
                kind = sampler.SAMPLERTYPE_LINEAR_COLOR
            pins[key] = node(ue.MaterialExpressionTextureObjectParameter, -1340, -360+i*310,
                             parameter_name=key, texture=textures[key], sampler_type=kind)
        finish = node(ue.MaterialExpressionCustom, -610, -380, description="Pitch markings and wet ground",
                      code=PITCH, inputs=[configure(ue.CustomInput(), input_name=k) for k in pins],
                      output_type=channel.CMOT_FLOAT3,
                      additional_outputs=[configure(ue.CustomOutput(), output_name=k, output_type=width)
                                          for k, width in (("PitchRough", channel.CMOT_FLOAT1),
                                                           ("PitchNormal", channel.CMOT_FLOAT3))])
        for key, value in pins.items():
            connect(value, finish, key)
        output(finish, prop.MP_BASE_COLOR)
        output(finish, prop.MP_ROUGHNESS, "PitchRough")
        output(finish, prop.MP_NORMAL, "PitchNormal")
        GRAPH.recompile_material(parent)
        save(parent, stamp)
    build_instance("Pitch", row, parent, textures, tools, landscape="Pitch")
    ue.log("POSADKA_PITCH_OK instances=1")


BALLAST = r"""
// The source planar mapping repeats at 0.31 cycles per physical metre.
float2 p = UV0 / .31;
float2 q = float2(-p.y,p.x)*.843 + float2(.38,.17);
float4 a = Texture2DSample(BallastBase,BallastBaseSampler,p);
float4 b = Texture2DSample(BallastBase,BallastBaseSampler,q);
float2 n = Texture2DSample(BallastNormal,BallastNormalSampler,p).rg*2.-1.;
float2 m = Texture2DSample(BallastNormal,BallastNormalSampler,q).rg*2.-1.;
// Low frequencies vary the blend over a few metres. Rotate the slope back
// into the UV basis before mixing. Do not rotate the normal's Z component.
float patchA = sin(dot(p,float2(.73,1.31)));
float patchB = sin(dot(p,float2(-1.63,.89))+.72*patchA);
float mixRock = smoothstep(-.47,.47,patchA+.82*patchB);
float4 stone = lerp(a,b,mixRock);
float wet = saturate(Wetness*(.84+.055*patchB+.24*(stone.a-.8)));
float dry = saturate(stone.a*SourceRough);
BallastRough = clamp(lerp(dry,.12+.32*dry,wet),.17,.98);
float2 xy = lerp(n,float2(m.y,-m.x),mixRock)*(1.-.27*wet);
BallastNormalTS = normalize(float3(xy,sqrt(max(.012,1.-dot(xy,xy)))));
float3 tint = Tint.rgb / float3(.67058824,.67843137,.69803922);
return saturate(stone.rgb*tint*(1.+.066*patchB)*(1.-.41*wet));
"""


PLATFORM = r"""
// UV0 in metres. Independent stain scales break up repetitions along the platform.
float tone = saturate(Tint.r);
float horizontal = saturate(Tint.g);
float asphalt = saturate(Tint.b);
float2 p = UV0 / 1.5;
float4 grain = Texture2DSample(PlatformBase,PlatformBaseSampler,p);
float2 micro = Texture2DSample(PlatformNormal,PlatformNormalSampler,p).rg*2.-1.;
float2 flowUV = float2(UV0.x/12.,lerp(-UV0.y/.55,UV0.y*lerp(.56,.20,asphalt),horizontal));
float3 stain = Texture2DSample(PlatformRuns,PlatformRunsSampler,flowUV).rgb;
float3 wash = Texture2DSample(PlatformRuns,PlatformRunsSampler,float2(.39-UV0.x/19.7,flowUV.y*.89+.07)).rgb;
float trails = saturate(.79*stain.r + .38*wash.r - .07);
float damp = saturate(.66*stain.b+.34*wash.b);
float loss = saturate(.8*stain.g+.2*wash.g);
float extent = .060-(loss-.3)*.029;
float stripeOffset = UV0.y-.30;
float aa = max(.002,fwidth(UV0.y)*.5);
float lineMask = saturate((min(stripeOffset+aa,extent)-max(stripeOffset-aa,-extent))/(2.*aa));
float wear = smoothstep(.25,.81,loss + (.31-grain.g)*1.1);
float paint = horizontal*(1.-asphalt)*lineMask*(1.-.93*wear);
float grime = trails*lerp(.68,.16,horizontal);
float3 concrete = grain.rgb*lerp(float3(.94,.98,1.),float3(.89,.80,.69),grime)*(1.-grime);
float3 dry = lerp(concrete,grain.rgb*float3(.235,.251,.273),asphalt);
dry = lerp(dry,.49+.37*grain.rgb,paint)*tone;
float wet = saturate(Wetness)*(.47+.53*damp)*lerp(.61,1.,horizontal);
float rough = saturate(grain.a*SourceRough+.045*asphalt-.13*paint);
PlatformRough = clamp(lerp(rough,.13+.15*rough,wet),.14,.98);
float2 slope = micro*(1.+.34*asphalt-.34*paint)*(1.-.44*wet);
PlatformNormalTS = normalize(float3(slope,sqrt(max(.015,1.-dot(slope,slope)))));
return saturate(dry*(1.-.36*wet));
"""


def build_platform(source, rows, tools, weather, refresh):
    path = source / "meshes/city_39.p35"
    if not path.exists():
        return
    if not {66, 70}.issubset(mesh_indices(path, rows)) or rows[70]["type"] != "Surface":
        raise ValueError("city_39 — проверьте исходное покрытие и разметку перрона")
    textures = import_textures(source.parent / "Python/Platform", tools, platform=True)
    row = dict(rows[70], roughness=1., **PLATFORM_MAPS)
    station_material("Platform", row, PLATFORM_MAPS, PLATFORM, "Platform concrete, worn stripe and wet asphalt",
                     textures, tools, weather, refresh)
    ue.log("POSADKA_PLATFORM_OK instances=1")


def build_ballast(source, rows, tools, weather, refresh):
    paths = [source / "meshes" / f"city_{tile}.p35" for tile in (39, 40)]
    paths = [p for p in paths if p.exists()]
    if not paths:
        return
    # Use the same fallback as outdoor_indices for exports without surface roles.
    marked = any("roadSurface" in row for row in rows)
    for path in paths:
        if 75 not in mesh_indices(path, rows):
            raise ValueError(f"{path.stem} — отсутствует секция насыпи")
        row = rows[75]
        role = row.get("roadSurface") if marked else LEGACY_ROADS.get((row["base"], row["normal"]))
        if row["type"] != "Surface" or role != "dirt":
            raise ValueError(f"{path.stem} — проверьте исходный материал насыпи")
    textures = import_textures(source.parent / "Python/Ballast", tools, ballast=True)
    row = dict(rows[75], roughness=1., **BALLAST_MAPS)
    station_material("Ballast", row, BALLAST_MAPS, BALLAST, "Crushed railway stone and rain",
                     textures, tools, weather, refresh)
    ue.log("POSADKA_BALLAST_OK instances=1")


def station_material(surface, row, maps, code, description, textures, tools, weather, refresh):
    name = "M_" + surface
    stamp = surface.lower() + "-v1-" + hashlib.sha256(code.encode()).hexdigest()
    parent = generated(f"{MATERIALS}/{name}", ue.Material)
    if not parent or refresh or ASSETS.get_metadata_tag(parent, STAMP) != stamp:
        if parent:
            GRAPH.delete_all_material_expressions(parent)
        else:
            parent = tools.create_asset(name, MATERIALS, ue.Material, ue.MaterialFactoryNew())
            if not parent:
                raise RuntimeError(f"Не удалось создать {name}")
        configure(parent, blend_mode=ue.BlendMode.BLEND_OPAQUE, two_sided=False, tangent_space_normal=True)
        node, connect, output, _ = graph_helpers(parent)
        sampler, prop = ue.MaterialSamplerType, ue.MaterialProperty
        channel = ue.CustomMaterialOutputType
        pins = dict(UV0=node(ue.MaterialExpressionTextureCoordinate, -1340, -1020, coordinate_index=0),
                    SourceRough=node(ue.MaterialExpressionScalarParameter, -1340, -810,
                                     parameter_name="Roughness", default_value=1.),
                    Wetness=node(ue.MaterialExpressionCollectionParameter, -1340, -590,
                                 collection=weather, parameter_name="RoadWetness"))
        pins["Tint"] = node(ue.MaterialExpressionVertexColor, -1340, -1190)
        for i, key in enumerate(maps.values()):
            kind = sampler.SAMPLERTYPE_NORMAL if key.endswith("Normal") else sampler.SAMPLERTYPE_COLOR
            if key == "PlatformRuns":
                kind = sampler.SAMPLERTYPE_LINEAR_COLOR
            pins[key] = node(ue.MaterialExpressionTextureObjectParameter, -1340, -360+i*310,
                             parameter_name=key, texture=textures[key], sampler_type=kind)
        finish = node(ue.MaterialExpressionCustom, -610, -380, description=description,
                      code=code, inputs=[configure(ue.CustomInput(), input_name=k) for k in pins],
                      output_type=channel.CMOT_FLOAT3,
                      additional_outputs=[configure(ue.CustomOutput(), output_name=k, output_type=width)
                                          for k, width in ((surface + "Rough", channel.CMOT_FLOAT1),
                                                           (surface + "NormalTS", channel.CMOT_FLOAT3))])
        for key, value in pins.items():
            connect(value, finish, key)
        output(finish, prop.MP_BASE_COLOR)
        output(finish, prop.MP_ROUGHNESS, surface + "Rough")
        output(finish, prop.MP_NORMAL, surface + "NormalTS")
        GRAPH.recompile_material(parent)
        save(parent, stamp)
    build_instance(surface, row, parent, textures, tools, landscape=surface)



FENCE = """
// Encoded in alpha of the baked vertices, constant across each triangle.
float sheet = step(.75,Role);
float frame = step(.375,Role)-sheet;
float zinc = step(.188,Role)-sheet-frame;
float rubber = 1.-sheet-frame-zinc;
float3 base = sheet*Pigment.rgb + frame*lerp(float3(.49,.49,.49),Pigment.rgb,.58)
    + zinc*float3(.83,.85,.86) + rubber;
float rough = sheet*(SheetRough+SourceRough-.45) + frame*(.53+.55*(SheetRough-.48))
    + zinc*.34 + rubber*.79;
// Oxidised and splashed areas have less specular metal showing through.
float patina = smoothstep(.55,.81,SheetRough);
float wet = saturate(Wetness)*(.62+.16*patina);
FenceMetal = sheet*.30*(1.-patina) + frame*.33 + zinc*.94;
FenceRough = clamp(lerp(rough,.10+.34*rough,wet),.10,.97);
float relief = sheet+frame*.55+zinc*.20+rubber*.14;
FenceNormal = normalize(float3(TangentNormal.xy*relief*(1.-.18*wet),max(.25,TangentNormal.z)));
return saturate(Tint.rgb*base*(1.-wet*(.19-.15*FenceMetal)));
"""


def build_fence(source, rows, tools, weather, refresh):
    # MI_79 по-прежнему обслуживает остальные ограды. Только новый профиль
    # на двух плитках имеет развёртку и маркеры фурнитуры в альфе вершин.
    paths = [source / "meshes" / (name + ".p35") for name in ("detail_15", "detail_34")]
    if not any(path.exists() for path in paths):
        return
    for path in paths:
        if not path.is_file() or 79 not in mesh_indices(path, rows):
            raise ValueError(f"{path.name} — ожидается секция MI_79")
    if rows[79]["type"] != "Surface" or rows[79]["roughness"] != .45:
        raise ValueError("MI_79 — проверьте исходный материал ограды")
    textures = import_textures(source.parent / "Python/Fence", tools, fence=True)
    row = dict(rows[79], base="FenceBase", normal="FenceNormal")
    name = "M_Fence"
    stamp = "fence-v1-" + hashlib.sha256(FENCE.encode()).hexdigest()
    parent = generated(f"{MATERIALS}/{name}", ue.Material)
    if not parent or refresh or ASSETS.get_metadata_tag(parent, STAMP) != stamp:
        if parent:
            GRAPH.delete_all_material_expressions(parent)
        else:
            parent = tools.create_asset(name, MATERIALS, ue.Material, ue.MaterialFactoryNew())
            if not parent:
                raise RuntimeError(f"Не удалось создать {name}")
        configure(parent, blend_mode=ue.BlendMode.BLEND_OPAQUE, two_sided=False, tangent_space_normal=True)
        node, connect, output, _ = graph_helpers(parent)
        sampler, prop = ue.MaterialSamplerType, ue.MaterialProperty
        channel = ue.CustomMaterialOutputType
        vertex = node(ue.MaterialExpressionVertexColor, -1280, -680)
        base = node(ue.MaterialExpressionTextureSampleParameter2D, -1280, -440, parameter_name="BaseMap",
                    texture=textures[row["base"]], sampler_type=sampler.SAMPLERTYPE_COLOR, const_coordinate=0)
        normal = node(ue.MaterialExpressionTextureSampleParameter2D, -1280, -90, parameter_name="NormalMap",
                      texture=textures[row["normal"]], sampler_type=sampler.SAMPLERTYPE_NORMAL, const_coordinate=0)
        rough = node(ue.MaterialExpressionScalarParameter, -1280, 260,
                     parameter_name="Roughness", default_value=.45)
        wet = node(ue.MaterialExpressionCollectionParameter, -1280, 420,
                   collection=weather, parameter_name="RoadWetness")
        pins = dict(Tint=vertex, Role=vertex, Pigment=base, SheetRough=base, TangentNormal=normal,
                    SourceRough=rough, Wetness=wet)
        finish = node(ue.MaterialExpressionCustom, -650, -340, description="Fence weathering", code=FENCE,
                      inputs=[configure(ue.CustomInput(), input_name=k) for k in pins],
                      output_type=channel.CMOT_FLOAT3,
                      additional_outputs=[configure(ue.CustomOutput(), output_name=k, output_type=width)
                                          for k, width in (("FenceRough", channel.CMOT_FLOAT1),
                                                           ("FenceMetal", channel.CMOT_FLOAT1),
                                                           ("FenceNormal", channel.CMOT_FLOAT3))])
        for key, value in pins.items():
            connect(value, finish, key, "A" if key in ("Role", "SheetRough") else "")
        output(finish, prop.MP_BASE_COLOR)
        output(finish, prop.MP_ROUGHNESS, "FenceRough")
        output(finish, prop.MP_METALLIC, "FenceMetal")
        output(finish, prop.MP_NORMAL, "FenceNormal")
        GRAPH.recompile_material(parent)
        save(parent, stamp)
    build_instance("Fence", row, parent, textures, tools, landscape="Fence")
    ue.log("POSADKA_FENCE_OK instances=1")


def build_spruce_bark(source, rows, textures, tools, weather, refresh):
    # MI_61 нужен также 10 плиткам декора. Только Bake трёх елей с новой
    # развёрткой выбирает MI_SpruceBark вместо общего экземпляра.
    for name in SPRUCE_MODELS:
        path = source / "meshes" / (name + ".p35")
        if mesh_indices(path, rows) != {61, 62}:
            raise ValueError(f"{name} — ожидаются MI_61 и MI_62")
    row = rows[61]
    if row["type"] != "Surface" or not row["base"] or not row["normal"]:
        raise ValueError("MI_61 — ожидаются цвет и нормали коры")
    defaults = {k: textures[row[k]] for k in ("base", "normal")}
    parent = build_landscape("SpruceBark", tools, weather, refresh, defaults)
    build_instance("SpruceBark", row, parent, textures, tools, landscape="SpruceBark")
    ue.log("POSADKA_SPRUCE_BARK_OK instances=1")


def main():
    root = ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())
    source = Path(root) / "PosadkaData"
    rows = read_manifest(source)
    deformable = crash_indices(source, rows)
    street = set()
    roads, landscape = outdoor_indices(source, rows, street)
    tyres = tyre_indices(source, rows)
    tools = ue.AssetToolsHelpers.get_asset_tools()
    kasper = source / "kasper"
    portraits = {}
    if (source / "hero").is_dir():
        portraits[HERO] = source / "hero"
    if (source / "runtime/utug.rig").is_file():
        portraits[UTUG] = source / "utug"
    if kasper.is_dir() and (source / "runtime/kasper.rig").is_file():
        portraits[KASPER] = kasper
    # Только установленный P35H включает дополнительный образ. Проверяем
    # обе карты до импорта, чтобы не смешать новый цвет со старой нормалью.
    outfits = {}
    for name, portrait in KASPER_OUTFITS.items():
        if not (source / "runtime" / f"kasper_{name}.rig").is_file():
            continue
        if KASPER not in portraits:
            raise FileNotFoundError(f"Для {name.title()} нужна базовая модель Каспера. "
                                    f"Повторите KasperBake.py --{name}")
        for key in HERO_MAPS["Body"]:
            path = kasper / name / (key + ".png")
            if not path.is_file():
                raise FileNotFoundError(f"Нет {path}. Повторите KasperBake.py --{name}")
        outfits[name] = portrait
    clothes = {}
    if (source / "wardrobe" / "receipt.json").is_file():
        for key, folder in WARDROBE.items():
            if not (source / "runtime" / "wardrobe" / (key + ".wear")).is_file():
                raise FileNotFoundError("Missing wardrobe mesh " + key)
            clothes[key] = folder
    folders = [TEXTURES, MATERIALS]
    for portrait in (*portraits, *outfits.values(), *clothes.values()):
        folders.extend([portrait, portrait + "/Textures"])
    for folder in folders:
        if not ASSETS.does_directory_exist(folder) and not ASSETS.make_directory(folder):
            raise RuntimeError(f"Не удалось создать {folder}")
    portrait_maps = {portrait: import_textures(folder, tools, hero=True, portrait=portrait)
                     for portrait, folder in portraits.items()}
    canopy = {row["base"] for row in rows if row.get("canopy")}
    # На сером асфальте видны цветные квадраты DXT1. Сохраняем тонкие
    # переходы между зерном, грунтом и травой, сохраняя штатный стриминг.
    terrain = {rows[index]["base"] for index in roads}
    for index, kind in landscape.items():
        if kind == "Ground":
            terrain.update(rows[index][key] for key in ("base", "yardBase", "mudBase"))
    spruce = {rows[i]["base"] for i, kind in landscape.items() if kind == "Spruce"}
    textures = import_textures(source / "textures", tools, canopy=canopy, terrain=terrain, spruce=spruce,
                               forest="Ground" in landscape.values(),
                               tyres={rows[i]["base"] for i in tyres})
    # UE требует допустимую текстуру даже при нулевом весе параметра.
    def first(normal, fallback):
        for name in sorted(textures):
            if name != "t_clear" and name.startswith("n_") == normal:
                return textures[name]
        asset = ASSETS.load_asset(fallback)
        if not isinstance(asset, ue.Texture2D):
            raise RuntimeError(f"Не найдена текстура по умолчанию {fallback}")
        return asset

    color = first(False, "/Engine/EngineResources/WhiteSquareTexture")
    normal = first(True, "/Engine/EngineMaterials/DefaultNormal")

    weather, refresh = weather_collection(tools)
    build_rain(tools)
    ue.log("POSADKA_RAIN_OK materials=1")
    if tyres:
        tyre_parent = build_material("Tyre", tools, color, normal, None, None)
        ue.log(f"POSADKA_TYRES_OK instances={len(tyres)}")
    if (source / "meshes" / "klassik_wheel_fl.p35").exists():
        stock = build_material("StockTyre", tools, color, normal, None, None)
        build_instance("StockTyre", rows[1], stock, textures, tools)
        wheel = build_material("StockWheel", tools, color, normal, None, None,
                               split_wheel=has_stock_rim(source / "meshes"))
        build_instance("StockWheel", rows[1], wheel, textures, tools)
    tyre_prints = {i for file in (source / "meshes").glob("mod_tyre_*.p35")
                   for i in mesh_indices(file, rows) if rows[i]["type"] == "Cutout"}
    if tyre_prints:
        print_parent = build_material("TyrePrint", tools, color, normal, None, None)
    if roads:
        road_parent = build_material("Road", tools, color, normal, None, None, weather=weather, refresh=refresh)
    garage_path = source / "meshes" / "garage.p35"
    if garage_path.exists() or street:
        python_dir = Path(__file__).resolve().parent if "__file__" in globals() else source.parent / "Python"
        maps = import_textures(python_dir / "Workshop", tools, workshop=True)
    if street:
        street_parent = build_material("Street", tools, color, normal, None, None,
                                       weather=weather, refresh=refresh, workshop=maps)
        ue.log(f"POSADKA_STREET_OK instances={len(street)}")
    terrain = {}
    for index, kind in landscape.items():
        if kind not in terrain:
            defaults = {k: textures[rows[index][k]] for k in LANDSCAPE_MAPS[kind]}
            if kind == "Ground":
                defaults["trees"] = textures[TREE_CELLS]
            terrain[kind] = build_landscape(kind, tools, weather, refresh, defaults)

    # Пакеты до 0.15 не содержат выделенных секций углепластика.
    carbon = any(row["type"] == "Carbon" for row in rows)

    def build_set(types, indices, crash=False):
        parents = {kind: build_material(kind, tools, color, normal,
                                        textures.get("t_wrap_00"), textures.get("t_clear"), crash,
                                        weather=weather, refresh=refresh and kind in ("Paint", "Carbon", "Glass"))
                   for kind in types if kind != "Carbon" or carbon}
        for index in indices:
            row = rows[index]
            role = roads.get(index) if not crash else None
            parent = road_parent if role else parents[row["type"]]
            if not crash and index in street:
                parent = street_parent
            kind = landscape.get(index) if not crash else None
            if kind:
                parent = terrain[kind]
            tyre = tyres.get(index) if not crash else None
            if tyre is not None:
                parent = tyre_parent
            if index in tyre_prints and not crash:
                parent = print_parent
            build_instance(index, row, parent, textures, tools, crash, role, kind, tyre)
        return len(parents)

    material_count = build_set(TYPES, range(len(rows)))
    build_fence(source, rows, tools, weather, refresh)
    build_pitch(source, rows, tools, weather, refresh)
    build_platform(source, rows, tools, weather, refresh)
    build_ballast(source, rows, tools, weather, refresh)
    build_kubena(source, rows, tools, weather, refresh)
    if spruce:
        build_spruce_bark(source, rows, textures, tools, weather, refresh)
    if garage_path.exists():
        # Материалы общей фурнитуры не меняются вне SM_garage.
        indices = mesh_indices(garage_path, rows)
        parent = build_material("Garage", tools, color, normal, None, None, workshop=maps)
        garage_textures = {**textures, **maps}
        for i in sorted(indices):
            row = rows[i]
            if row["type"] != "Surface":
                raise ValueError(f"garage.p35 — неожиданный тип MI_{i}")
            role = workshop_role(row)
            if row["base"] and not row["normal"] and row["metallic"] == 0.:
                if row["roughness"] == .73:
                    row = dict(row, base="g_poster")
                if row["roughness"] == .78:
                    row = dict(row, base="g_wall", normal="g_wall_n")
            build_instance(i, row, parent, garage_textures, tools, garage=role)
        ue.log(f"POSADKA_GARAGE_OK instances={len(indices)}")
    if roads:
        ue.log(f"POSADKA_WEATHER_OK roads={len(roads)}")
    for kind in terrain:
        count = sum(value == kind for value in landscape.values())
        ue.log(f"POSADKA_{kind.upper()}_OK instances={count}")
    if deformable:
        crash_count = build_set(CRASH_TYPES, deformable, crash=True)
        ue.log(f"POSADKA_CRASH_OK materials={crash_count} instances={len(deformable)}")
    for portrait, maps in portrait_maps.items():
        for kind in HERO_MAPS:
            build_hero(kind, tools, maps, portrait=portrait)
        actor = portraits[portrait].name.upper()
        ue.log(f"POSADKA_{actor}_OK materials={len(HERO_MAPS)} textures={len(maps)}")
    for key, portrait in clothes.items():
        maps = import_textures(source / "wardrobe" / key, tools, hero=True, portrait=portrait)
        build_hero("Body", tools, maps, portrait=portrait)
    ue.log(f"POSADKA_WARDROBE_OK outfits={len(clothes)}")
    for name, portrait in outfits.items():
        jersey = import_textures(kasper / name, tools, hero=True, portrait=portrait)
        build_hero("Body", tools, jersey, portrait=portrait)
        ue.log(f"POSADKA_KASPER_{name.upper()}_OK materials=1 textures={len(jersey)}")
    ue.log(f"POSADKA_MATERIALS_OK materials={material_count} textures={len(textures)} instances={len(rows)}")


if __name__ == "__main__":
    main()
