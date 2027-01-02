// №60, оба рига P35H. Проверяем оси двух глаз на всём проходе,
// отдельно измеряем паузы после стука и контрольные точки с отказом.
// SuiteFocus DATA UTUG [--measure] печатает CSV для сравнения версий.
#include "StarletCast.h"
#include "SuiteReview.h"

namespace
{
using namespace PosadkaSuite;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Actor
{
    Vec Eyes[2],Sight[2],Head,Wrist;
    float Closed=0;
    Vec Mid() const {return (Eyes[0]+Eyes[1])*.5f;}
};

Actor Sample(const Take& V,bool Friend,const StarletReview::Cast& R)
{
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    Actor A;
    const auto F=Face(V,Friend);
    A.Closed=F.Lids(Pose(V,Friend,R.Gait,Rig,B.data()));
    assert(A.Closed>=0.f && A.Closed<=1.f && F.Squint>=0.f && F.Squint<=1.f);
    assert(F.Brow>=-1.f && F.Brow<=1.f && F.Tension>=0.f && F.Tension<=1.f);
    assert(!F.Jaw || Speaking(V,Friend));
    for (float X:B) assert(std::isfinite(X));
    const auto H=Get(B.data(),4);
    const Vec Offset{0,Where(V,Friend).Y,0};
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
    int Poses=0,Grips=0,Faces=0,Screens=0,Wake=0;
    float Partner=0,Following=0,Card=0,Phone=0,Hand=0;
    float HeadRate=0,EyeRate=0,WristRate=0,Twitch=0,Recognise=0,Closed=0,Idle=0;
    Actor Last[2]{};
    bool Room=false;

    void Visit(const Take& V,const StarletReview::Cast& R,int Hz)
    {
        const Actor Pair[]{Sample(V,false,R),Sample(V,true,R)};
        const auto In=[&](Phase P,double A,double B){return V.Now==P && V.T+1.e-6>=A && V.T+1.e-6<B;};
        for (bool Friend:{false,true})
        {
            const auto& A=Pair[Friend];
            const auto& Prev=Last[Friend];
            const bool SameSet=Poses && Room==V.InRoom();
            for (int I=0;I<2;++I)
            {
                const auto Error=[&](Vec Point){return Degrees(A.Sight[I],Point+A.Eyes[I]*(-1));};
                if (In(Phase::Entry,2.60,5.8) || In(Phase::Answer,2.16,3.86) ||
                    (V.Pick==1 && (In(Phase::Support,3.,6.82) || In(Phase::Review,.21,3.24))))
                {
                    Partner=std::max(Partner,Error(Pair[!Friend].Mid()));++Faces;
                }
                if (In(Phase::Card,.75,1.89) && Friend==V.Utug)
                {
                    Card=std::max(Card,Error(Pad(V,Friend)));++Grips;
                }
                if (V.InRoom() && V.Pick==2)
                {
                    const auto P=PhoneAt(Friend);
                    Phone=std::max(Phone,Error({float(P.X),float(P.Y),float(P.Z)}));++Screens;
                }
                if (V.Pick==1 && Friend)
                {
                    if (In(Phase::Support,1.25,2.40))
                    {
                        Following=std::max(Following,Error(Pair[0].Mid()));++Wake;
                    }
                    if (V.Now==Phase::Signal || In(Phase::Support,0.,.27))
                        Hand=std::max(Hand,Error(Pad(V,true)));
                }
                if (SameSet) EyeRate=std::max(EyeRate,Hz*Degrees(A.Sight[I],Prev.Sight[I]));
            }
            if (SameSet)
            {
                HeadRate=std::max(HeadRate,Hz*Degrees(A.Head,Prev.Head));
                if (In(Phase::Support,0.,.89) && Friend)
                    WristRate=std::max(WristRate,Hz*.01f*std::sqrt((A.Wrist+Prev.Wrist*(-1)).Size2()));
            }
            Last[Friend]=A;
            const auto F=Face(V,Friend);
            if (V.Pick==1 && !Friend)
            {
                if (In(Phase::Support,.11,.35)) Twitch=std::max(Twitch,-F.Brow);
                if (In(Phase::Support,1.,1.46)) Recognise=std::max(Recognise,F.Brow);
                if (In(Phase::Support,2.4,3.48)) Closed=std::max(Closed,A.Closed);
            }
            if (V.Ready()) Idle=std::max(Idle,F.Smile+F.Jaw+F.Tension+F.Downturn+F.Squint+std::abs(F.Brow));
        }
        Room=V.InRoom();
        Poses+=2;
    }
};
// При отказе Царёв не вздрагивает на отсутствующий стук. После
// загрузки принятого ответа воспоминание действует на реакцию, но
// не переносит первый звук или артикуляцию на начало дубля.
void Replies(const StarletReview::Cast& R,int Hz,int Plan)
{
    auto B=SuiteReview::Book(Plan);
    const auto Signal=SuiteReview::At(Plan,35.5).Suite;
    assert(Signal.Now==Phase::Signal && Signal.Tapping);
    Take V=Signal;
    V.Advance(1./Hz,2,false);
    assert(V.Now==Phase::Support && !V.Helped);
    Report Refused;
    Refused.Visit(Signal,R,Hz);
    while (!V.Ready())
    {
        Refused.Visit(V,R,Hz);
        if (V.Now==Phase::Support && V.T<1.64 && Plan==1)
            assert(Sleep(V,false)==1.f && Face(V,false).Tension<.21f);
        V.Advance(1./Hz,0,false);
    }
    assert(Refused.HeadRate<170.f && Refused.EyeRate<250.f);
    assert(Refused.Partner<4.5f && Refused.Phone<4.f);
    if (Plan!=1) return;
    const auto Accepted=SuiteReview::At(Plan,36.).Suite.Progress();
    Take Normal,Echo;
    B.DawnEcho=false;
    Normal.Begin(B,Accepted);
    B.DawnEcho=true;
    Echo.Begin(B,Accepted);
    assert(Normal.Now==Phase::Support && Normal.Helped && Echo.Helped);
    float Delta=0;
    for (int I=0;I<4*Hz;++I)
    {
        if (I*10<9*Hz) assert(!Face(Normal,true).Jaw && !Face(Echo,true).Jaw);
        Delta=std::max(Delta,Face(Echo,false).Brow-Face(Normal,false).Brow);
        Normal.Advance(1./Hz,0,false);
        Echo.Advance(1./Hz,0,false);
    }
    assert(Delta>.2f);
}

void Run(const StarletReview::Cast& R,int Hz,int Plan,bool Measure)
{
    Report D;
    auto N=SuiteReview::Start(Plan);
    auto& V=N.Suite;
    for (int I=0;I<SuiteReview::Length*120;I+=120/Hz)
    {
        D.Visit(V,R,Hz);
        SuiteReview::Next(N,Plan,I,Hz);
    }
    assert(V.Ready() && V.Pick==Plan && V.Helped && D.Grips && D.Faces);
    assert((D.Wake>0)==(Plan==1) && (D.Screens>0)==(Plan==2));
    std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Hz,Plan,D.Poses,D.Partner,D.Following,D.Card,D.Phone,D.Hand,D.HeadRate,D.EyeRate,
        D.WristRate,D.Twitch,D.Recognise,D.Closed,D.Idle);
    std::fflush(stdout);
    if (!Measure)
    {
        assert(!D.Idle && D.Partner<4.5f && D.Following<5.f && D.Card<1.f && D.Phone<4.f && D.Hand<1.5f);
        assert(D.HeadRate<170.f && D.EyeRate<250.f && D.WristRate<.24f);
        Replies(R,Hz,Plan);
        if (Plan==1) assert(D.Twitch>.35f && D.Recognise>.25f && D.Closed<.28f);
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,partner_deg,wake_deg,card_deg,phone_deg,hand_deg,head_deg_s,eyes_deg_s,knock_wrist_m_s,first_frown,second_brow,recognition_lids,idle");
    for (int Hz:{30,60,120}) for (int Plan:{1,2}) Run(R,Hz,Plan,argc==4);
}
