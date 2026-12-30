// Из unreal/: c++ -std=c++20 -O2 -UNDEBUG Tests/MedicVan.cpp -o MedicVan
// ./MedicVan [OUT] — секции и две сборки P35M в OUT. Стекло идёт отдельно.
#include "../Source/Posadka35/PosadkaMedicLift.h"
#include "../Source/Posadka35/PosadkaWestStage.h"
#include "../Source/Posadka35/PosadkaGurney.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
namespace fs=std::filesystem;
using PosadkaStory::Handset::Mesh;
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;

void Export(const Mesh& M,const fs::path& File,unsigned Slot=1)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,Slot,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
    Out.close();
}

void Inspect(const Mesh& M,const char* Label)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    std::printf("%s,%zu,%zu,%zu\n",Label,M.Vertices.size(),M.Indices.size()/3,
                M.Vertices.size()*36+M.Indices.size()*4);
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
    }
    int Failed=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return Point{X,Y,Z};
        };
        const auto N=Cross(Minus(Read(1),Read(0)),Minus(Read(2),Read(0)));
        double Dot=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Dot+=N.X*X+N.Y*Y+N.Z*Z;
        }
        if (N.X*N.X+N.Y*N.Y+N.Z*N.Z<=1.e-12 || Dot>=0.)
        {
            if (Failed<8) std::fprintf(stderr,"%s #%zu at %.3f %.3f %.3f dot %.6g\n",Label,I,Read(0).X,Read(0).Y,Read(0).Z,Dot);
            ++Failed;
        }
    }
    assert(!Failed);
}

void Attach(Mesh& Base,const Mesh& Piece,Point Centre,double Degrees)
{
    const auto Offset=Mesh::Index(Base.Vertices.size());
    const double C=std::cos(Degrees*Pi/180.),S=std::sin(Degrees*Pi/180.);
    for (auto V:Piece.Vertices)
    {
        for (auto* P:{V.Position,V.Normal})
        {
            const double X=P[0],Y=P[1];
            P[0]=float(C*X-S*Y); P[1]=float(S*X+C*Y);
        }
        V.Position[0]+=float(Centre.X);
        V.Position[1]+=float(Centre.Y);
        V.Position[2]+=float(Centre.Z);
        Base.Vertices.push_back(V);
    }
    for (const auto K:Piece.Indices) Base.Indices.push_back(K+Offset);
}

// Для свободного прохода достаточно, чтобы даже AABB каждого
// треугольника были вне контрольного объёма от бампера до перегородки.
void Clear(const Mesh& M,Point Lo,Point Hi)
{
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto* A=M.Vertices[M.Indices[K]].Position;
        const auto* B=M.Vertices[M.Indices[K+1]].Position;
        const auto* C=M.Vertices[M.Indices[K+2]].Position;
        const auto Outside=[&](int I,double L,double R)
        {
            return std::max({A[I],B[I],C[I]})<=L || std::min({A[I],B[I],C[I]})>=R;
        };
        assert(Outside(0,Lo.X,Hi.X) || Outside(1,Lo.Y,Hi.Y) || Outside(2,Lo.Z,Hi.Z));
    }
}

void Verify(const Mesh& M,bool Open)
{
    unsigned Mask=0;
    float Length=0,Width=0,Height=0,Ground=1.e5f;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        Length=std::max(Length,std::abs(X));
        Width=std::max(Width,std::abs(Y));
        Height=std::max(Height,Z);
        Ground=std::min(Ground,Z);
        if (Z<.001f)
        {
            assert(std::abs(X)==115.f && std::abs(std::abs(Y)-73.f)<=7.3f);
            Mask|=1u<<((X>0 ? 2:0)+(Y>0));
        }
        if (std::abs(Y)>97.f) assert(X>153.f && Z>120.f);
    }
    assert(Mask==15 && Ground==0 && Height>=234.f && Height<=239.f && Width<=111.f);
    if (Open)
    {
        assert(Length<=291.f);
        Clear(M,{-300.,-48.,62.},{32.,48.,198.});
    }
    else assert(Length==225.f);
    Clear(M,{-225.,-52.01,50.59},{-166.99,52.01,56.61});
    assert(M.Vertices.size()*36+M.Indices.size()*4<4*1024*1024);
}

// Вращение по Y сохраняет длину вектора в XZ, после поворота
// на ±31° контролируем ширину и радиус этого объёма в арке.
void WheelClearance(const Mesh& Bodywork)
{
    using namespace PosadkaMedic;
    for (int Side:{-1,1})
    {
        const auto Moving=Wheel(Side);
        for (bool Front:{true,false})
        {
            const double X=Front ? 115.:-115.,Inner=Front ? 45.:61.;
            for (const auto& V:Moving.Vertices)
            {
                const auto [U,W,H]=V.Position;
                const double R=std::hypot(U,H);
                for (int Deg=0;Deg<=(Front ? 31:0);++Deg)
                {
                    const double A=Deg*Pi/180.;
                    const double L=R*std::sin(A)+std::abs(W)*std::cos(A);
                    assert(73.-L>Inner && 73.+L<101.);
                    assert(std::hypot(R,W)<37.9);
                }
            }
            for (std::size_t K=0;K<Bodywork.Indices.size();K+=3)
            {
                const auto* A=Bodywork.Vertices[Bodywork.Indices[K]].Position;
                const auto* B=Bodywork.Vertices[Bodywork.Indices[K+1]].Position;
                const auto* C=Bodywork.Vertices[Bodywork.Indices[K+2]].Position;
                if (std::max({Side*A[1],Side*B[1],Side*C[1]})<Inner) continue;
                const auto Distance=[&](int Axis,double Centre)
                {
                    return std::max({0.,std::min({A[Axis],B[Axis],C[Axis]})-Centre,
                                    Centre-std::max({A[Axis],B[Axis],C[Axis]})});
                };
                // Допустим только контакт полуоси со ступицей.
                if (std::hypot(Distance(0,X),Distance(2,37.))<37.9)
                    for (const auto* P:{A,B,C}) assert(std::hypot(P[0]-X,P[2]-37.)<5.37);
            }
        }
    }
}

