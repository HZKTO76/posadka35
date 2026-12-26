// Мягкое тело: балки по четыре за раз (SIMD), земля, коробки, шаг узлов
#include <wasm_simd128.h>
typedef double d; typedef float f; typedef unsigned short u16; typedef unsigned char u8;
#define SQ __builtin_sqrt
#define EX(n) __attribute__((export_name(#n)))
#define V4 v128_t
#define add wasm_f32x4_add
#define sub wasm_f32x4_sub
#define mul wasm_f32x4_mul
#define dv wasm_f32x4_div
#define sp wasm_f32x4_splat
static inline V4 cv(const d*a,const d*b){return wasm_i32x4_shuffle(wasm_f32x4_demote_f64x2_zero(wasm_v128_load(a)),wasm_f32x4_demote_f64x2_zero(wasm_v128_load(b)),0,1,4,5);}
static inline V4 l4(const d*a){return cv(a,a+2);}
// предел: лист потёк, после потери устойчивости держит слабее, смятый в комок снова твёрдый
static void flow(int b,d l,d rv,const u16*restrict A,const u16*restrict B,d*restrict L,const f*restrict L0,const f*restrict Y,f*restrict Yw,const f*restrict KN,f*restrict D){
  d l0=L[b],y=Yw[b],e=l-l0,yl=y*l0,L00=L0[b]; if(e>yl||e<-yl){ d u=l/(e>0?1+y:1-y),lo=L00*.22,hi=L00*KN[b]; if(u<lo)u=lo; if(u>hi)u=hi; d dl=u-l0; if(dl<0)dl=-dl; L[b]=u; d c=1-u/L00,y0=Y[b]; if(c>0){ d w=c*9; if(w>1)w=1; Yw[b]=y0*(1-.45*w+(c>.5?(c-.5)*3.4:0)); } else { d w=-c*1.6; if(w>.6)w=.6; Yw[b]=y0*(1+w); } d a=dl/L00*.30,da=D[A[b]],db=D[B[b]]; D[A[b]]=da+a/(1+da*1.5); D[B[b]]=db+a/(1+db*1.5); }
  else if(e<-.004*l0&&rv>.4) L[b]=l0+e*.005; }
