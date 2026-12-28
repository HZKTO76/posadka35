// Тест обеих пар бамперов SX. Не требует редактора или готовых мешей.
#include "../Source/PosadkaBake/Private/P35TicoApron.h"
#include <cassert>
#include <cstring>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using namespace PosadkaBake::Niva;

bool Has(const FRefinedSection& Mesh,Vec P)
{
    return std::any_of(Mesh.Vertices.begin(),Mesh.Vertices.end(),[&](const FVertex& V)
    {
        const auto D=Point(V)-P;
        return D.Dot(D)<1.e-7;
    });
}

bool Same(const FRefinedSection& A,const FRefinedSection& B)
{
    return A.Indices==B.Indices && A.Vertices.size()==B.Vertices.size() &&
        !std::memcmp(A.Vertices.data(),B.Vertices.data(),A.Vertices.size()*sizeof(FVertex));
}

// Наклонный глушитель от (-139,-22.54,17.48) до (-164,-28,17.21).
// В YZ после вычитания оси трубка проецируется внутрь круга R=2,26.
// Ближайшую точку ищем по всему ребру треугольника, а не только по концам.
void Pipe(Vec A,Vec B,Vec C)
{
    if (std::min({A.Z,B.Z,C.Z})>23. || std::min({A.Y,B.Y,C.Y})> -21. || std::max({A.Y,B.Y,C.Y})< -35.) return;
    const auto Offset=[](Vec P)
        {return Vec{0.,P.Y+28.-.2184*(P.X+164.),P.Z-17.21-.0108*(P.X+164.)};};
    const Vec Q[]={Offset(A),Offset(B),Offset(C)};
    bool Above=true,Below=true;
    for (int I=0;I<3;++I)
    {
        const auto P=Q[I],D=Q[(I+1)%3]-P;
        Above&=P.Cross(D).X>0.;
        Below&=P.Cross(D).X<0.;
        const auto F=P+D*std::clamp(-P.Dot(D)/std::max(1.e-12,D.Dot(D)),0.,1.);
        assert(F.Dot(F)>4.1*4.1);
    }
    assert(!Above && !Below);
}

void Factory(bool Back,const FRefinedSection& Number,const FRefinedSection& Rubber)
{
    double Low=100.,High=0.;
    for (const auto& V:Number.Vertices)
    {
        const auto P=Point(V);
        Low=std::min(Low,P.Z);
        High=std::max(High,P.Z);
        assert(std::abs(P.X-(Back ? -166.96 : 167.))<.001);
    }
    const double Centre=.5*(Low+High);
    assert(std::abs(Centre-(Back ? 35.56 : 35.25))<.001 && std::abs(High-Low-11.2)<.001);
    double Arch=200.;
    for (const auto& V:Rubber.Vertices)
    {
        const auto P=Point(V);
        if (std::abs(P.Y)>45.)
            Arch=std::min(Arch,std::hypot(P.X-(Back ? Tico::RH : Tico::FH),P.Z-Tico::AZ));
    }
    assert(Arch>29.5 && Arch<=Tico::Opening+.001);
    for (int S:{-1,1})
    {
        Low=100.;
        High=0.;
        const unsigned Glass=Back ? (S>0 ? White : Tico::Ruby).RGB : Tico::Apricot.RGB;
        for (const auto& V:Rubber.Vertices)
        {
            const auto P=Point(V);
            if (S*P.Y<=0. || ((unsigned(V.Color[0])<<16)+(unsigned(V.Color[1])<<8)+V.Color[2])!=Glass)
                continue;
            Low=std::min(Low,P.Z);
            High=std::max(High,P.Z);
            assert(S*P.Y>27. && S*P.Y<57.);
        }
        assert(High-Low>6. && std::abs(.5*(Low+High)-Centre)<.001);
    }
    if (!Back) return;
    for (std::size_t J=0;J<Rubber.Indices.size();J+=3)
    {
        const auto At=[&](int I){return Point(Rubber.Vertices.at(Rubber.Indices[J+I]));};
        Pipe(At(0),At(1),At(2));
    }
    // Глубину ниши и подворот проверяем на поверхности фартука.
    const auto Seat=Tico::Body::BumperPoint(true,0.,Centre);
    assert(Seat.X-Tico::Body::BumperPoint(true,.63,Centre).X>1.4);
    assert(Tico::Body::BumperPoint(true,1.,20.7).X-Tico::Body::BumperPoint(true,1.,34.).X>1.8);
}

