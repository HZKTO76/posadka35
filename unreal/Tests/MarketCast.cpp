// №38. Репетиция с двумя реальными P35H, без мира UE.
#include "StarletCast.h"
#include "MarketReview.h"
#include "PosadkaMarketProps.h"

namespace
{
using namespace PosadkaMarket;
using StarletReview::Cast;
using StarletReview::Bones;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Bounds
{
    float Error=0,Behind=-1000;
    float Lens=1000,Feet=1000,Inner=1000,Frame=0;
    int Talking=0,Smiling=0;
};
void Measure(const Take& V,bool Friend,const Cast& Actors,Bounds& Limits,bool Skin)
{
    const auto M=Where(Friend);
    const auto& Model=Friend ? Actors.Pilot:Actors.Writer;
    const auto F=Face(V,Friend);
    Bones B{};
    const float Blink=Pose(V,Friend,Actors.Gait,Model,B.data());
    assert(Blink>=0 && F.Lids(Blink)<=1.f && F.Smile>=0.f && F.Smile<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    for (const auto K:B) assert(std::isfinite(K));
    assert(F.Jaw<.001f || std::string_view(V.Who())==(Friend ? "УТЮГ":"ЦАРЁВ"));
    Limits.Talking+=F.Jaw>.1f;
    Limits.Smiling+=F.Smile>.1f;
    if (V.Now==Phase::Miss || V.Now==Phase::Wrong || V.Now==Phase::Arrival) assert(F.Smile==0);
    if (V.Ready() && V.T>2.7) assert(!F.Smile && F.Jaw<.001f);
    const auto C=Camera(V);
    const Vec Eye{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
    const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
    const Vec Axis=(Aim+Eye*(-1)).Unit(),Right=Vec{-Axis.Y,Axis.X,0}.Unit();
    const auto Up=PosadkaReunion::Gesture::Cross(Axis,Right);
    const float A=M.Yaw*.01745329252f,Cos=std::cos(A),Sin=std::sin(A);
    const auto World=[&](Vec P)->Vec
    {
        return {M.X+100*(Sin*P.X+Cos*P.Z),M.Y+100*(Sin*P.Z-Cos*P.X),M.Z+100*P.Y};
    };
    const auto Nose=World(Get(B.data(),4).Point({0,1.64f,.12f}));
    const bool Both=C.Cut==124 || C.Cut==136 || C.Cut==143;
    const bool Single=Friend ? (C.Cut==125 || C.Cut==134 || C.Cut==139):(C.Cut==126 || C.Cut==135 || C.Cut==142);
    if (Both || Single)
    {
        const auto R=Nose+Eye*(-1);
        const float D=R.Dot(Axis)*std::tan(float(C.Fov)*.00872664626f);
        assert(D>0.);
        Limits.Frame=std::max(Limits.Frame,std::max(std::abs(R.Dot(Right)),std::abs(R.Dot(Up))*2.39f)/D);
    }
    const bool Press=Friend && V.Now==Phase::Knock;
    float Contact=1000.f;
    if (!Skin && !Press) return;
    float Base=1000.f;
    for (const auto& Vertex:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto W=World(PosadkaRig::Bone(B.data(),Vertex).Point(Vertex.P));
        Base=std::min(Base,W.Z);
        // Расстояние до объёма столешницы и рамы сверху, сбоку или снизу.
        const float Gap=std::max({std::abs(W.X-53.f)-19.6f,std::abs(W.Y+110.f)-47.5f,W.Z-112.1f,108.f-W.Z});
        if (Press)
        {
            Contact=std::min(Contact,std::sqrt((W+Vec{-208.f,-74.f,-143.f}).Size2()));
            Limits.Behind=std::max(Limits.Behind,W.X-208.f);
        }
        Limits.Inner=std::min(Limits.Inner,Gap);
        Limits.Lens=std::min(Limits.Lens,std::sqrt((W+Eye*(-1)).Size2()));
    }
    if (Press && V.T>=.46 && V.T<=.64) Limits.Error=std::max(Limits.Error,10*Contact);
    assert(Base<3.f);
    Limits.Feet=std::min(Limits.Feet,Base);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast Actors(argv[1],argv[2]);
    // Независимый момент нажатия. В том числе после долгой подсказки
    // и вблизи перехода часов анимации через 1100 секунд.
    for (double Start:{0.,.317,2.099,3.48,11.24,71.4,1099.43,4021.92})
    {
        Take V;
        V.Now=Phase::Knock;
        Bounds Hand;
        for (int I=0;I<=144;++I)
        {
            V.T=I/120.;
            V.Clock=Start+V.T;
            Measure(V,true,Actors,Hand,true);
        }
        assert(Hand.Error>0.f && Hand.Error<1.f && Hand.Behind<.05f);
    }
    const auto Meshes=Props::Objects();
    for (const auto& M:Meshes)
    {
        assert(!M.Vertices.empty() && !M.Indices.empty() && !(M.Indices.size()%3));
        for (const auto I:M.Indices) assert(size_t(I)<M.Vertices.size());
        for (const auto& V:M.Vertices)
        {
            for (float Q:V.Position) assert(std::isfinite(Q));
            const auto* K=V.Normal;
            assert(std::abs(K[0]*K[0]+K[1]*K[1]+K[2]*K[2]-1.f)<.005f);
            assert(V.Position[2]>-.05f);
        }
    }
    std::puts("hz,plan,utug_first,poses,samples,frame_ratio,gap_cm,lens_cm,feet_cm,button_mm,over_mm,tsarev,utug,tsarev_smile,utug_smile");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) for (bool Friend:{false,true})
    {
        auto N=MarketReview::Start(Plan,Friend);
        Bounds A,B;
        int Samples=0;
        for (int I=0;I<Hz*32;++I)
        {
            const bool Skin=I%(Hz/5)==0;
            Measure(N.Market,false,Actors,A,Skin);
            Measure(N.Market,true,Actors,B,Skin);
            Samples+=2*int(Skin)+int(!Skin && N.Market.Now==Phase::Knock);
            MarketReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        const auto Lens=std::min(A.Lens,B.Lens),Frame=std::max(A.Frame,B.Frame),Base=std::min(A.Feet,B.Feet);
        std::printf("%d,%d,%d,%d,%d,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d\n",Hz,Plan,int(Friend),64*Hz,Samples,Frame,
            std::min(A.Inner,B.Inner),Lens,Base,B.Error,10*B.Behind,A.Talking,B.Talking,A.Smiling,B.Smiling);
        std::fflush(stdout);
        assert(A.Talking && B.Talking && A.Smiling && B.Smiling && N.Market.Ready() && N.Market.Pick==Plan);
        assert(Frame<.91f && Lens>20.f && Base>-1.25f && std::min(A.Inner,B.Inner)>0.f);
        assert(B.Error>0.f && B.Error<1.f && B.Behind<.05f);
    }
}
