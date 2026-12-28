// Станция Харовская. Единицы — сантиметры UE, локально относительно плитки 39.
// Ограниченная корректировка известных пар city/detail. Не перемещает пути,
// здания или улицы. Высота низкой платформы +20 см — проектное допущение.
#pragma once

#include "P35Mesh.h"
#include "P35StationDoors.h"
#include "P35StationGrilles.h"
#include "P35StationRails.h"
#include "P35StationSteps.h"
#include "P35StationTransoms.h"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

namespace PosadkaBake::KharovskStation
{
struct Buffer
{
    std::vector<FVertex> V;
    std::vector<uint32_t> I;
};
using Storage=std::vector<Buffer>;
using Mesh=std::vector<FSection>;

inline std::string_view Partner(std::string_view Name)
{
    if (Name=="city_39") return "detail_39";
    if (Name=="detail_39") return "city_39";
    return {};
}

inline uint64_t Hash(std::span<const uint8_t> File)
{
    uint64_t H=14695981039346656037ULL;
    for (uint8_t B:File) H=(H^B)*1099511628211ULL;
    return H;
}

struct Profile
{
    double CX,CY,DX,DY,Old;
    double X[45],Z[45];

    explicit Profile(const Mesh& City)
    {
        const auto& Slab=City[5];
        const auto A=Slab.Vertex(1834),B=Slab.Vertex(1835),C=Slab.Vertex(1836);
        CX=(double(A.Position[0])+C.Position[0])*.5;
        CY=(double(A.Position[1])+C.Position[1])*.5;
        Old=A.Position[2];
        DX=(double(B.Position[0])-C.Position[0])/15000.;
        DY=(double(B.Position[1])-C.Position[1])/15000.;
        // Платформа примыкает к пути 2 из пяти путей. Правый рельс, 44 пролёта.
        const auto& Rail=City[11];
        for (unsigned J=0;J<=44;++J)
        {
            const auto Id=12*(std::min(J,43u))+630;
            const auto K=Rail.IndexAt(3*Id+(J==44 ? 2 : 0));
            const auto V=Rail.Vertex(K);
            X[J]=Along(V);
            Z[J]=V.Position[2]+20.;
        }
    }
    double Along(const FVertex& V) const
    {
        return (V.Position[0]-CX)*DX+(V.Position[1]-CY)*DY;
    }
    double Height(double S) const
    {
        unsigned J=1;
        while (J<44 && S>X[J]) ++J;
        const double T=(S-X[J-1])/(X[J]-X[J-1]);
        return Z[J-1]+T*(Z[J]-Z[J-1]);
    }
    double Deck(double S) const
    {
        const double A=300.*std::floor(S/300.);
        return std::lerp(Height(A),Height(A+300.),(S-A)/300.);
    }
    void Normal(FVertex& V,double Slope) const
    {
        const double N=1./std::sqrt(1.+Slope*Slope);
        V.Normal[0]=float(-DX*Slope*N);
        V.Normal[1]=float(-DY*Slope*N);
        V.Normal[2]=float(N);
    }
    // Сохраняем исходное положение наружных швов плитки на обоих концах.
    void Gauge(Buffer& B) const
    {
        for (size_t I=192;I<B.V.size();++I)
        {
            auto& V=B.V[I];
            const double S=Along(V);
            const double Weight=std::clamp((9500.-std::abs(S))/1600.,0.,1.);
            const double Move=((I-192)%24<12 ? -3.5 : 3.5)*Weight;
            V.Position[0]-=float(DY*Move);
            V.Position[1]+=float(DX*Move);
        }
    }
    // На двух ближних путях в detail_39 смонтированы 308 пар подкладок,
    // клемм и болтов. Каждый комплект из 144 вершин перемещается целиком.
    void Fasteners(Buffer& B) const
    {
        for (unsigned I=0;I<616*144;++I)
        {
            auto& V=B.V[1178+I];
            const double Move=(I/144)%2 ? -3.5 : 3.5;
            V.Position[0]-=float(DY*Move);
            V.Position[1]+=float(DX*Move);
        }
    }
    // Заменяем один прямоугольник его 50 последовательными отрезками.
    // Координаты, UV и порядок обхода задаёт исходный четырёхугольник.
    void Divide(Buffer& B,uint32_t First,bool Top) const
    {
        const FVertex Quad[]={B.V[First],B.V[First+1],B.V[First+2],B.V[First+3]};
        for (int J=0;J<50;++J)
        {
            const double S=J*300.-7500.;
            const uint32_t Base=J ? uint32_t(B.V.size()) : First;
            for (unsigned K=0;K<4;++K)
            {
                const auto& A=Quad[K];
                const auto& C=Quad[K^(Top ? 3u : 1u)];
                const double X0=Along(A),X1=Along(C);
                const double Here=S+(X0>0. ? 300. : 0.);
                const double T=std::clamp((Here-X0)/(X1-X0),0.,1.);
                FVertex V=A;
                for (int K2=0;K2<2;++K2)
                {
                    V.Position[K2]=float(std::lerp(double(A.Position[K2]),double(C.Position[K2]),T));
                    V.UV[K2]=float(std::lerp(double(A.UV[K2]),double(C.UV[K2]),T));
                }
                V.Position[2]+=float(Height(Here)-Old);
                if (Top) Normal(V,(Height(S+300.)-Height(S))/300.);
                if (J) B.V.push_back(V);
                else B.V[First+K]=V;
            }
            if (J) for (uint32_t K:{0u,1u,2u,0u,2u,3u}) B.I.push_back(Base+K);
        }
    }
    double Fade(double S) const
    {
        const double T=std::clamp((7200.-std::abs(S))/1800.,0.,1.);
        return T*T*(3.-2.*T);
    }
    // Край площади примыкает к тыльной стороне. Ровно 47 внутренних
    // колонок из 49 и четыре ряда до глубины 11,43 м. Стыки сохранены.
    void Apron(Buffer& B) const
    {
        for (int I=1;I<48;++I)
        {
            const auto& Edge=B.V[1933+I];
            const double S=Along(Edge);
            const double Lift=(Deck(S)-10.-Edge.Position[2])*Fade(S);
            for (int J=0;J<4;++J)
                B.V[1933+I-49*J].Position[2]+=float(Lift*(1.-.25*J));
        }
        for (int I=1;I<48;++I) for (int J=0;J<4;++J)
        {
            const int K=1933+I-49*J;
            const double U=(B.V[K+1].Position[2]-B.V[K-1].Position[2])/600.;
            const double W=(B.V[K-49].Position[2]-B.V[K].Position[2])/(2000./7.);
            const double N=1./std::sqrt(1.+U*U+W*W);
            auto& V=B.V[K];
            V.Normal[0]=float((DY*W-DX*U)*N);
            V.Normal[1]=float((-DX*W-DY*U)*N);
            V.Normal[2]=float(N);
        }
    }
    void Platform(Buffer& B) const
    {
        for (size_t I=1818;I<1826;++I)
            B.V[I].Position[2]+=float(Deck(Along(B.V[I]))-Old);
        Divide(B,1826,false);
        Divide(B,1830,false);
        Divide(B,1834,true);
        for (unsigned I=1838;I<2010;++I)
        {
            auto& V=B.V[I];
            const double S=Along(V);
            V.Position[2]=float(std::lerp(double(V.Position[2]),Deck(S)-2.,Fade(S)));
        }
        // Сохраняем верх кромки и закрываем внешний торец до грунта.
        for (unsigned I=1838;I<2010;I+=4)
        {
            const uint32_t K=uint32_t(B.V.size());
            for (unsigned J=0;J<4;++J)
            {
                FVertex V=B.V[I+(J==0 || J==3 ? 2u : 3u)];
                if (J<2) {V.Position[2]-=55.f; V.UV[1]+=.275f;}
                V.Normal[0]=float(-DY);
                V.Normal[1]=float(DX);
                V.Normal[2]=0.f;
                B.V.push_back(V);
            }
            for (unsigned D:{0u,1u,2u,0u,2u,3u}) B.I.push_back(K+D);
        }
    }
    // Семь стоек, семь плафонов и семь линз. Переносим светильник целиком.
    void Lamps(Buffer& B,unsigned First,unsigned Count) const
    {
        std::vector<bool> Done(B.V.size());
        for (unsigned J=0;J<7;++J)
            for (unsigned K=(First+J*Count)*3;K<(First+(J+1)*Count)*3;++K)
            {
                const auto I=B.I[K];
                if (Done[I]) continue;
                auto& V=B.V[I];
                const bool Foot=First==748 && std::abs(V.Position[2]-Old)<.01;
                V.Position[2]+=float(Deck(Foot ? Along(V) : 2000.*J-6000.)-Old);
                Done[I]=true;
            }
    }
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Data,std::span<const uint8_t> Other,
                    Mesh& Sections,Storage& Store)
{
    const bool City=Name=="city_39";
    if (!City && Name!="detail_39") return false;
    const auto Main=City ? Data : Other, Decor=City ? Other : Data;
    if (Hash(Main)!=0xb75ff48cad8537a2ULL || Hash(Decor)!=0x7fa48a5ced7e4981ULL) return false;
    Mesh Solid,Detail;
    if (Parse(Main,Solid) || Parse(Decor,Detail)) return false;
    const Profile P(Solid);
    auto& Meshes=City ? Solid : Detail;
    Storage Buffers(Meshes.size());
    for (size_t S=0;S<Meshes.size();++S)
    {
        if (City ? (S!=0 && S!=2 && S!=3 && S!=5 && S!=11 && S!=14) : (S!=1 && S!=2 && S!=3 && S!=10)) continue;
        auto& Section=Meshes[S];
        auto& B=Buffers[S];
        for (uint32_t I=0;I<Section.NumVertices;++I) B.V.push_back(Section.Vertex(I));
        for (uint32_t I=0;I<Section.NumIndices;++I) B.I.push_back(Section.IndexAt(I));
        if (City)
        {
            if (S==0) P.Apron(B);
            if (S==2 && !StationDoors::Build(Solid[14],true,B.V,B.I)) return false;
            if (S==3)
            {
                P.Divide(B,4078,true);
                P.Divide(B,4082,true);
                if (!StationTransoms::Build(Solid[14],B.V,B.I)) return false;
                if (!StationDoors::Build(Solid[14],false,B.V,B.I)) return false;
            }
            if (S==5) P.Platform(B);
            if (S==5 && !StationSteps::Build(Solid[13],B.V,B.I)) return false;
            if (S==11) P.Gauge(B);
            if (S==14 && !StationDoors::OuterGlass(Solid[14],B.V,B.I)) return false;
        }
        else
        {
            if (S==1)
            {
                P.Lamps(B,1928,10);
                if (!StationGrilles::Build(Solid[14],B.V,B.I)) return false;
                if (!StationRails::Build(Solid[5],Solid[0],B.V,B.I)) return false;
            }
            if (S==2) P.Fasteners(B);
            if (S==3) P.Lamps(B,748,12);
            if (S==10) P.Lamps(B,0,2);
        }
        Section={Section.Material,uint32_t(B.V.size()),uint32_t(B.I.size()),
            reinterpret_cast<const uint8_t*>(B.V.data()),reinterpret_cast<const uint8_t*>(B.I.data())};
    }
    Store=std::move(Buffers);
    Sections=std::move(Meshes);
    return true;
}
}
