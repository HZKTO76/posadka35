// №57. P35H обоих героев, смартфоны и восемь ударов и кадр 2,39:1.
#include "../Source/Posadka35/PosadkaEightStage.h"
#include "EightReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaEight;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Cast
{
    PosadkaRig::Model Rig[2];
    PosadkaGait::Library Gait;
    Cast(std::filesystem::path Data,std::filesystem::path Pilot)
    {
        const auto Load=[](auto& Asset,const std::filesystem::path& File)
        {
            std::ifstream In(File,std::ios::binary);
            std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
            assert(In && Asset.Load(Bytes.data(),Bytes.size()));
        };
        Load(Rig[0],Data/"runtime/hero.rig");
        Load(Rig[1],Pilot/"runtime/utug.rig");
        Load(Gait,Data/"runtime/hero.gait");
    }
};

struct Lens
{
    Vec Eye,Axis,Across,Up;
    double Scale;
    explicit Lens(const Shot& C)
    {
        Eye={float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
        const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
        Axis=(Aim+Eye*(-1)).Unit();
        Across=Vec{-Axis.Y,Axis.X,0}.Unit();
        Up=PosadkaReunion::Gesture::Cross(Across,Axis);
        Scale=std::tan(C.Fov*.00872664626);
    }
    double Project(Vec P) const
    {
        const Vec R=P+Eye*(-1);
        const double Depth=R.Dot(Axis);
        assert(Depth>10.);
        return std::max(std::abs(double(R.Dot(Across))),2.39*std::abs(R.Dot(Up)))/(Depth*Scale);
    }
};

struct Report
{
    unsigned Cuts=0,Strikes=0;
    int Poses=0,Talk[2]{},Touches=0,Edges=0;
    float Floor=100,Speed=0,LensSq=1.e6f,Gap=0.f,Table=100,PhoneSq=0.f,Look=1.f;
    double Frame=0.,Insert=0.,Crown=0.,SightSq=1.e6;
    bool Down=false;
    Vec Last[2][2]{};
    void Visit(const Take& V,const Cast& R,int Hz)
    {
        const auto C=Camera(V);
        const int Cut=C.Cut;
        assert(Cut>=352 && Cut<=360);
        Cuts|=1u<<(Cut-352);
        const Lens L(C);
        const bool Touch=Stroke(V)>.999999f;
        if (Touch)
        {
            assert(V.Good && V.Last>=0 && V.Last<8);
            Strikes|=1u<<V.Last;
            if (!Down) ++Edges;
            ++Touches;
        }
        Down=Touch;
        for (bool Friend:{false,true})
        {
            const auto& Rig=R.Rig[Friend];
            const auto M=Where(V,Friend);
            const Vec Actor{M.X,M.Y,M.Z};
            const auto F=Face(V,Friend);
            float B[27*12]{};
            const float Blink=Pose(V,Friend,R.Gait,Rig,B);
            for (float A:B) assert(std::isfinite(A));
            assert(F.Lids(Blink)>=0.f && F.Lids(Blink)<=1.f && F.Jaw>=0.f && F.Jaw<=1.f);
            if (F.Jaw>.01f)
            {
                assert(V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev));
                ++Talk[Friend];
            }
            if (V.Ready()) assert(!F.Smile && !F.Tension && !F.Jaw);
            const auto Head=Get(B,4);
            const auto Phone=Receiver(Friend);
            const bool Screen=Cut==(Friend ? 356:355);
            if (Screen || (Friend && Cut==354))
                for (float Y:{-7.5f,7.5f}) for (float Z:{-3.65f,3.65f})
                    Insert=std::max(Insert,L.Project(Phone.Point(-.42f,Y,Z).UE(100)+Actor));
            if (!Friend && Cut==357)
            {
                for (float Y:{7.f,33.f}) for (float X:{64.f,69.f})
                    Insert=std::max(Insert,L.Project(Actor+Vec{X,Y,103.f}));
            }
            if (!Friend && (Cut==357 || Cut==358))
                Insert=std::max(Insert,L.Project(Actor+StrikePoint(V).UE(100)));
            const Vec ScreenCentre=Phone.Point(-.42f,0,0).UE(100)+Actor;
            const Vec Ray=(ScreenCentre+L.Eye*(-1)).Unit();
            if (V.Now==Phase::Count)
            {
                const auto Centre=(Rig.Centers[0]+Rig.Centers[1])*.5f;
                const auto Eyes=Head.Point(Centre).UE(100)+Actor;
                const auto Target=(ScreenCentre+Eyes*(-1)).Unit();
                const auto Gaze=Head.Rotate((Get(B,25).Rotate({0,0,1})+Get(B,26).Rotate({0,0,1})).Unit()).UE();
                Look=std::min(Look,Gaze.Dot(Target));
            }
            if (Friend ? (Cut==352 || Cut==354):(Cut==353 || Cut==359 || Cut==360))
            {
                for (auto Q:Rig.Centers) Frame=std::max(Frame,L.Project(Head.Point(Q).UE(100)+Actor));
                for (const auto& H:Rig.Parts[PosadkaRig::Hair].Rest)
                {
                    const auto Rho=Head.Point(H.P).UE(100)+Actor+L.Eye*(-1);
                    Crown=std::max(Crown,-2.39*Rho.Dot(L.Up)/(Rho.Dot(L.Axis)*L.Scale));
                }
            }
            for (int I:{0,1})
            {
                const float X=I ? -.1803f:.1803f;
                const auto A=Get(B,2).Point({X,1.383f,-.005f});
                const auto E=Get(B,I ? 10:6).Point({X,1.093f,-.005f});
                const auto H=Get(B,I ? 11:7).Point({X,.838f,-.005f});
                assert(std::abs((E+A*(-1)).Size2()-.29f*.29f)<.0001f);
                assert(std::abs((H+E*(-1)).Size2()-.255f*.255f)<.0001f);
                auto& Prev=Last[Friend][I];
                if (Prev.Y>0) Speed=std::max(Speed,std::sqrt((Prev+H*(-1)).Size2())*Hz);
                Prev=H;
            }
            ++Poses;
            const auto Tip=StrikePoint(V).UE(100);
            float Nearest=100.f,Held[2]{100.f,100.f};
            const auto& Vertices=Rig.Parts[PosadkaRig::Body].Rest;
            for (const auto& Vertex:Vertices)
            {
                const auto Local=PosadkaRig::Bone(B,Vertex).Point(Vertex.P);
                const auto Q=Local.UE(100),D=Q+Actor+L.Eye*(-1);
                Floor=std::min(Floor,Q.Z);
                LensSq=std::min(LensSq,D.Size2());
                if (Screen && D.Dot(Ray)>0 && D.Dot(Ray)<22.f)
                    SightSq=std::min(SightSq,double((D+Ray*(-D.Dot(Ray))).Size2()));
                if (Screen)
                {
                    // Project onto the display from the cut's actual optical centre.
                    // Both thumbs must stay clear of the digits and the eight cells.
                    const Vec Axis=Phone.Forward.UE();
                    const float Depth=D.Dot(Axis);
                    const float Plane=(ScreenCentre+L.Eye*(-1)).Dot(Axis);
                    if (Depth>9.f && Depth<Plane)
                    {
                        const Vec On=L.Eye+D*(Plane/Depth)+ScreenCentre*(-1);
                        const float Y=On.Dot(Phone.Right.UE()),Z=On.Dot(Phone.Up.UE());
                        assert(std::abs(Y)>5.38f || Z>.62f || Z<-1.6f);
                    }
                }
                if (Q.X<23) continue;
                if (!Friend)
                {
                    Table=std::min(Table,std::max({33.f-Q.X,3.f-Q.Y,Q.Z-102.f}));
                    if (Touch) Nearest=std::min(Nearest,(Q+Tip*(-1)).Size2());
                }
                if (Q.Z<122.f || Q.Z>145.f) continue;
                // As in PassengerClearance, track each end of the bounding box.
                const auto W=(Local+Phone.Centre*(-1))*100.f;
                const float Y=W.Dot(Phone.Right);
                const Vec GapToBody{std::max(0.f,std::abs(W.Dot(Phone.Forward))-.425f),
                    std::max(0.f,std::abs(Y)-7.5f),std::max(0.f,std::abs(W.Dot(Phone.Up))-3.65f)};
                auto& Bound=Held[Y>0];
                Bound=std::min(Bound,GapToBody.Size2());
            }
            if (!Friend && Touch) Gap=std::max(Gap,std::sqrt(Nearest));
            PhoneSq=std::max(PhoneSq,Friend ? std::max(Held[0],Held[1]):Held[0]);
        }
    }
};