// P4,V4,F4 — узлы четвёрками float: рабочая память
EX(beams) void beams(const d*restrict p,const d*restrict v,d*restrict F,const u16*restrict A,const u16*restrict B,const f*restrict K,d*restrict L,const f*restrict L0,const f*restrict Y,f*restrict Yw,const f*restrict KN,const f*restrict CD,const u8*restrict AX,const f*restrict KB,f*restrict D,int nb,const d*restrict X,f*restrict W,int nn){
  f*P4=W,*U4=W+nn*4,*F4=W+nn*8; for(int k=0;k<nn;k++){ const d*a=p+k*3,*b=v+k*3; P4[k*4]=a[0];P4[k*4+1]=a[1];P4[k*4+2]=a[2];P4[k*4+3]=0; U4[k*4]=b[0];U4[k*4+1]=b[1];U4[k*4+2]=b[2];U4[k*4+3]=0; wasm_v128_store(F4+k*4,sp(0)); }
  const V4 ONE=sp(1),EPS=sp(1e-12f),Z=sp(0); int b=0;
  for(;b+4<=nb;b+=4){
    V4 r[4],q[4]; for(int k=0;k<4;k++){ int i=A[b+k]*4,j=B[b+k]*4; r[k]=sub(wasm_v128_load(P4+j),wasm_v128_load(P4+i)); q[k]=sub(wasm_v128_load(U4+j),wasm_v128_load(U4+i)); }
#define TR(m,x,y,z) V4 x,y,z;{V4 a=wasm_i32x4_shuffle(m[0],m[1],0,4,1,5),c=wasm_i32x4_shuffle(m[2],m[3],0,4,1,5),e=wasm_i32x4_shuffle(m[0],m[1],2,6,3,7),g=wasm_i32x4_shuffle(m[2],m[3],2,6,3,7);x=wasm_i64x2_shuffle(a,c,0,2);y=wasm_i64x2_shuffle(a,c,1,3);z=wasm_i64x2_shuffle(e,g,0,2);}
    TR(r,dx,dy,dz) TR(q,ux,uy,uz)
    V4 l=wasm_f32x4_sqrt(add(add(add(mul(dx,dx),mul(dy,dy)),mul(dz,dz)),EPS)),il=dv(ONE,l),rv=mul(add(add(mul(ux,dx),mul(uy,dy)),mul(uz,dz)),il),l0=l4(L+b),y=wasm_v128_load(Yw+b),k=wasm_v128_load(K+b),yl=mul(y,l0),cap=mul(mul(k,yl),sp(.4f)),g=mul(wasm_v128_load(CD+b),rv);
    g=wasm_f32x4_pmax(wasm_f32x4_neg(cap),wasm_f32x4_pmin(cap,g)); V4 e=sub(l,l0),Q=mul(add(mul(k,e),g),il),fx=mul(Q,dx),fy=mul(Q,dy),fz=mul(Q,dz);
    u8 t=AX[b]; if(t|AX[b+1]|AX[b+2]|AX[b+3]) for(int k2=0;k2<4;k2++){ int T=AX[b+k2]; if(!T)continue; const d*E=X+T*3; f x=P4[B[b+k2]*4]-P4[A[b+k2]*4],y2=P4[B[b+k2]*4+1]-P4[A[b+k2]*4+1],z=P4[B[b+k2]*4+2]-P4[A[b+k2]*4+2]; f s=L0[b+k2]*.28f-(x*(f)E[0]+y2*(f)E[1]+z*(f)E[2]); if(s>0){ f R=((f*)&rv)[k2],G=KB[b+k2]*s; if(R<0)G-=R*260; ((f*)&fx)[k2]-=(f)E[0]*G; ((f*)&fy)[k2]-=(f)E[1]*G; ((f*)&fz)[k2]-=(f)E[2]*G; } }
    { V4 a=wasm_i32x4_shuffle(fx,fy,0,4,1,5),c=wasm_i32x4_shuffle(fz,Z,0,4,1,5),h=wasm_i32x4_shuffle(fx,fy,2,6,3,7),o=wasm_i32x4_shuffle(fz,Z,2,6,3,7),w[4]={wasm_i64x2_shuffle(a,c,0,2),wasm_i64x2_shuffle(a,c,1,3),wasm_i64x2_shuffle(h,o,0,2),wasm_i64x2_shuffle(h,o,1,3)};
      for(int n=0;n<4;n++){ f*i=F4+A[b+n]*4,*j=F4+B[b+n]*4; wasm_v128_store(i,add(wasm_v128_load(i),w[n])); wasm_v128_store(j,sub(wasm_v128_load(j),w[n])); } }
    V4 m=wasm_v128_or(wasm_f32x4_gt(wasm_f32x4_abs(e),yl),wasm_v128_and(wasm_f32x4_lt(e,mul(l0,sp(-.004f))),wasm_f32x4_gt(rv,sp(.4f)))); if(wasm_v128_any_true(m)){ int M=wasm_i32x4_bitmask(m); f le[4],re[4]; wasm_v128_store(le,l); wasm_v128_store(re,rv); for(int n=0;n<4;n++) if(M>>n&1) flow(b+n,le[n],re[n],A,B,L,L0,Y,Yw,KN,D); }
  }
  for(;b<nb;b++){ int i=A[b]*3,j=B[b]*3; d dx=p[j]-p[i],dy=p[j+1]-p[i+1],dz=p[j+2]-p[i+2],l0=L[b],l=SQ(dx*dx+dy*dy+dz*dz+1e-12),il=1/l,rv=((v[j]-v[i])*dx+(v[j+1]-v[i+1])*dy+(v[j+2]-v[i+2])*dz)*il,y=Yw[b],k=K[b],cap=k*y*l0*.4,g=CD[b]*rv; if(g>cap)g=cap; if(g<-cap)g=-cap; d e=l-l0,q=(k*e+g)*il,fx=q*dx,fy=q*dy,fz=q*dz; int t=AX[b];
    if(t){ const d*E=X+t*3; d s=L0[b]*.28-(dx*E[0]+dy*E[1]+dz*E[2]); if(s>0){ d G=KB[b]*s; if(rv<0)G-=rv*260; fx-=E[0]*G; fy-=E[1]*G; fz-=E[2]*G; } }
    F[i]+=fx;F[i+1]+=fy;F[i+2]+=fz;F[j]-=fx;F[j+1]-=fy;F[j+2]-=fz; flow(b,l,rv,A,B,L,L0,Y,Yw,KN,D); }
  for(int k=0;k<nn;k++){ F[k*3]+=F4[k*4]; F[k*3+1]+=F4[k*4+1]; F[k*3+2]+=F4[k*4+2]; }
}
EX(move) d move(d*restrict p,d*restrict v,const d*restrict F,const d*restrict im,const f*restrict D,int n,d H){ d mx=0; for(int k=0;k<n;k++){ int i=k*3; d q=H*im[k],x=v[i]+F[i]*q,y=v[i+1]+F[i+1]*q,z=v[i+2]+F[i+2]*q,s=x*x+y*y+z*z; if(s>6400){ d c=80/SQ(s); x*=c;y*=c;z*=c; } v[i]=x;v[i+1]=y;v[i+2]=z; p[i]+=x*H;p[i+1]+=y*H;p[i+2]+=z*H; if(D[k]>mx)mx=D[k]; } return mx; }
// земля и коробки. C — по 20 чисел: x z c s hx hz y0 y1 vx vz m sx sz sd (sx,sz: −1, 0, 1). R: сила, узел, узел у земли
#define AB __builtin_fabs
static inline d mn(d a,d b){return a<b?a:b;} static inline d mxx(d a,d b){return a>b?a:b;}
EX(cont) void cont(const d*restrict p,const d*restrict v,d*restrict F,const d*restrict m,f*restrict sc,int nn,d H,d g0,d g1,d g2,d ox,d oz,d*restrict C,int nc,d*restrict R){
  for(int n=0;n<nn;n++){ int i=n*3; d X=p[i],Y=p[i+1],Z=p[i+2],mm=m[n]; F[i+1]-=mm*9.81; d g=g0+g1*X+g2*Z;
    if(Y<g+.015){ d pen=g+.015-Y,N=mxx(0,pen*2.2e5-v[i+1]*320); F[i+1]+=N; d vt=SQ(v[i]*v[i]+v[i+2]*v[i+2])+1e-6,T=mn(.55*N,vt*mm/H*.5); F[i]-=v[i]/vt*T; F[i+2]-=v[i+2]/vt*T; if(vt>3&&N>200){ R[2]=n; if(sc[n]<1)sc[n]+=T*vt*H*1.2e-4; } }
    for(int c=0;c<nc;c++){ d*o=C+c*20; d rx=X+ox-o[0],rz=Z+oz-o[1],lx=rx*o[2]-rz*o[3],lz=rx*o[3]+rz*o[2],hx=o[4],hz=o[5],sx=o[11],sz=o[12],ex=hx+.02-(sx?sx*lx:AB(lx)),ez=hz+.02-(sz?sz*lz:AB(lz)),ey=o[7]+.02-Y; int sd=o[13]!=0;
      if(ex<=0||ez<=0||ey<=0||Y<o[6]||(sd&&((sx&&ex>hx*2+(hx<.3?.6:.04))||(sz&&ez>hz*2+(hz<.3?.6:.04)))))continue;
      d vx=v[i]-o[8],vz=v[i+2]-o[9],nx=0,ny=0,nz=0,pe; if(ey<ex&&ey<ez&&ey<.12){ ny=1; pe=ey; } else if(sd&&(!sx)!=(!sz)?sx!=0:ex<ez){ d q=sx?sx:lx>0?1:lx<0?-1:0; nx=o[2]*q; nz=-o[3]*q; pe=ex; } else { d q=sz?sz:lz>0?1:lz<0?-1:0; nx=o[3]*q; nz=o[2]*q; pe=ez; }
      d vn=vx*nx+v[i+1]*ny+vz*nz,N=mxx(0,mn(pe*1.2e6*(vn>0?.10:1)-vn*500,sd?1.2e5:9e4)); F[i]+=nx*N; F[i+1]+=ny*N; F[i+2]+=nz*N; d tx=vx-vn*nx,ty=v[i+1]-vn*ny,tz=vz-vn*nz,tl=SQ(tx*tx+ty*ty+tz*tz)+1e-6,T=mn(.45*N,tl*mm/H*.4); F[i]-=tx/tl*T; F[i+1]-=ty/tl*T; F[i+2]-=tz/tl*T;
      if(sc[n]<1)sc[n]+=(T*tl+N*.4)*H*1.6e-4; if(N>R[0]){ R[0]=N; R[1]=n; } if(o[10]){ o[8]-=(nx*N-tx/tl*T)/o[10]*H; o[9]-=(nz*N-tz/tl*T)/o[10]*H; } } } }
