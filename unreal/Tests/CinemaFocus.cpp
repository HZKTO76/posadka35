// №64. Направления обоих глаз, скорость на стыках фаз и опора рук по P35H.
// CinemaFocus DATA UTUG [--measure]. Для сравнения --measure не проверяет
// новые пределы, но сохраняет проверку рига, ролей и состояния журнала.
#include "StarletCast.h"
#include "CinemaReview.h"

namespace
{
using namespace PosadkaCinema;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;

struct Actor
{
    Vec Eyes[2],Sight[2],Head,Pad[2];
    PosadkaFace::Cue Cue;
    Vec Mid() const {return (Eyes[0]+Eyes[1])*.5f;}
};

Actor Sample(const Take& V,bool Friend,const StarletReview::Cast& R)
{
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    Actor A;
    A.Cue=Face(V,Friend);
    const auto& F=A.Cue;
    const float Lids=F.Lids(Pose(V,Friend,R.Gait,Rig,B.data()));
    assert(Lids>=0.f && Lids<=1.f && F.Squint>=0.f && F.Squint<=1.f);
    assert(F.Brow>=-1.f && F.Brow<=1.f && F.Tension>=0.f && F.Tension<=1.f);
    assert(!F.Jaw || Acting::Speaking(V,Friend));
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
        // Нижняя точка среднего пальца по сетке в системе пясти.
        const Vec Wrist{I ? .1803f:-.1803f,.838f,-.005f};
        const Vec Tip=I ? Vec{-.0408f,-.20363f,.0045f}:Vec{.04092f,-.20325f,.0045f};
        A.Pad[I]=Get(B.data(),I ? 7:11).Point(Wrist+Tip).UE(100)+Offset;
    }
    return A;
}

float Degrees(Vec A,Vec B)
{
    return std::atan2(std::sqrt(PosadkaReunion::Gesture::Cross(A,B).Size2()),A.Dot(B))*57.29578f;
}

struct Report
{
    int Count=0,Look=0,Read=0,Touch=0,Watch=0,Plays=0,Answered=0;
    float Partner=0,Disc=0,Stamp=0,Lever=0,Projection=0;
    float HeadRate=0,EyeRate=0,Support=0,Press=0,Response=0,Idle=0;
    Actor Last[2]{};

    void Visit(const Take& V,const StarletReview::Cast& R,int Hz)
    {
        const Actor Pair[]{Sample(V,false,R),Sample(V,true,R)};
        const auto In=[&](Phase P,double A,double B){return V.Now==P && V.T+1.e-6>=A && V.T+1.e-6<B;};
        for (bool Friend:{false,true})
        {
            const auto& A=Pair[Friend];
            const auto& Prev=Last[Friend];
            const auto K=LeverPosition(V,Friend);
            for (int I=0;I<2;++I)
            {
                const auto Error=[&](Vec Point){return Degrees(A.Sight[I],Point+A.Eyes[I]*(-1));};
                if (In(Phase::Entry,1.30,1.54) || (In(Phase::Found,1.94,3.36) && !V.Friend)
                    || In(Phase::Export,1.40,1.53) || In(Phase::Export,5.90,6.1))
                {
                    Partner=std::max(Partner,Error(Pair[!Friend].Mid()));++Look;
                }
                if (In(Phase::Entry,3.70,4.25))
                {
                    Disc=std::max(Disc,Error({54,-66,77}));++Read;
                }
                if (V.Friend && In(Phase::Found,2.65,3.88))
                {
                    Stamp=std::max(Stamp,Error({55,65,75}));++Watch;
                }
                if (V.Now==Phase::Play && Friend==V.Friend && std::abs(V.T-V.Beat())<.219)
                {
                    Lever=std::max(Lever,Error(K));++Touch;
                    Press=std::max(Press,std::sqrt((A.Pad[Friend]+K*(-1)).Size2()));
                }
                if (In(Phase::Play,.92,4.47) && Friend!=V.Friend)
                {
                    const auto P=V.Friend ? Emblem(V):Place(V,Packet);
                    Projection=std::max(Projection,Error({float(P.X),float(P.Y),float(P.Z)}));++Plays;
                }
                if (Count) EyeRate=std::max(EyeRate,Hz*Degrees(A.Sight[I],Prev.Sight[I]));
            }
            if (Count) HeadRate=std::max(HeadRate,Hz*Degrees(A.Head,Prev.Head));
            const Vec Rest=A.Pad[!Friend];
            Support=std::max(Support,std::hypot(std::max(0.f,38.f-Rest.X),Rest.Z-74.f));
            const auto& F=A.Cue;
            if (V.Now==Phase::Found && V.Friend && !Friend && V.T>=.35 && V.T<=.8)
            {
                ++Answered;Response=std::max(Response,F.Brow);
            }
            if (V.Ready()) Idle=std::max(Idle,F.Smile+F.Jaw+F.Tension+F.Downturn+F.Squint+std::abs(F.Brow));
            Last[Friend]=A;
        }
        Count+=2;
    }