void Check(int Panel,int Style)
{
    const bool Back=Panel==3;
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    assert(Tico::Build(Panel,Parts,Storage));
    const auto Get=[&](unsigned M)->const FRefinedSection&
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==M) return Storage[I];
        assert(false);
        return Storage.front();
    };
    const auto Stock=Storage;
    assert(TicoApron::Apply(Panel,0,Parts,Storage));
    assert(!TicoApron::Apply(8,Style,Parts,Storage));
    assert(!TicoApron::Apply(Panel,3,Parts,Storage));
    assert(std::equal(Storage.begin(),Storage.end(),Stock.begin(),Stock.end(),Same));
    const auto Number=Get(18);
    const auto Rubber=Get(1);
    Factory(Back,Number,Rubber);
    assert(TicoApron::Apply(Panel,Style,Parts,Storage));
    assert(Parts.size()==Storage.size() && Parts.size()==(Back ? 4u : 5u));
    // На заводской накладке передний номер стоит в одном ряду с
    // янтарными вставками, на обеих сменных он остаётся выше ПТФ.
    if (Back) assert(Same(Number,Get(18)));
    else
    {
        auto Moved=Get(18);
        assert(Moved.Vertices.size()==Number.Vertices.size());
        for (std::size_t I=0;I<Moved.Vertices.size();++I)
        {
            auto& Z=Moved.Vertices[I].Position[2];
            const auto StockZ=Number.Vertices[I].Position[2];
            assert(std::abs((Z-StockZ)-(43.2-Tico::Body::FrontPlateZ))<.00001);
            Z=StockZ;
        }
        assert(Same(Number,Moved));
    }
    const auto& Paintwork=Get(17);
    const auto& Inserts=Get(1);
    const double Top=Back ? 54.4 : 55.66;
    // Сравниваем верхний шов с результатом штатной подгонки по наклону
    // фар. У прямой части совпадает минимум каждый второй узел.
    int Common=0;
    for (const auto& V:Rubber.Vertices)
    {
        const auto P=Point(V);
        if (std::abs(P.Z-Top)<.0001 && Has(Paintwork,P)) ++Common;
    }
    assert(Common>=110);
    if (Back)
    {
        for (int S:{-1,1})
        {
            unsigned Mud=0;
            for (const auto& V:Rubber.Vertices)
            {
                const auto P=Point(V);
                if (P.Y*S<51. || P.Z>16.) continue;
                assert(Has(Inserts,P));
                ++Mud;
            }
            assert(Mud>10);
        }
    }
    else for (int S:{-1,1})
    {
        const Vec Centre=Style==1 ? Vec{163.,S*47.9,30.2} : Vec{162.1,S*50.8,28.7};
        for (unsigned M:{3,5})
        {
            double Tip=-300.;
            for (const auto& V:Get(M).Vertices)
            {
                const auto D=Point(V)-Centre;
                if (std::hypot(D.Y,D.Z)<.03) Tip=std::max(Tip,D.X);
                if (M==3 && S*V.Position[1]>0.)
                    assert(std::abs(D.Y)<(Style==1 ? 6.2 : 3.7) && std::abs(D.Z)<3.7);
            }
            assert(Tip>-.02 && Tip<.6);
        }
    }
    std::size_t Total=0;
    double Bottom=100.,Arch=200.;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& Mesh=Storage[I];
        const auto& Part=Parts[I];
        const auto View=Mesh.View(Part.Material);
        assert(View.Vertices==Part.Vertices && View.Indices==Part.Indices);
        assert(!Mesh.Indices.empty() && !(Mesh.Indices.size()%3));
        for (const auto& Vertex:Mesh.Vertices)
        {
            const auto [X,Y,Z]=Point(Vertex);
            assert(std::isfinite(X+Y+Z+Vertex.UV[0]+Vertex.UV[1]));
            assert(std::abs(X)<=167. && std::abs(Y)<70.5 && Z<Top+.001);
            if (std::abs(Y)>45.) Arch=std::min(Arch,std::hypot(X-(Back ? Tico::RH : Tico::FH),Z-Tico::AZ));
            Bottom=std::min(Bottom,Z);
        }
        for (std::size_t J=0;J<Mesh.Indices.size();J+=3)
        {
            const auto& A=Mesh.Vertices.at(Mesh.Indices[J]);
            const auto& B=Mesh.Vertices.at(Mesh.Indices[J+1]);
            const auto& C=Mesh.Vertices.at(Mesh.Indices[J+2]);
            const auto N=(Point(B)-Point(A)).Cross(Point(C)-Point(A));
            for (const auto K:{A.Normal,B.Normal,C.Normal})
                assert(std::abs(std::hypot(K[0],K[1],K[2])-1.)<.001 && N.Dot({K[0],K[1],K[2]})<0.);
            if (Back) Pipe(Point(A),Point(B),Point(C));
            ++Total;
        }
    }
    assert(Total<43000 && Arch>29.5 && Arch<=29.801);
    assert(std::abs(Bottom-(Back ? 13.97 : Style==1 ? 18.24 : 15.94))<.01);
    std::cout<<"Tico panel "<<Panel<<", style "<<Style<<", "<<Total<<" triangles, arch min "<<Arch<<" cm\n";
}
}
int main()
{
    for (int Panel:{2,3}) for (int Style:{1,2}) Check(Panel,Style);
}