// столб: r>.4 — толстый (дерево, бочка), иначе кузов наматывается слоями. Возвращает 1, если упёрлись
#define ID(i,j,k) (((k)*NY+(j))*NX+(i))
EX(pole) int pole(const d*restrict p,const d*restrict v,d*restrict F,const d*restrict m,f*restrict sc,int NX,int NY,int NZ,d H,d K,d Z0,d r,d y0,d y1,d vx0,d vz0,int z,d ox,d oz,d*restrict R){
  int NN=NX*NY*NZ,hit=0; if(r>.412){ for(int n=0;n<NN;n++){ int i=n*3; d dx=p[i]-K,dz=p[i+2]-Z0,d2=dx*dx+dz*dz; if(d2>r*r||p[i+1]>y1||p[i+1]<y0)continue; d e=SQ(d2)+1e-9,nx=dx/e,nz=dz/e,vn=(v[i]-vx0)*nx+(v[i+2]-vz0)*nz,N=mxx(0,mn((r-e)*1.4e6*(vn>0?.12:1)-vn*900,1.3e5)); F[i]+=nx*N; F[i+2]+=nz*N; F[i]-=(v[i]-vx0-vn*nx)*m[n]/H*.1; F[i+2]-=(v[i+2]-vz0-vn*nz)*m[n]/H*.1; if(N>R[0]){R[0]=N;R[1]=n;} } return 0; }
  for(int j=0;j<NY;j++)for(int a=0,A=z?NZ:NX;a<A;a++)for(int b=0,B=(z?NX:NZ)-1;b<B;b++){ int n0=z?ID(b,j,a):ID(a,j,b),n1=z?ID(b+1,j,a):ID(a,j,b+1),i=n0*3,k=n1*3; d ax=p[i],az=p[i+2],ex=p[k]-ax,ez=p[k+2]-az,dx=K-ax,dz=Z0-az,s0=dx*ox+dz*oz; if(s0>1.2||s0<-1.6)continue; d l=ex*ex+ez*ez+1e-9,t=(dx*ex+dz*ez)/l; if(t<-.02||t>1.02)continue; d L=SQ(l),nx=ez/L,nz=-ex/L; if(nx*ox+nz*oz<0){nx=-nx;nz=-nz;} d pen=r-(dx*nx+dz*nz); if(pen<=0||pen>1.3)continue; d u=1-t,y=p[i+1]*u+p[k+1]*t; if(y>y1||y<y0)continue;
    d vx=v[i]*u+v[k]*t-vx0,vy=v[i+1]*u+v[k+1]*t,vz=v[i+2]*u+v[k+2]*t-vz0,vn=vx*nx+vz*nz,N=mxx(0,mn(pen*1.4e6*(vn<0?.12:1)+vn*1500,1.3e5)),tx=vx-vn*nx,tz=vz-vn*nz,tl=SQ(tx*tx+vy*vy+tz*tz)+1e-6,T=mn(.4*N,tl*(m[n0]+m[n1])/H*.2)/tl,fx=-nx*N-tx*T,fy=-vy*T,fz=-nz*N-tz*T; F[i]+=fx*u;F[i+1]+=fy*u;F[i+2]+=fz*u;F[k]+=fx*t;F[k+1]+=fy*t;F[k+2]+=fz*t; hit=1; d w=(T*tl+N*.4)*H*1.6e-4; if(sc[n0]<1)sc[n0]+=w*u; if(sc[n1]<1)sc[n1]+=w*t; if(N>R[0]){R[0]=N;R[1]=n0;} }
  for(int n=0;n<NN;n++){ int i=n*3; d dx=p[i]-K,dz=p[i+2]-Z0,d2=dx*dx+dz*dz; if(d2>=r*r||p[i+1]>y1||p[i+1]<y0)continue; d e=SQ(d2)+1e-9,nx=dx/e,nz=dz/e; if(nx*ox+nz*oz>.3){nx=-ox;nz=-oz;} d vn=(v[i]-vx0)*nx+(v[i+2]-vz0)*nz,N=mxx(0,mn((r-e)*1.4e6*(vn>0?.12:1)-vn*900,1.1e5)); F[i]+=nx*N; F[i+2]+=nz*N; hit=1; }
  return hit; }
