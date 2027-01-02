// №51. Повороты и взгляд на игровых ригах P35H, включая стыки при вводе.
// StudioFocus DATA UTUG [--measure] вне UE. Оба каталога содержат runtime/.
#include "StarletCast.h"
#include "../Source/Posadka35/PosadkaStudioProps.h"

namespace
{
using namespace PosadkaStudio;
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
    int Poses=0,Contacts=0,Pads=0,Calls=0,Credits=0;
    float Partner=0,Handle=0,Phone=0,Sheet=0,HeadSpeed=0,EyeSpeed=0,WristSpeed=0;
    Actor Last[2]{};
    void Visit(const Take& V,const StarletReview::Cast& R,int Hz)
    {
        const Actor Pair[]{Sample(V,false,R),Sample(V,true,R)};
        const auto In=[&](Phase P,double A,double B){return V.Now==P && V.T+1.e-6>=A && V.T+1.e-6<B;};
        // Цели измеряем по реальным глазам собеседника и координатам
        // реквизита. Интервалы оставляют время на перевод взгляда.
        const bool Meet=In(Phase::Entry,1.,3.4) || In(Phase::Listen,2.76,3.15) ||
            In(Phase::Mix,2.21,3.55) || In(Phase::Mix,6.89,7.15) ||
            In(Phase::Answer,.91,3.48) || In(Phase::Review,2.5,3.25);
        for (bool Friend:{false,true})
        {
            const auto& A=Pair[Friend];
            const auto& L=Last[Friend];
            for (int I=0;I<2;++I)
            {
                const auto Error=[&](Vec Point){return Degrees(A.Sight[I],Point+A.Eyes[I]*(-1));};
                if (Meet)
                {
                    Partner=std::max(Partner,Error(Pair[!Friend].Mid()));++Contacts;
                }
                if (In(Phase::Listen,.71,1.46) || In(Phase::Mix,.71,1.17))
                {
                    const bool Channel=V.Now==Phase::Mix ? Friend:V.Friend;
                    const auto Q=Place(V,Channel ? Right:Left);
                    Handle=std::max(Handle,Error({float(Q.X),float(Q.Y),float(Q.Z)+2.8f}));++Pads;
                }
                if (In(Phase::Mix,4.9,5.96))
                {
                    Phone=std::max(Phone,Error({77,0,101.6f}));++Calls;
                }
                if (V.Now==Phase::Choose)
                {
                    const auto Q=Place(V,Card);
                    Sheet=std::max(Sheet,Error({float(Q.X),float(Q.Y),float(Q.Z)+.16f}));++Credits;
                }
                if (Poses) EyeSpeed=std::max(EyeSpeed,Hz*Degrees(A.Sight[I],L.Sight[I]));
            }
            if (Poses)
            {
                HeadSpeed=std::max(HeadSpeed,Hz*Degrees(A.Head,L.Head));
                WristSpeed=std::max(WristSpeed,Hz*.01f*std::sqrt((A.Wrist+L.Wrist*(-1)).Size2()));
            }
            Last[Friend]=A;
        }
        Poses+=2;
    }
};

void Run(const StarletReview::Cast& R,int Hz,int Pick,bool Measure)
{
    Report D;
    Take V;
    V.Coin=V.Friend=Pick!=2;
    V.Deal=Pick==3 ? 2:1;
    V.Cut(Phase::Entry);
    bool Missed=false,Back=false,Repeat=false,Change=false;
    for (int I=0;I<92*Hz;++I)
    {
        D.Visit(V,R,Hz);
        // После фразы «Дальше пой один» ладонь уходит к себе.
        // В остальных вариантах Утюг всё ещё тянется к пульту.
        if (!Measure && V.Now==Phase::Review && V.T>=3.24 && V.T<3.33)
            assert(V.Pick==2 ? D.Last[1].Wrist.X<18.f:D.Last[1].Wrist.X>26.f);
        if (Change && V.Ready() && V.Pick==Pick && V.T>4.18) break;
        int Key=0;
        bool E=false,Tab=false;
        if (V.Now==Phase::Desk)
        {
            if (V.Heard==3) Key=Back ? 2:1;
            else E=true;
        }
        if (V.Now==Phase::Listen && V.T==0.) Tab=true;
        if (V.Now==Phase::Cue) E=Missed ? V.T>=1.94:Pick==1 || (Pick==2 && V.T>=1.12);
        if (V.Now==Phase::Miss)
        {
            Missed=true;
            if (V.T==0.) Key=Pick==3 ? 2:1;
        }
        if (V.Now==Phase::Choose)
        {
            if (!Repeat) {E=true;Repeat=true;}
            else if (!Back) {Tab=true;Back=true;}
            else Key=Change ? Pick:2;
        }
        if (V.Now==Phase::Review && !Change && V.T>=2.52)
        {
            Key=1;Change=true;
        }
        V.Advance(1./Hz,Key,E,Tab);
    }
    assert(Change && V.Ready() && V.Pick==Pick && Back && Repeat && Missed);
    assert(D.Contacts && D.Pads && D.Calls && D.Credits);
    std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.3f\n",Hz,Pick,D.Poses,
        D.Partner,D.Handle,D.Phone,D.Sheet,D.HeadSpeed,D.EyeSpeed,D.WristSpeed);
    std::fflush(stdout);
    if (!Measure)
    {
        assert(D.Partner<3.5f && D.Handle<.5f && D.Phone<.5f && D.Sheet<.5f);
        assert(D.HeadSpeed<300.f && D.EyeSpeed<450.f && D.WristSpeed<1.f);
    }
}

// Повтор в первый же кадр после Tab. В первом случае сразу же
// слушаем второй канал, во втором ошибаемся с вводом и слышим Викторию.
void BackToDesk(const StarletReview::Cast& R,int Hz,bool Miss)
{
    Report D;
    Take V;
    V.Heard=3;V.Mixed=true;V.Clock=31.;
    V.Cut(Phase::Choose);
    const auto Step=[&](int Key,bool E,bool Tab)
    {
        D.Visit(V,R,Hz);
        V.Advance(1./Hz,Key,E,Tab);
    };
    Step(0,false,true);
    assert(V.Now==Phase::Desk && V.Friend);
    Step(Miss ? 1:0,!Miss,false);
    if (Miss) Step(0,true,false);
    assert(V.Now==(Miss ? Phase::Miss:Phase::Listen));
    for (int I=0;I<Hz;++I) Step(0,false,false);
    assert(D.HeadSpeed<300.f && D.EyeSpeed<450.f && D.WristSpeed<1.f);
}
}
int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,pick,poses,partner_deg,pad_deg,phone_deg,card_deg,head_deg_s,eye_deg_s,wrist_m_s");
    for (int Hz:{30,60,120})
    {
        for (int I:{1,2,3}) Run(R,Hz,I,argc==4);
        if (argc==3) for (bool Miss:{false,true}) BackToDesk(R,Hz,Miss);
    }
}
