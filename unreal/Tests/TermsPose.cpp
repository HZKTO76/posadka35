// №92. Запуск TermsPose <PosadkaData> <UtugBake> с моделями героев из игры.
#include "../Source/Posadka35/PosadkaTermsPose.h"
#include "../Source/Posadka35/PosadkaTermsProps.h"
#include "PosadkaCaptain.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <vector>

namespace
{
namespace X=PosadkaTerms;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
struct Point { double X,Y,Z; };
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};
Point World(const PosadkaFirst::Mark& M,Vec V)
{
    const auto P=V.UE(100);
    const double Z=M.Yaw*Pi/180.;
    return {M.X+P.X*std::cos(Z)-P.Y*std::sin(Z),M.Y+P.X*std::sin(Z)+P.Y*std::cos(Z),M.Z+P.Z};
}
}
// На стыке измеряем наибольшую дельту одного канала, а не изменение
// положения головы. Моргание и прищур проверяются также в комбинации.
float FaceDelta(const PosadkaFace::Cue& A,const PosadkaFace::Cue& B)
{
    using Cue=PosadkaFace::Cue;
    float Max=0;
    for (auto Field:{&Cue::Smile,&Cue::Tension,&Cue::Brow,&Cue::Squint,&Cue::Jaw,
                     &Cue::Round,&Cue::Glance,&Cue::Pitch,&Cue::Downturn})
        Max=std::max(Max,std::abs(A.*Field-B.*Field));
    return Max;
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[3];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    Load(Rig[2],argc==4 ? fs::path(argv[3]):fs::path(argv[1])/"runtime/hero.rig");
    if (argc==3) assert(PosadkaCaptain::Fit(Rig[2]));
    using namespace PosadkaReunion::Gesture;
    const auto Prop=X::Props::Pistol();
    assert(!Prop.Vertices.empty());
    Span Arms,Legs,Sole,Lids[3],Talk[3],Eye[3],Posture,Sedan,Rail,Palm,Slide,Speed,Join,Knee,Shoulder;
    Span RawCut,FaceStep[3];
    int Frames=0,Routes=0;
    for (int Hz:{30,60,120}) for (int Pick:{1,2})
    {
        // Оба порядка передачи ключей. Стартовый кадр в координатах кузова.
        PosadkaClash::Take Start;
        Start.Game.FirstUtug=Pick==1;Start.Game.Caught=Pick==2;
        Start.Game.Now=PosadkaBend::Phase::Done;
        Start.Clock=16.9;Start.T=1.8;Start.Grip=5.66;Start.Pull=9.6;
        Start.Live=true;
        PosadkaChapters::Reading Book;
        Book.Page=92;Book.Choice[91]=Pick==1 ? 3:1;Book.Answered=Pick==2;
        X::Take V;
        V.Begin(Start,Book);
        // Частота основного прогона на репликах ниже. Переход проверяем
        // без прореживания, с последним кадром автозака и первым после стыка.
        for (int J:{0,1})
        {
            auto Prior=PosadkaClash::Face(Start,J==1);
            RawCut.Add(FaceDelta(Prior,X::RoadFace(V,J)));
            auto State=V;
            for (;;)
            {
                const auto F=X::Face(State,J);
                assert(State.Speaker()==-1);
                assert(X::Face(State,2)==X::RoadFace(State,2));
                if (State.Clock==0.) assert(F==Prior);
                const float Delta=FaceDelta(Prior,F);
                FaceStep[Hz==30 ? 0:Hz==60 ? 1:2].Add(Delta);
                assert(Delta<5.f/Hz);
                if (State.Clock>=X::JoinSeconds)
                {
                    assert(F==X::RoadFace(State,J));
                    break;
                }
                Prior=F;
                State.Advance(1./Hz);
            }
        }
        Point Previous[3][7]{};
        int Last=-1;
        for (int Tick=0;Tick<48*Hz;++Tick)
        {
            const bool Action=V.Clock<=7.1 || (V.Pick==2 && V.T<=3.05);
            // Мелкий шаг на движении, в разговорах проверяем каждую реплику.
            const bool Sample=Hz==30 ? Tick%2==0 : Hz==120 ? Action || Tick%12==0:Tick%6==0;
            if (Sample)
            {
                const auto G=X::Grip(V);
                const double GY=G.Yaw*Pi/180.,GP=X::Tilt(V)*Pi/180.;
                for (int J=0;J<3;++J)
                {
                    const auto M=X::Where(V,J);
                    float B[27*12]{};
                    const auto F=X::Face(V,J);
                    if (V.Speaker()>=0 || V.Clock>=X::JoinSeconds)
                        assert(F==X::RoadFace(V,J));
                    const float Blink=X::Pose(V,J,Gait,Rig[J],B);
                    Lids[J].Add(Blink);
                    if (V.Speaker()==J) Talk[J].Add(F.Jaw);
                    Eye[J].Add(F.Glance);
                    ++Frames;
                    for(float Val:B) assert(std::isfinite(Val));
                    const auto Track=[&](int Id,Vec Bone)
                    {
                        const auto P=World(M,Bone);
                        auto& Q=Previous[J][Id];
                        if (Last>=0)
                        {
                            const double S=std::hypot(P.X-Q.X,P.Y-Q.Y,P.Z-Q.Z)*Hz/(Tick-Last);
                            Speed.Add(S);
                        }
                        Q=P;
                    };
                    Track(0,Get(B,4).Point({0,1.65f,.01f}));
                    for(int K:{5,9})
                    {
                        const float S=K==5 ? 1.f:-1.f;
                        const auto U=Get(B,K).Point({S*.1803f,1.383f,-.005f});
                        const auto E=Get(B,K+1).Point({S*.1803f,1.093f,-.005f});
                        const auto W=Get(B,K+2).Point({S*.1803f,.838f,-.005f});
                        Arms.Add(std::sqrt((U+E*(-1)).Size2())-.29);
                        Arms.Add(std::sqrt((W+E*(-1)).Size2())-.255);
                        const auto Hip=Get(B,K+8).Point({S*.095f,.94f,0});
                        const auto Cap=Get(B,K+9).Point({S*.095f,.5f,0});
                        const auto Ankle=Get(B,K+10).Point({S*.095f,.08f,0});
                        Legs.Add(std::sqrt((Hip+Cap*(-1)).Size2())-.44);
                        Legs.Add(std::sqrt((Ankle+Cap*(-1)).Size2())-.42);
                        const auto First=K==5 ? 1:4;
                        Track(First,E);Track(First+1,W);Track(First+2,Ankle);
                    }
                    if (!Tick && J!=2)
                    {
                        const auto Coach=PosadkaClash::Position(Start,PosadkaClash::Coach);
                        const auto Prior=PosadkaClash::Where(Start,J==1);
                        float Old[27*12]{};
                        const float WasBlink=PosadkaClash::Pose(Start,J==1,Gait,Rig[J],Old);
                        assert(F.Lids(Blink)==PosadkaClash::Face(Start,J==1).Lids(WasBlink));
                        assert(std::equal(Old+25*12,Old+27*12,B+25*12));
                        for(const auto& U:Rig[J].Parts[PosadkaRig::Body].Rest)
                        {
                            const auto Local=World(Prior,PosadkaRig::Bone(Old,U).Point(U.P));
                            const auto Was=PosadkaClash::On(Coach,{Local.X,Local.Y,Local.Z});
                            const auto Now=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                            Join.Add(std::hypot(Was.X-Now.X,Was.Y-Now.Y,Was.Z-Now.Z));
                        }
                    }
                    if (V.Pick==2 && V.T>3. && J==2) assert(F.Jaw<.05f);
                    if (Hz!=30 || Tick%6) continue;
                    Span Floor,Top,Off,CapGap,ArmGap,Upper;
                    for (int Part:{PosadkaRig::Body,PosadkaRig::Hair,PosadkaRig::Face})
                    for (const auto& U:Rig[J].Parts[Part].Rest)
                    {
                        const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                        const double Road=P.Y< -370. ? X::Props::Detail::Shoulder(P.X,P.Y):PosadkaClash::Road::Height(P.X,P.Y);
                        const double Gap=P.Z-Road;
                        const int K=U.Joint[0];
                        Floor.Add(Gap);Top.Add(Gap);
                        if(K==14 || K==18) CapGap.Add(Gap);
                        if(K==9) ArmGap.Add(Gap);
                        if (Gap>43. && Gap<86.) Rail.Add(P.Y+411.);
                        if (P.X>658. && Gap<141. && P.X<1135.) Sedan.Add(std::abs(P.Y+166.38)-104.);
                        if (J!=0 || V.Clock<4.75 || Part!=PosadkaRig::Body) continue;
                        if (K!=10 && K!=11 && K!=12 && K!=22 && K!=24) continue;
                        // Проекция обхвата в оси реквизита. Прямоугольные границы
                        // до скругления заведомо шире деревянных накладок.
                        const double DX=(P.X-G.X)*std::cos(GY)+(P.Y-G.Y)*std::sin(GY);
                        const double Y=(P.Y-G.Y)*std::cos(GY)-(P.X-G.X)*std::sin(GY);
                        const double X0=DX*std::cos(GP)+(P.Z-G.Z)*std::sin(GP);
                        const double Z=(P.Z-G.Z)*std::cos(GP)-DX*std::sin(GP);
                        Off.Add(std::max({std::abs(X0-.16*Z)-2.36,std::abs(Y)-1.82,std::abs(Z+1.1)-5.18}));
                        Upper.Add(std::max({std::abs(X0-5.85)-10.78,std::abs(Y)-1.51,std::abs(Z-5.73)-1.75}));
                    }
                    Sole.Add(Floor.Lo);
                    if (J==2 && V.Pick==2)
                    {
                        if (V.T>=2. && V.T<2.28) Knee.Add(CapGap.Lo);
                        if (V.T>2.33) Shoulder.Add(ArmGap.Lo);
                        if (V.T>=3.) Posture.Add(Top.Hi);
                    }
                    if (J==0 && V.Clock>=4.75) {Palm.Add(Off.Lo);Slide.Add(Upper.Lo);}
                }
                Last=Tick;
            }
            if(V.Now==X::Scene::End) break;
            V.Advance(1./Hz,V.Now==X::Scene::Choose && V.T>.36 ? V.Asked ? Pick:3:0,V.Now==X::Scene::Confirm && V.T>.45);
        }
        assert(V.Now==X::Scene::End && V.Pick==Pick && V.Asked);
        ++Routes;
    }
    assert(Arms.Within(-.00001,.00001) && Legs.Within(-.00001,.00001));
    assert(Sole.Within(-1.,.7) && Join.Within(0.,.002));
    assert(Sedan.Lo>15. && Rail.Lo>25.);
    assert(Posture.Within(48.,74.) && Knee.Within(-.1,.5) && Shoulder.Within(-.1,1.1));
    assert(Speed.Within(0.,620.));
    assert(Palm.Within(0.,.4) && Slide.Within(0.,.4));
    for (int J=0;J<3;++J)
    {
        assert(Lids[J].Within(0.,1.) && Lids[J].Hi>.95 && Lids[J].Lo<.1);
        assert(Talk[J].Within(0.,1.) && Talk[J].Hi>.55 && Talk[J].Lo<.12);
        assert(Eye[J].Within(-1.,1.) && Eye[J].Hi-Eye[J].Lo>.75);
    }
    assert(RawCut.Hi>.5);
    std::printf("Terms face raw cut %.5f, first frame identical, peak step at 30/60/120 Hz %.5f %.5f %.5f\n",
        RawCut.Hi,FaceStep[0].Hi,FaceStep[1].Hi,FaceStep[2].Hi);
    std::printf("TermsPose %d poses, %d runs at 30/60/120 Hz, cut %.5f mm, peak speed %.2f cm/s\n",
        Frames,Routes,10.*Join.Hi,Speed.Hi);
    std::printf("Grip %.2f..%.2f mm, upper %.2f..%.2f mm, road %.2f..%.2f mm, rail %.2f cm, sedan %.2f cm\n",
        10.*Palm.Lo,10.*Palm.Hi,10.*Slide.Lo,10.*Slide.Hi,10.*Sole.Lo,10.*Sole.Hi,Rail.Lo,Sedan.Lo);
}
