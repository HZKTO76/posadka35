// Кузов M150, салон и силовой агрегат проходят те же три этапа, что в Bake.
// c++ -std=c++20 -O2 unreal/Tests/MatizShell.cpp -o /tmp/m150 && /tmp/m150
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include "../Source/PosadkaBake/Private/P35MatizCabin.h"
#include "../Source/PosadkaBake/Private/P35MatizMotor.h"
#include <array>
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Niva::Vec;
using Skin=std::array<std::vector<Vec>,15>;
using Stats=std::array<std::size_t,19>;

Stats Inspect(int Panel,Skin& Sheet)
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    assert(!Matiz::Build(15,Parts,Storage));
    assert(Matiz::Build(Panel,Parts,Storage));
    assert(MatizMotor::Build(Panel,Parts,Storage));
    assert(MatizCabin::Build(Panel,Parts,Storage));
    assert(!Storage.empty() && Parts.size()==Storage.size());
    Stats Triangles{};
    const FRefinedSection* Rubber=nullptr;
    for (std::size_t K=0;K<Parts.size();++K)
        if (Parts[K].Material==1) Rubber=&Storage[K];
    Vec Min{300,300,300},Max{-300,-300,-300};
    double Width=0,Roof=0;
    std::array<int,4> Openings{};
    std::array<bool,2> Wraps{};
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        assert(!Triangles.at(S.Material) && S.NumIndices && S.NumIndices%3==0);
        assert(S.Vertices==G.View(S.Material).Vertices && S.Indices==G.View(S.Material).Indices);
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        Triangles[S.Material]=S.NumIndices/3;
        for (const auto& V:G.Vertices)
        {
            const auto P=Niva::Point(V);
            const auto [X,Y,Z]=P;
            Min={std::min(Min.X,X),std::min(Min.Y,Y),std::min(Min.Z,Z)};
            Max={std::max(Max.X,X),std::max(Max.Y,Y),std::max(Max.Z,Z)};
            assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
            if (S.Material==2)
            {
                assert(V.UV[0]>=2.f && V.UV[0]<=3.f);
                // Глухая задняя стойка. Боковые стёкла снимаются вместе с дверьми.
                if (Panel==0) assert(X>0);
                if (Panel==14) assert(X< -120.);
                // Все четыре кромки стекла точно входят в чёрный профиль
                // на этой же детали, включая углы у водостока.
                if (Panel>=0 && (V.UV[0]==2.f || V.UV[0]==3.f || V.UV[1]==0.f || V.UV[1]==1.f))
                {
                    assert(Rubber);
                    assert(std::any_of(Rubber->Vertices.begin(),Rubber->Vertices.end(),[&](const auto& Edge)
                    {
                        const auto D=Niva::Point(Edge)-P;
                        return D.Dot(D)<1.e-8;
                    }));
                }
            }
            if (S.Material==3) assert(X>134. && Z>58. && std::abs(Y)>30.);
            if (S.Material==4) assert(X< -155. && Z>67. && std::abs(Y)>43.);
            if (S.Material==5 && X< -145. && std::abs(Y)>71. && Z>76.) Wraps[Y>0.]=true;
            if (S.Material!=17) continue;
            if (Panel>=0) Sheet[Panel].push_back(P);
            if (Z<96.) Width=std::max(Width,std::abs(Y));
            Roof=std::max(Roof,Z);
            if (std::abs(Y)<58.) continue;
            const auto Distance=std::hypot(X-(X>0 ? 105.75 : -128.75),Z-26.6);
            assert(Distance>31.98);
            if (std::abs(Distance-32.)<.001) ++Openings[(X<0)*2+(Y>0)];
        }
        for (std::size_t I=0;I<G.Indices.size();I+=3)
        {
            const auto V=[&](int J){return G.Vertices.at(G.Indices[I+J]);};
            const auto A=Niva::Point(V(0));
            const auto Face=(Niva::Point(V(1))-A).Cross(Niva::Point(V(2))-A);
            for (int J=0;J<3;++J)
            {
                const auto P=V(J);
                const auto& N=P.Normal;
                const Vec Normal{N[0],N[1],N[2]};
                assert(std::abs(Normal.Dot(Normal)-1.)<.0001 && Face.Dot(Normal)<0.);
                // В верхнем переднем углу боковой панели прежнее продолжение
                // ребра крыши на стекло меняло нормаль более чем на 60°.
                if (S.Material==2) assert(Face.Unit().Dot(Normal)<-.99);
            }
        }
    }
    if (Panel<0)
    {
        for (auto Count:Openings) assert(Count>=45);
        assert(std::abs(Min.X+174.75)<.02 && std::abs(Max.X-174.75)<.02);
        assert(std::abs(Min.Z-10.6)<.01 && std::abs(Max.Z-151.8)<.01);
        assert(std::abs(Width-74.75)<.01 && std::abs(Roof-148.5)<.01);
    }
    if (Panel==0)
    {
        assert(Wraps[0] && Wraps[1]); // Оба рассеивателя заходят на крылья.
        // Выступающая над крылом крышка лючка, только справа.
        // Проверяем габариты, независимо от шага сетки.
        double X0=0.,X1=-200.,Z0=100.,Z1=0.;
        for (auto [X,Y,Z]:Sheet[0])
        {
            if (X< -149. || X> -134. || Z<64. || Z>77.) continue;
            if (std::abs(Y)-Matiz::Shell::Half(X,Z)<.10) continue;
            assert(Y>0.);
            X0=std::min(X0,X); X1=std::max(X1,X);
            Z0=std::min(Z0,Z); Z1=std::max(Z1,Z);
        }
        assert(X1-X0>12. && X1-X0<13.5 && Z1-Z0>12. && Z1-Z0<13.);
    }
    if (Panel<=0) assert(Parts[0].Material==17 && Parts[1].Material==1 && Triangles[4]);
    if (Panel==2 || Panel==14) assert(Triangles[18]);
    if (Panel==4) assert(Parts.size()==1 && Triangles[1]>1000);
    if (Panel==5 || Panel==6) assert(Triangles[3] && Triangles[5]);
    if (Panel>=10) assert(Triangles[17] && Triangles[2] && Triangles[1]);
    return Triangles;
}

