// Из unreal/. Без аргументов таблица проверки. --frame даёт вершины
// одной ночной выборки в см относительно рамы, без рендера Unreal.
#include "../Source/Posadka35/PosadkaSmokePlume.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaSmoke::Plume;
constexpr Point Eye{21660.,55030.,170.};

bool Same(Point A,Point B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z;
}
void Compare(const Field& A,const Field& B)
{
    assert(A.Lumens==B.Lumens);
    for (int I=0;I<Count;++I)
    {
        const auto& L=A.Sprites[I];
        const auto& R=B.Sprites[I];
        assert(Same(L.At,R.At) && Same(L.Across,R.Across) && Same(L.Along,R.Along));
        assert(L.Taper==R.Taper && L.Low==R.Low && L.High==R.High && L.Energy==R.Energy && L.Mask==R.Mask);
    }
}

void Inspect(const Field& F,bool Print=false)
{
    int Glow=0,Flame=0,Smoke=0,Sparks=0;
    assert(F.Lumens>1800. && F.Lumens<3450.);
    for (int I=0;I<Count;++I)
    {
        const auto& Q=F.Sprites[I];
        assert(Q.Energy>=1. && Q.Energy<=16000.);
        assert(Q.Across.Cross(Q.Along).Squared()>1.e-7);
        if (Q.Low.Opacity+Q.High.Opacity>.02)
        {
            if (!I) ++Glow;
            else if (I<=2*Jets) ++Flame;
            else if (I<=2*Jets+Puffs) ++Smoke;
            else ++Sparks;
        }
        for (int J=0;J<4;++J)
        {
            const auto V=Q.Corner(J);
            const auto& L=J>=2 ? Q.High:Q.Low;
            for (double K:{L.R,L.G,L.B,L.Opacity}) assert(K>=0. && K<=1.);
            assert(V.X>=-16.0001 && V.X<=320. && std::abs(V.Y)<270. && V.Z>-84. && V.Z<600.);
            if (!I) assert(V.X==-16. && std::abs(V.Y)<65. && V.Z>=-79. && V.Z<=78.);
            if (Print)
                std::printf("%d,%d,%.6f,%.6f,%.6f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.4f,%.4f,%.4f,%.6f\n",
                    I,J,V.X,V.Y,V.Z,int(Q.Mask),Q.Energy,L.R,L.G,L.B,L.Opacity,F.Lumens,
                    Origin.X,Origin.Y,Origin.Z,Yaw);
        }
    }
    assert(Glow==1 && Flame>=2 && Smoke>=2 && Sparks>=2);
}

void Run(int Hz,double Sun)
{
    const auto Local=Relative(Eye);
    assert(Local.X>300. && Local.X<310. && Local.Y>295. && Local.Y<305.);
    double Seconds=0.,Low=1.e5,High=0.,Prev=0.;
    int Matches=0;
    const float Step=1.f/Hz;
    for (int I=0;I<=Hz*15;++I)
    {
        const auto F=Sample(Seconds,Local,Sun);
        Inspect(F);
        if (I) assert(std::abs(Prev-F.Lumens)<13000.*Step);
        Low=std::min(Low,F.Lumens);
        High=std::max(High,F.Lumens);
        Prev=F.Lumens;
        if (!(I%(Hz/30)))
        {
            const int Anchor=I/(Hz/30);
            Compare(F,Sample(double(Anchor)*double(1.f/30),Local,Sun));
            ++Matches;
        }
        Seconds=Time(Seconds,Step);
    }
    assert(High-Low>600. && Matches==451);
    std::printf("%d,%.0f,%d,%d,%d,%d,%.3f,%.3f\n",Hz,Sun,Hz*15+1,Matches,Count*4,Count*2,Low,High);
}
}

int main(int argc,char** argv)
{
    if ((argc==2 || argc==6) && std::string_view(argv[1])=="--frame")
    {
        const double At=argc==6 ? std::atof(argv[2]):1.35;
        const Point Camera=argc==6 ? Point{std::atof(argv[3]),std::atof(argv[4]),std::atof(argv[5])}:Eye;
        if (!(At>=0. && At<36000.) || !(Relative(Camera).Squared()<4000.*4000.)) return 2;
        std::puts("quad,vertex,x_cm,y_cm,z_cm,mask,energy,r,g,b,opacity,lumens,wx_cm,wy_cm,wz_cm,yaw");
        Inspect(Sample(At,Relative(Camera),0.),true);
        return 0;
    }
    if (argc!=1) return 2;
    assert(Time(.5,-1.)==.5 && Time(.5,0.)==.5);
    assert(Time(.5,std::numeric_limits<double>::infinity())==.5);
    assert(Time(.5,std::numeric_limits<double>::quiet_NaN())==.5);
    // Несколько углов и кадр ровно на оси столба дыма.
    const auto Initial=Sample(1.35,Relative(Eye),0.);
    for (const auto& Q:Initial.Sprites) Inspect(Sample(1.35,Q.At,0.));
    Inspect(Sample(1.35,{0.,0.,1500.},0.));
    for (const auto& Q:Sample(.5,{5200.,0.,0.},0.).Sprites)
        assert(Q.Low.Opacity==0. && Q.High.Opacity==0.);
    std::puts("hz,sun_lux,frames,shared_samples,vertices,triangles,min_lm,max_lm");
    for (double Sun:{0.,65000.}) for (int Hz:{30,60,120}) Run(Hz,Sun);
}
