// №21. Обе кисти Утюга относительно поперечной ручки P35M.
// Из unreal/: c++ -std=c++20 -O2 -UNDEBUG Tests/WardPush.cpp -o WardPush
// ./WardPush Content/PosadkaData Content/PosadkaData [OUT] > push.csv
#include "../Source/Posadka35/PosadkaWardPush.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cstdio>
#include "WardExport.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion::Gesture;
namespace fs=std::filesystem;
namespace Ward=PosadkaWard;
using Bones=std::array<float,27*12>;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}

std::array<float,2> Check(const Ward::Rescue& V,const Section& Hands,const Model& Actor,const PosadkaGait::Library& Gait,float& Error)
{
    Bones B{};
    const float Closed=Ward::Push(V,Gait,Actor,B.data());
    assert(Closed>=0.f && Closed<=1.00001f);
    for (float A:B) assert(std::isfinite(A));
    const auto Gap=[](Vec L,Vec R){return std::sqrt((L+R*(-1)).Size2());};
    for (const float Side:{-1.f,1.f})
    {
        const int I=Side>0 ? 5:9;
        const auto S=Get(B.data(),I).Point({Side*.1803f,1.383f,-.005f});
        const auto E=Get(B.data(),I+1).Point({Side*.1803f,1.093f,-.005f});
        const auto W=Get(B.data(),I+2).Point({Side*.1803f,.838f,-.005f});
        Error=std::max({Error,std::abs(Gap(S,E)-.29f),std::abs(Gap(E,W)-.255f)});
    }
    std::array<float,2> Pocket{100,100};
    Skin(Hands,B.data(),0.f,[&](size_t,Vec P,Vec,Vec)
    {
        const float X=std::abs(P.Y);
        const float Y=P.X+float(Ward::AtHead)+109.f;
        const float Z=P.Z-97.f;
        // У кольца на торце тоже есть толщина.
        const float Side=X-20.f,Top=std::sqrt(Y*Y+Z*Z)-2.37f;
        const float D=Side>0 && Top>0 ? std::hypot(Side,Top):std::max(Side,Top);
        Pocket[P.Y>0]=std::min(Pocket[P.Y>0],D);
    });
    return Pocket;
}

void CheckRun(int Rate,int Path,const Section& Hands,const Model& Actor,const PosadkaGait::Library& Gait)
{
    Ward::Rescue V;
    V.Begin();
    float Error=0,Min=100,Highest=-100,Release=0,Reply=0;
    for (int I=0;I<=7*Rate;++I)
    {
        const int At=Rate*(Path==2 ? 44:39)/10;
        const bool Respond=(Path==2 || Path==3);
        const int KnockAt=Rate*(Path==2 ? 16:23)/10;
        if (I) V.Advance(1./Rate,(I==KnockAt && Respond) || (Path && I==At),
            Path && I>=At && !(Path==3 && I>=Rate*46/10));
        assert(V.Pressure>=0. && V.Pressure<=1.);
        const auto D=Check(V,Hands,Actor,Gait,Error);
        Min=std::min({Min,D[0],D[1]});
        const bool Hurt=!V.Caught && V.T>=5.-1.e-6 && V.T<=6.86;
        const bool Tap=V.Knock && V.T-V.ReplyAt<.41;
        if (Hurt) Release=std::max(Release,D[0]);
        if (Tap) Reply=std::max(Reply,D[1]);
        Highest=std::max({Highest,Hurt ? -100.f:D[0],Tap ? -100.f:D[1]});
    }
    assert(V.Review() && V.Caught==(Path==1 || Path==2) && V.Knock==(Path>=2));
    std::printf("%d,%d,%d,%d,%d,%.7f,%.4f,%.4f,%.4f,%.4f\n",Rate,Path,V.Knock,V.Caught,7*Rate+1,
                Error,Min,Highest,Release,Reply);
    assert(Min>0.f && Highest<.08f);
    assert(Error<.00001f && (!V.Knock || Reply>.4f) && (V.Caught || Release>7.f));
}

void Export(const fs::path& File,const Model& Hero,const PosadkaGait::Library& Gait,float T,bool Held)
{
    Bones B{};
    Ward::Rescue Vw;
    Vw.Begin();
    for (int I=1;I<=std::lround(T*120);++I)
        Vw.Advance(1./120,I==192 || (Held && I==528),Held && I>=528);
    const auto Shot=Vw.Frame();
    std::ofstream Cam(File.string()+".csv");
    Cam<<"x,y,z,a,b,c,fov\n"<<Shot.X<<','<<Shot.Y<<','<<Shot.Z<<','<<Shot.A<<','<<Shot.B<<','<<Shot.C<<','<<Shot.Fov<<'\n';
    const auto Cue=Ward::Look(Vw);
    const auto Closed=Cue.Lids(Ward::Push(Vw,Gait,Hero,B.data()));
    WardSkin(File.string()+"-utug.bin",Hero,B,Cue,Closed,true);
}

}

int main(int argc,char** argv)
{
    if (argc<3 || argc>5) return 2;
    Model Hero;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Hero,fs::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(Hero) && PosadkaOral::Fit(Hero,true));
    if (argc==5)
    {
        Export(fs::path(argv[3])/"take",Hero,Gait,float(std::atof(argv[4])),true);
        return 0;
    }
    if (argc==4)
    {
        const fs::path Out(argv[3]);
        fs::create_directories(Out);
        Export(Out/"knock",Hero,Gait,1.15f,true);
        Export(Out/"speech",Hero,Gait,2.36f,true);
        Export(Out/"shock",Hero,Gait,3.56f,false);
        Export(Out/"rest",Hero,Gait,6.52f,true);
    }
    Section Hands;
    for (const auto& V:Hero.Parts[Body].Rest)
        for (int K=0;K<4;++K)
        {
            const int J=V.Joint[K];
            if (V.Weight[K] && ((J>=6 && J<=8) || (J>=10 && J<=12) || (J>=21 && J<=24)))
            {
                Hands.Rest.push_back(V);
                break;
            }
        }
    assert(Hands.Rest.size()>3000);
    std::puts("hz,path,knock,caught,frames,joint_error_m,min_clearance_cm,grip_max_cm,slip_max_cm,answer_max_cm");
    for (const int Rate:{30,60,120})
        for (int Path=0;Path<4;++Path) CheckRun(Rate,Path,Hands,Hero,Gait);
}
