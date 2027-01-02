// №55. Обе оптические оси, реакция слушателя и непрерывность крупных планов.
// CourtesyFocus DATA UTUG [--measure], по игровым P35H/P35G вне UE.
#include "StarletCast.h"
#include "CourtesyReview.h"

namespace
{
using namespace PosadkaCourtesy;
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
    assert(!F.Smile && F.Downturn>=0.f && F.Downturn<=1.f && F.Tension>=0.f && F.Tension<=1.f);
    assert(!F.Jaw || V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
    for (float X:B) assert(std::isfinite(X));
    const auto H=Get(B.data(),4);
    const Vec Offset{0,Where(V,Friend).Y,0};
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
    int Poses=0,Meet=0,Floor=0,Reach=0;
    float Partner=0,Guard=0,Glove=0,HeadRate=0,EyeRate=0,HandRate=0;
    float Shock=0,React=0,Idle=0;
    Actor Last[2]{};
    void Visit(const Take& V,const StarletReview::Cast& R,int Hz)
    {
        const Actor Pair[]{Sample(V,false,R),Sample(V,true,R)};
        const auto In=[&](Phase P,double A,double B){return V.Now==P && V.T+1.e-6>=A && V.T+1.e-6<B;};
        for (bool Friend:{false,true})
        {
            const auto& A=Pair[Friend];
            const auto& Prev=Last[Friend];
            for (int I=0;I<2;++I)
            {
                const auto Error=[&](Vec Point){return Degrees(A.Sight[I],Point+A.Eyes[I]*(-1));};
                if (In(Phase::Entry,3.28,3.9) || In(Phase::Leave,4.35,5.6) || In(Phase::Help,3.81,4.17))
                {
                    Partner=std::max(Partner,Error(Pair[!Friend].Mid()));++Meet;
                }
                if (In(Phase::Listen,.25,3.2))
                {
                    const auto E=Camera(V).Eye;
                    Guard=std::max(Guard,Error({float(E.X),float(E.Y),float(E.Z)}));++Floor;
                }
                if (V.Now==Phase::Grip && V.T>=.8)
                {
                    const auto W=Hand::Place(V);
                    Glove=std::max(Glove,Error({float(W.X+11.),float(W.Y+2.),float(W.Z+5.)}));++Reach;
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
            if (Friend && In(Phase::Blackout,.60,1.2)) Shock=std::max(Shock,F.Squint);
            if (Friend && (In(Phase::Help,3.3,3.9) || In(Phase::Leave,4.8,5.9)))
                React=std::max(React,F.Tension);
            if (V.Ready()) Idle=std::max(Idle,F.Smile+F.Jaw+F.Tension+F.Downturn+F.Squint+std::abs(F.Brow));
        }
        Poses+=2;
    }
};
void Run(const StarletReview::Cast& R,int Hz,int Plan,bool Measure)
{
    Report D;
    auto N=CourtesyReview::Start(Plan);
    auto& V=N.Courtesy;
    for (int I=0;I<CourtesyReview::Length*120;I+=120/Hz)
    {
        D.Visit(V,R,Hz);
        CourtesyReview::Next(N,Plan,I,Hz);
    }
    assert(V.Ready() && V.Pick==CourtesyReview::Choice(Plan));
    assert(D.Meet && D.Floor && (D.Reach>0)==(V.Pick==1));
    std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f\n",Hz,Plan,D.Poses,
        D.Partner,D.Guard,D.Glove,D.HeadRate,D.EyeRate,D.HandRate,D.Shock,D.React,D.Idle);
    std::fflush(stdout);
    if (!Measure)
    {
        assert(!D.Idle && D.React>.42f && D.Shock>.78f);
        assert(D.Partner<4.5f && D.Guard<1.f && D.Glove<2.f);
        assert(D.HeadRate<300.f && D.EyeRate<500.f && D.HandRate<1.1f);
    }
}

// Мгновенная отмена во время вылета руки. Выбор идти дальше или вновь
// тянуться к сторожу не должен давать скачок даже при автоматической помощи.
void Reconsider(const StarletReview::Cast& R,int Hz)
{
    for (int Misses:{0,2}) for (int Pick:{1,2})
        for (int Tick:{0,1,Hz/4,Hz/2,Hz*4/5,Hz})
        {
            Take V;
            V.Now=Phase::Grip;V.Pick=1;V.Misses=Misses;
            V.T=double(Tick)/Hz;V.Clock=19.+V.T;
            Report D;
            D.Visit(V,R,Hz);
            V.Advance(1./Hz,0,false,true);
            assert(V.Now==Phase::Choose);
            D.Visit(V,R,Hz);
            V.Advance(1./Hz,Pick,false);
            D.Visit(V,R,Hz);
            V.Advance(1./Hz,0,Pick==1 && Misses==2);
            assert(V.Now==(Pick==2 ? Phase::Leave:Misses==2 ? Phase::Help:Phase::Grip));
            for (int I=0;I<Hz;++I)
            {
                D.Visit(V,R,Hz);
                V.Advance(1./Hz,0,false);
            }
            assert(D.HeadRate<170.f && D.EyeRate<270.f && D.HandRate<1.4f);
        }
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,partner_deg,guard_deg,glove_deg,head_deg_s,eye_deg_s,wrist_m_s,shock,reaction,idle");
    for (int Hz:{30,60,120})
    {
        for (int Plan:{1,2,3,4}) Run(R,Hz,Plan,argc==4);
        if (argc==3) Reconsider(R,Hz);
    }
}
