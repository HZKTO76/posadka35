// Оптика 2110, 2111 и 2112. Каждая пара запекается заново из штатных панелей partner.
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>

using namespace PosadkaBake;
namespace
{
using Vintage::Point;
using Lamp=std::map<unsigned,FRefinedSection>;
using Rim=std::multiset<std::array<float,3>>;

Lamp Bake(const std::filesystem::path& Root,int Id,int Panel,int Style)
{
    const auto File=Root/"panels"/("partner_"+std::to_string(Panel)+".p35");
    std::ifstream In(File,std::ios::binary);
    assert(In);
    const std::vector<uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    std::vector<FSection> Parts;
    assert(!Parse(Data,Parts));
    constexpr int Source=4;
    FRefinedSection Arches;
    std::vector<std::vector<FVertex>> Fit;
    Coachwork::SeatRails(Source,Parts,Fit);
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    assert(Lineup::Build(Id,Panel,Parts,Storage,Style));
    assert(Parts.size()==3 && Parts.size()==Storage.size());
    assert(!SamaraKits::Apply(Id,Panel,-1,Parts,Storage));
    assert(!SamaraKits::Apply(Id,Panel,3,Parts,Storage));
    Lamp Out;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto P=Parts[I];
        assert(P.Material==1 || P.Material==3 || P.Material==5);
        const auto Actual=Storage[I].View(P.Material);
        assert(P.NumVertices && P.NumIndices && P.NumIndices%3==0);
        assert(P.Vertices==Actual.Vertices && P.Indices==Actual.Indices);
        assert(P.NumVertices==Actual.NumVertices && P.NumIndices==Actual.NumIndices);
        assert(Out.emplace(P.Material,std::move(Storage[I])).second);
    }
    return Out;
}

void Mirror(const Lamp& Left,const Lamp& Right)
{
    for (auto& [Mat,M]:Left)
    {
        const auto& R=Right.at(Mat);
        assert(M.Vertices.size()==R.Vertices.size() && M.Indices.size()==R.Indices.size());
        // После локального разрыва сглаживания вершины дублируются
        // в порядке обхода грани. При отражении этот порядок обратный.
        constexpr int Reverse[]={0,2,1};
        for (std::size_t I=0;I<M.Indices.size();++I)
        {
            const auto& A=M.Vertices.at(M.Indices[I]);
            const auto& B=R.Vertices.at(R.Indices[I-I%3+Reverse[I%3]]);
            assert(A.Position[1]<0.f && B.Position[1]>0.f);
            for (int J=0;J<3;++J)
            {
                const int S=J==1 ? -1 : 1;
                assert(std::abs(A.Position[J]-S*B.Position[J])<.0001f);
                assert(std::abs(A.Normal[J]-S*B.Normal[J])<.0001f);
            }
            assert(std::equal(std::begin(A.Color),std::end(A.Color),B.Color));
            for (int J=0;J<2;++J)
            {
                assert(A.UV[J]==B.UV[J]);
                if (Mat==1) assert(A.UV[J]>=-13.f && A.UV[J]<=-12.f);
                else assert(A.UV[J]>=0.f && A.UV[J]<=1.f);
            }
        }
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            for (const auto* Side:{&M,&R})
            {
                const auto At=[&](int J)->const FVertex&{return Side->Vertices.at(Side->Indices[I+J]);};
                const auto A=Point(At(0)),N=(Point(At(2))-A).Cross(Point(At(1))-A);
                assert(N.Dot(N)>1.e-13);
                for (int J=0;J<3;++J)
                {
                    const auto& D=At(J).Normal;
                    assert(std::abs(std::hypot(D[0],D[1],D[2])-1.)<.001);
                    assert(N.Dot({D[0],D[1],D[2]})>0.);
                }
            }
        }
    }
}

// У кромок стёкол и отбортовок на обоих торцах сохраняем все точки
// контакта, включая соседние грани общего шва двух рассеивателей.
Rim Contour(const FRefinedSection& M,bool Glass)
{
    Rim Result;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        assert(X>179. && X<206.13 && Y>=31.779 && Y<80.081 && Z>58.219 && Z<72.321);
        if (Glass ? (V.UV[0]==0.f || V.UV[0]==1.f || V.UV[1]==0.f || V.UV[1]==1.f) :
            (std::abs(Z-TenFront::Top(Y))<.0001 || std::abs(Z-TenFront::Base(Y))<.0001 ||
             std::abs(Y-31.78)<.0001 || std::abs(Y-80.08)<.0001 ||
             std::abs(std::abs(Y-64.64)-.042)<.0001))
            Result.insert({V.Position[0],V.Position[1],V.Position[2]});
    }
    assert(Result.size()>100);
    return Result;
}

bool Amber(const FVertex& V)
{
    return V.Color[0]>155 && V.Color[1]>46 && V.Color[1]<210 && V.Color[2]<90;
}

void Identical(const FRefinedSection& A,const FRefinedSection& B)
{
    assert(A.Indices==B.Indices && A.Vertices.size()==B.Vertices.size());
    assert(!std::memcmp(A.Vertices.data(),B.Vertices.data(),A.Vertices.size()*sizeof(FVertex)));
}

