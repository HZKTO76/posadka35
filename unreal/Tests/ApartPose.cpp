// №93. ApartPose <PosadkaData> <UtugBake> > apart-pose.csv.
#include "PosadkaApartPose.h"
#include "PosadkaCrossCordon.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaApart;
namespace fs=std::filesystem;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};

double Distance(Point A,Point B)
{
    return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
}
struct Space
{
    PosadkaFirst::Mark M;
    double C,S;
    explicit Space(PosadkaFirst::Mark At):M(At),C(std::cos(At.Yaw*Pi/180.)),S(std::sin(At.Yaw*Pi/180.)){}
    Point World(Vec P) const
    {
        return {M.X+100.*(C*P.Z+S*P.X),M.Y+100.*(S*P.Z-C*P.X),M.Z+100.*P.Y};
    }
};
struct Report
{
    Point Previous[2][9]{};
    Span Arms,Legs,Blink,Join,Speed,Contact,Air,Between,Curb,Disc,Knee,Shoulder,Slide,Still,Door,Grate,Boot,Head,Hip,Sole[2],Hands[2];
    double Inside=0.,Back=0.;
    int Tick=0;
    void Inspect(const Take& V,bool U,int Hz,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig)
    {
        const bool Cover=V.Pick==2 && !U;
        const double T=V.ApartTime(),Hit=Cover ? T-X::Shot:-10.;
        const auto F=X::Face(V,U);
        const Space M(X::Where(V,U));
        float B[27*12]{};
        const auto Closed=X::Pose(V,U,Gait,Rig,B);
        for (float A:B) assert(std::isfinite(A));
        Blink.Add(F.Lids(Closed));
        if (Hit>=1.55) assert(Closed==1.f);
        if (std::abs(Hit)<.00001) assert(std::abs(M.M.X-622.)<.01);
        if (T<=1.16)
        {
            float Old[27*12]{};
            auto A=V;
            if (!Tick) {A.Now=Phase::Answer;A.T=6.;}
            const auto Blink0=Tick ? PosadkaStairs::Pose(A,U,Gait,Rig,Old):PosadkaCross::Pose(A,U,Gait,Rig,Old);
            assert(Blink0==Closed && (Tick ? PosadkaStairs::Face(A,U):PosadkaCross::Face(A,U))==F);
            const Space Start(Tick ? PosadkaStairs::Where(A,U):PosadkaCross::Where(A,U));
            for (int I=0;I<27*12;++I) assert(B[I]==Old[I]);
            Join.Add(Distance(M.World({}),Start.World({})));
        }
        const X::Motion::Path R(V,U);
        const double N=Cover ? PosadkaRush::Movement::Run(X::Motion::CoverKey(V),false).Step:R.Steps;
        const double Beat=N-std::floor(N);
        const auto Track=[&](int K,Vec P)
        {
            const auto Q=M.World(P);
            auto& Last=Previous[U][K];
            if (Tick) Speed.Add(Distance(Q,Last)*Hz);
            if (Hit>2.) Still.Add(Distance(Q,Last));
            // Сдвиг по горизонтали во время опоры, исключая переходные кадры.
            if (K>=7 && int(N)%2==(U ? 8-K:K-7) && N>=1. && Beat>.12 && Beat<.72 && Hit<0.)
            {
                const double DX=std::hypot(Q.X-Last.X,Q.Y-Last.Y);
                Slide.Add(DX*Hz);
            }
            Last=Q;
            return Q;
        };
        Track(0,Get(B,4).Point({0,1.65f,.01f}));

        for (int K:{5,9})
        {
            const float S=K==5 ? 1.f:-1.f;
            const auto A=Get(B,K).Point({S*.1803f,1.383f,-.005f});
            const auto E=Get(B,K+1).Point({S*.1803f,1.093f,-.005f});
            const auto W=Get(B,K+2).Point({S*.1803f,.838f,-.005f});
            const auto H=Get(B,K+8).Point({S*.095f,.94f,0});
            const auto L=Get(B,K+9).Point({S*.095f,.5f,0});
            const auto Foot=Get(B,K+10).Point({S*.095f,.08f,0});
            Arms.Add(std::sqrt((E+A*(-1)).Size2())-.29);
            Arms.Add(std::sqrt((W+E*(-1)).Size2())-.255);
            Legs.Add(std::sqrt((L+H*(-1)).Size2())-.44);
            Legs.Add(std::sqrt((Foot+L*(-1)).Size2())-.42);
            const int J=K==5 ? 1:4;
            Track(J,E);Track(J+1,W);Track(J+2,L);Track(K==5 ? 7:8,Foot);
        }
        // Проецируем вершины ботинок на ось между их серединами.
        // При положительном зазоре подошвы не могут пересечься на развороте.
        const auto FootLine=(Get(B,15).Point({.095f,.07f,.064f})+
            Get(B,19).Point({-.095f,.07f,.064f})*(-1)).Unit();
        Span Left,Right;
        auto Drop=V;
        Drop.T=T;Drop.Now=Phase::Stairs;
        const auto Disk=PosadkaStairs::DiskPlace(Drop);
        Span Ground,Edge,Extent,Cap,Arm,Skull,Thigh,Shoes[2],Palm[2];
        for (const auto& J:Rig.Parts[PosadkaRig::Body].Rest)
        {
            const auto Local=PosadkaRig::Bone(B,J).Point(J.P);
            if (J.Joint[0]==15 || J.Joint[0]==16) Left.Add(100.*Local.Dot(FootLine));
            if (J.Joint[0]==19 || J.Joint[0]==20) Right.Add(100.*Local.Dot(FootLine));
            const auto P=M.World(Local);
            Ground.Add(P.Z);
            Edge.Add(P.Y);Extent.Add(P.X);
            if (V.DealMade)
            {
                Door.Add(P.X+295.);
                if (P.Z<1.) Grate.Add(std::abs(P.X-572.)-12.);
            }
            if (T>=1.16 && P.Z<=3.) Disc.Add(std::max(std::abs(P.X-Disk.X)-5.2,std::abs(P.Y-Disk.Y)-3.5));
            if (J.Joint[0]==14 || J.Joint[0]==18) Cap.Add(P.Z);
            if (J.Joint[0]==9) Arm.Add(P.Z);
            if (J.Joint[0]==17) Thigh.Add(P.Z);
            if (J.Joint[0]==4) Skull.Add(P.Z);
            for (int Side:{0,1})
            {
                const int K=J.Joint[0]-4*Side;
                if (K==15 || K==16) Shoes[Side].Add(P.Z);
                if (K==7 || K==8 || J.Joint[0]==21+Side || J.Joint[0]==23+Side) Palm[Side].Add(P.Z);
            }
        }
        if (Hit<0.) Boot.Add(Left.Lo-Right.Hi);
        if (Hit>1.04 || Tick%(Hz/10)==0)
            for (int Part:{PosadkaRig::Hair,PosadkaRig::Face}) for (const auto& J:Rig.Parts[Part].Rest)
            {
                const auto P=M.World(PosadkaRig::Bone(B,J).Point(J.P));
                Ground.Add(P.Z);Edge.Add(P.Y);Extent.Add(P.X);Skull.Add(P.Z);
                if (V.DealMade) Door.Add(P.X+295.);
            }
        if (!U) {Inside=Edge.Lo;Back=Extent.Lo;}
        else Between.Add(std::hypot(std::max(0.,Inside-Edge.Hi),std::max(0.,Back-Extent.Hi)));
        // Край тротуара на −148 см, кромка перил на +184 см.
        Curb.Add(std::min(148.+Edge.Lo,184.-Edge.Hi));
        if (Cover && N>0. && Hit<=.23 && Beat>.721) Air.Add(Ground.Lo);
        else Contact.Add(Ground.Lo);
        if (Hit>.68 && Hit<.99) Knee.Add(Cap.Lo);
        if (Hit>2.)
        {
            Shoulder.Add(Arm.Lo);Head.Add(Skull.Lo);Hip.Add(Thigh.Lo);
            for (int Side:{0,1}) {Sole[Side].Add(Shoes[Side].Lo);Hands[Side].Add(Palm[Side].Lo);}
        }
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    BridgeRig(Rig[0]);BridgeRig(Rig[1]);
    for (const auto& P:PosadkaCross::Cordon::Fence().Vertices) assert(P.Position[1]<-197.f);
    std::puts("hz,tower,ending,poses,join_cm,peak_cm_s,contact_lo_cm,contact_hi_cm,flight_cm,between_cm,curb_cm,disk_cm,door_cm,grate_cm,boot_cm,knee_cm,arm_cm,ankle_cm_s,rest_cm,head_cm,thigh_cm,left_shoe_cm,right_shoe_cm,left_hand_cm,right_hand_cm");
    for (int Hz:{30,60,120}) for (bool Tower:{false,true}) for (int Pick:{1,2,3})
    {
        Take V;
        V.Pick=Pick;V.DealMade=Tower;V.Split=true;V.Now=Phase::Answer;V.Pass=true;V.T=6.-1./Hz;
        V.Clock=42.+Hz*.39;
        assert(V.Advance(1./Hz,0,false,false) && V.Now==Phase::Apart);
        Report R;
        for (;R.Tick<=9*Hz;++R.Tick)
        {
            R.Inspect(V,false,Hz,Gait,Rig[0]);
            R.Inspect(V,true,Hz,Gait,Rig[1]);
            if (R.Tick!=9*Hz) V.Advance(1./Hz,0,false,false);
        }
        assert(V.Now==Phase::LastFrame);
        for (bool U:{false,true})
        {
            const auto M=X::Where(V,U);
            const float EndX=U ? (Pick==1 ? 0.f:-245.f):(Pick==2 ? 713.f:807.f);
            const float EndY=U ? (Pick==1 ? -47.f:-60.f):(Pick==2 ? 64.f:86.f);
            assert(std::hypot(M.X-EndX,M.Y-EndY)<.01f);
        }
        std::printf("%d,%d,%d,%d,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
            Hz,int(Tower),Pick+7,2*R.Tick,R.Join.Hi,R.Speed.Hi,R.Contact.Lo,R.Contact.Hi,Pick==2 ? R.Air.Hi:0.,
            R.Between.Lo,R.Curb.Lo,R.Disc.Lo,Tower ? R.Door.Lo:0.,Tower ? R.Grate.Lo:0.,R.Boot.Lo,
            Pick==2 ? R.Knee.Lo:0.,Pick==2 ? R.Shoulder.Hi:0.,R.Slide.Hi,Pick==2 ? R.Still.Hi:0.,Pick==2 ? R.Head.Hi:0.,
            Pick==2 ? R.Hip.Hi:0.,Pick==2 ? R.Sole[0].Hi:0.,Pick==2 ? R.Sole[1].Hi:0.,
            Pick==2 ? R.Hands[0].Hi:0.,Pick==2 ? R.Hands[1].Hi:0.);
        std::fflush(stdout);
        assert(R.Arms.Within(-.00001,.00001) && R.Legs.Within(-.00001,.00001));
        assert(R.Join.Within(0.,.0001) && R.Blink.Within(0.,1.));
        assert(R.Speed.Within(0.,800.) && R.Slide.Within(0.,.01));
        assert(R.Contact.Within(-.015,.025) && R.Boot.Lo>2.);
        assert(R.Between.Lo>1. && R.Curb.Lo>3. && R.Disc.Lo>15.);
        if (Tower) assert(R.Door.Lo>4. && R.Grate.Lo>0.);
        if (Pick==2)
        {
            assert(R.Air.Within(-.015,4.5) && R.Still.Within(0.,.0001));
            assert(R.Knee.Lo<1.6 && R.Shoulder.Hi<1.7);
            assert(R.Head.Hi<2. && R.Hip.Hi<2.);
            for (int Side:{0,1}) assert(R.Sole[Side].Hi<1.5 && R.Hands[Side].Hi<3.);
        }
    }
}