void HatchProfile()
{
    using M=Matiz::Shell;
    // Вид сбоку. Верх стекла расположен над задней осью. Уплотнитель
    // и обе кромки не должны образовывать обратный уклон или ступеньку.
    for (int I=0;I<=36;++I)
    {
        auto Prev=M::Profile(M::ScreenPoint(true,I/36.,0.));
        for (int J=1;J<=24;++J)
        {
            const auto P=M::Profile(M::ScreenPoint(true,I/36.,J/24.));
            assert(P.X>Prev.X && P.Z>Prev.Z);
            assert(std::abs(P.Y)<=std::abs(Prev.Y)+.001);
            // В боковой проекции измеряем стойку у кромки.
            // Середина выпуклого стекла выступает назад ещё на 3,8 см.
            if (J==12 && (I==0 || I==36)) assert(P.X>=-153. && P.X<=-146.);
            if (J==24) assert(std::abs(P.X-Matiz::RearAxle)<4.);
            Prev=P;
        }
    }
    for (int J=0;J<=24;++J)
    {
        const double T=J/24.;
        const auto L=M::RearAperture(0,T,2.68,-.08);
        const auto R=M::RearAperture(1,T,2.68,-.08);
        assert(R.Y-L.Y>88. && std::abs(L.Y+R.Y)<1.e-5);
        assert(M::RearPost(T)-M::PillarX(true,T)>8.);
    }
}

