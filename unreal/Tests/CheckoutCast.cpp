// №33. Положение актёров, опора и видимость на сетках P35H.
// Из unreal/: CheckoutCast Content/PosadkaData путь_к_данным_Утюга
#include "StarletCast.h"
#include "PosadkaCheckoutPose.h"

namespace
{
using namespace PosadkaCheckout;
using StarletReview::Cast;
using StarletReview::Bones;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;

Vec World(PosadkaFirst::Mark M,Vec P)
{
    const float A=M.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
    return {M.X+100*(S*P.X+C*P.Z),M.Y+100*(S*P.Z-C*P.X),M.Z+100*P.Y};
}

struct Bounds
{
    float Bottom=1000.f,Near=1000.f,Far=-1000.f,End=0.f,Inner=1000.f,Eye=1.e8f;
    float Head=1000.f;
    Vec Nose{};
    Bones Matrices{};
};

Bounds Measure(const Take& V,bool Friend,const Cast& Actors,bool Skin)
{
    const auto M=Where(V,Friend);
    const auto& Model=Friend ? Actors.Pilot:Actors.Writer;
    const auto F=Face(V,Friend);
    Bounds Box;
    auto& B=Box.Matrices;
    const float Blink=Pose(V,Friend,Actors.Gait,Model,B.data());
    assert(Blink>=0 && F.Lids(Blink)<=1.f && F.Smile==0 && F.Jaw>=0 && F.Jaw<=1.);
    for (const auto K:B) assert(std::isfinite(K));
    const auto Head=Get(B.data(),4);
    Box.Nose=World(M,Head.Point({0,1.64f,.12f}));
    if (!Skin) return Box;
    const auto C=Camera(V);
    const Vec At{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
    const Vec Centre=Head.Point({0,1.65f,.024f});
    for (const auto& Vertex:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto P=PosadkaRig::Bone(B.data(),Vertex).Point(Vertex.P);
        const auto W=World(M,P);
        Box.Bottom=std::min(Box.Bottom,W.Z);
        Box.Near=std::min(Box.Near,W.X);
        Box.Far=std::max(Box.Far,W.X);
        Box.End=std::max(Box.End,std::abs(W.Y));
        Box.Inner=std::min(Box.Inner,Friend ? W.Y:-W.Y);
        Box.Eye=std::min(Box.Eye,(W+At*(-1)).Size2());
        if (Vertex.P.Y<.83f && Vertex.P.Y>.57f && std::abs(Vertex.P.X)>.08f)
            Box.Head=std::min(Box.Head,(P+Centre*(-1)).Size2());
    }
    Box.Eye=std::sqrt(Box.Eye);
    Box.Head=std::sqrt(Box.Head)*100;
    return Box;
}

float Framing(const Take& V,Vec P)
{
    const auto C=Camera(V);
    const Vec Eye{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
    const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
    const Vec F=(Aim+Eye*(-1)).Unit(),Right=Vec{-F.Y,F.X,0}.Unit();
    const auto Up=PosadkaReunion::Gesture::Cross(F,Right);
    const auto R=P+Eye*(-1);
    const float D=R.Dot(F)*std::tan(float(C.Fov)*.00872664626f);
    if (D<=0) return 100.f;
    return std::max(std::abs(R.Dot(Right)),std::abs(R.Dot(Up))*2.39f)/D;
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Cast Actors(argv[1],argv[2]);
    Reading Book;
    while (Book.Page<32) assert(Book.Record(1,true));
    Book.FairKey=Book.DelightsPass=true;
    assert(Book.Record(2,true) && Book.Laundry());
    int Frames=0,Skins=0,Jaw=0,FriendJaw=0;
    float MinGap=1000,MinLens=1000,MaxEnd=0;
    std::puts("phase,sec,cut,tsarev_jaw,utug_jaw,tsarev_h,utug_h,tsarev_frame,utug_frame,floor,left_cm,right_cm,end_cm,gap_cm,lens_cm,palm_cm");
    for (auto Part:{Phase::Alarm,Phase::Shutter,Phase::Impact,Phase::Decide,Phase::Signal,Phase::Miss,Phase::Clear})
    {
        const int Total=Part==Phase::Alarm ? 312:Part==Phase::Clear ? 276:
                        Part==Phase::Shutter ? 188:Part==Phase::Signal ? 240:336;
        struct Sample
        {
            Bones Writer,Partner;
            PosadkaFace::Cue F,U;
            PosadkaFirst::Shot C;
        };
        std::vector<Sample> Ref;
        for (int Hz:{30,60,120})
        {
            Take V;
            V.Begin(Book);
            V.Choice=3;
            V.Cut(Part);V.Clock=int(Part)*2.6;
            assert(V.Route==Exit::Laundry);
            for (int I=0;I<Total;I+=120/Hz)
            {
                assert(V.Now==Part && std::abs(V.T-I/120.)<.000001);
                const bool Skin=Hz==30;
                const auto A=Measure(V,false,Actors,Skin),B=Measure(V,true,Actors,Skin);
                const auto F=Face(V,false),U=Face(V,true);
                const auto C=Camera(V);
                assert(!F.Jaw || !U.Jaw);
                ++Frames;
                if (I%4==0)
                {
                    if (Skin) Ref.push_back({A.Matrices,B.Matrices,F,U,C});
                    const auto& P=Ref[I/4];
                    assert(P.Writer==A.Matrices && P.Partner==B.Matrices && P.F==F && P.U==U);
                    assert(C.Cut==P.C.Cut && C.Fov==P.C.Fov && C.Eye.X==P.C.Eye.X && C.Eye.Y==P.C.Eye.Y &&
                           C.Eye.Z==P.C.Eye.Z && C.Target.X==P.C.Target.X && C.Target.Y==P.C.Target.Y && C.Target.Z==P.C.Target.Z);
                }
                if (Skin)
                {
                    ++Skins;
                    Jaw+=F.Jaw>.1f;
                    FriendJaw+=U.Jaw>.1f;
                    const auto Front=Framing(V,A.Nose),Mate=Framing(V,B.Nose);
                    // Двойной, обратный на проём, одиночные крупности,
                    // отдельно вставки на сумку и аварийный выключатель.
                    if (C.Cut==71 || C.Cut==78) assert(Front<.9f && Mate<.9f);
                    if (C.Cut==72) assert(Framing(V,{-218,-6,140-59*float(V.Closed())})<.01f);
                    if (C.Cut==73 || C.Cut==76) assert(Front<.58f);
                    if (C.Cut==75 || C.Cut==77) assert(Mate<.58f);
                    if (C.Cut==74) assert(Framing(V,{-5,0,105})<.9f && Framing(V,{-5,0,142})<.98f);
                    if (C.Cut==79) assert(Framing(V,{-202,-120,125})<.01f);
                    for (const auto* Hero:{&A,&B})
                    {
                        // Огибающая тела с одеждой остаётся в пределах
                        // пола между стойкой и рамой внутренней роллеты.
                        assert(Hero->Bottom>-.001f && Hero->Bottom<3.f);
                        assert(Hero->Near>-195 && Hero->Far<-33 && Hero->End<202);
                        assert(Hero->Eye>20 && Hero->Head>14);
                    }
                    assert(A.Inner+B.Inner>8);
                    MinGap=std::min(MinGap,A.Inner+B.Inner);
                    MinLens=std::min({A.Eye,B.Eye,MinLens});
                    MaxEnd=std::max({A.End,B.End,MaxEnd});
                    if (I%12==0)
                        std::printf("%d,%.6f,%d,%.4f,%.4f,%.2f,%.2f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",
                            int(Part),V.T,C.Cut,F.Jaw,U.Jaw,A.Nose.Z,B.Nose.Z,Front,Mate,
                            std::min(A.Bottom,B.Bottom),std::min(A.Near,B.Near),std::max(A.Far,B.Far),std::max(A.End,B.End),
                            A.Inner+B.Inner,std::min(A.Eye,B.Eye),std::min(A.Head,B.Head));
                }
                V.Advance(1.f/Hz,Book,0,false);
            }
        }
    }
    assert(Jaw>30 && FriendJaw>30);
    std::fprintf(stderr,"CheckoutCast: %d poses at 30/60/120 Hz, %d body skins, minima %.2f cm pair, %.2f cm lens, %.2f cm side wall\n",
                 2*Frames,2*Skins,MinGap,MinLens,207-MaxEnd);
}
