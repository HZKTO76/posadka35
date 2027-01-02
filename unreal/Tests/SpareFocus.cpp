// №45. Траектория синего ключа, направление взгляда и касание скобы бирки.
// SpareFocus DATA UTUG [--measure] на игровых P35H, вне UE.
#include "StarletCast.h"
#include "SpareReview.h"
namespace
{
using namespace PosadkaSpare;
using PosadkaReunion::Gesture::Get;
using PosadkaRig::Vec;
struct Actor
{
    Vec Eye[2],Sight[2],Head,Wrist,Pad;
    Vec Mid() const {return (Eye[0]+Eye[1])*.5f;}
};
float Angle(Vec A,Vec B){return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))*57.29578f;}
Actor Read(const Take& V,bool Friend,const StarletReview::Cast& R)
{
    StarletReview::Bones B{};
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    const float Blink=Pose(V,Friend,R.Gait,Rig,B.data());
    const auto F=Face(V,Friend);
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1 && (!F.Jaw || V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev)));
    const auto Offset=Vec{0,Where(Friend).Y,0};
    const auto H=Get(B.data(),4);
    Actor Q;
    Q.Head=H.Rotate({0,0,1}).UE();
    for (int I=0;I<2;++I)
    {
        const auto Eye=Get(B.data(),25+I);
        const auto C=Rig.Centers[I];
        assert((Eye.Point(C)+C*(-1)).Size2()<1.e-10f);
        Q.Eye[I]=H.Point(C).UE(100)+Offset;
        Q.Sight[I]=H.Rotate(Eye.Rotate({0,0,1})).UE();
    }
    Q.Wrist=Get(B.data(),Friend ? 7:11).Point({Friend ? .1803f:-.1803f,.838f,-.005f}).UE(100)+Offset;
    if (Friend) Q.Pad=Get(B.data(),21).Point({.13525f,.645f,.051375f}).UE(100)+Offset;
    return Q;
}
struct Report
{
    int Poses=0,Spares=0,Faces=0,Presses=0;
    float Object=0,Other=0,Gap=0,HeadSpeed=0,EyeSpeed=0,HandSpeed=0;
};
Report Play(const StarletReview::Cast& R,int Plan,int Hz)
{
    Report D;
    auto N=SpareReview::Start(Plan);
    Actor Prev[2]{};
    for (int I=0;I<38*Hz;++I)
    {
        const auto& V=N.Change;
        if (V.Now==Phase::Hand || V.Now==Phase::Exit)
        {
            const Actor Pair[]{Read(V,false,R),Read(V,true,R)};
            const auto BlueKey=PiecePosition(V,Blue);
            auto P=BlueKey.P;
            if (V.Pick==2) P={150.,-233.,109.};
            const Vec Target{float(P.X),float(P.Y),float(P.Z)};
            const auto In=[&](double A,double B){return V.T>=A-1.e-6 && V.T<B-1.e-6;};
            const bool Give=V.Now==Phase::Hand;
            // Утюг подталкивает бирку за горизонтальную часть проволочной скобы
            // (см. PosadkaSpareSet). Приводим точку подушечки в систему ключа.
            if (Give && ((V.Pick==1 && In(.76,1.06)) || (V.Pick==3 && In(1.81,1.94))))
            {
                const auto Offset=Pair[1].Pad+Target*(-1);
                const float A=float(BlueKey.Yaw)*.01745329252f,C=std::cos(A),S=std::sin(A);
                const float X=Offset.X*C+Offset.Y*S,Y=Offset.Y*C-Offset.X*S;
                const auto Error=Vec{X,Y-std::clamp(Y,-3.86f,-1.90f),Offset.Z-1.34f};
                D.Gap=std::max(D.Gap,10.f*std::abs(std::sqrt(Error.Size2())-.094f));
                ++D.Presses;
            }
            const bool Meet=Give ? In(4.32,4.63):In(1.12,1.57);
            for (bool Friend:{false,true})
            {
                const auto& Q=Pair[Friend];
                const bool Follow=Give && (V.Pick==1 ? (Friend ? In(.75,1.38):In(1.78,2.29)):
                    V.Pick==2 ? In(1.18,2.03):In(2.53,2.96));
                for (int K=0;K<2;++K)
                {
                    if (Follow)
                    {
                        D.Object=std::max(D.Object,Angle(Q.Sight[K],Target+Q.Eye[K]*(-1)));
                        ++D.Spares;
                    }
                    if (Meet)
                    {
                        D.Other=std::max(D.Other,Angle(Q.Sight[K],Pair[!Friend].Mid()+Q.Eye[K]*(-1)));
                        ++D.Faces;
                    }
                    if (D.Poses>=2) D.EyeSpeed=std::max(D.EyeSpeed,Hz*Angle(Q.Sight[K],Prev[Friend].Sight[K]));
                }
                if (D.Poses>=2)
                {
                    D.HeadSpeed=std::max(D.HeadSpeed,Hz*Angle(Q.Head,Prev[Friend].Head));
                    D.HandSpeed=std::max(D.HandSpeed,Hz*.01f*std::sqrt((Q.Wrist+Prev[Friend].Wrist*(-1)).Size2()));
                }
                Prev[Friend]=Q;++D.Poses;
            }
        }
        SpareReview::Next(N,Plan,I*(120/Hz),Hz);
    }
    assert(N.Change.Ready() && D.Poses==20*Hz && D.Spares && D.Faces && (D.Presses>0)==(Plan!=2));
    return D;
}
}
int main(int argc,char** argv)
{
    const bool Measure=argc==4 && std::string_view(argv[3])=="--measure";
    if (argc!=3 && !Measure) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    bool Pass=true;
    std::puts("hz,plan,poses,target_rays,mutual_rays,touches,target_deg,friend_deg,tag_mm,head_deg_s,eyes_deg_s,wrist_m_s");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=4;++Plan)
    {
        const auto D=Play(R,Plan,Hz);
        Pass&=D.Object<7.f && D.Other<5.f && D.Gap<1.f && D.HeadSpeed<230.f && D.EyeSpeed<320.f && D.HandSpeed<2.5f;
        std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Hz,Plan,D.Poses,D.Spares,D.Faces,D.Presses,
                    D.Object,D.Other,D.Gap,D.HeadSpeed,D.EyeSpeed,D.HandSpeed);
    }
    return Pass || Measure ? 0:1;
}
