// №52. Обе оптические оси, реакция слушателя и непрерывность крупных планов.
// AdvanceFocus DATA UTUG [--measure], по игровым P35H/P35G вне UE.
#include "StarletCast.h"
#include "AdvanceReview.h"

namespace
{
using namespace PosadkaAdvance;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;

struct Actor
{
    Vec Eyes[2],Sight[2],Head,Wrist;
    Vec Mid() const {return (Eyes[0]+Eyes[1])*.5f;}
};
Actor Sample(const Take& V,bool Friend,const StarletReview::Cast& R)
{
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const float Blink=Pose(V,Friend,R.Gait,Rig,B.data());
    const auto F=Face(V,Friend);
    assert(F.Lids(Blink)>=0.f && F.Lids(Blink)<=1.f);
    assert(!F.Jaw || V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
    for (float X:B) assert(std::isfinite(X));
    const auto H=Get(B.data(),4);
    const Vec Offset{0,Where(Friend).Y,0};
    Actor A;
    A.Head=H.Rotate({0,0,1}).UE();
    for (int I=0;I<2;++I)
    {
        const auto E=Get(B.data(),25+I);
        const auto C=Rig.Centers[I];
        assert((E.Point(C)+C*(-1)).Size2()<1.e-10f);
        A.Eyes[I]=H.Point(C).UE(100)+Offset;
        A.Sight[I]=H.Rotate(E.Rotate({0,0,1})).UE();
    }
    const float X=Friend ? .1803f:-.1803f;
    A.Wrist=Get(B.data(),Friend ? 7:11).Point({X,.838f,-.005f}).UE(100)+Offset;
    return A;
}

float Degrees(Vec A,Vec B)
{
    return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))*57.29578f;
}
struct Report
{
    int Poses=0,Meets=0,Touches=0,Tests=0,Slips=0,OnAir=0;
    float Partner=0,Item=0,Key=0,Receipt=0,Panel=0,HeadRate=0,EyeRate=0,HandRate=0;
    float Stress=0,Relief=0,Idle=0;
    Actor Last[2]{};
    void Visit(const Take& V,const StarletReview::Cast& R,int Hz)
    {
        const Actor Pair[]{Sample(V,false,R),Sample(V,true,R)};
        const auto In=[&](Phase P,double A,double B){return V.Now==P && V.T+1.e-6>=A && V.T+1.e-6<B;};
        // Участки полного контакта проверяем относительно фактического
        // положения собеседника и точек реквизита из AdvanceCast.
        const bool Meet=In(Phase::Entry,2.25,3.41) || In(Phase::Inspect,2.48,3.11) ||
            In(Phase::Answer,2.27,3.32) || In(Phase::Review,2.52,3.24) || In(Phase::Live,2.25,3.35);
        for (bool Friend:{false,true})
        {
            const auto& A=Pair[Friend];
            const auto& Prev=Last[Friend];
            for (int I=0;I<2;++I)
            {
                const auto Error=[&](Vec Point){return Degrees(A.Sight[I],Point+A.Eyes[I]*(-1));};
                if (Meet)
                {
                    Partner=std::max(Partner,Error(Pair[!Friend].Mid()));++Meets;
                }
                if (In(Phase::Inspect,.77,1.45))
                {
                    Item=std::max(Item,Error(V.Item==1 ? Vec{56,-32,105.5f}:Vec{53,32,99}));++Touches;
                }
                if (In(Phase::Trial,.68,.90))
                {
                    Key=std::max(Key,Error({49,0,101.5f}));++Tests;
                }
                if (In(Phase::Answer,4.54,5.25))
                {
                    const auto At=Place(V,Slip);
                    Receipt=std::max(Receipt,Error({float(At.X),float(At.Y),92.1f}));++Slips;
                }
                if (In(Phase::Live,.7,1.28))
                {
                    Panel=std::max(Panel,Error({72,0,99.07f}));++OnAir;
                }
                if (Poses) EyeRate=std::max(EyeRate,Hz*Degrees(A.Sight[I],Prev.Sight[I]));
            }
            if (Poses)
            {
                HeadRate=std::max(HeadRate,Hz*Degrees(A.Head,Prev.Head));
                HandRate=std::max(HandRate,Hz*.01f*std::sqrt((A.Wrist+Prev.Wrist*(-1)).Size2()));
            }
            Last[Friend]=A;
            const auto F=Face(V,Friend);
            if (Friend && In(Phase::Answer,1.98,2.02)) Stress=std::max(Stress,F.Tension);
            if (Friend && In(Phase::Live,2.53,3.22)) Relief=std::max(Relief,F.Smile);
            if (V.Ready()) Idle=std::max(Idle,F.Smile+F.Jaw+F.Tension+std::abs(F.Brow));
        }
        Poses+=2;
    }
};
void Run(const StarletReview::Cast& R,int Hz,int Pick,bool Measure)
{
    Report D;
    auto N=AdvanceReview::Start(Pick);
    auto& V=N.Fund;
    for (int I=0;I<AdvanceReview::Length*120;I+=120/Hz)
    {
        D.Visit(V,R,Hz);
        AdvanceReview::Next(N,Pick,I,Hz);
    }
    assert(V.Ready() && V.Pick==Pick);
    assert(D.Meets && D.Touches && bool(D.Slips)==(Pick!=3));
    assert(bool(D.Tests)==(Pick==3) && bool(D.OnAir)==(Pick==3));
    std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f\n",Hz,Pick,D.Poses,
        D.Partner,D.Item,D.Key,D.Receipt,D.Panel,D.HeadRate,D.EyeRate,D.HandRate,D.Stress,D.Relief,D.Idle);
    std::fflush(stdout);
    if (!Measure)
    {
        assert(!D.Idle);
        assert(D.Partner<3.5f && D.Item<.5f && D.Key<.5f && D.Receipt<.5f && D.Panel<.5f);
        assert(D.HeadRate<300.f && D.EyeRate<450.f && D.HandRate<1.5f);
        if (Pick==2) assert(D.Stress>.7f);
        if (Pick==3) assert(D.Relief>.25f && D.Relief<.65f);
    }
}