unsigned Run(const Cast& R,int Hz,int Plan)
{
    Report L;
    auto N=EightReview::Start(Plan);
    const auto& V=N.Eight;
    for (int I=0;I<EightReview::Length*120;I+=120/Hz)
    {
        L.Visit(V,R,Hz);
        EightReview::Next(N,Plan,I,Hz);
    }
    assert(V.Ready() && V.Pick==EightReview::Choice(Plan));
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.4f,%.4f,%.3f,%d,%d,%d,%.5f,%.4f,%.5f,%.4f,%d,%u,%.4f,%.3f\n",Hz,Plan,L.Poses,
        std::popcount(L.Cuts),L.Floor,std::sqrt(L.LensSq),L.Frame,L.Insert,L.Speed,L.Talk[0],L.Talk[1],
        L.Touches,L.Gap,L.Crown,L.Table,std::sqrt(L.PhoneSq),L.Edges,L.Strikes,L.Look,std::sqrt(L.SightSq));
    std::fflush(stdout);
    assert(L.Talk[0] && L.Talk[1] && L.Touches);
    assert(L.Strikes==255u && L.Edges==(Plan>=3 ? 10:8));
    assert(L.Crown<.9 && L.Floor>-.1f && L.LensSq>100.f && L.Frame<1. && L.Insert<1.);
    assert(L.Speed<.9f && L.Gap<.001f && L.Table>-.001f);
    assert(L.PhoneSq<.01f && L.SightSq>4. && L.Look>.96f);
    return L.Cuts;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,cuts,floor_cm,lens_cm,eye_frame,insert_frame,wrist_m_s,tsarev,utug,touch_frames,contact_cm,crown_frame,table_cm,phone_box_cm,strikes,mask,look_dot,screen_ray_cm");
    for (int Hz:{30,60,120})
    {
        // After two misses the wall clock keeps running but the count waits
        // for actual input. Holding the pause must not repeat the last tap.
        Take Slow;
        Slow.Now=Phase::Count;Slow.Misses=2;
        int Taps=0;
        bool Down=false;
        for (int I=0;I<Hz*6;++I)
        {
            Slow.Advance(1./Hz,0,I==Hz || I==2*Hz || I==4*Hz || I==5*Hz);
            const bool Contact=Stroke(Slow)>.999999f;
            if (Contact && !Down) ++Taps;
            Down=Contact;
            if (I==3*Hz) assert(Slow.Hits==2 && Slow.Focus() && !Contact);
        }
        assert(Taps==4 && Slow.Bar==1 && Slow.Now==Phase::Count);
        unsigned Cuts=0;
        for (int I:{1,2,3,4}) Cuts|=Run(R,Hz,I);
        assert(Cuts==0x1ff);
    }
}
