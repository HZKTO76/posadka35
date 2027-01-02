// №77. Поворот по голосу за дверью, контакт взглядов, возврат из подтверждения.
#include "StarletCast.h"
#include "LotReview.h"
namespace
{
using namespace PosadkaLot;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
float Degrees(Vec U,Vec V)
{
    return std::atan2(std::sqrt(PosadkaReunion::Gesture::Cross(U,V).Size2()),U.Dot(V))*57.29578f;
}
struct Trace
{
    Vec Head,Eye[2],Hand[2];
    float Brow,Tension;
};

void Check(const StarletReview::Cast& R,int Hz,int Plan,bool Friend,bool Measure)
{
    auto N=LotReview::Start(Plan);
    auto& V=N.Lot;
    const auto& Rig=Friend ? R.Pilot:R.Writer;
    const auto A=Where(V,Friend),Other=Where(V,!Friend);
    int Frames=0,Looking=0,OnPhone=0,Silent=0,Words=0;
    float HeadPeak=0,EyePeak=0,HandPeak=0,Door=0,Meet=0,Screen=0,Frown=0,Close=0,BrowPeak=0,TensionPeak=0;
    Trace Last{};
    for (int I=0;I<LotReview::Length*Hz;++I)
    {
        StarletReview::Bones B{};
        const auto F=Face(V,Friend);
        const float Lids=F.Lids(Pose(V,Friend,R.Gait,Rig,B.data()));
        assert(Lids>=0 && Lids<=1 && F.Smile==0 && (Speaking(V,Friend) || !F.Jaw));
        for (float Value:B) assert(std::isfinite(Value));
        const auto H=Get(B.data(),4);
        Trace Now{};
        Now.Head=H.Rotate({0,0,1});
        Now.Brow=F.Brow;
        Now.Tension=F.Tension;
        if (Frames)
        {
            HeadPeak=std::max(HeadPeak,Degrees(Last.Head,Now.Head)*Hz);
            BrowPeak=std::max(BrowPeak,std::abs(Last.Brow-F.Brow)*Hz);
            TensionPeak=std::max(TensionPeak,std::abs(Last.Tension-F.Tension)*Hz);
        }
        for (int J=0;J<2;++J)
        {
            const auto E=Get(B.data(),25+J);
            const auto C=Rig.Centers[J];
            assert((E.Point(C)+C*(-1)).Size2()<1.e-10f);
            Now.Eye[J]=H.Rotate(E.Rotate({0,0,1})).UE();
            const float Side=J ? -.1803f:.1803f;
            Now.Hand[J]=Get(B.data(),7+4*J).Point({Side,.838f,-.005f});
            if (Friend && !J && V.Now==Phase::After && V.Muted && V.Pick==2 && V.T>.24 && V.T<7.91)
            {
                const auto Shoulder=Get(B.data(),2).Point({Side,1.383f,-.005f});
                const auto Elbow=Get(B.data(),6).Point({Side,1.093f,-.005f});
                assert(std::abs((Elbow+Shoulder*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((Now.Hand[J]+Elbow*(-1)).Size2()-.255f*.255f)<.0001f);
            }
            const auto Error=[&](Site P)
            {
                const Vec D{float(P.X-A.X),float(P.Y-A.Y),float(P.Z)};
                return Degrees(Now.Eye[J],D+H.Point(C).UE(-100));
            };
            if (Frames)
            {
                EyePeak=std::max(EyePeak,Degrees(Last.Eye[J],Now.Eye[J])*Hz);
                HandPeak=std::max(HandPeak,std::sqrt((Last.Hand[J]+Now.Hand[J]*(-1)).Size2())*Hz);
            }
            if (V.Now==Phase::Reveal && V.T>2.8 && V.T<3.5)
                Door=std::max(Door,Error({98.,0.,164.}));
            if (V.Now==Phase::Reveal && V.T>6.3 && V.T<7.4)
            {
                Meet=std::max(Meet,Error({Other.X+9.,Other.Y,164.}));
                ++Looking;
            }
            if ((!Friend && V.Window()) || (Friend && V.Now==Phase::After && ShowTape(V)==1.f))
            {
                Screen=std::max(Screen,Error(Place(V,Friend ? Recorder:Phone)));
                ++OnPhone;
            }
        }
        if (V.Now==Phase::Reveal && V.Part()==1)
        {
            assert(!Speaking(V,Friend));
            Frown=std::max(Frown,F.Downturn);
            if (!Friend) Close=std::max(Close,Lids);
            ++Silent;
        }
        if (V.Now==Phase::Reveal && V.Part()==2 && Friend) Close=std::max(Close,Lids);
        if (F.Jaw>.18f) ++Words;
        Last=Now;++Frames;
        // Через секунду после конца реплик снова открыть выбор клавишей Tab.
        if (I==36*Hz) V.Advance(1./Hz,0,false,true);
        else LotReview::Next(N,Plan,I*(120/Hz),Hz);
    }
    assert(V.Now==Phase::Choice && Looking && Silent && Words && (OnPhone>0)==(!Friend || Plan==3));
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Hz,Plan,int(Friend),Frames,HeadPeak,EyePeak,HandPeak,Door,Meet,Screen,Frown,Close,BrowPeak,TensionPeak);
    std::fflush(stdout);
    if (!Measure)
    {
        assert(HeadPeak<160 && EyePeak<300 && HandPeak<2.5);
        assert(Door<1 && Meet<4 && Screen<1 && Frown>.25f && Close>.78f);
        assert(BrowPeak<10 && TensionPeak<8);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,plan,utug,poses,head_deg_s,eye_deg_s,wrist_m_s,door_deg,friend_deg,screen_deg,downturn,lids,brow_s,tension_s");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4}) for (bool Friend:{false,true})
        Check(R,Hz,Plan,Friend,argc==4);
}