// Возврат из итогов, быстрый Tab у верстака и отмена настройки не дают
// времени скрыть скачок за монтажной склейкой.
void Revisit(const StarletReview::Cast& R,int Hz)
{
    auto N=AdvanceReview::At(3,36.);
    auto& V=N.Fund;
    Report D;
    const auto Step=[&](int Key=0,bool E=false,bool Tab=false)
    {
        D.Visit(V,R,Hz);
        V.Advance(1./Hz,Key,E,Tab);
    };
    assert(V.Ready());
    Step(1);
    assert(V.Now==Phase::Choose);
    Step(0,true);
    assert(V.Now==Phase::Bench);
    const int First=V.Item;
    Step(0,false,true);
    assert(V.Item!=First);
    Step(0,false,true);
    Step(1);
    Step(3);
    assert(V.Now==Phase::Tune);
    Step(0,false,true);
    assert(V.Now==Phase::Choose);
    Step(2);
    for (int I=0;I<10*Hz;++I) Step();
    assert(V.Ready() && V.Pick==2);
    assert(D.HeadRate<300.f && D.EyeRate<450.f && D.HandRate<1.5f);
    assert(D.Stress>.7f && !D.Idle);
}
}
int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,pick,poses,partner_deg,item_deg,key_deg,slip_deg,air_deg,head_deg_s,eye_deg_s,wrist_m_s,stress,relief,idle");
    for (int Hz:{30,60,120})
    {
        for (int Pick:{1,2,3}) Run(R,Hz,Pick,argc==4);
        if (argc==3) Revisit(R,Hz);
    }
}
