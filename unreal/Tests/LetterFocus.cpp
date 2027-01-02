// №42. Голова, взгляд и жесты обеих P35H из игровой постановки. Вне UE.
#include "StarletCast.h"
#include "LetterReview.h"
namespace
{
using namespace PosadkaMothersYard;
using PosadkaReunion::Gesture::Get;
using PosadkaRig::Vec;
using StarletReview::Bones;
namespace S=PosadkaStarlet;
struct Sample
{
    Vec Centre[2],Sight[2],Head,Wrist;
    Vec Eyes() const {return (Centre[0]+Centre[1])*.5f;}
};
float Degrees(Vec A,Vec B)
{
    return 57.29578f*std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f));
}
Sample Read(const S::Night& N,bool Friend,const StarletReview::Cast& R)
{
    const auto& Model=Friend ? R.Pilot:R.Writer;
    Bones B{};
    const float Blink=Pose(N.Visit,Friend,R.Gait,Model,B.data());
    const auto F=Face(N.Visit,Friend);
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1 && F.Smile==0);
    // Внешняя ось глаза остаётся в пространстве головы. Все
    // точки переводим в см UE с поправкой на позицию героя на дворе.
    const auto Offset=Vec{0,Where(Friend).Y,0};
    const auto H=Get(B.data(),4);
    Sample Q;
    Q.Head=H.Rotate({0,0,1}).UE();
    for (int I=0;I<2;++I)
    {
        const auto Eye=Get(B.data(),25+I);
        const auto C=Model.Centers[I];
        assert((Eye.Point(C)+C*(-1)).Size2()<1.e-10f);
        Q.Centre[I]=H.Point(C).UE(100)+Offset;
        Q.Sight[I]=H.Rotate(Eye.Rotate({0,0,1})).UE();
    }
    Q.Wrist=Get(B.data(),Friend ? 7:11).Point({Friend ? .1803f:-.1803f,.838f,-.005f}).UE(100)+Offset;
    return Q;
}
struct Report
{
    int Poses=0,Readings=0,Meetings=0;
    float Paper=0,Partner=0,HeadSpeed=0,SightSpeed=0,HandSpeed=0;
};
Report Play(const StarletReview::Cast& R,int Plan,int Hz)
{
    Report D;
    auto N=LetterReview::Start(Plan);
    Sample Prev[2]{};
    for (int I=0;I<34*Hz;++I)
    {
        const auto& V=N.Visit;
        if (V.Now==Phase::Talk || V.Now==Phase::Key || V.Now==Phase::Leave)
        {
            const Sample Pair[]{Read(N,false,R),Read(N,true,R)};
            const auto P=PiecePosition(V,Mail);
            const Vec Letter{float(P.X),float(P.Y),float(P.Z)};
            const auto In=[&](double A,double B){return V.T>=A-1.e-6 && V.T<B-1.e-6;};
            // Интервалы внутри конкретных реплик, независимо от кривых сцены.
            // Цель при встрече взглядов измеряем на второй подвижной голове.
            const bool Together=(V.Now==Phase::Talk && Plan>=3 && In(5.14,5.41)) ||
                                 (V.Now==Phase::Leave && In(2.03,2.18));
            for (bool Friend:{false,true})
            {
                const auto& Q=Pair[Friend];
                const bool ReadingNow=V.Now==Phase::Talk && (Plan==1 ? Friend && In(4.31,4.72):
                   Plan==2 ? In(3.63,3.76):Friend ? In(1.85,3.72):In(.98,1.94));
                const bool Number=V.Now==Phase::Key && Plan==4 && !Friend && In(2.06,2.65);
                for (int K=0;K<2;++K)
                {
                    if (ReadingNow || Number)
                    {
                        D.Paper=std::max(D.Paper,Degrees(Q.Sight[K],Letter+Q.Centre[K]*(-1)));
                        ++D.Readings;
                    }
                    if (Together)
                    {
                        D.Partner=std::max(D.Partner,Degrees(Q.Sight[K],Pair[!Friend].Eyes()+Q.Centre[K]*(-1)));
                        ++D.Meetings;
                    }
                    if (D.Poses>=2) D.SightSpeed=std::max(D.SightSpeed,Hz*Degrees(Q.Sight[K],Prev[Friend].Sight[K]));
                }
                if (D.Poses>=2)
                {
                    D.HeadSpeed=std::max(D.HeadSpeed,Hz*Degrees(Q.Head,Prev[Friend].Head));
                    const float Speed=Hz*.01f*std::sqrt((Q.Wrist+Prev[Friend].Wrist*(-1)).Size2());
                    D.HandSpeed=std::max(D.HandSpeed,Speed);
                }
                Prev[Friend]=Q;
                if (Plan>=3 && Friend && V.Now==Phase::Talk && In(2.77,4.75)) assert(Q.Wrist.Z>114.f);
                if (!Friend && V.Now==Phase::Key && In(2.72,2.81))
                    assert(Plan==4 ? Q.Wrist.Z>112.f && Q.Wrist.X>26.f:Q.Wrist.Z<96.f);
                ++D.Poses;
            }
        }
        LetterReview::Next(N,Plan,I*(120/Hz),Hz);
    }
    assert(N.Visit.Ready() && D.Poses==(Plan>=3 ? 152:132)*Hz/5 && D.Readings && D.Meetings);
    return D;
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,letter_rays,mutual_rays,letter_err_deg,friend_err_deg,head_deg_s,eyes_deg_s,wrist_m_s");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=4;++Plan)
    {
        const auto D=Play(R,Plan,Hz);
        assert(D.Paper<5.f && D.Partner<4.f);
        assert(D.HeadSpeed<165.f && D.SightSpeed<210.f && D.HandSpeed<1.6f);
        std::printf("%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f\n",Hz,Plan,D.Poses,D.Readings,D.Meetings,
                    D.Paper,D.Partner,D.HeadSpeed,D.SightSpeed,D.HandSpeed);
    }
}
