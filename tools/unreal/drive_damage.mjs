// Процедурные карты лака общие для гаража и заезда. Единицы — см UE.
// Шероховатость покрытия, основы, налёт и микронормаль, как в COAT_RELIEF.
export function lacquerRelief(){
  return `
    vec3 p35Film(vec3 LocalCM, vec3 LocalNormal, float PaintMask, float SourceRough,
                 float SourceGloss, out vec3 FilmSlope){
      FilmSlope = vec3(0.,0.,0.);
      vec3 original = vec3(0.,SourceRough,SourceGloss);
      vec3 p = LocalCM;
      float cm = max(length(dFdx(p)),length(dFdy(p)));
      if (PaintMask <= 0.) return original;
      // Orange peel on the paint surface. Sample an isotropic lattice in
      // centimetres. Its analytic gradient is independent of UVs and view.
      float resolved = 1.-smoothstep(.065,.41,cm);
      vec3 grain = vec3(0.,0.,0.);
      if (resolved>0.){
          vec3 g = p*2.48;
          vec3 cell = floor(g), f = fract(g);
          vec3 a = f*f*(3.-2.*f);
          vec4 hashXY = dot(cell,vec3(17.,59.,137.))+vec4(0.,17.,59.,76.);
          vec4 lower = fract(hashXY*.1031);
          vec4 upper = fract((hashXY+137.)*.1031);
          lower *= lower+33.33; upper *= upper+33.33;
          lower = fract(lower*(lower+lower));
          upper = fract(upper*(upper+upper));
          vec4 h = mix(lower,upper,a.z);
          vec4 dz = upper-lower;
          grain = 6.*f*(1.-f)*vec3(mix(h.y-h.x,h.w-h.z,a.y),
                                  mix(h.z-h.x,h.w-h.y,a.x),
                                  mix(mix(dz.x,dz.y,a.x),mix(dz.z,dz.w,a.x),a.y));
      }
      // Broader paint flow, visible even after the fine relief falls below a pixel.
      vec3 waves = sin(p.xyz*vec3(.151,.087,.262)+p.yzx*vec3(.079,.126,.091));
      vec3 flow = sin(.93*p+1.26*p.zxy+waves);
      float wide = 1.-smoothstep(.45,2.2,cm);
      float grainSize = .0095*resolved;
      vec3 ripple = grainSize*grain+.0027*flow*wide;
      vec3 unitN = normalize(LocalNormal);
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
      return mix(original,vec3(dust,tintRough,gloss),PaintMask);
    }
  `;
}

