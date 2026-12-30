// №36. Репетиция с двумя реальными P35H, без мира UE.
#include "StarletCast.h"
#include "SpotReview.h"

namespace
{
using namespace PosadkaSpot;
using StarletReview::Cast;
using StarletReview::Bones;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
struct Bounds
{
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
    if (V.Now==Phase::Miss || V.Now==Phase::Run || V.Now==Phase::Opening) assert(F.Smile==0);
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
    const bool Both=C.Cut==100 || C.Cut==103 || C.Cut==108 || C.Cut==110;
    if (Both || C.Cut==101 || C.Cut==102 || C.Cut==107 || C.Cut==109)
    {
        assert(Eye.X<M.X);
        if (Both || (C.Cut==101)==Friend)
        {
            const auto R=Nose+Eye*(-1);
            const float D=R.Dot(Axis)*std::tan(float(C.Fov)*.00872664626f);
            assert(D>0.);
            Limits.Frame=std::max(Limits.Frame,std::max(std::abs(R.Dot(Right)),std::abs(R.Dot(Up))*2.39f)/D);
        }
    }
    if (!Skin) return;
    float Base=1000.f;
    for (const auto& Vertex:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto W=World(PosadkaRig::Bone(B.data(),Vertex).Point(Vertex.P));
        Base=std::min(Base,W.Z);
        Limits.Inner=std::min(Limits.Inner,Friend ? W.Y:-W.Y);
        Limits.Lens=std::min(Limits.Lens,std::sqrt((W+Eye*(-1)).Size2()));
    }
    assert(Base<3.f);
    Limits.Feet=std::min(Limits.Feet,Base);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const Cast Actors(argv[1],argv[2]);
    std::puts("hz,plan,poses,samples,frame_ratio,gap_cm,lens_cm,feet_cm,tsarev,utug,tsarev_smile,utug_smile");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3})
    {
        auto N=SpotReview::Start(Plan);
        Bounds A,B;
        int Samples=0;
        for (int I=0;I<Hz*23;++I)
        {
            const bool Skin=Hz==120 && Plan==1;
            Measure(N.Spot,false,Actors,A,Skin);
            Measure(N.Spot,true,Actors,B,Skin);
            Samples+=2*int(Skin);
            SpotReview::Next(N,Plan,I*(120/Hz),Hz);
        }
        const auto Lens=std::min(A.Lens,B.Lens),Frame=std::max(A.Frame,B.Frame),Base=std::min(A.Feet,B.Feet);
        std::printf("%d,%d,%d,%d,%.4f,%.3f,%.3f,%.3f,%d,%d,%d,%d\n",Hz,Plan,46*Hz,Samples,Frame,
            Samples ? A.Inner+B.Inner:0.f,Samples ? Lens:0.f,Samples ? Base:0.f,A.Talking,B.Talking,A.Smiling,B.Smiling);
        std::fflush(stdout);
        assert(A.Talking && B.Talking && A.Smiling && B.Smiling && N.Spot.Ready() && N.Spot.Hits==3);
        assert(Frame<.91f && Lens>33.f && Base>-1.25f && A.Inner+B.Inner>5.f);
    }
}
