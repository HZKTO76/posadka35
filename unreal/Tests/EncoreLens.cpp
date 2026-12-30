// Из unreal/: c++ -std=c++20 -O3 Tests/EncoreLens.cpp -o /tmp/EncoreLens
// /tmp/EncoreLens DATA UTUG > EncoreLens.csv  (каталоги над runtime/)
// Проекция относительно активной области 1920 / 2,39. Без трассировки
// перекрытий. Лицо P35H от подбородка, ободок и плюш по обе стороны,
// точка бубенца и запас на сдвиг по каждой оси до 1 см.
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaEncoreHead.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
using PosadkaRig::Vec;
using PosadkaFirst::Cross;
constexpr float Width=1920.f,Height=Width/2.39f,Far=1.e6f;

template<class T>
void Load(T& Out,const std::filesystem::path& File)
{
    std::ifstream F(File,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(F),{}};
    if (!F || Data.empty() || !Out.Load(Data.data(),Data.size())) throw std::runtime_error(File.string());
}

struct Lens
{
    Vec Eye,Fwd,X,Y;
    float Focal;
    explicit Lens(PosadkaFirst::Shot Shot)
    {
        const auto Point=[](PosadkaFirst::Point P){return Vec{float(P.X),float(P.Y),float(P.Z)};};
        Eye=Point(Shot.Eye);
        Fwd=(Point(Shot.Target)+Eye*(-1)).Unit();
        X=Cross({0,0,1},Fwd).Unit();
        Y=Cross(Fwd,X);
        Focal=float(.5*Width/std::tan(Shot.Fov*std::numbers::pi/360.));
    }
    float Margin(Vec World) const
    {
        const Vec D=World+Eye*(-1);
        if (!(D.Dot(Fwd)>0.f)) return -Far;
        const float Scale=Focal/D.Dot(Fwd);
        return std::min(Width*.5f-std::abs(D.Dot(X))*Scale,Height*.5f-std::abs(D.Dot(Y))*Scale);
    }
};

// Как в StartRecording: смещение от стула и разворот по местам актёров.
struct Mark
{
    Vec Root;
    float C,S;
    explicit Mark(bool Friend)
    {
        const auto M=PosadkaFirst::Stage(Friend);
        Root={M.X,M.Y,M.Z};
        C=std::cos(M.Yaw*.01745329252f);
        S=std::sin(M.Yaw*.01745329252f);
    }
    Vec World(Vec P) const { return Root+Vec{C*P.X-S*P.Y,S*P.X+C*P.Y,P.Z}; }
};

enum Feature { Author,Mate,Left,Right,Bell,Swing,Count };
struct Stat
{
    int Frames=0,Clipped=0;
    float Worst=Far;
    double At=0.;
    void Add(float Pixels,double Seconds)
    {
        ++Frames;
        Clipped+=Pixels<0;
        if (Pixels<Worst) {Worst=Pixels; At=Seconds;}
    }
};

