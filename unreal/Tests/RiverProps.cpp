#include "../Source/Posadka35/PosadkaRiverProps.h"
#include "../Source/Posadka35/PosadkaRiver.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
using namespace PosadkaRiver;
using namespace PosadkaRiver::Props;
void Measure(const std::filesystem::path& Out,const char* Part,Mesh M,double X=0,double Y=0,
             double Z=0,double Yaw=0,double Pitch=0)
{
    const auto Rotate=[&](auto& V)
    {
        const double U=V[0]*std::cos(Pitch)-V[2]*std::sin(Pitch);
        const double H=V[0]*std::sin(Pitch)+V[2]*std::cos(Pitch);
        V[0]=float(U*std::cos(Yaw)-V[1]*std::sin(Yaw));
        V[1]=float(U*std::sin(Yaw)+V[1]*std::cos(Yaw));
        V[2]=float(H);
    };
    assert(M.Indices.size()%3==0 && !M.Indices.empty());
    for (auto& V:M.Vertices)
    {
        Rotate(V.Position);Rotate(V.Normal);
        V.Position[0]+=float(X);V.Position[1]+=float(Y);V.Position[2]+=float(Z);
        const auto [A,B,C]=V.Normal;
        assert(std::abs(A*A+B*B+C*C-1)<1.e-4);
        assert(std::isfinite(V.Position[0]+V.Position[1]+V.Position[2]) && V.Position[2]>=-.01f);
        for (float F:V.UV) assert(F>=-13 && F<=-12);
    }
    for (size_t I=0;I<M.Indices.size();I+=3)
    {
        using namespace PosadkaStory::FirstDeck::Detail;
        const auto Read=[&](int J)
        {
            const auto [A,B,C]=M.Vertices.at(M.Indices[I+J]).Position;
            return PosadkaStory::Handset::Point{A,B,C};
        };
        const auto N=Cross(Minus(Read(1),Read(0)),Minus(Read(2),Read(0)));
        assert(N.X*N.X+N.Y*N.Y+N.Z*N.Z>1.e-12);
    }
    std::ofstream File(Out/Part,std::ios::binary);
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    File.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    File.write(reinterpret_cast<const char*>(M.Vertices.data()),36*M.Vertices.size());
    File.write(reinterpret_cast<const char*>(M.Indices.data()),4*M.Indices.size());
    File.close();
    assert(File);
    std::printf("%s,%zu,%zu,%zu\n",Part,M.Vertices.size(),M.Indices.size()/3,
        M.Vertices.size()*36+M.Indices.size()*4);
}

void Boundaries()
{
    Visit V;
    const double A=std::cos(Bus.Yaw),B=std::sin(Bus.Yaw);
    for (double S:{-18.,-14.,-11.,-8.,-6.,0.,20.})
    for (double R:{-4.,0.,3.09,3.11}) for (double F:{-1.,1.})
    {
        V.Road(Bus.X+S*A-R*B,Bus.Y+S*B+R*A,F*A,F*B);
        assert(V.Stopped==(S>=-15. && S<=-7. && std::abs(R)<=3.1 && F>0.));
    }
    for (int N:{16,17})
    {
        const auto L=N==16 ? Bank:Landing;
        for (bool Still:{false,true}) for (bool Facing:{false,true}) for (double S:{-.8,0.,.7,1.2,2.,2.2,2.7})
        {
            V.Foot(L.X+S*std::cos(L.Yaw),L.Y+S*std::sin(L.Yaw),L.Yaw+(Facing ? 3.14:0.),Still,N);
            assert((N==16 ? V.NearDoor:V.AtRamp)==(Still && Facing &&
                (N==16 ? S>=1.04 && S<=2.15:S>=.68 && S<=2.3)));
        }
    }
    for (double Gap:{.09,.15999,.16,.27,.52999,.53,.66})
    {
        V.Start(Beat::Locker);
        assert(!V.Knock(3.));
        assert(V.Knock(3.+Gap)==(Gap>=.16 && Gap<.53));
    }
    for (int Hz:{30,60,120})
    {
        V.Start(Beat::Locker);
        for (int I=0;I<=Hz;++I)
        {
            V.T=double(I)/Hz;
            const double Angle=V.Door(16)*98.*std::numbers::pi/180.;
            assert(Angle>=0 && Angle<1.72);
            for (const auto& P:Hatch().Vertices)
            {
                const double X=HingeX+P.Position[0]*std::cos(Angle)+P.Position[1]*std::sin(Angle);
                assert(X>27 && X<79);
            }
        }
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    Boundaries();
    std::filesystem::path Out=argv[1];
    std::filesystem::create_directories(Out);
    std::puts("mesh,vertices,triangles,bytes");
    Measure(Out,"locker.p35",Cabinet());
    Measure(Out,"bag.p35",Satchel());
    Measure(Out,"open.p35",Hatch(),HingeX,HingeY,91.,-98.*std::numbers::pi/180.);
    Measure(Out,"closed.p35",Hatch(),HingeX,HingeY,91.);
    Measure(Out,"rail.p35",Support());
    Measure(Out,"ramp.p35",Gangway(),0.,0.,Axle);
    Measure(Out,"dropped.p35",Gangway(),0.,0.,Axle,0.,22.*std::numbers::pi/180.);
}
