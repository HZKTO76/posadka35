#include "BillReview.h"
#include "WardExport.h"
#include "../Source/Posadka35/PosadkaBillStage.h"
#include "../Source/Posadka35/PosadkaBillGate.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cstdio>
#include <iterator>

namespace
{
namespace S=PosadkaBill;
namespace fs=std::filesystem;
using namespace PosadkaRig;
template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}
void Frame(const S::Take& V)
{
    const auto C=S::Camera(V);
    const auto A=S::Actor(V);
    std::printf("%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%.5f,%.5f,%.5f,%.5f",
        C.Eye.X,C.Eye.Y,C.Eye.Z,C.Target.X,C.Target.Y,C.Target.Z,C.Fov,C.Cut,A.X,A.Y,A.Z,A.Yaw);
    for (int I=0;I<5;++I)
    {
        const auto P=S::Prop(V,I);
        std::printf(",1,%.6f,%.6f,%.6f,0,0",P.X,P.Y,P.Z);
    }
    int I=0;
    for (const auto& L:S::Lamps)
        std::printf(",%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",L.P.X,L.P.Y,L.P.Z,L.R,L.G,L.B,S::Output(V,I++));
    std::puts("");
}
void Signs()
{
    // Наружные края обеих табличек, включая окантовку и запас в 1 см.
    // Камера сохраняет горизонтальный угол даже при широкой картинке.
    S::Take V;
    V.Now=S::Phase::Fork;
    double Max=0.;
    for (int Y=132;Y<=363;++Y)
    {
        V.Y=Y;
        const auto C=S::Camera(V);
        const double Pitch=std::atan2(C.Eye.Z-C.Target.Z,C.Target.Y-C.Eye.Y);
        const double Half=std::tan(C.Fov*std::acos(-1.)/360.);
        for (double Z:{244.,280.}) for (double D:{595.,604.})
        {
            const double Run=D-C.Eye.Y,Up=Z-C.Eye.Z;
            const double Depth=Run*std::cos(Pitch)-Up*std::sin(Pitch);
            assert(Depth>0. && 215.<.95*Half*Depth);
            const double Height=(Up*std::cos(Pitch)+Run*std::sin(Pitch))*2.4/(Half*Depth);
            assert(std::abs(Height)<.95);
            Max=std::max(Max,Height);
        }
    }
    std::fprintf(stderr,"Bill signs: %.2f px top margin at 576x240\n",120.*(1.-Max));
}
void Gate(const fs::path& File)
{
    const auto M=S::Props::PanelMesh();
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X)<92 && std::abs(Y)<2 && Z>0 && Z<77.2);
    }
    std::fprintf(stderr,"BillGate: %zu tris per leaf\n",M.Indices.size()/3);
    if (File.empty()) return;
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
}
}
int main(int argc,char** argv)
{
    using namespace BillReview;
    if (argc<3 || argc>7) return 2;
    Model Friend;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Friend,fs::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(Friend) && PosadkaOral::Fit(Friend,true));
    std::array<float,27*12> B{};
    if (argc>=5)
    {
        const int Choice=argc>=6 ? std::atoi(argv[5]):2;
        const bool Miss=argc==7;
        if ((Choice!=1 && Choice!=2) || (Miss && std::string_view(argv[6])!="--miss")) return 2;
        const auto V=At(std::atoi(argv[4]),Choice,Miss);
        const auto C=S::Face(V);
        const float Closed=C.Lids(S::Pose(V,Gait,Friend,B.data()));
        WardSkin(fs::path(argv[3])/"utug.bin",Friend,B,C,Closed,true,false);
        Frame(V);
        return 0;
    }
    Signs();
    Gate(argc==4 ? fs::path(argv[3])/"bill-gate.p35":fs::path{});
    Section Hands;
    for (const auto& P:Friend.Parts[Body].Rest)
        for (int I=0;I<4;++I)
        {
            const int J=P.Joint[I];
            if (P.Weight[I] && ((J>=6 && J<=8) || (J>=10 && J<=12) || (J>=21 && J<=24)))
            {
                Hands.Rest.push_back(P);break;
            }
        }
    assert(Hands.Rest.size()>3000);
    int Poses=0;
    float Low=1.e4f,High=-1.e4f;
    std::puts("door,miss,hz,time,phase,cut,x_cm,y_cm,speed,jaw,handle_min_mm,handle_max_mm");
    for (int Door:{1,2}) for (bool Miss:{false,true})
    {
        std::array<S::Take,Ticks/4> Base{};
        for (int Rate:{30,60,120})
        {
            auto V=Start();
            for (int I=0;I<Ticks;I+=120/Rate)
            {
                const auto C=S::Face(V);
                const auto View=S::Camera(V);
                const auto Closed=C.Lids(S::Pose(V,Gait,Friend,B.data()));
                for (float X:B) assert(std::isfinite(X));
                assert(Closed>=0 && Closed<=1.0001 && !C.Smile);
                if (I%4==0)
                {
                    auto& P=Base[I/4];
                    if (Rate==30) P=V;
                    assert(P.Now==V.Now && P.X==V.X && P.Y==V.Y && P.Caught==V.Caught &&
                        P.Path==V.Path && S::Face(P)==C && S::Camera(P).Cut==View.Cut);
                }
                float Gap[2]={-1,-1};
                if (V.Holding())
                {
                    Gap[0]=Gap[1]=1000;
                    Skin(Hands,B.data(),0.f,[&](size_t,Vec P,Vec,Vec)
                    {
                        const float Side=std::abs(P.Y)-20.f;
                        const float Top=std::hypot(P.X+float(PosadkaWard::AtHead)+109.f,P.Z-97.f)-2.37f;
                        const float D=Side>0 && Top>0 ? std::hypot(Side,Top):std::max(Side,Top);
                        Gap[P.Y>0]=std::min(Gap[P.Y>0],D*10);
                    });
                    if (Gap[1]<Gap[0]) std::swap(Gap[0],Gap[1]);
                    Low=std::min(Low,Gap[0]);High=std::max(High,Gap[1]);
                }
                if (I%12==0) std::printf("%d,%d,%d,%.1f,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                    Door,int(Miss),Rate,I/120.,int(V.Now),View.Cut,V.X,V.Y,std::hypot(V.VX,V.VY),C.Jaw,Gap[0],Gap[1]);
                ++Poses;
                V.Advance(1./Rate,Keys(I,Door,Miss));
            }
            assert(V.Caught!=Miss && V.Ready() && V.Choice==Door && V.Y==883.);
        }
    }
    std::fprintf(stderr,"BillCast: %d poses, %.4f..%.4f mm grip\n",Poses,Low,High);
    assert(Low>0 && High<.8f);
}