std::array<float,Count> Frame(double T,PosadkaFirst::Shot Shot,const PosadkaGait::Library& Gait,
                              const PosadkaRig::Model (&Cast)[2],const PosadkaStory::Handset::Mesh& Crown,
                              PosadkaFace::Patch (&Cheeks)[2],PosadkaRig::Section (&Local)[2])
{
    std::array<float,Count> Result;
    Result.fill(Far);
    const int K=Shot.Cut;
    const Lens Camera(Shot);
    for (int Id=0;Id<2;++Id)
    {
        const bool Friend=Id==1;
        const bool Pair=K==2 || K==6;
        if (!Pair && (Friend ? K!=1 && K!=3 && K!=5 : K!=0 && K!=4)) continue;
        const Mark Actor(Friend);
        const auto Check=[&](Feature F,Vec P)
        {
            Result[F]=std::min(Result[F],Camera.Margin(Actor.World(P)));
        };
        float Bones[27*12]{};
        const float Closed=PosadkaEncore::Pose(Friend,float(T),Gait,Cast[Id],Bones);
        if (K==3)
        {
            const auto Chest=PosadkaFirst::Get(Bones,2);
            const Vec Centre{0,1.4246f,.1718f}; // UE {17.18,0,142.46}
            Check(Bell,Chest.Point(Centre).UE(100));
            for (float X:{-.01f,.01f}) for (float Y:{-.01f,.01f}) for (float Z:{-.01f,.01f})
                Check(Swing,Chest.Point(Centre+Vec{X,Y,Z}).UE(100));
            continue;
        }
        if (Friend && !Pair)
        {
            const auto Head=PosadkaFirst::Get(Bones,4);
            for (const auto& V:Crown.Vertices)
            {
                const auto& P=V.Position;
                if (P[2]<168.f) continue; // исключить вкладыши
                const Vec Rest=Vec{-P[1],P[2],P[0]}*.01f;
                Check(P[1]<0 ? Left:Right,Head.Point(Rest).UE(100));
            }
        }
        const auto& Face=Cast[Id].Parts[PosadkaRig::Face];
        const auto Voice=PosadkaFace::Recording(Friend,true,float(T));
        Cheeks[Id].Apply(Local[Id],Voice.Smile,Voice.Tension,Voice.Jaw,Voice.Round);
        const auto Skull=PosadkaFirst::Get(Bones,4);
        PosadkaRig::Skin(Local[Id],Bones,Voice.Lids(Closed),[&](size_t I,Vec P,Vec,Vec)
        {
            if (Face.Rest[I].P.Y<1.54f) return;
            Vec Delta{};
            PosadkaFace::Brow(Face.Rest[I],Delta,Voice.Brow,Friend);
            P=P+Skull.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
            Check(Friend ? Mate:Author,P);
        });
    }
    return Result;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    using std::filesystem::path;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Cast[2];
    Load(Gait,path(argv[1])/"runtime/hero.gait");
    Load(Cast[0],path(argv[1])/"runtime/hero.rig");
    Load(Cast[1],path(argv[2])/"runtime/utug.rig");
    if (!PosadkaUtug::IsWitness(Cast[1]) || !PosadkaPortrait::Fit(Cast[0]) ||
        !PosadkaScalp::Fit(Cast[0]) || !PosadkaOral::Fit(Cast[0],false) || !PosadkaOral::Fit(Cast[1],true)) return 3;
    const auto Crown=PosadkaEncore::Headwear();
    PosadkaFace::Patch Cheeks[2];
    PosadkaRig::Section Local[2]{Cast[0].Parts[PosadkaRig::Face],Cast[1].Parts[PosadkaRig::Face]};
    for (int I=0;I<2;++I) Cheeks[I].Prepare(Local[I],I);
    Stat Scores[3][7][Count]{};
    for (int I=0;I<16*120;++I)
    {
        const double T=I/120.;
        const auto Shot=PosadkaEncore::Camera(T);
        const auto Margins=Frame(T,Shot,Gait,Cast,Crown,Cheeks,Local);
        for (int R=0;R<3;++R) if (I%(4>>R)==0)
            for (int F=0;F<Count;++F) if (Margins[F]<Far)
                Scores[R][Shot.Cut][F].Add(Margins[F],T);
    }
    bool Ok=true;
    std::puts("hz,cut,subject,frames,margin_px,worst_second,clipped_frames");
    constexpr const char* Name[]={"tsarev_face","utyug_face","left_ear","right_ear","bell","bell_1cm"};
    for (int R=0;R<3;++R) for (int K=0;K<7;++K) for (int F=0;F<Count;++F)
    {
        const auto& S=Scores[R][K][F];
        const bool Pair=K==2 || K==6;
        const bool Portrait=K==1 || K==5;
        const bool Required=Pair ? F<=Mate : Portrait ? F>=Mate && F<=Right : K==3 ? F>=Bell:F==Author;
        if (Required) Ok&=S.Frames>0 && S.Worst>(K==3 ? 8.f:0.f);
        if (S.Frames) std::printf("%d,%d,%s,%d,%.2f,%.6f,%d\n",
            30<<R,K,Name[F],S.Frames,S.Worst,S.At,S.Clipped);
    }
    return Ok ? 0:1;
}
