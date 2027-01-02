// №51. Передача наушников на игровых ригах P35H. StudioGrip DATA UTUG вне UE.
#include "StarletCast.h"
#include "../Source/Posadka35/PosadkaStudioProps.h"

namespace
{
using namespace PosadkaStudio;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Arm
{
    Vec Wrist,Elbow,Fore,Palm;
};
struct Report
{
    int Poses=0,Touch[2]{},Both=0;
    float Gap=0,Cup=100,Band=100,DeskGap=100,Handle=100,Free=100;
    float Speed=0,ElbowSpeed=0,Turn=0;
    Arm Last[2]{};
    void Visit(const Take& V,const StarletReview::Cast& R,int Hz)
    {
        const auto WhereSet=Place(V,Phones);
        const Vec Center{float(WhereSet.X),float(WhereSet.Y),float(WhereSet.Z)};
        const bool Moving=V.Passing();
        int Hands=0;
        for (bool Friend:{false,true})
        {
            const auto& Rig=Friend ? R.Pilot:R.Writer;
            StarletReview::Bones B{};
            Pose(V,Friend,R.Gait,Rig,B.data());
            for (float K:B) assert(std::isfinite(K));
            const int I=Friend ? 5:9;
            const float S=Friend ? 1.f:-1.f;
            const auto Palm=Get(B.data(),I+2),Fore=Get(B.data(),I+1);
            const auto Shoulder=Get(B.data(),2).Point({S*.1803f,1.383f,-.005f});
            const Arm A{Palm.Point({S*.1803f,.838f,-.005f}),Fore.Point({S*.1803f,1.093f,-.005f}),
                Fore.Rotate({1,0,0}),Palm.Rotate({1,0,0})};
            const auto Distance=[](Vec P,Vec Q){return std::sqrt((P+Q*(-1)).Size2());};
            assert(std::abs(Distance(A.Elbow,Shoulder)-.29f)<.0001f);
            assert(std::abs(Distance(A.Wrist,A.Elbow)-.255f)<.0001f);
            auto& L=Last[Friend];
            if (L.Wrist.Y>0.f)
            {
                const auto Rate=[&](Vec P,Vec Q)
                {
                    return Hz*57.29578f*std::acos(std::clamp(P.Dot(Q),-1.f,1.f));
                };
                Speed=std::max(Speed,Hz*Distance(A.Wrist,L.Wrist));
                ElbowSpeed=std::max(ElbowSpeed,Hz*Distance(A.Elbow,L.Elbow));
                Turn=std::max({Turn,Rate(A.Fore,L.Fore),Rate(A.Palm,L.Palm)});
            }
            L=A;
            const auto U=Place(V,Friend ? Right:Left);
            const Vec Pad{float(U.X),float(U.Y),float(U.Z)+2.8f};
            float Near=100.f;
            const Vec Offset{0,Where(Friend).Y,0};
            for (const auto& G:Rig.Parts[PosadkaRig::Body].Rest)
            {
                const Vec Q=PosadkaRig::Bone(B.data(),G).Point(G.P).UE(100)+Offset;
                assert(S*Q.Y>0.f);
                if (Moving)
                {
                    const auto Y=Q+Pad*(-1);
                    Handle=std::min(Handle,std::max({std::abs(Y.X)-1.8f,std::abs(Y.Y)-2.5f,Y.Z}));
                    DeskGap=std::min(DeskGap,std::max(34.f-Q.X,Q.Z-101.4f));
                }
                // Консервативные габариты обеих чашек и пружины оголовья.
                const Vec D=Q+Center*(-1);
                const float Side=std::abs(D.Y);
                const float Radial=std::hypot(D.X,D.Z*4.5f/5.3f);
                const float Rim=std::max({Side-10.f,5.f-Side,Radial-4.5f});
                Cup=std::min(Cup,Rim);
                if (!Moving) Free=std::min(Free,Rim);
                if (std::abs(D.X)>5.f) continue;
                const float Radius=std::hypot(D.Y,std::max(0.f,D.Z-6.86f));
                Band=std::min(Band,std::max({std::abs(D.X)-1.97f,4.8f-D.Z,std::abs(Radius-8.22f)-.91f}));
                // Только пясть над диском своей стороны. Манжета и кончики
                // пальцев не засчитываются. Высота краски на диске до 0,18 мм.
                if (G.Joint[0]==I+2 && D.X*D.X+D.Z*D.Z<2.74f*2.74f)
                    Near=std::min(Near,std::abs(S*D.Y-10.f));
            }
            if (Handoff::Grip(V,Friend)==1.f)
            {
                Gap=std::max(Gap,Near);
                ++Touch[Friend];++Hands;
            }
            ++Poses;
        }
        if (Hands==2) ++Both;
        if (Center.Z>106.301f) assert(Hands>0);
    }
};
void Run(const StarletReview::Cast& R,int Hz,bool Friend,int Path)
{
    const bool Cancel=Path==0,Reverse=Path==2;
    Take V;
    V.Friend=Friend;V.Heard=3;V.Clock=Path==1 ? 12.26:Path==2 ? 24.5:0.;
    V.Cut(Phase::Desk);
    Report D;
    for (int I=0;I<12*Hz;++I)
    {
        D.Visit(V,R,Hz);
        if ((V.Now==Phase::Listen && V.T>=3.92) || (V.Now==Phase::Mix && V.T>=5.4)) break;
        // Сразу отменить до движения или поставить работу на пульте
        // в очередь. Повторный Tab в середине дуги возвращает наушники.
        const bool Switch=!I || (Reverse && I==Hz);
        const bool Work=I==(Cancel ? 2:Hz+Hz/2);
        V.Advance(1./Hz,Work && Path==3 ? 2:0,Work && Path!=3,Switch);
    }
    assert(V.Friend==(Reverse ? Friend:!Friend));
    assert(!V.Passing() && V.Now==(Path==3 ? Phase::Mix:Phase::Listen));
    if (Cancel) assert(!D.Touch[0] && !D.Touch[1] && !D.Both);
    else
    {
        assert(D.Touch[0] && D.Touch[1]);
        assert(D.Both>=int(.15f*Hz)*(Reverse ? 2:1));
    }
    std::printf("%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.1f\n",
        Hz,int(Friend),Path,D.Poses,D.Touch[0],D.Touch[1],D.Both,D.Gap,D.Cup,D.Band,D.DeskGap,D.Handle,D.Free,
        D.Speed,D.ElbowSpeed,D.Turn);
    std::fflush(stdout);
    assert(D.Gap<.03f && D.Cup>-.001f && D.Band>0.f && D.Free>1.f);
    assert(D.DeskGap>0.f && D.Handle>0.f && D.Speed<1.5f && D.ElbowSpeed<2.f && D.Turn<750.f);
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,source,path,poses,left,right,both,gap_cm,cup_cm,band_cm,desk_cm,fader_cm,free_cm,wrist_m_s,elbow_m_s,deg_s");
    for (int Hz:{30,60,120}) for (bool Friend:{false,true}) for (int Path:{0,1,2,3}) Run(R,Hz,Friend,Path);
}
