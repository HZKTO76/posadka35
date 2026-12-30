// g++ -std=c++20 -O2 Tests/TaxiSign.cpp -o taxi && ./taxi [taxi.p35 [baked/3/torp_0.p35]]
// Та же система координат, порядок граней, MI_1 и UV, что в MakeTaxiSign.
#include "../Source/Posadka35/PosadkaTaxiSign.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <vector>

using namespace PosadkaStory::TaxiSign;

using Packed=PosadkaBake::FVertex;

// Высота крыши под кромкой подпятника по фактической грани краски.
// Весь нижний контур должен утопиться в металл менее чем на миллиметр,
// следующий контур остаётся выше него. Не полагаемся на AABB крыши.
static void Contact(const char* Roof,const std::vector<Packed>& Points)
{
    std::ifstream In(Roof,std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<PosadkaBake::FSection> Parts;
    if (const auto* Error=PosadkaBake::Parse(Bytes,Parts)) throw std::runtime_error(Error);
    std::set<std::array<float,3>> Edges;
    for (const auto& P:Points)
        if (P.Position[2]<140.) Edges.insert({P.Position[0],P.Position[1],P.Position[2]});
    double Low[2]{100.,100.},High[2]{-100.,-100.};
    int Hits[2]{};
    for (auto [X,Y,Z]:Edges)
    {
        double Top=0.;
        for (const auto& S:Parts) if (S.Material==20)
            for (std::uint32_t I=0;I<S.NumIndices;I+=3)
            {
                const auto A=S.Vertex(S.IndexAt(I)),B=S.Vertex(S.IndexAt(I+1)),C=S.Vertex(S.IndexAt(I+2));
                const auto& [AX,AY,AZ]=A.Position;
                const auto& [BX,BY,BZ]=B.Position;
                const auto& [CX,CY,CZ]=C.Position;
                const double D=(BX-AX)*(CY-AY)-(CX-AX)*(BY-AY);
                if (std::abs(D)<1.e-8) continue;
                const double U=((X-AX)*(CY-AY)-(Y-AY)*(CX-AX))/D;
                const double V=((Y-AY)*(BX-AX)-(X-AX)*(BY-AY))/D;
                if (U>=-1.e-6 && V>=-1.e-6 && U+V<=1.+1.e-6)
                    Top=std::max(Top,AZ+U*(BZ-AZ)+V*(CZ-AZ));
            }
        const auto R=std::hypot(std::abs(X-Centre)-FootX,std::abs(Y)-FootY);
        const int K=R>2.3;
        Low[K]=std::min(Low[K],10.*(Z-Top));
        High[K]=std::max(High[K],10.*(Z-Top));
        ++Hits[K];
    }
    assert(Hits[0]==64 && Hits[1]==64);
    assert(Low[0]>-1. && High[0]<0. && Low[1]>0. && High[1]<1.5);
    std::printf("Roof contact, 4 x 16 points per ring, mm %.3f..%.3f / %.3f..%.3f\n",
        Low[0],High[0],Low[1],High[1]);
}

int main(int argc,char** argv)
{
    if (argc>3) return 2;
    std::vector<Packed> Points;
    int Feet[4]{},Checks[2][2]{};
    double Low=160.,High=0.;
    Build([&](Vertex A,Vertex B,Vertex C,Finish F)
    {
        const double U=B.X-A.X,V=B.Y-A.Y,W=B.Z-A.Z;
        const double X=C.X-A.X,Y=C.Y-A.Y,Z=C.Z-A.Z;
        const double NX=V*Z-W*Y,NY=W*X-U*Z,NZ=U*Y-V*X;
        const double Length=std::hypot(NX,NY,NZ);
        assert(Length>1.e-4);
        for (const auto& P:{A,B,C})
        {
            assert(std::abs(std::hypot(P.NX,P.NY,P.NZ)-1.)<1.e-7);
            assert(P.NX*NX+P.NY*NY+P.NZ*NZ<-.25*Length);
            assert(std::abs(P.X-Centre)<8. && std::abs(P.Y)<23.);
            Low=std::min(Low,P.Z);
            High=std::max(High,P.Z);
            if (P.Z<140.) ++Feet[2*(P.X>Centre)+(P.Y>0.)];
            Points.push_back({{float(P.X),float(P.Y),float(P.Z)},{float(P.NX),float(P.NY),float(P.NZ)},
                {-12.f-F.Rough,-12.f-F.Metal},
                {std::uint8_t(F.RGB>>16),std::uint8_t(F.RGB>>8),std::uint8_t(F.RGB),255}});
        }
        if (F.RGB==Ink.RGB)
        {
            assert(std::abs(A.NX)>.95 && std::abs(A.NY)<1.e-7);
            ++Checks[A.X>Centre][(A.Z+B.Z+C.Z)/3.>147.9];
        }
    });
    assert(Low>139.2 && Low<139.4 && High==155.05);
    for (int N:Feet) assert(N>0);
    for (const auto& Side:Checks) for (int N:Side) assert(N==8);
    const auto Count=std::uint32_t(Points.size());
    assert(Count%3==0 && Count<=7200);
    if (argc==3) Contact(argv[2],Points);
    if (argc>=2)
    {
        std::ofstream Out(argv[1],std::ios::binary);
        Out.exceptions(std::ios::failbit|std::ios::badbit);
        const std::uint32_t Header[]={0x4d353350,1,1,1,Count,Count};
        Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
        Out.write(reinterpret_cast<const char*>(Points.data()),Count*sizeof(Packed));
        for (std::uint32_t I=0;I<Count;++I)
            Out.write(reinterpret_cast<const char*>(&I),sizeof(I));
        Out.close();
    }
    std::printf("TaxiSign OK: %u triangles, Z %.3f..%.3f cm, 4 feet, 2 x 8 checks\n",Count/3,Low,High);
}
