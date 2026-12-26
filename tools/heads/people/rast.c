#include <math.h>
#include <string.h>
// растеризация атрибутов в развёртку: uv в пикселях
void rast(const float*uv,const int*t,int nt,const float*a,int k,float*o,unsigned char*m,int W,int H){
 for(int i=0;i<nt;i++){const float*A=uv+2*(3*i),*B=A+2,*C=A+4;float x0=fminf(A[0],fminf(B[0],C[0]))-1,x1=fmaxf(A[0],fmaxf(B[0],C[0]))+1,y0=fminf(A[1],fminf(B[1],C[1]))-1,y1=fmaxf(A[1],fmaxf(B[1],C[1]))+1;
  float d=(B[0]-A[0])*(C[1]-A[1])-(C[0]-A[0])*(B[1]-A[1]);if(fabsf(d)<1e-9)continue;
  for(int y=(int)fmaxf(0,y0);y<=y1&&y<H;y++)for(int x=(int)fmaxf(0,x0);x<=x1&&x<W;x++){float px=x+.5f,py=y+.5f,u=((px-A[0])*(C[1]-A[1])-(C[0]-A[0])*(py-A[1]))/d,v=((B[0]-A[0])*(py-A[1])-(px-A[0])*(B[1]-A[1]))/d,w=1-u-v;float e=-.02f;
   if(u<e||v<e||w<e)continue;int p=y*W+x;m[p]=1;const float*a0=a+k*t[3*i],*a1=a+k*t[3*i+1],*a2=a+k*t[3*i+2];for(int q=0;q<k;q++)o[p*k+q]=w*a0[q]+u*a1[q]+v*a2[q];}}}