    static Vec LeverPosition(const Take& V,bool Friend)
    {
        const auto L=PosadkaCinema::Lever(V,Friend);
        return {float(L.X),float(L.Y),float(L.Z+2.8)};
    }
};

// Промах, загрузка в пульт и повтор с подсказкой. До нажатия ползунок
// остаётся на месте. Не переносим выражение неудачи в следующий дубль.
void Retry(const StarletReview::Cast& R,int Hz,bool Friend)
{
    auto B=CinemaReview::Book(3);
    Take V;
    V.Begin(B,{},Friend);
    while (V.Now==Phase::Entry) V.Advance(1./Hz,0,false);
    assert(V.Now==Phase::Desk && V.Friend==Friend);
    for (bool Assist:{false,true})
    {
        Report D;
        D.Visit(V,R,Hz);
        V.Advance(1./Hz,Assist ? 1:0,!Assist);
        assert(V.Now==Phase::Play && V.Assist==Assist);
        while (V.Now==Phase::Play)
        {
            D.Visit(V,R,Hz);
            if (!Assist) assert(!V.Hit && Level(V,Friend)==0.);
            V.Advance(1./Hz,0,false);
        }
        assert(V.Now==(Assist ? Phase::Found:Phase::Miss));
        float Doubt=0;
        while (V.Now!=Phase::Desk)
        {
            D.Visit(V,R,Hz);
            Doubt=std::max(Doubt,Face(V,!Friend).Downturn);
            V.Advance(1./Hz,0,false);
        }
        D.Visit(V,R,Hz);
        assert(D.Touch && D.Press<.01f && D.Support<.1f);
        assert(D.HeadRate<190.f && D.EyeRate<270.f);
        assert(Face(V,Friend).Downturn==0.f && Face(V,!Friend).Downturn==0.f);
        if (!Assist)
        {
            assert(Doubt>.30f && V.Missed==V.Bit() && !V.Seen);
            const auto Point=V.Progress();
            V.Begin(B,Point,!Friend);
            assert(V.Now==Phase::Desk && V.Friend==Friend && V.Progress()==Point);
        }
        else assert(V.Seen==V.Bit() && !V.Clean && !V.Missed);
    }
}

void Run(const StarletReview::Cast& R,int Hz,int Plan,bool Measure)
{
    Report D;
    auto N=CinemaReview::Start(Plan);
    auto& V=N.Cinema;
    for (int I=0;I<CinemaReview::Length*120;I+=120/Hz)
    {
        D.Visit(V,R,Hz);
        CinemaReview::Next(N,Plan,I,Hz);
    }
    assert(V.Ready() && V.Pick==Plan && V.Seen==3);
    assert(D.Look && D.Read && D.Watch && D.Touch && D.Plays && D.Answered);
    std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.4f,%.4f,%.3f,%.3f\n",
        Hz,Plan,D.Count,D.Partner,D.Disc,D.Stamp,D.Lever,D.Projection,D.HeadRate,D.EyeRate,
        D.Support,D.Press,D.Response,D.Idle);
    std::fflush(stdout);
    if (!Measure)
    {
        assert(!D.Idle && D.Partner<5.f && D.Disc<2.f && D.Stamp<2.f);
        assert(D.Lever<2.f && D.Projection<1.f && D.HeadRate<190.f && D.EyeRate<270.f);
        assert(D.Support<.1f && D.Press<.01f && D.Response>.18f);
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,partner_deg,disc_deg,stamp_deg,lever_deg,projection_deg,head_deg_s,eyes_deg_s,rest_cm,press_cm,listener_brow,idle");
    for (int Hz:{30,60,120})
    {
        for (int Plan:{3,1,2}) Run(R,Hz,Plan,argc==4);
        if (argc==3) for (bool Friend:{false,true}) Retry(R,Hz,Friend);
    }
}
