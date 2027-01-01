// №93. StairsCaptain <PosadkaData> > stairs-captain.csv.
// Контакт в рукояти и положение подошв по вершинам модели Вити.
#include "StairsSight.h"
#include "../Source/Posadka35/PosadkaCaptain.h"
#include "../Source/Posadka35/PosadkaTermsProps.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace O=PosadkaStairs::Officer;
namespace fs=std::filesystem;
using PosadkaReunion::Gesture::Get;
using PosadkaRig::Vec;
using PosadkaFirst::Point;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
constexpr double Rad=std::numbers::pi/180.;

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
double Distance(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);}
Point World(Vec V){return {391.-V.Z*100.,V.X*100.,V.Y*100.};}

struct Prop
{
    PosadkaFirst::Mark Origin;
    double C,S,P,Q;
    explicit Prop(const Take& V):Origin(O::Grip(V)),C(std::cos(Origin.Yaw*Rad)),
        S(std::sin(Origin.Yaw*Rad)),P(std::cos(O::Tilt(V)*Rad)),Q(std::sin(O::Tilt(V)*Rad)) {}
    Point Local(Point A) const
    {
        const double X=C*(A.X-Origin.X)+S*(A.Y-Origin.Y),Y=C*(A.Y-Origin.Y)-S*(A.X-Origin.X);
        const double Z=A.Z-Origin.Z;
        return {P*X+Q*Z,Y,P*Z-Q*X};
    }
    Point Trace(Point Start,double X) const
    {
        const double D=(X-Start.X)/(C*P);
        return {X,Start.Y+D*S*P,Start.Z+D*Q};
    }
};

struct Clip
{
    Span Arms,Legs,Sole,Speed,Hand,Slide,Lids,Left,Stance,CameraGap;
    Point Previous[8]{};
    void Inspect(const Take& V,const float* B,float Closed,int Hz,const std::vector<PosadkaRig::Vertex>& Skin)
    {
        const auto M=O::Where(V);
        assert(O::Armed(V) && M.X==391.f && M.Y==0.f && M.Z==0.f && M.Yaw==180.f);
        const auto F=O::Face(V);
        assert(F.Jaw>=0.f && F.Jaw<.14f && F.Round==0.f);
        const auto G=Prop(V);
        const auto A=O::Muzzle(V);
        assert(Distance(G.Local(A),{17.,0.,5.77})<.0001);
        if (V.T==4.6 || (V.T==6.2 && V.Pick!=2))
        {
            const auto Actor=PosadkaStairs::Where(V,V.T==6.2);
            assert(Distance(G.Trace(A,Actor.X),{Actor.X,Actor.Y,V.T==6.2 ? 120.:122.})<.09);
        }
        if (V.T==6.2 && V.Pick==2) assert(O::Tilt(V)<-24.f);
        if (V.T<2.9) assert((O::Tilt(V)<-55.f)==(V.Pick==1));
        if (V.T>=8.5) assert(O::Tilt(V)<-63.f);
        Lids.Add(Closed);
        const auto Track=[&](int Id,Point P)
        {
            if (V.T>0.) Speed.Add(Hz*Distance(P,Previous[Id]));
            Previous[Id]=P;
        };
        Track(0,A);
        Track(1,World(Get(B,4).Point({0,1.65f,.01f})));
        for (int K:{5,9})
        {
            const float S=K==5 ? 1.f:-1.f;
            const auto Shoulder=World(Get(B,K).Point({S*.1803f,1.383f,-.005f}));
            const auto Elbow=World(Get(B,K+1).Point({S*.1803f,1.093f,-.005f}));
            const auto Wrist=World(Get(B,K+2).Point({S*.1803f,.838f,-.005f}));
            const auto Hip=World(Get(B,K+8).Point({S*.095f,.94f,0}));
            const auto Knee=World(Get(B,K+9).Point({S*.095f,.5f,0}));
            const auto Ankle=World(Get(B,K+10).Point({S*.095f,.08f,0}));
            Arms.Add(Distance(Shoulder,Elbow)-29.);
            Arms.Add(Distance(Wrist,Elbow)-25.5);
            Legs.Add(Distance(Hip,Knee)-44.);
            Legs.Add(Distance(Ankle,Knee)-42.);
            Stance.Add(std::hypot(Ankle.X-391.,Ankle.Y-S*13.5));
            const int I=K==5 ? 2:5;
            Track(I,Elbow);Track(I+1,Wrist);Track(I+2,Ankle);
            if (K==5 && V.T<2.9) Left.Add(Wrist.Z);
        }
        Span Floor[2],Palm,Upper;
        for (const auto& U:Skin)
        {
            const auto P=World(PosadkaRig::Bone(B,U).Point(U.P));
            if (U.P.Y<.13f)
            {
                Floor[P.Y>0.].Add(P.Z);
                continue;
            }
            // Оболочки детали №92 до скругления. Допуск в сантиметрах.
            const auto L=G.Local(P);
            Palm.Add(std::max({std::abs(L.X-.16*L.Z)-2.36,std::abs(L.Y)-1.82,std::abs(L.Z+1.1)-5.18}));
            Upper.Add(std::max({std::abs(L.X-5.85)-10.78,std::abs(L.Y)-1.51,std::abs(L.Z-5.73)-1.75}));
        }
        Hand.Add(Palm.Lo);Slide.Add(Upper.Lo);
        for (const auto& Foot:Floor) Sole.Add(Foot.Lo);
    }

