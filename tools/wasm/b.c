// Балки мягкого тела: упругость, демпфер, текучесть с потерей устойчивости, запрет на перестановку слоёв
typedef double d; typedef float f; typedef unsigned short u16; typedef unsigned char u8;
#define SQ __builtin_sqrt
__attribute__((export_name("beams"))) void beams(d*restrict p,d*restrict v,d*restrict F,const u16*restrict A,const u16*restrict B,const f*restrict K,d*restrict L,const f*restrict L0,const f*restrict Y,f*restrict Yw,const f*restrict KN,const f*restrict CD,const u8*restrict AX,const f*restrict KB,f*restrict D,int nb,const d*restrict X){
  for(int b=0;b<nb;b++){ int i=A[b]*3,j=B[b]*3; d dx=p[j]-p[i],dy=p[j+1]-p[i+1],dz=p[j+2]-p[i+2],l0=L[b]; f lf=__builtin_sqrtf((f)(dx*dx+dy*dy+dz*dz)+1e-12f),ilf=1.f/lf; d l=lf,il=ilf,rv=((v[j]-v[i])*dx+(v[j+1]-v[i+1])*dy+(v[j+2]-v[i+2])*dz)*il,y=Yw[b],k=K[b],cap=k*y*l0*.4,g=CD[b]*rv; if(g>cap)g=cap; if(g<-cap)g=-cap; d e=l-l0,q=(k*e+g)*il,fx=q*dx,fy=q*dy,fz=q*dz; int t=AX[b]; d L00=L0[b];
    if(t){ const d*E=X+t*3; d s=L00*.28-(dx*E[0]+dy*E[1]+dz*E[2]); if(s>0){ d G=KB[b]*s; if(rv<0)G-=rv*260; fx-=E[0]*G; fy-=E[1]*G; fz-=E[2]*G; } }
    F[i]+=fx;F[i+1]+=fy;F[i+2]+=fz;F[j]-=fx;F[j+1]-=fy;F[j+2]-=fz;
    d yl=y*l0; if(e>yl||e<-yl){ d u=l/(e>0?1+y:1-y),lo=L00*.22,hi=L00*KN[b]; if(u<lo)u=lo; if(u>hi)u=hi; d dl=u-l0; if(dl<0)dl=-dl; L[b]=u; d c=1-u/L00,y0=Y[b]; if(c>0){ d w=c*9; if(w>1)w=1; Yw[b]=y0*(1-.45*w+(c>.5?(c-.5)*3.4:0)); } else { d w=-c*1.6; if(w>.6)w=.6; Yw[b]=y0*(1+w); } d a=dl/L00*.30,da=D[A[b]],db=D[B[b]]; D[A[b]]=da+a/(1+da*1.5); D[B[b]]=db+a/(1+db*1.5); }
    else if(e<-.004*l0&&rv>.4) L[b]=l0+e*.005; }
}
__attribute__((export_name("move"))) d move(d*restrict p,d*restrict v,const d*restrict F,const d*restrict im,const f*restrict D,int n,d H){ d mx=0; for(int k=0;k<n;k++){ int i=k*3; d q=H*im[k],x=v[i]+F[i]*q,y=v[i+1]+F[i+1]*q,z=v[i+2]+F[i+2]*q,s=x*x+y*y+z*z; if(s>6400){ d c=80/SQ(s); x*=c;y*=c;z*=c; } v[i]=x;v[i+1]=y;v[i+2]=z; p[i]+=x*H;p[i+1]+=y*H;p[i+2]+=z*H; if(D[k]>mx)mx=D[k]; } return mx; }
