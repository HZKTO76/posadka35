// Все планы и входы в бокс. Положение зрачков и рук с игрового рига Утюга.
// На макро проверяем зазор до геометрии актёра и поля кадра 2,39:1.
#include "StarletCast.h"
#include "StairsSight.h"
#include "PosadkaStayPhone.h"
#include <numbers>

namespace
{
using PosadkaFirst::Point;
namespace X=PosadkaSummit;
namespace D=PosadkaStay;

struct Survey
{
    double Gap=1.e6,Eyes=0.,Text=0.,Button=0.,Seat=0.;
    unsigned Shots=0,Messages=0;
    static double Edge(const PosadkaFirst::Shot& C,Point Q)
    {
        const auto FromLens=[&](Point P){return Point{P.X-C.Eye.X,P.Y-C.Eye.Y,P.Z-C.Eye.Z};};
        const auto D=FromLens(C.Target),P=FromLens(Q);
        const double R=std::hypot(D.X,D.Y),L=std::hypot(R,D.Z);
        const double Depth=(D.X*P.X+D.Y*P.Y+D.Z*P.Z)/L;
        assert(Depth>10.);
        const double W=Depth*std::tan(C.Fov*std::numbers::pi/360.);
        const double H=(D.X*P.Y-D.Y*P.X)/(R*W);
        const double V=2.39*(P.Z*R-D.Z*(D.X*P.X+D.Y*P.Y)/R)/(L*W);
        return std::max(std::abs(H),std::abs(V));
    }
    void Frame(const X::Take& V,const StarletReview::Cast& A,const StairsSight::Actor& Skin)
    {
        const auto Cam=X::Camera(V);
        assert(Cam.Cut>=1122 && Cam.Cut<=1129);
        Shots|=1u<<(Cam.Cut-1122);
        StarletReview::Bones B{};
        const auto M=X::Where(V,true);
        assert(M.Yaw==0.f);
        X::Pose(V,true,A.Gait,A.Pilot,B.data());
        const double Clearance=Skin.Gap(B.data(),M,Cam.Eye);
        if (Clearance<=10.) std::fprintf(stderr,"cut %d, %.5fs, camera gap %.3f cm\n",Cam.Cut,V.StayTime(),Clearance);
        Gap=std::min(Gap,Clearance);
        if (Cam.Cut==1124 || Cam.Cut==1129)
        {
            const auto Head=PosadkaFirst::Get(B.data(),4);
            for (int I=0;I<2;++I)
            {
                const auto Eye=PosadkaFirst::Get(B.data(),25+I);
                const auto R=Head.Point(Eye.Point(A.Pilot.Centers[I])).UE(100);
                Eyes=std::max(Eyes,Edge(Cam,{M.X+R.X,M.Y+R.Y,M.Z+R.Z}));
            }
        }
        if (Cam.Cut==1127) Seat=std::max(Seat,Edge(Cam,{-60.,-50.,77.}));
        if (Cam.Cut==1125)
        {
            const auto T=D::Mobile::Touch;
            Button=std::max(Button,Edge(Cam,{T.X,T.Y,T.Z}));
        }
        const auto Ms=int(std::lround(1000.*V.StayTime()));
        const int Id=Ms<500 ? 0:Ms<4750 ? 1:!V.ShareRun || Ms<5320 ? 2:!V.Known || Ms<6600 ? 3:4;
        assert(D::Message(V)==Id);
        int Count=0;
        for (int I=0;I<X::Pieces(V);++I)
        {
            if (!X::Visible(V,I)) continue;
            const int J=I-X::Splash;
            assert(J>=0 && (J<=2 || J==D::Handset || J==D::Handset+Id));
            ++Count;
        }
        assert(Count==(Id ? 5:4));
        if (Cam.Cut==1123 || Cam.Cut==1126 || Cam.Cut==1128)
        {
            Messages|=1u<<Id;
            for (double X1:{-29.25,-22.75}) for (double Y:{17.,31.})
                Text=std::max(Text,Edge(Cam,{X1,Y,D::Mobile::Top}));
        }
    }
};
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    StarletReview::Cast Actors(argv[1],argv[2]);
    const StairsSight::Actor Skin(Actors.Pilot);
    std::puts("hz,cue,frames,shots_mask,messages_mask,min_actor_cm,eyes_edge,message_edge,touch_edge,chair_edge");
    for (int Hz:{30,60,120}) for (int Id:{46,47,48})
    {
        X::Take V;
        V.DealMade=V.Pass=true;V.Pick=2;V.Known=Id==48;V.Cut(X::Phase::Order);
        Survey S;
        for (int I=0;I<=9*Hz;++I)
        {
            assert(V.AtStay() && !V.AtStairs() && !V.AtBog() && V.WantsFriend());
            S.Frame(V,Actors,Skin);
            if (I<9*Hz) V.Advance(1./Hz,0,Id>=47 && I==Hz,false);
        }
        assert(V.Now==X::Phase::LastFrame && V.RunCue()==Id && V.StayTime()==9.);
        assert(S.Shots==(Id==48 ? 255u:191u));
        assert(S.Messages==(Id==46 ? 6u:Id==47 ? 14u:30u));
        std::printf("%d,%d,%d,%u,%u,%.3f,%.4f,%.4f,%.4f,%.4f\n",Hz,Id,9*Hz+1,
            S.Shots,S.Messages,S.Gap,S.Eyes,S.Text,S.Button,S.Seat);
        std::fflush(stdout);
        assert(S.Gap>10. && S.Eyes<.94 && S.Text<1. && S.Button<.8 && S.Seat<.9);
    }
}
