// №93. Телефон и связка на реальной столешнице. Зона касания на значке ответа.
#include "../Source/Posadka35/PosadkaStayPhone.h"
#include "../Source/Posadka35/PosadkaBogDesk.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaStay::Mobile;
using PosadkaStay::Mesh;
using PosadkaStory::Handset::Vertex;

Point Read(const float* V) {return {V[0],V[1],V[2]};}
double Dot(Point A,Point B) {return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
unsigned Paint(const Vertex& V) {return (V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2];}

void FreeSpace()
{
    // Два прямоугольника, охватывающих все треугольники телефона и ключей.
    const auto M=PosadkaBog::Desk();
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=Read(M.Vertices.at(M.Indices[I]).Position);
        const auto B=Read(M.Vertices.at(M.Indices[I+1]).Position);
        const auto C=Read(M.Vertices.at(M.Indices[I+2]).Position);
        if (std::min({A.Z,B.Z,C.Z})>91.1) continue;
        assert(std::min({A.X,B.X,C.X})>-16. || std::min({A.Y,B.Y,C.Y})>32.1 ||
               std::max({A.Y,B.Y,C.Y})<-8.1 || std::max({A.X,B.X,C.X})<-31.1);
    }
}

bool Contains(Point P,Point A,Point B,Point C)
{
    const auto Side=[&](Point U,Point V){return Cross(Minus(U,P),Minus(V,P)).Z;};
    return Side(A,B)<=0. && Side(B,C)<=0. && Side(C,A)<=0.;
}

void Inspect(int J)
{
    const auto M=PosadkaStay::Phone(J);
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    assert(M.Indices.size()/3<(J ? 1800:22000));
    std::set<unsigned> Colours;
    unsigned OnTable=0,Keys=0;
    double ZMax=0.,ZTouch=0.,Row[2]{};
    for (const auto& V:M.Vertices)
    {
        const auto P=Read(V.Position),N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        assert(V.Color[3]==255);
        Colours.insert(Paint(V));
        ZMax=std::max(ZMax,P.Z);
        assert(P.Z>=90. && P.Z<=Top+1.e-5);
        if (J)
        {
            assert(std::abs(P.Y-Y)<7.16 && std::abs(P.X-X)<3.47);
            assert(P.Z>91.026);
        }
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto U=Read(A.Position),V=Read(B.Position),W=Read(C.Position);
        const auto N=Cross(Minus(V,U),Minus(W,U));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        if (!(Dot(N,N)>1.e-15 && Dot(N,D)<0.))
        {
            std::fprintf(stderr,"section %d triangle %zu at %.3f %.3f %.3f dot %.9g\n",J,I/3,U.X,U.Y,U.Z,Dot(N,D));
            assert(false);
        }
        const bool Body=U.Y>12.;
        for (const auto& P:{U,V,W})
        {
            if (Body) assert(std::abs(P.X-X)<4.04 && std::abs(P.Y-Y)<=8.);
            else assert(P.X>=-31. && P.X<=-16. && P.Y>=-8. && P.Y<=7.);
        }
        if (U.Z==90. && V.Z==90. && W.Z==90.)
        {
            assert(N.Z>0.);
            if (Body) ++OnTable;
            else ++Keys;
        }
        if (U.Z==V.Z && V.Z==W.Z && N.Z<0. && Contains(Touch,U,V,W))
            ZTouch=std::max(ZTouch,U.Z);
        if (J && std::abs(U.Z-Top)<1.e-5 && U.X<X+1.6 && U.X>X-2.58 && U.Y<Y+4.46)
        {
            assert(Paint(A)==IvoryText.RGB || Paint(A)==(J==1 ? Honey:Aqua).RGB);
            assert(N.Z<0.);
            Row[U.X<X-.33]+=-.5*N.Z;
        }
    }
    if (J)
    {
        assert(Row[0]>1.55 && Row[1]>2.);
        assert(std::abs(Top-ZMax)<1.e-5 && Top-ZTouch<.007);
        if (J==1) assert(std::abs(ZTouch-Touch.Z)<1.e-5);
    }
    else assert(OnTable>24 && Keys>64 && ZTouch>91.02 && ZTouch<91.026);
    std::printf("%d,%zu,%zu,%zu,%u,%u,%.4f,%.4f,%.3f,%.3f\n",J,M.Vertices.size(),
        M.Indices.size()/3,Colours.size(),OnTable,Keys,ZMax,ZTouch,Row[0],Row[1]);
}
}

int main()
{
    FreeSpace();
    assert(PosadkaStay::Phone(-1).Vertices.empty() && PosadkaStay::Phone(5).Vertices.empty());
    std::puts("part,vertices,triangles,colours,body_support,keys_support,max_z_cm,touch_z_cm,row1_cm2,row2_cm2");
    for (int J=0;J<=4;++J) Inspect(J);
}
