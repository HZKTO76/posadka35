// №48. Оба глаза следят за рукой партнёра и возвращаются к его лицу.
// OpenAirFocus DATA UTUG [--measure] на игровых P35H, вне UE.
#include "StarletCast.h"
#include "OpenAirReview.h"

namespace
{
using namespace PosadkaOpenAir;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Actor
{
    Vec Eye[2],Sight[2],Head,Wrist,Palm;
    float Opening;
    Vec Mid() const {return (Eye[0]+Eye[1])*.5f;}
};
float Degrees(Vec A,Vec B){return 57.29578f*std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f));}
Actor Read(const Take& V,bool Friend,const StarletReview::Cast& R)
{
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const float Blink=Pose(V,Friend,R.Gait,Rig,B.data());
    const auto F=Face(V,Friend);
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1 && (!F.Jaw || V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev)));
    const Vec Offset{0,Where(Friend).Y,0};
    Actor Q;
    const auto H=Get(B.data(),4);
    Q.Head=H.Rotate({0,0,1}).UE();
    for (int I=0;I<2;++I)
    {
        const auto Eye=Get(B.data(),25+I);
        const auto C=Rig.Centers[I];
        assert((Eye.Point(C)+C*(-1)).Size2()<1.e-10f);
        Q.Eye[I]=H.Point(C).UE(100)+Offset;
        Q.Sight[I]=H.Rotate(Eye.Rotate({0,0,1})).UE();
    }
    const float Side=Friend ? 1.f:-1.f;
    const auto Hand=Get(B.data(),Friend ? 7:11);
    Q.Wrist=Hand.Point({Side*.1803f,.838f,-.005f}).UE(100)+Offset;
    Q.Palm=Hand.Point({Side*.178f,.758f,-.005f}).UE(100)+Offset;
    // Две метки на кончиках большого и указательного пальцев P35H.
    const auto Index=Get(B.data(),Friend ? 21:22).Point({Side*.1375f,.64325f,.048f});
    const auto Thumb=Get(B.data(),Friend ? 23:24).Point({Side*.110625f,.7315f,.089875f});
    Q.Opening=1000.f*std::sqrt((Index+Thumb*(-1)).Size2());
    if (Friend && V.Single && V.Pick==1)
        Q.Palm=(Q.Palm+Get(B.data(),11).Point({-.178f,.758f,-.005f}).UE(100)+Offset)*.5f;
    return Q;
}
struct Report
{
    int Poses=0,Faces=0,Hands=0;
    float Other=0,Signal=0,HeadSpeed=0,EyeSpeed=0,HandSpeed=0,MinOpen=1000.f,MaxOpen=0.f;
};
Report Play(const StarletReview::Cast& R,int Plan,int Hz)
{
    Report D;
    auto N=OpenAirReview::Start(Plan);
    Actor Prev[2]{};
    for (int I=0;I<36*Hz;++I)
    {
        const auto& V=N.Concert;
        const auto Pair=std::array{Read(V,false,R),Read(V,true,R)};
        const auto In=[](double T,double A,double B){return T>=A-1.e-6 && T<B-1.e-6;};
        // Независимые окна вокруг срыва, пауз между сигналами и финальной
        // реплики. Цели берём с движущихся костей второго персонажа.
        const bool Meet=(V.Now==Phase::Drop && In(V.T,.86,1.31)) ||
            (V.Now==Phase::Review && In(V.T,.85,1.18)) ||
            (V.Now==Phase::Answer && V.Part()>0 && In(Bar(V),.03,.23));
        for (bool Friend:{false,true})
        {
            const auto& Q=Pair[Friend];
            const bool HandCue=V.Now==Phase::Answer && (Friend ? In(Bar(V),1.33,1.53):In(Bar(V),.83,1.11));
            const bool Free=(Friend && V.Now==Phase::Drop && In(V.T,.79,1.04)) ||
                (V.Now==Phase::Answer && In(V.T,1.25,5.31) && !(Friend && V.Single && V.Pick==1));
            if (Free)
            {
                D.MinOpen=std::min(D.MinOpen,Q.Opening);
                D.MaxOpen=std::max(D.MaxOpen,Q.Opening);
            }
            for (int K=0;K<2;++K)
            {
                if (Meet)
                {
                    D.Other=std::max(D.Other,Degrees(Q.Sight[K],Pair[!Friend].Mid()+Q.Eye[K]*(-1)));
                    ++D.Faces;
                }
                if (HandCue)
                {
                    D.Signal=std::max(D.Signal,Degrees(Q.Sight[K],Pair[!Friend].Palm+Q.Eye[K]*(-1)));
                    ++D.Hands;
                }
                if (I) D.EyeSpeed=std::max(D.EyeSpeed,Hz*Degrees(Q.Sight[K],Prev[Friend].Sight[K]));
            }
            if (I)
            {
                D.HeadSpeed=std::max(D.HeadSpeed,Hz*Degrees(Q.Head,Prev[Friend].Head));
                D.HandSpeed=std::max(D.HandSpeed,Hz*.01f*std::sqrt((Q.Wrist+Prev[Friend].Wrist*(-1)).Size2()));
            }
            Prev[Friend]=Q;++D.Poses;
        }
        OpenAirReview::Next(N,Plan,I*(120/Hz),Hz);
    }
    assert(N.Concert.Ready() && N.Concert.Hits==3 && D.Faces && D.Hands);
    return D;
}
// Бросок мимо сигнала во время подъёма рук, ожидания и хлопка.
// Сравниваем последние кости Answer с началом Miss и повторным вступлением.
bool Recovery(const StarletReview::Cast& R)
{
    float Hand=0.f,Head=0.f,Eye=0.f;
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Plan:{1,2}) for (int BeatIndex:{0,1,2})
    for (double Early:{.02,.45,.75,1.30})
    {
        auto V=OpenAirReview::Start(Plan).Concert;
        V.Pick=Plan==1 ? 2:1;V.Hits=BeatIndex;
        V.Cut(Phase::Answer);
        V.T=2.*BeatIndex+std::floor((Early==1.30 ? 1.30-1./Hz:Early)*Hz+1.e-6)/Hz;
        V.Clock=12.5+V.T;
        for (bool Friend:{false,true})
        {
            Take W=V;
            auto Prev=Read(W,Friend,R);
            for (int I=0;I<=2*Hz+1;++I)
            {
                W.Advance(1./Hz,I==1 ? 1:0,!I && Early<1.30);
                if (!I) assert(W.Now==Phase::Miss);
                const auto Q=Read(W,Friend,R);
                Hand=std::max(Hand,.01f*Hz*std::sqrt((Q.Wrist+Prev.Wrist*(-1)).Size2()));
                Head=std::max(Head,Hz*Degrees(Q.Head,Prev.Head));
                for (int J:{0,1}) Eye=std::max(Eye,Hz*Degrees(Q.Sight[J],Prev.Sight[J]));
                Prev=Q;
            }
            assert(W.Now==Phase::Drop && W.Assist && !W.Hits);
        }
        ++Runs;
    }
    std::fprintf(stderr,"Recovery: %d misses, wrist %.3f m/s, head %.3f, eyes %.3f deg/s\n",Runs,Hand,Head,Eye);
    return Hand<4.f && Head<260.f && Eye<360.f;
}
}
int main(int argc,char** argv)
{
    const bool Measure=argc==4 && std::string_view(argv[3])=="--measure";
    if (argc!=3 && !Measure) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    bool Pass=Recovery(R);
    std::puts("hz,plan,poses,mutual_rays,hand_rays,friend_deg,palm_deg,head_deg_s,eyes_deg_s,wrist_m_s,min_open_mm,max_open_mm");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=3;++Plan)
    {
        const auto D=Play(R,Plan,Hz);
        Pass&=D.Other<3.f && D.Signal<2.f && D.HeadSpeed<230.f && D.EyeSpeed<320.f && D.HandSpeed<3.2f;
        Pass&=D.MinOpen>20.f && D.MaxOpen<65.f && D.MaxOpen-D.MinOpen>5.f;
        std::printf("%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Hz,Plan,D.Poses,D.Faces,D.Hands,
                    D.Other,D.Signal,D.HeadSpeed,D.EyeSpeed,D.HandSpeed,D.MinOpen,D.MaxOpen);
    }
    return Pass || Measure ? 0:1;
}
