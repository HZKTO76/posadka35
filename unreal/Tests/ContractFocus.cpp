// №49. Контроль взглядов и касания бумаги на P35H обоих актёров.
// ContractFocus DATA UTUG [--measure] печатает пики по всем трём веткам.
#include "StarletCast.h"
#include "ContractReview.h"
#include "PosadkaContractProps.h"

namespace
{
using namespace PosadkaContract;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
float Angle(Vec A,Vec B)
{
    const auto C=PosadkaReunion::Gesture::Cross(A,B);
    return 57.29578f*std::atan2(std::sqrt(C.Size2()),A.Dot(B));
}

struct Actor
{
    Vec Eye[2],Ray[2],Head,Wrist,Tip;
    Vec Mid() const {return (Eye[0]+Eye[1])*.5f;}
};
Actor Sample(const PosadkaStarlet::Night& N,const StarletReview::Cast& R,bool Friend,
             const PosadkaRig::Vertex& Pad)
{
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    PosadkaStarlet::Pose(N,Friend,R.Gait,Rig,B.data());
    const auto H=Get(B.data(),4);
    const Vec Root{0,Where(Friend).Y,0};
    Actor Q;
    for (int K:{0,1})
    {
        const Vec C=Rig.Centers[K];
        const auto Eye=Get(B.data(),25+K);
        assert((Eye.Point(C)+C*(-1)).Size2()<1.e-10f);
        Q.Eye[K]=H.Point(C).UE(100)+Root;
        Q.Ray[K]=H.Rotate(Eye.Rotate({0,0,1})).UE();
    }
    Q.Head=H.Rotate({0,0,1}).UE();
    Q.Wrist=Get(B.data(),Friend ? 7:11).Point({Friend ? .1803f:-.1803f,.838f,-.005f}).UE(100)+Root;
    if (Friend) Q.Tip=PosadkaRig::Bone(B.data(),Pad).Point(Pad.P).UE(100)+Root;
    return Q;
}

struct Stats
{
    float Papers=0,Partner=0,Eye=0,Head=0,Hand=0,Gap=0;
    int Poses=0,Looks=0,Meet=0,Indicate=0;
};
Stats Check(const StarletReview::Cast& R,int Plan,int Hz)
{
    // Ближайшая к контрольной точке вершина подушечки в исходной сетке.
    const auto& Body=R.Pilot.Parts[PosadkaRig::Body].Rest;
    const auto Pad=std::find_if(Body.begin(),Body.end(),[](const auto& P)
    {
        return (P.P+Vec{-.13525f,-.645f,-.051375f}).Size2()<1.e-10f;
    });
    assert(Pad!=Body.end());
    Stats A;
    auto N=ContractReview::Start(Plan);
    Actor Last[2]{};
    bool Visible[2]{};
    for (int I=0;I<41*Hz;++I)
    {
        auto& V=N.Contract;
        const auto At=[&](double First,double End){return V.T+1.e-6>=First && V.T+1.e-6<End;};
        Actor Now[2]{};
        for (bool Friend:{false,true}) if (Friend || V.Pair())
            Now[Friend]=Sample(N,R,Friend,*Pad);
        // Независимые интервалы внутри планов. Метки берём из реквизита игры.
        int Item=-1;
        if (V.Now==Phase::Read) Item=At(.78,1.60) ? Form:At(2.31,2.78) ? Slip:-1;
        if (V.Now==Phase::Case && At(.85,1.67)) Item=Disc;
        if (V.Now==Phase::Tape && At(.85,1.67)) Item=Phone;
        if (V.Now==Phase::Stamp && At(1.15,3.03)) Item=Ink;
        if (V.Now==Phase::Seal && At(.87,1.51)) Item=Ink;
        if (V.Now==Phase::Answer && (At(1.03,1.29) || At(4.67,5.24))) Item=FirstSign;
        if (V.Now==Phase::Answer && V.Pair() && At(6.79,7.31)) Item=SecondSign;
        const bool Meet=V.Pair() && ((V.Now==Phase::Answer && At(2.94,3.26)) ||
                                    (V.Now==Phase::Review && At(.87,1.25)));
        for (bool Friend:{false,true})
        {
            if (!Friend && !V.Pair()) continue;
            const auto& Q=Now[Friend];
            ++A.Poses;
            if (Item>=0)
            {
                const auto M=Place(V,Item);
                const Vec Target{float(M.X),float(M.Y),float(M.Z)};
                for (int K:{0,1})
                {
                    A.Papers=std::max(A.Papers,Angle(Q.Ray[K],Target+Q.Eye[K]*(-1)));
                    ++A.Looks;
                }
                if (V.Now==Phase::Answer && !V.Part())
                {
                    assert(Q.Tip.Z>Target.Z);
                    A.Gap=std::max(A.Gap,10.f*std::sqrt((Target+Q.Tip*(-1)).Size2()));
                    ++A.Indicate;
                }
            }
            if (Meet) for (int K:{0,1})
            {
                A.Partner=std::max(A.Partner,Angle(Q.Ray[K],Now[!Friend].Mid()+Q.Eye[K]*(-1)));
                ++A.Meet;
            }
            if (Visible[Friend])
            {
                const auto& P=Last[Friend];
                A.Hand=std::max(A.Hand,.01f*Hz*std::sqrt((P.Wrist+Q.Wrist*(-1)).Size2()));
                A.Head=std::max(A.Head,Hz*Angle(P.Head,Q.Head));
                for (int K:{0,1}) A.Eye=std::max(A.Eye,Hz*Angle(P.Ray[K],Q.Ray[K]));
            }
            Last[Friend]=Q;Visible[Friend]=true;
        }
        ContractReview::Next(N,Plan,I*(120/Hz),Hz);
    }
    assert(N.Contract.Ready() && A.Looks && A.Indicate && bool(A.Meet)==N.Contract.Pair());
    return A;
}
}
int main(int argc,char** argv)
{
    const bool Measure=argc==4 && std::string_view(argv[3])=="--measure";
    if (!Measure && argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    bool Pass=true;
    std::puts("plan,hz,poses,prop_rays,eye_rays,hand_frames,prop_deg,friend_deg,tip_mm,wrist_m_s,head_deg_s,eye_deg_s");
    for (int Plan:{1,2,3}) for (int Hz:{30,60,120})
    {
        const auto A=Check(R,Plan,Hz);
        std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Plan,Hz,A.Poses,A.Looks,A.Meet,
            A.Indicate,A.Papers,A.Partner,A.Gap,A.Hand,A.Head,A.Eye);
        Pass&=A.Papers<1.f && A.Partner<2.f && A.Gap<3.f && A.Hand<3.6f && A.Head<255.f && A.Eye<365.f;
    }
    return Pass || Measure ? 0:1;
}