// Встраивается в просмотрщик через toString(). Формат поля общий с PosadkaBodyField.h.
export function crushMaterial(T,field,finish=null){
  if(!(field instanceof Float32Array) || field.length!==32*1024*4)
    throw new RangeError('Ожидается поле деформации 32×1024 RGBA32F');
  // Та же память, что у четырёх полос UE, без переупаковки в каждом кадре.
  // В WebGL2 линейный фильтр объёмной текстуры смешивает также соседние срезы Z.
  const volume=new T.Data3DTexture(field,32,16,64);
  volume.type=T.FloatType;
  volume.minFilter=volume.magFilter=T.LinearFilter;
  volume.needsUpdate=true;
  const texture={value:volume},enabled={value:false},attached=new WeakSet();
  let half=null;
  function update(active,source=field){
    enabled.value=!!active;
    if(!active)return;
    if(half)for(let i=0;i<source.length;i++)half[i]=T.DataUtils.toHalfFloat(source[i]);
    else volume.image.data=source;
    volume.needsUpdate=true;
  }

  // Оси и единицы движка. Сэмплы на границах Z попадают точно в центр
  // крайнего вокселя своей полосы. Между сдвигом и нормалями нет утечки.
  const grid=`
    #define P35_SAT(T) clamp((T),0.0,1.0)
    uniform highp sampler3D p35Volume;
    uniform bool p35Enabled;
    vec3 p35UE(vec3 v){return vec3(v.z,-v.x,v.y);}
    vec3 p35Local(vec3 v){return vec3(-v.y,v.z,v.x);}
    vec3 p35UV(vec3 p){
      vec3 t=clamp((p+vec3(225.,100.,0.))/vec3(450.,200.,170.),0.,1.);
      return (t*vec3(31.,15.,15.)+.5)/vec3(32.,16.,64.);
    }
    vec4 p35Band(vec3 uvw,float band){
      return textureLod(p35Volume,uvw+vec3(0.,0.,.25*band),0.);
    }
    float p35Fold(vec3 p,out vec3 gradient){
        float t = dot(p,vec3(.017,.003,.006)) + .16*sin(.063*p.y+.018*p.z) + .07*sin(.043*p.x+.074*p.z);
        float u = dot(p,vec3(-.005,.014,.009)) + .13*sin(.055*p.x-.028*p.z);
        vec2 offset = fract(vec2(t,u))-.5;
        vec2 lobes = P35_SAT(1.0-4.0*abs(offset));
        vec2 envelope = smoothstep(-.36,.75,sin(vec2(.082*p.x-.037*p.y+.064*p.z,.043*p.z+.052*p.y-.078*p.x)));
        vec2 lift = vec2(.86,-.52)*envelope;
      #ifdef P35_FRAGMENT
        vec2 slope = -8.0*sign(offset)*lobes*lift;
        vec3 dt = vec3(.017,.003,.006) + vec3(0.0,.01008,.00288)*cos(.063*p.y+.018*p.z)
                  + vec3(.00301,0.0,.00518)*cos(.043*p.x+.074*p.z);
        vec3 du = vec3(-.005,.014,.009) + vec3(.00715,0.0,-.00364)*cos(.055*p.x-.028*p.z);
        gradient = dt*slope.x+du*slope.y;
      #else
        gradient = vec3(0.0);
      #endif
      return dot(lift,lobes*lobes);
    }
    vec3 p35Axis(vec3 p){
      return vec3(.35*sign(p.x)*smoothstep(162.,208.,abs(p.x)),
                  sign(p.y)*smoothstep(40.,80.,abs(p.y)),.35+.65*smoothstep(40.,80.,p.z));
    }
  `;
  const varying=`
    varying vec3 p35Rest, p35Normal;
    #ifdef P35_PAINT
      varying float p35PaintMask;
    #endif
  `;
  const shift=`
    if(p35Enabled){
      vec3 p=100.*p35UE(position);
      vec4 delta=p35Band(p35UV(p),0.);
      #ifndef P35_GLASS
        vec3 gradient;
        delta.xyz+=p35Axis(p)*(smoothstep(.12,.85,delta.a)*p35Fold(p,gradient));
      #endif
      transformed+=.01*p35Local(delta.xyz);
    }
  `;
  // Три канала покрытия — матирование, утрата эмали, открытая сталь.
  // В стекле по той же маске растут непрозрачность и шероховатость.
  const marks=`
    #ifdef P35_LACQUER
      uniform vec4 p35Finish;
      uniform vec2 p35Effects;
      // Слюда и интерференция под лаком по тем же формулам, что у M_Paint.
      // Расчёт ведётся до удаления лака и обнажения металла в сколах.
      void p35Enamel(vec3 n,vec3 eye,inout vec3 base,inout float matte,inout float metal){
        metal=mix(metal,p35Finish.y,p35PaintMask);
        matte=mix(matte,p35Finish.x,p35PaintMask);
        if(p35Effects.y>0.){
          float nv=min(abs(dot(normalize(n),normalize(eye))),1.);
          float inner=sqrt(1.-(1.-nv*nv)/(1.52*1.52));
          vec3 phase=(6.2831853*2.*1.52*394.*inner)/vec3(650.,530.,460.);
          vec3 pearl=(.5-.5*cos(phase))*(.085+.48*max(base.r,max(base.g,base.b)));
          base=mix(base,pearl,p35Effects.y*p35PaintMask*(.17+.23*(1.-nv)));
        }
        vec3 p=p35Rest*3.2;
        float pixel=max(length(dFdx(p)),length(dFdy(p)));
        float nearMask=1.-smoothstep(.42,1.75,pixel);
        vec3 h=fract((floor(p)+.5)*vec3(.1031,.1030,.0973));
        h+=dot(h,h.yzx+33.33);
        float fleck=smoothstep(.73,.95,fract((h.x+h.y)*h.z));
        float dotMask=1.-smoothstep(.20,.62,length(fract(p)-.5));
        float sparkle=.52*p35Effects.x*p35PaintMask*nearMask*dotMask*fleck;
        base=mix(base,vec3(.51),sparkle);
        matte=mix(matte,.085,sparkle);
        metal=mix(metal,1.,sparkle);
      }
    #endif
    // Высота восстанавливается по моменту от давления, как в M_CrashPaint.
    #ifdef P35_PAINT
    vec3 p35Scrape(vec3 LocalCM,float Pressure,float Moment){
      float pixelHeight = max(.04,fwidth(LocalCM.z));
      float loadMask = smoothstep(.025,.91,Pressure);
      if (loadMask <= 0.0) return vec3(0.0,0.0,0.0);
      float centre = 170.0*Moment/max(Pressure,.001);
      float alongCM = LocalCM.x + .73*LocalCM.y;
      float rake = .28*sin(.097*alongCM+.031*centre) + .12*sin(.38*alongCM) + .078*sin(1.17*alongCM);
      float lineZ = LocalCM.z-centre-rake;
      vec3 distZ = vec3(lineZ,lineZ-2.15-.44*sin(.072*alongCM),lineZ+3.63-.21*cos(.084*alongCM));
      vec3 pits = .50+.26*sin(alongCM*vec3(.137,.235,.069)+vec3(.07,.31,.23)*centre)
                        +.24*sin(alongCM*vec3(.381,.577,.276)+2.8*rake);
      vec3 edges = vec3(.68,.22,.33)*(.53+.57*loadMask)*(.61+.86*pits);
      vec3 threads = P35_SAT(.5+(edges-abs(distZ))/pixelHeight)*min(2.0*edges/pixelHeight,1.0);
      vec3 broken = smoothstep(.18,.64,pits+.16*loadMask);
      threads *= broken;
      float cut = max(threads.x,max(.72*threads.y,.89*threads.z));
      float rub = 1.0-smoothstep(1.7,8.6,abs(lineZ));
      vec3 ridge = 1.0-smoothstep(.45*edges,2.45*edges+pixelHeight,abs(distZ));
      float lip = dot(sign(distZ)*ridge*broken,vec3(.48,.18,.25))*min(1.0,.91/pixelHeight);
      return loadMask*vec3(rub*.57+cut*.42,cut*1.17+rub*.165,lip);
    }
    #endif
    vec3 p35Wear(vec3 LocalCM,vec3 LocalNormal,float Damage,vec3 NormalDelta,vec3 Scrape,float incidence){
      vec3 dx = dFdx(LocalCM), dy = dFdy(LocalCM);
      float pixel = max(.035,sqrt(length(cross(dx,dy))));
      float bend = max(length(dFdx(NormalDelta))/max(.01,length(dx)),length(dFdy(NormalDelta))/max(.01,length(dy)));
      if (Damage <= 0.0 && Scrape.x <= 0.0) return vec3(0.0,0.0,0.0);
      vec3 p = LocalCM;
      vec3 n = abs(LocalNormal);
      // The trilinear field is continuous, but its derivatives jump across cell
      // faces. Use the smooth normal excursion for broad wear, curvature for accents.
      float tilt = smoothstep(.16,1.06,length(NormalDelta));
      float strain = .81*tilt+.19*smoothstep(.014,.080,bend);
      float D = Damage;
      #define P35_ZIG(T) (abs(fract(T)*2.0-1.0)-1.0)
      #ifdef P35_GLASS
          // Damage centroid in the rest frame of this pane. Two exact field
          // slices at 102 and 124.67 cm avoid filtering across adjacent rows.
          bool side = n.y>max(n.x,n.z);
          float lane = side ? floor((p.x+27.0)/98.0)*98.0+22.0 : 0.0;
          float pane = side ? 72.0*sign(p.y) : (p.x>0.0 ? 63.0 : (n.x>.84 ? -193.0 : -127.0));
          float seed = fract(.618034*lane+.2927*pane);
          vec3 paneMass = vec3(0.0,0.0,0.0);
          for(int j=0;j<10;++j){
              float du = (float(j%5)-2.0)*(side ? 20.0 : 28.0);
              float sliceZ = j<5 ? 9.0 : 11.0;
              float paneZ = sliceZ*(170.0/15.0);
              float paneX = pane+(114.0-paneZ)*(side ? .30 : 1.35)*sign(pane);
              vec2 sampleXY = side ? vec2(lane+du,paneX) : vec2(paneX,du);
              float pressure = p35Band(p35UV(vec3(sampleXY,paneZ)),0.).a;
              float weight = pressure*pressure;
              paneMass += vec3(du,paneZ,1.0)*(weight*weight);
          }
          vec2 focus = (paneMass.xy+vec2(0.0,.00114))/(paneMass.z+.00001);
          vec2 q = vec2(side ? p.x-lane : p.y,p.z)-focus;
          q.y *= side ? 1.045 : (pane< -180.0 ? 1.1 : 1.68);
          seed = .46+.30*seed+.0065*focus.x+.003*(focus.y-114.0);
          q += vec2(2.4,-1.6)*(seed-.5);
          float r = length(q);
          float activeCrush = smoothstep(.001,.26,D)*(1.0-smoothstep(26.0,49.0,r));
          if (activeCrush<=0.0) return vec3(0.0,0.0,0.0);
          // Four asymmetrical fractures, with independent kinks on either side.
          // Offshoots leave an existing fissure at the fork, then taper out.
          vec2 axis = vec2(cos(4.1*seed),sin(4.1*seed));
          float x = dot(q,axis), y = dot(q,vec2(-axis.y,axis.x));
          vec4 along = vec4(y,x,.785*x-.62*y,.51*x+.86*y);
          vec4 span = abs(along);
          vec4 bendAt = vec4(6.1,9.8,4.5,12.7)+sign(along)*(seed-.5)*5.4;
          vec4 offset = max(span-bendAt,0.0);
          vec4 kink = offset*vec4(-.28,.13,-.34,.21)+min(bendAt,span)*vec4(.10,-.16,.21,.07);
          vec4 jag = P35_ZIG(along*vec4(.043,.061,.070,.081))-.23*P35_ZIG(along*.248)+.078*P35_ZIG(along*.719);
          vec4 dist = vec4(x,y,.62*x+.785*y,.86*x-.51*y)+kink+jag;
          vec4 tips = vec4(36.0,44.0,29.0,23.0)+sign(along)*(seed-.5)*22.0;
          vec4 width = vec4(.154,.120,.093,.075)*(1.0-.67*smoothstep(tips*.0,tips,span));
          vec4 stroke = P35_SAT(.5+(width-abs(dist))/pixel)*min(2.0*width/pixel,1.0);
          stroke *= 1.0-smoothstep(.53*tips,tips,span);
          vec4 forkDist = abs(dist+offset*vec4(.68,-.42,.47,-.59));
          vec4 forkRay = P35_SAT(.5+(.062-forkDist)/pixel)*min(.124/pixel,1.0);
          forkRay *= smoothstep(.0,.56,offset)*(1.0-smoothstep(2.5,13.0,offset));
          float rays = max(max(stroke.x,stroke.y),max(stroke.z,stroke.w));
          float forks = max(max(forkRay.x,forkRay.y),max(forkRay.z,forkRay.w));
          // Small angular chips within the crushed laminate. Fragments catch
          // the light independently, dark edges remain visible against the sky.
          vec2 facet = q+vec2(.29,-.23)*P35_ZIG(x*.39-y*.13);
          vec3 planar = vec3(facet.x,.43*facet.x+.9*facet.y,.63*facet.y-.77*facet.x);
          vec3 fracture = abs(fract(planar*vec3(.37,.51,.29)+seed)-.5)*vec3(2.7,1.96,3.45);
          float edge = min(fracture.x,min(fracture.y,fracture.z));
          float speck = fract(dot(floor(planar*vec3(.37,.51,.29)+seed),vec3(.371,.587,.843))+seed);
          float crushed = 1.0-smoothstep(.86,6.9,r+speck);
          float chips = crushed*P35_SAT(.5+(.11-edge)/pixel)*min(.22/pixel,1.0);
          float split = max(rays,max(.66*forks,chips));
          float catchLight = .32+.46*smoothstep(-.64,.82,sin(.47*x+.31*y+6.2*incidence+seed))+.22*(1.0-incidence);
          float core = 1.0-smoothstep(.21,1.21+pixel*.32,r+.31*speck);
          float frost = P35_SAT(activeCrush*(.57*core+.24*crushed+.35*split+.12*strain*crushed));
          float glint = P35_SAT(activeCrush*(split*catchLight+.50*core+.31*speck*crushed));
          float opacity = P35_SAT(activeCrush*(.82*split+.62*core+.17*crushed));
          return vec3(frost,glint,opacity);
      #else
          // UV-independent wear in centimetres. The scratch follows a door, a bonnet or an end panel.
          bool top = n.z>max(n.x,n.y);
          bool side = n.y>n.x;
          float a = top || !side ? p.y : p.x;
          float b = top ? abs(p.x)+.27*abs(p.y)-.072*p.y : p.z;
          vec2 tile = vec2(a,b)*.62;
          vec2 cell = floor(tile), f = fract(tile);
          f = f*f*(3.0-2.0*f);
          vec4 hx = fract((cell.x+vec4(0.0,1.0,0.0,1.0))*.1031);
          vec4 hy = fract((cell.y+vec4(0.0,0.0,1.0,1.0))*.0973);
          vec4 h = hx*(hy+33.33)+hy*(hx+33.33);
          h = fract((hx+h)*(hy+h));
          float mottling = mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y);
          float grit = fract(52.982*fract(dot(floor(vec2(a,b)*2.2),vec2(.06711,.00584))));
          float grain = mix(mottling,.5,.72*smoothstep(.75,3.2,pixel)) + (grit-.5)*.39*(1.0-smoothstep(.17,.82,pixel));
          float scratch = b-(top ? (p.x>0.0 ? 157.0 : 190.0) : 59.0-.046*a);
          scratch += .36*P35_ZIG(.054*a)-.12*P35_ZIG(.244*a);
          vec3 d = vec3(scratch,scratch-1.83+.022*a,top ? scratch+3.4-.017*a : b-36.4-.035*a);
          d += (grain-.5)*vec3(.56,.37,.52);
          vec3 widths = vec3(.53,.17,.31)*(.54+grain);
          vec3 lines = P35_SAT(.5+(widths-abs(d))/pixel)*min(2.0*widths/pixel,1.0);
          vec3 breaks = P35_ZIG(vec3(.019,.037,.027)*a);
          lines *= smoothstep(-.58,.09,breaks+grain*.53);
          float score = max(lines.x,max(lines.y,lines.z));
          float rub = (1.0-smoothstep(1.0,6.0,abs(scratch)))*smoothstep(.29,.85,grain);
          // More brittle failure along ridges where the field rotates the surface rapidly.
          float flake = smoothstep(.81,1.02,grain+.18*strain+.08*D);
          float chip = flake*(.13+.87*strain);
          float loss = P35_SAT(D*(.81*chip+1.33*score+.61*rub));
          loss = max(loss,P35_SAT(Scrape.y*(.52+.79*grain)));
          float steel = smoothstep(.55,.98,loss+.09*grain);
          float matte = P35_SAT(D*(.12+.18*strain+.13*grain)+loss+Scrape.x*(.68+.33*grain));
          return vec3(matte,loss,steel);
      #endif
      #undef P35_ZIG
    }
  `;
  // Три столбца матрицы кофакторов вычислены решателем. Корректируем
  // нормаль на пиксель перед стандартной обработкой normal map, лака и дождя.
  const correction=`
    vec3 p35Coating=vec3(0.);
    #ifdef P35_PAINT
      vec3 p35Slope=vec3(0.);
      float p35Gloss=.1;
    #endif
    #ifndef FLAT_SHADED
      vec3 p35View=vNormal;
      if(p35Enabled){
        vec3 p=p35Rest, n=p35Normal;
        vec3 uvw=p35UV(p);
        float damage=smoothstep(.12,.85,p35Band(uvw,0.).a);
        vec4 colX=p35Band(uvw,1.), colY=p35Band(uvw,2.);
        vec3 scrape=vec3(0.);
        #ifdef P35_PAINT
          scrape=p35Scrape(p,colX.a,colY.a);
          n.z-=scrape.z*P35_SAT(1.-abs(n.z))*p35PaintMask;
        #endif
        #ifndef P35_GLASS
          vec3 gradient;
          p35Fold(p,gradient);
          n-=dot(n,p35Axis(p))*damage*gradient;
        #endif
        vec3 moved=mat3(colX.xyz,colY.xyz,p35Band(uvw,3.).xyz)*n;
        if(dot(moved,moved)>1.e-10)p35View=normalMatrix*p35Local(moved);
        else moved=p35Normal;
        #if defined(P35_PAINT) || defined(P35_GLASS)
          p35Coating=p35Wear(p,p35Normal,damage,moved-p35Normal,scrape,
                             P35_SAT(abs(dot(normalize(p35View),normalize(vViewPosition)))));
          #ifdef P35_GLASS
            roughnessFactor=mix(roughnessFactor,.64,p35Coating.x);
            diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.51,.63,.67),p35Coating.y);
            diffuseColor.a=mix(diffuseColor.a,1.,p35Coating.z);
          #else
            p35Coating*=p35PaintMask;
          #endif
        #endif
      }
      #ifdef P35_LACQUER
        p35Enamel(p35View,vViewPosition,diffuseColor.rgb,roughnessFactor,metalnessFactor);
      #endif
      #ifdef P35_PAINT
        #ifdef P35_LACQUER
          p35Gloss=p35Finish.w;
        #elif defined(USE_CLEARCOAT)
          p35Gloss=clearcoatRoughness;
        #endif
        vec3 p35FilmData=p35Film(p35Rest,p35Normal,p35PaintMask,roughnessFactor,p35Gloss,p35Slope);
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.155,.137,.111),p35FilmData.x);
        roughnessFactor=p35FilmData.y;
        p35Gloss=p35FilmData.z;
        vec3 substrate=mix(vec3(.145,.136,.121),vec3(.515,.546,.57),p35Coating.z);
        diffuseColor.rgb=mix(diffuseColor.rgb,substrate,p35Coating.y);
        roughnessFactor=mix(roughnessFactor,mix(.83,.37,p35Coating.z),p35Coating.x);
        metalnessFactor=mix(metalnessFactor,mix(.04,.87,p35Coating.z),p35Coating.y);
      #endif
    #endif
  `;

  function patch(material,source,shadow){
    const glass=source.transparent,paint=source.isMeshPhysicalMaterial;
    const enamel=finish&&paint&&!glass&&!shadow;
    const defines=(glass?'#define P35_GLASS\n':paint?'#define P35_PAINT\n':'')+(enamel?'#define P35_LACQUER\n':'');
    const base=shadow?material:source;
    const compile=base.onBeforeCompile,key=base.customProgramCacheKey();
    material.customProgramCacheKey=()=>key+'-crash-'+defines;
    material.onBeforeCompile=function(shader,renderer){
      compile.call(this,shader,renderer);
      // Для GPU без линейного фильтра RGBA32F оставляем те же 3D-координаты
      // и переводим данные в RGBA16F, фильтруемые в WebGL2 без расширений.
      if(!half && renderer.extensions.has('OES_texture_float_linear')===false){
        half=new Uint16Array(field.length);
        volume.image.data=half;
        volume.type=T.HalfFloatType;
        update(enabled.value);
      }
      shader.uniforms.p35Volume=texture;
      shader.uniforms.p35Enabled=enabled;
      if(enamel)Object.assign(shader.uniforms,finish);
      shader.vertexShader=defines+grid+(shadow?'':varying+`
        #ifdef P35_PAINT
          attribute float paintMask;
        #endif
        #ifdef P35_LACQUER
          attribute float paintShade;
          uniform vec4 p35Tint;
        #endif
      `)+shader.vertexShader.replace(
        '#include <begin_vertex>', '#include <begin_vertex>\n'+(shadow?'':`
          p35Rest=p35UE(position)*100.;
          p35Normal=p35UE(objectNormal);
          #ifdef P35_PAINT
            p35PaintMask=paintMask;
          #endif
          #ifdef P35_LACQUER
            vColor.rgb=mix(vColor.rgb,p35Tint.rgb*paintShade,p35Tint.a*paintMask);
          #endif
          #ifdef FLIP_SIDED
            p35Normal=-p35Normal;
          #endif
        `)+shift);
      if(shadow)return;
      const normals=T.ShaderChunk.normal_fragment_begin.replace(/\bvNormal\b/g,'p35View');
      shader.fragmentShader=defines+'#define P35_FRAGMENT\n'+grid+varying+'uniform mat3 normalMatrix;\n'+(paint&&!glass?lacquerRelief():'')+marks+
        shader.fragmentShader.replace('#include <normal_fragment_begin>',correction+normals)
          .replace('#include <lights_physical_fragment>',`
            #include <lights_physical_fragment>
            #ifdef USE_CLEARCOAT
              #ifdef P35_LACQUER
                material.clearcoat=p35Finish.z;
              #endif
              #ifdef P35_PAINT
                material.clearcoat*=p35PaintMask;
                material.clearcoatRoughness=min(1.,max(.0525,p35Gloss)+geometryRoughness);
                clearcoatNormal=normalize(clearcoatNormal+faceDirection*normalMatrix*p35Local(p35Slope));
              #endif
              material.clearcoat*=1.-p35Coating.y;
              material.clearcoatRoughness=mix(material.clearcoatRoughness,1.,p35Coating.x);
            #endif
          `);
    };
    return material;
  }

  function attach(body){
    for(const mesh of body.children){
      const source=mesh.material;
      if(!mesh.isMesh || !source?.isMeshStandardMaterial || attached.has(mesh))continue;
      attached.add(mesh);
      mesh.material=patch(source.clone(),source,false);
      mesh.frustumCulled=false;
      if(mesh.castShadow){
        mesh.customDepthMaterial=patch(new T.MeshDepthMaterial({depthPacking:T.RGBADepthPacking}),source,true);
        mesh.customDistanceMaterial=patch(new T.MeshDistanceMaterial(),source,true);
      }
    }
  }
  return {attach,update};
}