void Loading()
{
    using namespace PosadkaMedic;
    const auto Deck=Lift(),Legs=Jacks(),Cot=PosadkaBeat::Gurney(false);
    Mesh Bag=PosadkaRiver::Props::Satchel();
    Attach(Bag,Belt(),{},0.);
    for (const auto& V:Legs.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(X>=-540.f && X<=-217.f && std::abs(Y)<=52.f && Z>=0 && Z<=62);
    }
    for (const auto& V:Deck.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(X>=-540.f && X<=-217.f && std::abs(Y)<=52.f && Z>=-3.4f && Z<=2.6f);
        if (Z>.15f) assert(std::abs(Y)>44.f);
    }
    for (const auto& V:Cot.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X)<=47 && std::abs(Y)<112 && Z<=107);
        if (Z<3) assert(std::abs(X)<39);
    }
    const Mesh Leaves[]{Door(-1),Door(1)};
    for (int Hz:{30,60,120})
    {
        PosadkaWest::Escape Run;
        Run.Begin(false,true,100.);
        for (int I=0;I<=Hz*7;++I)
        {
            Run.Time=double(I)/Hz;
            const auto T=Run.Time;
            const auto Cart=PosadkaWest::Cot(Run);
            const auto Case=PosadkaWest::Case(Run);
            const auto DeckZ=PosadkaWest::Lower(Run),ScaleX=PosadkaWest::Fold(Run),X=PosadkaWest::Dock(Run);
            assert(Cart.X+112.<32. && Cart.Z>=0 && Cart.Z<=62.);
            assert(ScaleX>.12 && ScaleX<=1.);
            if (ScaleX<1.) assert(DeckZ==54.);
            if (T>=4.6) assert(X-540.*ScaleX>=-215. && X-217.*ScaleX<=-167.);
            if (Run.Slide()<=0.) assert(Cart.Z==DeckZ && Cart.X-112.>=-540.);
            if (Cart.X+112.>=-217.) assert(Cart.Z==62.);
            const auto A=Run.Door()*Pi/180.,C=std::cos(A),S=std::sin(A);
            for (int Side:{-1,1})
                for (const auto& V:Leaves[Side>0].Vertices)
                {
                    const auto [U,W,H]=V.Position;
                    const double DX=-215.+U*C+Side*W*S;
                    const double DY=76.+Side*W*C-U*S;
                    assert(H>62. && H<197. && DX<=-206. && DY>.4);
                    if (DX>=Cart.X-112. && DX<=Cart.X+112.) assert(DY>48.);
                    if (T>=3.53 && DX>=Case.X-22. && DX<=Case.X+22.) assert(DY>Case.Y+21.34);
                }
            if (T>=3.53)
                for (const auto& V:Bag.Vertices)
                {
                    const auto [U,W,H]=V.Position;
                    const double DX=Case.X-W,DY=Case.Y+U,Z=Case.Z+H;
                    if (DX<=-209.) assert(DY<72.);
                    if (DX>-209.) assert(DY<75.);
                    if (DX>Cart.X-112. && DY<=47.) assert(DY>43. && (DX>Cart.X-93. || Z>138.));
                    if (Z<=131. && DY>68.99) assert(DX>-174. && DX<-79.);
                    assert(Z>=97.50 && Z<190.);
                }
        }
    }
}
}

int main(int argc,char** argv)
{
    using namespace PosadkaMedic;
    if (argc>2) return 2;
    const fs::path Out=argc==2 ? argv[1]:"";
    if (!Out.empty()) fs::create_directories(Out);
    std::puts("section,vertices,triangles,bytes");
    const auto Bodywork=Body(),Glasswork=Windshield();
    const auto Output=[&](const Mesh& M,const char* Name,unsigned Slot=1)
    {
        Inspect(M,Name);
        if (!Out.empty()) Export(M,Out/Name,Slot);
    };
    Output(Bodywork,"body.p35");
    Output(Glasswork,"glass.p35",2);
    Output(Lift(),"lift.p35");
    Output(Jacks(),"jacks.p35");
    Output(Belt(),"belt.p35");
    Mesh Shut=Bodywork,Open=Bodywork;
    for (int S:{-1,1})
    {
        const auto Leaf=Door(S),Rolling=Wheel(S);
        Output(Leaf,S<0 ? "door_l.p35":"door_r.p35");
        Output(Rolling,S<0 ? "wheel_l.p35":"wheel_r.p35");
        for (double X:{-115.,115.}) for (auto* M:{&Shut,&Open}) Attach(*M,Rolling,{X,73.*S,37.},0.);
        Attach(Shut,Leaf,{-215.,76.*S,0.},0.);
        Attach(Open,Leaf,{-215.,76.*S,0.},-S*100.);
    }
    Output(Shut,"shut.p35");
    Output(Open,"open.p35");
    Verify(Shut,false);
    Verify(Open,true);
    WheelClearance(Bodywork);
    Loading();
}
