// №37. Вставка после монтажа. Положение головы и костей глаз в системе
// водительской посадки. Глаза записаны локально относительно головы.
#include "StarletCast.h"
#include "WarmReview.h"

namespace
{
namespace S=PosadkaStarlet;
namespace W=PosadkaWarm;
using P=W::Phase;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;

void Run(int Hz,int Pick,const StarletReview::Cast& Actors)
{
    auto N=WarmReview::Start(1);
    auto& V=N.Warm;
    int Frames=0,Messages=0,Deleted=0,Turns=0,Blinks=0;
    float Lid=0,Peak=0,Last=0,Drift=0,Frame=0,Side=1;
    bool Shut=false,Lead=false,Read=false;
    float EyeSample[2][3]{},Dip=0.f,Strain=0.f;
    int Samples[3]{};
    for (int I=0;I<42*Hz && V.Now!=P::Wait;++I)
    {
        if (V.Now==P::Watch)
        {
            const auto F=W::Face(V,true);
            assert(!F.Smile && !F.Jaw && V.Speaker()==W::Voice::None);
            const std::string_view Text=V.Line();
            if (V.T<.12 || V.T>=2.9) assert(Text.empty() && !*V.Who());
            else
            {
                assert(std::string_view(V.Who())=="БПАН");
                if (V.T<1.48) {assert(Text=="Почём ромашки?");++Messages;}
                else {assert(Text=="Сообщение удалено");++Deleted;}
            }
            StarletReview::Bones B{},Base{};
            const float L=F.Lids(W::Pose(V,true,Actors.Gait,Actors.Pilot,B.data()));
            for (float K:B) assert(std::isfinite(K));
            if (L>.8f && !Shut) ++Blinks;
            Shut=L>.8f;
            Actors.Gait.Sample(float(V.T),0,0,0,0,0,0,Base.data());
            for (int J:{5,6,7,8,9,10,11,12,21,22,23,24})
                for (int K=12*J;K<12*J+12;++K) assert(B[K]==Base[K]);
            for (const int J:{7,11})
            {
                const Vec Pin{J==7 ? .1803f:-.1803f,.838f,-.005f};
                const Vec D=Get(B.data(),J).Point(Pin)+Get(Base.data(),J).Point(Pin)*(-1);
                Drift=std::max(Drift,std::sqrt(D.Size2())*1000.f);
            }
            const auto H=Get(B.data(),4);
            const auto C=S::Camera(N);
            const auto M=S::Partner(N);
            assert(M.Yaw==0.f && C.Cut==137 && W::Show(V,W::Interior) && !W::Show(V,W::Kiosk));
            const Vec Eye{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
            const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
            const auto A=(Aim+Eye*(-1)).Unit(),R=Vec{-A.Y,A.X,0}.Unit();
            const auto Up=PosadkaReunion::Gesture::Cross(A,R);
            const auto Nose=H.Point({0,1.637f,.146f});
            const auto Offset=Vec{M.X+100*Nose.Z,M.Y-100*Nose.X,M.Z+100*Nose.Y}+Eye*(-1);
            const float Span=Offset.Dot(A)*std::tan(float(C.Fov)*.00872664626f);
            assert(Span>0);
            Frame=std::max(Frame,std::max(std::abs(Offset.Dot(R)),std::abs(Offset.Dot(Up))*2.39f)/Span);
            for (const int J:{25,26})
            {
                const auto Ray=H.Rotate(Get(B.data(),J).Rotate({0,0,1}));
                if (V.T>.5 && V.T<1.1 && Ray.Y<-.15f && S::Output(N,6)==90.f) Read=true;
                if (V.T>1.55 && V.T<1.63 && -Ray.X>.12f && F.DriverYaw<.2f) Lead=true;
                if (V.T>2.42 && V.T<3.78)
                {
                    // Вправо к пассажиру, отрицательный X в локальной системе P35H.
                    assert(F.DriverYaw==18.f && S::Output(N,6)==29.f);
                    Side=std::min(Side,-Ray.X);
                    // Измеряем по обеим костям глаз. Уход вниз, пока голова
                    // ещё почти неподвижна, затем восстановление контакта.
                    const int K=V.T<2.53 ? 0:V.T>=2.66 && V.T<2.80 ? 1:
                                V.T>=3.02 && V.T<3.16 ? 2:-1;
                    if (K>=0)
                    {
                        EyeSample[J-25][K]+=Ray.Y;
                        if (J==25) ++Samples[K];
                        if (K==1) assert(F.DriverPitch> -3.8f);
                    }
                    Dip=std::max(Dip,-3.1f-F.DriverPitch);
                    if (V.T>3.3 && V.T<3.6) Strain=std::max(Strain,F.Tension);
                    Lid=std::max(Lid,L);
                    ++Turns;
                }
            }
            Peak=std::max(Peak,std::abs(F.DriverYaw-Last)*Hz);
            Last=F.DriverYaw;
            ++Frames;
        }
        V.Advance(1./Hz,V.Now==P::Edit ? Pick:0,V.Now==P::Choose);
        N.T=V.T;N.Clock=V.Clock;
    }
    float Check=1.f,Return=1.f;
    for (auto& E:EyeSample)
    {
        for (int K=0;K<3;++K) {assert(Samples[K]>0);E[K]/=Samples[K];}
        Check=std::min(Check,E[0]-E[1]);
        Return=std::min(Return,E[2]-E[1]);
    }
    assert(Check>.045f && Return>.045f && Dip>1.f && Dip<1.5f && Strain>.9f);
    std::printf("%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.4f,%.3f,%.4f,%d,%d,%.4f,%.4f,%.3f,%.3f\n",Hz,Pick,Frames,Messages,Deleted,Blinks,
        Lid,Side,Drift,Peak,Frame,int(Read),int(Lead),Check,Return,Dip,Strain);
    std::fflush(stdout);
    assert(V.Now==P::Wait && V.Pick==Pick && Frames==Hz*46/10);
    assert(Messages>1.3*Hz && Deleted>1.3*Hz && Turns>2*Hz && Read && Lead);
    assert(Blinks==1 && Lid<.35f && Side>.35f && Drift==0 && Peak<38 && Frame<.55f);
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast Actors(argv[1],argv[2]);
    std::puts("hz,edit,frames,message,deleted,blinks,held_lid_max,passenger_dot_min,wrist_mm,yaw_deg_s,nose_frame,read,eyes_first,eye_drop,eye_return,dip_deg,pressure");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) Run(Hz,Pick,Actors);
}