    void Report(int Pick,int Hz) const
    {
        std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.3f\n",Pick,Hz,9*Hz,
            Speed.Hi,10.*Sole.Lo,10.*Sole.Hi,10.*Hand.Lo,10.*Hand.Hi,10.*Slide.Lo,10.*Slide.Hi,
            Left.Hi,Lids.Hi,CameraGap.Lo);
        std::fflush(stdout);
        assert(Arms.Within(-.001,.001) && Legs.Within(-.001,.001));
        assert(Sole.Within(-.001,.6) && Stance.Within(0.,.001));
        assert(Lids.Within(0.,1.) && Lids.Hi>.95 && Lids.Lo<.1);
        assert(Speed.Within(0.,450.));
        assert((Left.Hi>115.)==(Pick==1));
        assert(CameraGap.Lo>20.);
        assert(Hand.Within(0.,.4) && Slide.Within(0.,.4));
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==2);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig,fs::path(argv[1])/"runtime/hero.rig");
    assert(PosadkaCaptain::Fit(Rig));
    assert(!PosadkaTerms::Props::Pistol().Vertices.empty());
    std::vector<PosadkaRig::Vertex> Skin;
    for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
    {
        const int K=U.Joint[0];
        if (U.P.Y<.13f || K==10 || K==11 || K==12 || K==22 || K==24) Skin.push_back(U);
    }
    std::puts("pick,hz,poses,peak_cm_s,sole_min_mm,sole_max_mm,grip_min_mm,grip_max_mm,slide_min_mm,slide_max_mm,left_cm,closed,camera_captain_cm");
    const StairsSight::Actor Captain(Rig);
    for (int Pick:{1,2,3}) for (int Hz:{30,60,120})
    {
        Take V;
        V.Pick=Pick;V.DealMade=true;
        V.Now=Phase::Answer;
        assert(!O::Armed(V) && O::Pose(V,Gait,Rig,nullptr)==0.f);
        V.Now=Phase::Stairs;
        Clip Report;
        float B[27*12]{};
        for (int I=0;I<Hz*9;++I)
        {
            V.T=double(I)/Hz;
            const float Closed=O::Pose(V,Gait,Rig,B);
            for (float Value:B) assert(std::isfinite(Value));
            Report.Inspect(V,B,Closed,Hz,Skin);
            Report.CameraGap.Add(Captain.Gap(B,O::Where(V),PosadkaStairs::Camera(V).Eye));
        }
        const auto End=O::Muzzle(V);
        float Hold[27*12]{};
        O::Pose(V,Gait,Rig,Hold);
        assert(O::Armed(V) && Distance(End,O::Muzzle(V))==0.);
        assert(std::equal(std::begin(B),std::end(B),std::begin(Hold)));
        assert(V.Advance(1./Hz,0,false,false) && !V.AtStairs() && !O::Armed(V));
        assert(V.Now==(Pick==1 ? Phase::Bog:Pick==2 ? Phase::Order:Phase::Tape));
        Report.Report(Pick,Hz);
    }
}