// Луч вдоль оси X. Проверяем порядок реальных поверхностей от наблюдателя
// до отражателя, не полагаясь на порядок генерации вершин и секций.
enum class Surface { All,Reflective,Orange };
double Trace(const FRefinedSection& M,double Y,double Z,Surface Filter=Surface::All)
{
    double X=0.;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J)->const FVertex&{return M.Vertices[M.Indices[I+J]];};
        if (Filter==Surface::Reflective && !(At(0).UV[1]<-12.6f && At(0).UV[0]>-12.36f)) continue;
        if (Filter==Surface::Orange && !Amber(At(0))) continue;
        const auto A=Point(At(0)),B=Point(At(1))-A,C=Point(At(2))-A;
        const double D=B.Y*C.Z-B.Z*C.Y;
        if (std::abs(D)<1.e-10) continue;
        const double U=((Y-A.Y)*C.Z-(Z-A.Z)*C.Y)/D,V=((Z-A.Z)*B.Y-(Y-A.Y)*B.Z)/D;
        if (U>=0. && V>=0. && U+V<=1.) X=std::max(X,A.X+B.X*U+C.X*V);
    }
    return X;
}

void Optics(int Id,int Style,const Lamp& L,const Lamp& Stock)
{
    const auto& Light=L.at(3);
    const auto& Body=L.at(1);
    const auto& Glass=L.at(5);
    for (const auto& [Mat,M]:L)
        for (int Axis=0;Axis<3;++Axis)
        {
            const auto Span=[Axis](const FRefinedSection& Mesh)
            {
                const auto Ends=std::minmax_element(Mesh.Vertices.begin(),Mesh.Vertices.end(),
                    [Axis](const auto& A,const auto& B){return A.Position[Axis]<B.Position[Axis];});
                return std::pair{Ends.first->Position[Axis],Ends.second->Position[Axis]};
            };
            assert(Span(M)==Span(Stock.at(Mat)));
        }
    assert(Contour(Body,false)==Contour(Stock.at(1),false));
    assert(Contour(Glass,true)==Contour(Stock.at(5),true));
    Identical(Light,Stock.at(3));

    double Area=0.,YSum=0.,ZSum=0.;
    for (std::size_t I=0;I<Light.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Point(Light.Vertices[Light.Indices[I+J]]);};
        const auto A=At(0),B=At(1),C=At(2),N=(C-A).Cross(B-A);
        const double Weight=std::sqrt(N.Dot(N));
        Area+=Weight;
        YSum+=Weight*(A.Y+B.Y+C.Y)/3.;
        ZSum+=Weight*(A.Z+B.Z+C.Z)/3.;
    }
    const auto Center=PosadkaLineup::Layout(Id).Light;
    assert(Area>0. && std::abs(YSum/Area-Center.Y)<.01 && std::abs(ZSum/Area-Center.Z)<.01);
    for (double Y:{42.13,57.82})
    {
        const double Lens=Trace(Glass,Y,65.12),Bulb=Trace(Light,Y,65.12);
        const double MirrorX=Trace(Body,Y,65.12,Surface::Reflective);
        assert(MirrorX>190. && Bulb>MirrorX+.4 && Lens>Bulb+.1);
        assert(Trace(Body,Y,65.12)<Bulb);
    }

    int Turn=0,Orange=0;
    for (const auto& V:Glass.Vertices)
    {
        const bool Side=V.Position[1]>TenFront::GlassEnd;
        assert(Amber(V)==(Side && !Style));
        if (Side) ++Turn;
    }
    for (const auto& V:Body.Vertices)
    {
        if (!Amber(V)) continue;
        assert(V.Position[1]>TenFront::GlassEnd);
        ++Orange;
    }
    assert(Turn>100 && Orange>40);
    const double Bulb=Trace(Body,72.53,65.12,Surface::Orange);
    assert(Bulb>190. && Trace(Glass,72.53,65.12)>Bulb+.15);
    assert(Trace(Body,72.53,65.12)==Bulb && Trace(Light,72.53,65.12)==0.);
    if (Style)
    {
        const double Bowl=Trace(Body,72.53,65.12,Surface::Reflective);
        assert(Bowl>190. && Bulb>Bowl+1.);
        assert(Trace(Body,74.53,65.12,Surface::Orange)==0.);
    }
    std::cout<<Id<<'/'<<Style<<" amber "<<Orange<<" trim "<<Body.Vertices.size()<<std::endl;
}

int Dark(const Lamp& L)
{
    int Count=0;
    for (const auto& V:L.at(1).Vertices)
        if (V.Position[1]<TenFront::GlassEnd && V.Color[0]<50 && V.Color[1]<50 && V.Color[2]<50) ++Count;
    return Count;
}
}

int main(int argc,char** argv)
{
    const std::filesystem::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{PosadkaLineup::Ten,PosadkaLineup::Eleven,PosadkaLineup::Twelve})
    {
        std::array<Lamp,3> Styles;
        for (int I=0;I<3;++I)
        {
            Styles[I]=Bake(Root,Id,6,I);
            Mirror(Bake(Root,Id,5,I),Styles[I]);
            Optics(Id,I,Styles[I],Styles[0]);
        }
        assert(Dark(Styles[2])>Dark(Styles[1]) && Dark(Styles[2])>Dark(Styles[0]));
        const auto Original=Bake(Root,Id,6,0);
        for (const auto& [Mat,M]:Styles[0]) Identical(M,Original.at(Mat));
    }
}