void FrontProfile()
{
    using M=Matiz::Shell;
    // Измеряем проём на готовой поверхности, с учётом завала крыши.
    for (int I=0;I<=36;++I)
    {
        const double U=I/36.;
        auto Prev=M::Profile(M::ScreenPoint(false,U,0.));
        const auto Join=Prev-M::ScuttlePoint(U,0.);
        assert(Join.Dot(Join)<1.e-8);
        for (int K=1;K<=24;++K)
        {
            const auto P=M::Profile(M::ScreenPoint(false,U,K/24.));
            assert(P.X<Prev.X && P.Z>Prev.Z);
            assert(std::abs(P.Y)<=std::abs(Prev.Y)+.001);
            Prev=P;
        }
        if (I==18) assert(Prev.X>12. && Prev.X<15. && Prev.Z>142. && Prev.Z<144.);
        const auto Step=M::Bonnet(87.15,(2.*U-1.)*58.)-M::ScuttlePoint(U,1.);
        assert(Step.X>.29 && Step.X<.33 && std::abs(Step.Z)<.05);
    }
    for (int I=0;I<=24;++I)
    {
        const double V=I/24.;
        const auto L=M::FrontAperture(0.,V,2.68,-.08);
        const auto R=M::FrontAperture(1.,V,2.68,-.08);
        assert(std::abs(L.Y+R.Y)<1.e-6 && R.Y-L.Y>94.);
        if (I==0) assert(R.Y-L.Y>126.);
    }
    // Скат по центру и у рёбер не должен подниматься к фарам.
    for (int Y=-46;Y<=46;++Y)
    {
        auto Prev=M::Bonnet(87.15,Y);
        for (int I=1;I<=160;++I)
        {
            const auto P=M::Bonnet(std::lerp(87.15,Matiz::End,I/160.),Y);
            assert(P.Z<Prev.Z && P.X>Prev.X);
            Prev=P;
        }
        const auto Nose=M::NoseStrip(Y,M::CutLine(Y)-.18);
        assert(std::abs(Prev.Z-Nose.Z-.36)<1.e-6);
        assert(Prev.X-Nose.X>=0. && Prev.X-Nose.X<.28);
    }
}

void Seams(const Skin& Parts)
{
    const auto Has=[&](int Panel,Vec P,double Epsilon=.001)
    {
        return std::any_of(Parts[Panel].begin(),Parts[Panel].end(),[&](const auto& V)
        {
            return std::abs(V.X-P.X)<.001 && std::abs(V.Y-P.Y)<Epsilon && std::abs(V.Z-P.Z)<.001;
        });
    };
    for (int I:{0,1})
    {
        const int S=2*I-1;
        for (int J=0;J<=38;++J)
        {
            const double Z=std::lerp(26.6,96.,J/38.);
            const auto Check=[&](int Left,int Right,double X)
            {
                const auto P=Matiz::Shell::SkinPoint(S,X-.18,Z);
                const auto Q=Matiz::Shell::SkinPoint(S,X+.18,Z);
                assert(Has(Left,P) && Has(Right,Q));
                assert((Q-P).Dot(Q-P)<.45*.45);
            };
            Check(0,12+I,Matiz::Shell::DoorEdge(Z));
            Check(12+I,10+I,-35.);
            Check(10+I,8+I,73.);
        }
        for (int J=0;J<=24;++J) for (bool Rear:{false,true})
        {
            const auto P=Matiz::Shell::Profile(Matiz::Shell::ScreenPoint(Rear,I,double(J)/24.));
            assert(Has(Rear ? 14 : 0,P) && Has(Rear ? 0 : 10+I,P));
        }
    }
    for (int I=0;I<=36;++I)
    {
        for (bool Back:{false,true})
        {
            using M=Matiz::Shell;
            const auto P=M::Profile(M::ScreenPoint(Back,I/36.,1.));
            const auto D=P-M::Profile(M::Canopy(Back ? 0. : 1.,I/36.));
            assert(D.Dot(D)<1.e-8 && Has(0,P) && Has(Back ? 14 : 0,P));
        }
    }
}
}
int main()
{
    Stats Sum{};
    Skin Parts;
    for (int P=0;P<15;++P)
    {
        const auto Count=Inspect(P,Parts);
        for (std::size_t I=0;I<Sum.size();++I) Sum[I]+=Count[I];
    }
    FrontProfile();
    HatchProfile();
    Seams(Parts);
    assert(Sum==Inspect(-1,Parts));
    std::size_t Total=0;
    for (auto Count:Sum) Total+=Count;
    std::cout<<"M150: "<<Total<<" triangles, 15 panels, wheel arches, seams and winding OK\n";
}
