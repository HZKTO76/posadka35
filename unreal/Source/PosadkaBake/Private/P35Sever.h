// Спорткомплекс на Свободы. Сантиметры тайла detail_14.
// После ворот MI66. Сохраняем исходный рисунок MI122 и добавляем корпус в MI71.
#pragma once
#include "P35StreetNormals.h"
#include <numbers>

namespace PosadkaBake::Sever
{
using StreetNormals::Vec;
using RGB=std::array<uint8_t,3>;
struct Storage
{
    std::array<FVertex,4> Label{};
    std::vector<FVertex> Metal;
    std::vector<uint32_t> Indices;
};

struct Case
{
    Storage& Out;
    Vec Centre,X,N;
    static constexpr Vec Up{0,0,1};

    Vec At(double S,double H,double Offset) const
    {
        return Centre+X*S+Up*H+N*Offset;
    }

    void Vertex(Vec A,Vec Normal,RGB Colour,float U,float V)
    {
        Out.Metal.push_back({{float(A.X),float(A.Y),float(A.Z)},
            {float(Normal.X),float(Normal.Y),float(Normal.Z)},{U,V},
            {Colour[0],Colour[1],Colour[2],255}});
    }

    void Face(Vec A,Vec B,Vec C,Vec D,Vec Toward,RGB Colour,bool Tri=false)
    {
        const Vec Normal=(C-A).Cross(B-A).Unit();
        const bool Reverse=Normal.Dot(Toward)<0.;
        const Vec Axis=Reverse ? Normal*(-1.) : Normal;
        const auto I=uint32_t(Out.Metal.size());
        Vertex(A,Axis,Colour,0,0);
        Vertex(B,Axis,Colour,1,0);
        Vertex(C,Axis,Colour,1,1);
        if(!Tri) Vertex(D,Axis,Colour,0,1);
        for(uint32_t K=1;K<=(Tri ? 1u : 2u);++K)
            Out.Indices.insert(Out.Indices.end(),{I,I+K+unsigned(Reverse),I+K+unsigned(!Reverse)});
    }

    using Loop=std::array<Vec,4>;
    Loop Ring(double S,double W,double H,double Depth) const
    {
        return {At(S-W,H,Depth),At(S-W,-H,Depth),At(S+W,-H,Depth),At(S+W,H,Depth)};
    }

    void Wrap(const Loop& A,const Loop& B,double Delta,double Depth,RGB Colour)
    {
        const Vec Sides[]={X*(-1),Up*(-1),X,Up};
        for(int I=0;I<4;++I)
        {
            const int J=(I+1)%4;
            Face(A[I],A[J],B[J],B[I],N*Delta-Sides[I]*Depth,Colour);
        }
    }

    void Cap(double S,double H)
    {
        constexpr int Count=16;
        const Vec Origin=At(S,H,.42);
        const auto R=[&](int I)
        {
            const double A=2.*std::numbers::pi*(I%Count)/Count;
            return X*std::cos(A)+Up*std::sin(A);
        };
        for(int I=0;I<Count;++I)
        {
            const Vec A=R(I),B=R(I+1);
            const Vec L=Origin+A*.34+N*.23,T=Origin+B*.34+N*.23;
            Face(Origin+A*.48,Origin+B*.48,T,L,N,{76,86,95});
            Face(L,T,Origin+N*.29,{},N,{159,167,175},true);
        }
    }

    void Build(double W,double H)
    {
        // Завальцовка. Первый контур совпадает с четырьмя углами MI122.
        constexpr double Edge[]={0,.55,1.68,2.25,2.25,1.6};
        constexpr double Depth[]={0,.42,.42,-.23,-6.8,-7.5};
        constexpr RGB Finish[]={{18,23,27},{111,121,129},{77,87,98},{23,31,42},{37,41,47}};
        Loop A=Ring(0,W,H,0);
        for(int I=1;I<6;++I)
        {
            const Loop B=Ring(0,W+Edge[I],H+Edge[I],Depth[I]);
            Wrap(A,B,Edge[I]-Edge[I-1],Depth[I]-Depth[I-1],Finish[I-1]);
            A=B;
        }
        Face(A[0],A[1],A[2],A[3],N*(-1),{35,41,49});
        // Шесть опор от задней стенки до штукатурки. Торцы закрыты
        // поверхностями корпуса и фасада, наложенных граней здесь нет.
        for(double S:{-355.,-213.,-71.,71.,213.,355.})
        {
            Wrap(Ring(S,2.75,29.,-7.5),Ring(S,2.75,29.,-20.),0.,-12.5,{46,54,61});
            for(double Y:{-1.,1.}) Cap(S,Y*(H+1.115));
        }
    }
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,
                    std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="detail_14" || Sections.size()!=32) return false;
    uint64_t Hash=14695981039346656037ULL;
    for(uint8_t B:Bytes) Hash=(Hash^B)*1099511628211ULL;
    if(Hash!=0xa1044394a327d878ULL) return false;
    std::vector<FSection> Base;
    if(Parse(Bytes,Base) || Base.size()!=Sections.size()) return false;
    for(size_t I=0;I<Base.size();++I)
    {
        const auto& A=Base[I];
        const auto& S=Sections[I];
        if(S.Material!=A.Material || !S.Vertices || !S.Indices) return false;
        if(I==3 && S.Material==66 && S.NumVertices==30218 && S.NumIndices==87798) continue;
        if(S.NumVertices!=A.NumVertices || S.NumIndices!=A.NumIndices ||
           S.Vertices!=A.Vertices || S.Indices!=A.Indices) return false;
    }
    auto& Metal=Sections[5];
    auto& Label=Sections[29];
    if(Metal.Material!=71 || Label.Material!=122 || Label.NumVertices!=4 || Label.NumIndices!=6) return false;
    Storage Next;
    for(uint32_t I=0;I<4;++I)
    {
        auto& V=Next.Label[I];
        V=Label.Vertex(I);
        // MI93 делит 580 см по высоте на 512 пикселей текстуры.
        // Центр свободной полосы между окнами на строке 262 от верхнего края.
        V.Position[2]+=363.203125f;
    }
    Next.Metal.resize(Metal.NumVertices);
    Next.Indices.resize(Metal.NumIndices);
    std::memcpy(Next.Metal.data(),Metal.Vertices,Metal.NumVertices*sizeof(FVertex));
    std::memcpy(Next.Indices.data(),Metal.Indices,Metal.NumIndices*sizeof(uint32_t));
    const auto Point=[&](int I){return StreetNormals::Read(Next.Label[I].Position);};
    const Vec X=Point(2)-Point(0);
    Case{Next,(Point(0)+Point(3))*.5,X.Unit(),StreetNormals::Read(Next.Label[0].Normal).Unit()}
        .Build(X.Length()*.5,(Point(0).Z-Point(1).Z)*.5);
    Out=std::move(Next);
    Label.Vertices=reinterpret_cast<const uint8_t*>(Out.Label.data());
    Metal={71,uint32_t(Out.Metal.size()),uint32_t(Out.Indices.size()),
        reinterpret_cast<const uint8_t*>(Out.Metal.data()),reinterpret_cast<const uint8_t*>(Out.Indices.data())};
    return true;
}
}
