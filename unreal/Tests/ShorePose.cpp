// №93. ShorePose <PosadkaData> <UtugBake> > shore-pose.csv.
#include "PosadkaShorePose.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaShore;
namespace fs=std::filesystem;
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
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
struct Report
{
    Span BoneError,Speed,Blink,Gap[2],Plank,Edge,Head[2],Heave,Still;
    Span First[2],Strike,Radius,Water,Reach;
    Point Previous[2][25]{};
    std::vector<Point> Skin;
    double Inspect(double T,bool U,bool Signal,int Hz,const PosadkaGait::Library& Gait,
                   const PosadkaRig::Model& Rig,const Joint* Bind)
    {
        const Space M(X::Where(T,U));
        Bones B{};
        const auto Lids=X::Pose(T,U,Signal,Gait,Rig,B.data());
        const auto F=X::Face(T,U,Signal);
        Blink.Add(F.Lids(Lids));
        if (Signal && T<=(U ? PosadkaSummit::Take::Deadline:X::Heard))
        {
            Bones Before{};
            assert(Lids==X::Pose(T,U,false,Gait,Rig,Before.data()));
            assert(Before==B && F==X::Face(T,U,false));
        }
        for (int K=0;K<25;++K)
        {
            const auto A=Get(B.data(),K);
            const auto Axis=PosadkaReunion::Gesture::Axes::Read(A);
            assert(std::abs(Axis.X.Size2()-1.f)<.00003f && std::abs(Axis.Y.Size2()-1.f)<.00003f &&
                std::abs(Axis.Z.Size2()-1.f)<.00003f &&
                PosadkaReunion::Gesture::Cross(Axis.X,Axis.Y).Dot(Axis.Z)>.99997f);
            const auto P=M.World(A.Point(Bind[K].Rest));
            if (K) BoneError.Add(Distance(P,M.World(Get(B.data(),Bind[K].Parent).Point(Bind[K].Rest))));
            if (Hz && T>0.) Speed.Add(Hz*Distance(P,Previous[U][K]));
            if (Hz) Previous[U][K]=P;
        }
        const auto Face=M.World(Get(B.data(),4).Point({0,1.648f,.09f}));
        Head[U].Add(Face.Z+635.);
        if (!U)
        {
            for (int K:{7,11}) Water.Add(M.World(Get(B.data(),K).Point(Bind[K].Rest)).Z+635.);
            return 0.;
        }
        Heave.Add(M.World(Get(B.data(),5).Point(Bind[5].Rest)).Z+635.);
        const auto& Body=Rig.Parts[PosadkaRig::Body];
        Skin.clear();
        Span Low[2];
        for (const auto& J:Body.Rest)
        {
            const auto P=M.World(PosadkaRig::Bone(B.data(),J).Point(J.P));
            Skin.push_back(P);
            if (P.Y>=5880.)
            {
                const int Side=P.X<-88. ? 1:0;
                Low[Side].Add(P.Z+613.);
                Plank.Add(P.Z+613.);
                Radius.Add(std::abs(P.X+88.));
                Reach.Add(P.Y-5880.);
            }
            if (P.Z<-613.) Edge.Add(5880.-P.Y);
        }
        // Рёбра треугольников могут проходить через угол доски, даже если
        // обе вершины снаружи. Проверяем высоту в плоскости переднего края.
        for (size_t I=0;I<Body.Index.size();I+=3)
        {
            auto A=Skin[Body.Index[I+2]];
            for (size_t J:{0,1,2})
            {
                const auto D=Skin[Body.Index[I+J]];
                if ((A.Y>=5880.)!=(D.Y>=5880.))
                    Plank.Add(A.Z+613.+(D.Z-A.Z)*(5880.-A.Y)/(D.Y-A.Y));
                A=D;
            }
        }
        Gap[0].Add(Low[0].Lo);
        if (T>=1.16 && (!Signal || T<=2.77 || T>=4.2)) Gap[1].Add(Low[1].Lo);
        for (int I:{0,1})
        {
            if (I && (T<1.16 || (Signal && T>2.77 && T<4.2))) continue;
            const auto Wrist=M.World(Get(B.data(),I ? 11:7).Point(Bind[I ? 11:7].Rest));
            Still.Add(Distance(Wrist,{I ? -117.8:-58.2,5876.5,-609.75}));
        }
        for (int I:{0,1})
        {
            const double Hit=I ? X::SecondKnock:X::FirstKnock;
            if (Signal && T>Hit-.23 && T<Hit-.09) First[I].Add(Low[1].Lo);
            if (Signal && std::abs(T-Hit)<.0000001) Strike.Add(Low[1].Lo);
        }
        return Low[1].Lo;
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    const auto Steps=fs::path(argv[1])/"runtime/hero.gait";
    Load(Gait,Steps);
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    Joint Bind[25]{};
    std::ifstream In(Steps,std::ios::binary);
    assert(In.seekg(32).read(reinterpret_cast<char*>(Bind),sizeof(Bind)));
    std::puts("hz,signal,poses,peak_cm_s,joint_error_cm,top_cm,front_cm,left_cm,right_cm,reach_cm,width_cm,first_cm,second_cm,hit_cm,heave_cm,face0_cm,face1_cm,wrist0_cm");
    for (int Hz:{30,60,120}) for (bool Signal:{false,true})
    {
        Report R;
        for (int Tick=0;Tick<=6*Hz;++Tick)
            for (bool U:{false,true}) R.Inspect(double(Tick)/Hz,U,Signal,Hz,Gait,Rig[U],Bind);
        const auto Touch=R.Inspect(1.16,true,Signal,0,Gait,Rig[1],Bind);
        assert(Touch<.02 && R.Inspect(1.15,true,Signal,0,Gait,Rig[1],Bind)>Touch);
        if (Signal)
            for (double Hit:{X::FirstKnock,X::SecondKnock})
            {
                const auto At=R.Inspect(Hit,true,true,0,Gait,Rig[1],Bind);
                for (double D:{-.01,.01}) assert(R.Inspect(Hit+D,true,true,0,Gait,Rig[1],Bind)>At);
            }
        std::printf("%d,%d,%d,%.3f,%.6f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.4f,%.2f,%.2f,%.2f,%.2f\n",
            Hz,int(Signal),2*(6*Hz+1),R.Speed.Hi,R.BoneError.Hi,R.Plank.Lo,R.Edge.Lo,R.Gap[0].Hi,R.Gap[1].Hi,
            R.Reach.Hi,R.Radius.Hi,Signal ? R.First[0].Hi:0.,Signal ? R.First[1].Hi:0.,Signal ? R.Strike.Hi:0.,
            R.Heave.Hi-R.Heave.Lo,R.Head[0].Lo,R.Head[1].Lo,R.Water.Lo);
        std::fflush(stdout);
        assert(R.Blink.Within(0.,1.) && R.BoneError.Within(0.,.0001));
        assert(R.Speed.Within(0.,200.) && R.Still.Within(0.,.002));
        assert(R.Edge.Lo>1. && R.Plank.Lo>=0. && R.Heave.Hi-R.Heave.Lo>22.);
        assert(R.Radius.Hi<110. && R.Reach.Hi<35.);
        for (int I:{0,1}) assert(R.Gap[I].Within(0.,.02) && R.Head[I].Lo>12.);
        assert(R.Water.Lo>10.);
        if (Signal)
        {
            assert(R.Strike.Within(0.,.02) && R.First[0].Hi>15. && R.First[1].Hi>12.);
            assert(X::Face(4.74,false,true).Glance>X::Face(4.74,false,false).Glance+.3f);
        }
    }
}
