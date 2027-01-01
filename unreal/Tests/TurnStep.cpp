// Разворот на месте, смена курса с торможением и переход через границу +/-180°.
#include "../Source/Posadka35/PosadkaPlant.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaLocomotion;
using namespace PosadkaRig;
using Library=PosadkaGait::Library;

template<class T> void Read(T& D,const std::filesystem::path& Name)
{
    std::ifstream In(Name,std::ios::binary);
    std::vector<unsigned char> B{std::istreambuf_iterator<char>(In),{}};
    assert(D.Load(B.data(),B.size()));
}

void Travel(int Hz,int Sign,int Route,const Library& G,const Model& M,bool Partner)
{
    State S;
    Feet Ground;
    Root R{0,0,0,170.*Sign};
    const float Dt=1.f/Hz;
    float MaxPelvis=0,MaxKnee=0,Separation=100,Behind=0,Clear=1,Bank=0;
    Vec Previous[3]{};
    int Visible=0;
    float V=0;
    for (int I=0;I<=3*Hz;++I)
    {
        const float T=I*Dt;
        // Торможение до нуля перед рывком назад. Угол ограничен как в Walker.
        const float Target=Route==0 ? 0.f:T<1 ? 200.f:T<2 ? -200.f:0.f;
        V+=std::clamp(Target-V,-1150.f*Dt,1150.f*Dt);
        if (Route==2) V=Target;
        const double Angle=170.*Sign;
        if (Route==0) R.Yaw=Angle+Sign*180*Smooth((T-.5f)/1.2f);
        else if (V<-5)
        {
            const double Remaining=Angle+Sign*180.-R.Yaw;
            R.Yaw+=std::clamp(Remaining*(1.-std::exp(-12.*Dt)),-420.*Dt,420.*Dt);
        }
        const double A=Angle*.017453292519943;
        R.X+=V*Dt*std::cos(A);
        R.Y+=V*Dt*std::sin(A);
        Root Engine=R;
        Engine.Yaw=std::remainder(R.Yaw,360.);
        S.Advance(Engine,Dt,false,0);
        assert(I==0 || !S.Cut);
        float B[324]{};
        PosadkaGait::UpperBody Body;
        S.Act(Body);
        Bank=std::max(Bank,std::abs(Body.Bank));
        G.Sample(T,S.Phase,S.Move*S.Amplitude,S.Run,0,0,2,B,&Body);
        PosadkaFooting::Align(M,B,0,0,0);
        Vec Probe[2]{};
        int Count=0;
        Ground.Apply(S,B,M,0,[&](Vec Point)
        {
            assert(Count<2);
            Probe[Count++]=Point;
            return Floor{};
        });
        const Vec Left=Get(B,15).Point(Ankle(0)),Right=Get(B,19).Point(Ankle(1));
        assert(Count==(S.Cut ? 0:2));
        if (Count)
        {
            assert(std::abs(Probe[0].X-Left.X)<.0002f && std::abs(Probe[1].X-Right.X)<.0002f);
            assert(std::abs(Probe[0].Z-Left.Z)<.0002f && std::abs(Probe[1].Z-Right.Z)<.0002f);
        }
        const Vec Now[]={Get(B,0).Point({0,.94f,0}),Get(B,14).Point({.095f,.5f,0}),Get(B,18).Point({-.095f,.5f,0})};
        for(int J:{0,1,2})
        {
            if(I)
            {
                const float Rate=std::sqrt((Previous[J]+Now[J]*(-1)).Size2())/Dt;
                if(J) MaxKnee=std::max(MaxKnee,Rate);
                else MaxPelvis=std::max(MaxPelvis,Rate);
            }
            Previous[J]=Now[J];
        }
        Separation=std::min(Separation,std::sqrt((Left+Right*(-1)).Size2()));
        Behind=std::max(Behind,std::abs(Left.Z-Right.Z));
        // Просвет между поперечными сечениями обуви на общей глубине и высоте.
        float LeftEdge[64][24],RightEdge[64][24];
        for(int Z=0;Z<64;++Z)for(int Y=0;Y<24;++Y){LeftEdge[Z][Y]=1;RightEdge[Z][Y]=-1;}
        for(const auto& Q:M.Parts[PosadkaRig::Body].Rest) if(Q.P.Y<.11f)
        {
            const Vec P=Bone(B,Q).Point(Q.P);
            int Z=std::clamp(int(32+40*P.Z),0,63);
            int Y=std::clamp(int(50*P.Y),0,23);
            if(Q.P.X>0) LeftEdge[Z][Y]=std::min(LeftEdge[Z][Y],P.X);
            else RightEdge[Z][Y]=std::max(RightEdge[Z][Y],P.X);
        }
        bool Conflict=false;
        for(int Z=0;Z<64;++Z)for(int Y=0;Y<24;++Y)
        {
            const float Space=LeftEdge[Z][Y]-RightEdge[Z][Y];
            Clear=std::min(Clear,Space);
            Conflict|=Space<0;
        }
        if(Conflict) ++Visible;
    }
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%.5f\n",
        int(Partner),Hz,Sign,Route,MaxPelvis,MaxKnee,100*Separation,100*Behind,100*Clear,Visible,Bank);
    assert(Visible==0 && Clear>.012f && Separation>.10f && MaxKnee<8);
    assert(Route==0 ? Bank==0.f:Bank>.03f);
    assert(S.Current==Mode::Rest && S.Move==0 && std::abs(S.Turn)<.001f && std::abs(S.Lean)<.001f);
}
}
int main(int argc,char** argv)
{
    assert(argc==3);
    Library G;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    std::puts("utug,hz,sign,case,pelvis_m_s,knee_m_s,ankle_cm,span_cm,shoe_gap_cm,overlap_frames,bank_rad");
    for(bool U:{false,true})
    {
        Model M;
        Read(M,std::filesystem::path(argv[1+U])/"runtime"/(U ? "utug.rig":"hero.rig"));
        for(int Hz:{30,60,120}) for(int Sign:{-1,1}) for(int Route:{0,1,2})
            Travel(Hz,Sign,Route,G,M,U);
    }
}
