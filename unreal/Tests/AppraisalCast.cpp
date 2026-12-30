// №39. Реальные тела P35H, траектории лотка и реакции у прилавка.
#include "StarletCast.h"
#include "AppraisalReview.h"
#include "PosadkaAppraisalProps.h"

namespace
{
using namespace PosadkaAppraisal;
using PosadkaRig::Vec;
using StarletReview::Cast;
struct Limits
{
    double Counter=1000,Doc=1000,Phone=1000,Grip=0,Lens=1000,Ground=1000,Walk=0;
    int Talk[2]{},Hold[2]{},Count=0;
};

void Visit(const Take& V,const Cast& R,bool Friend,Limits& L)
{
    const auto& Model=Friend ? R.Pilot:R.Writer;
    StarletReview::Bones B{};
    const auto F=Face(V,Friend);
    const float Blink=Pose(V,Friend,R.Gait,Model,B.data());
    assert(F.Lids(Blink)>=0 && F.Lids(Blink)<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    for (float X:B) assert(std::isfinite(X));
    if (F.Jaw>.01f)
    {
        assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
        L.Talk[Friend]++;
    }
    if (V.Now!=Phase::Close || !Friend || V.Pick!=3) assert(F.Smile==0);
    if (V.Now==Phase::Review) assert(!F.Jaw && !F.Smile);
    const auto A=Tray(V);
    const auto Eye=Camera(V).Eye;
    const auto M=Where(Friend);
    const bool Hold=Friend ? V.Support()>.999999:
        V.Now==Phase::Shop || (V.Now==Phase::Lower && V.T<=1.12);
    double Reach=1000,Foot=1000;
    for (const auto& K:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto Local=PosadkaRig::Bone(B.data(),K).Point(K.P).UE(100);
        const double X=M.X+Local.X,Y=M.Y+Local.Y,Z=Local.Z;
        Foot=std::min(Foot,Z);
        const auto Sq=[](double D){return D*D;};
        L.Lens=std::min(L.Lens,Sq(X-Eye.X)+Sq(Y-Eye.Y)+Sq(Z-Eye.Z));
        // Габарит столешницы и лицевой панели. Под цоколем выемка для ног.
        if (Z>=8.) L.Counter=std::min(L.Counter,std::max(-23.-X,Z-100.));
        if (Hold && (K.Joint[0]==(Friend ? 8:12) || K.Joint[0]==(Friend ? 21:22)))
        {
            const auto D=Sq(Y-A.Y-(Friend ? 17.:-17.))+Sq(Z-A.Z-3.84)+Sq(std::max(0.,std::abs(X-A.X)-5.));
            Reach=std::min(Reach,D);
        }
        if (V.Now==Phase::Stamp && X>=-12. && X<=0. && Y>=-38. && Y<=-22.) L.Doc=std::min(L.Doc,Z-100.39);
        if (V.Now==Phase::Answer && V.Pick==3 && X>=-7. && X<=-1. && Y>=-58. && Y<=-44.)
            L.Phone=std::min(L.Phone,Z-100.91);
    }
    if (Hold)
    {
        L.Grip=std::max(L.Grip,std::sqrt(Reach));
        L.Hold[Friend]++;
    }
    assert(Foot<2.);
    L.Ground=std::min(L.Ground,Foot);
    ++L.Count;
}

// Проверить и живой ввод между ключевыми позами. Длина паузы меняет
// фазу дыхания, а ранний ответ может прервать отпускание рукояти.
void Pauses(const Cast& R)
{
    int Trials=0;
    Limits L;
    for (int Hz:{30,60,120}) for (int Pause:{0,1,4,9,13,25,64,87})
    {
        Take V;
        const auto Book=AppraisalReview::Book(1,2);
        V.Begin(Book,{});
        const auto Advance=[&](int Pick=0,bool E=false)
        {
            V.Advance(1./Hz,Pick,E);
            assert(V.Support()>=0. && V.Support()<=1.);
            if (V.Support()>0.) for (bool Friend:{false,true}) Visit(V,R,Friend,L);
        };
        const auto Until=[&](Phase P)
        {
            for (int I=0;I<12*Hz && V.Now!=P;++I) Advance();
            assert(V.Now==P);
        };
        Until(Phase::Weigh);
        Advance(0,true);
        assert(V.Now==Phase::Miss);
        Advance(2);
        assert(V.Now==Phase::Weigh && V.Window());
        for (int I=0;I<Pause*(Hz/30);++I) Advance();
        const double Before=V.Support();
        Advance(0,true);
        assert(V.Now==Phase::Check && std::abs(Before-V.Support())<1.e-6);
        Advance(Pause%2 ? 1:2);
        Until(Phase::Lift);
        assert(V.Support()==0.);
        Until(Phase::Choose);
        assert(V.Support()>.999);
        for (int I=0;I<Pause*(Hz/30);++I) Advance();
        const double Hold=V.Support();
        Advance(3);
        assert(V.Now==Phase::Answer && std::abs(Hold-V.Support())<1.e-6);
        Until(Phase::Review);
        assert(V.Support()==0.);
        Advance(1);
        assert(V.Now==Phase::Choose && V.Support()==0.);
        Advance(2);
        V.Begin(Book,V.Progress());
        assert(V.Now==Phase::Answer && V.Pick==2 && V.Support()==0.);
        ++Trials;
    }
    std::fprintf(stderr,"AppraisalCast: %d assisted takes, %d poses, grip %.3f, counter %.3f, lens %.3f cm\n",
        Trials,L.Count,L.Grip,L.Counter,std::sqrt(L.Lens));
    assert(L.Grip<.78 && L.Counter>=0. && L.Lens>100.);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    const auto Help=AppraisalReview::At(4,6.6);
    assert(Help.Appraisal.Window() && Help.Appraisal.Assist && Help.Appraisal.Support()==1.);
    assert(Camera(Help.Appraisal).Eye.Z>140.);
    Pauses(R);
    for (const auto& M:Props::Objects())
    {
        assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
        for (const auto I:M.Indices) assert(I<M.Vertices.size());
        for (auto& V:M.Vertices)
        {
            for (float X:V.Position) assert(std::isfinite(X));
            const auto* U=V.Normal;
            assert(std::abs(U[0]*U[0]+U[1]*U[1]+U[2]*U[2]-1.)<.005);
        }
    }
    std::puts("hz,plan,poses,sampled,counter_cm,hand_axis_cm,doc_mm,phone_mm,lens_cm,foot_cm,tsarev,utug,lower,lift,max_tray_m_s");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3})
    {
        Limits L;
        auto N=AppraisalReview::Start(Plan);
        for (int I=0;I<28*Hz;++I)
        {
            const auto& V=N.Appraisal;
            const auto A=Tray(V);
            assert(A.Z>=100.54-1.e-6 && (A.Z>=117.-.9*Load(V)-1.e-6 ||
                (V.Now==Phase::Lift && A.Y>30.) || Taken(V)));
            const auto TrayPose=PosadkaStarlet::Position(N,Carrier);
            const auto Bird=PosadkaStarlet::Position(N,Bronze);
            assert(std::abs(Bird.P.Z-TrayPose.P.Z-1.41)<.001 && A.X==Bird.P.X && A.Y==Bird.P.Y);
            if (V.Window()) assert(Angle(V)==78.);
            for (bool Friend:{false,true}) Visit(V,R,Friend,L);
            AppraisalReview::Next(N,Plan,I*(120/Hz),Hz);
            const auto Next=Tray(V);
            L.Walk=std::max(L.Walk,std::hypot(Next.Y-A.Y,Next.Z-A.Z)*Hz*.01);
        }
        std::printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%.4f\n",Hz,Plan,
            56*Hz,L.Count,L.Counter,L.Grip,Plan==2 ? -1.:10.*L.Doc,Plan==3 ? 10.*L.Phone:-1.,
            std::sqrt(L.Lens),L.Ground,L.Talk[0],L.Talk[1],L.Hold[0],L.Hold[1],L.Walk);
        std::fflush(stdout);
        assert(N.Appraisal.Ready() && L.Talk[0] && L.Talk[1] && L.Hold[0] && L.Hold[1]);
        assert(L.Counter>=0. && L.Grip<.78 && L.Doc>=0. && L.Phone>=0.);
        assert(L.Walk<1.15 && L.Ground>-1. && L.Lens>100.);
    }
}
