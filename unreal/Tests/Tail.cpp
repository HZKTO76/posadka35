// c++ -std=c++20 -O2 unreal/Tests/Tail.cpp -o Tail
// Tail [unreal/Content/PosadkaData]
#include "../Source/PosadkaBake/Private/P35Coachwork.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/Posadka35/PosadkaBodyField.h"
#include "../Source/Posadka35/PosadkaSoft.h"
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

namespace
{
using namespace PosadkaBake;
using Vec=Coachwork::V3;
namespace fs=std::filesystem;
struct Triangle { Vec P[3]; };
using Surface=std::vector<Triangle>;

std::vector<std::uint8_t> Read(const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    assert(File);
    return {std::istreambuf_iterator<char>(File),{}};
}

double Hit(const Surface& Faces,Vec Eye,Vec Ray)
{
    double Depth=1.e9;
    for (const auto& F:Faces)
    {
        const auto A=F.P[1]-F.P[0],B=F.P[2]-F.P[0],Q=Eye-F.P[0];
        const auto R=Ray.Cross(B),S=Q.Cross(A);
        const double D=A.Dot(R);
        if (std::abs(D)<1.e-10) continue;
        const double U=Q.Dot(R)/D,V=Ray.Dot(S)/D,T=B.Dot(S)/D;
        if (U>=-1.e-8 && V>=-1.e-8 && U+V<=1.00000001 && T>0) Depth=std::min(Depth,T);
    }
    return Depth;
}

// Камера в гараже, 800×450 и горизонтальный угол 47°. Сохраняем
// положительный контроль, чтобы тест не принял отсутствие оптики за ремонт.
void CheckCorner(const Surface& Housing,const Surface& Lens)
{
    const Vec Eye{-476,-470,172};
    auto Unit=[](Vec P){ const double L=std::sqrt(P.Dot(P)); return Vec{P.X/L,P.Y/L,P.Z/L}; };
    const Vec Forward=Unit(Vec{-12,0,78}-Eye);
    const Vec Right=Unit(Vec{0,0,1}.Cross(Forward)),Up=Forward.Cross(Right);
    auto Ray=[&](double X,double Y)
    {
        const double U=(X-400)/919.937,V=(225-Y)/919.937;
        return Vec{Forward.X+Right.X*U+Up.X*V,Forward.Y+Right.Y*U+Up.Y*V,Forward.Z+Right.Z*U+Up.Z*V};
    };
    // Блок 2190 завёрнут на крыло, силуэт смещается вправо к нижнему краю.
    int Visible=0;
    for (int X=670;X<=680;++X) Visible+=Hit(Lens,Eye,Ray(X,239))<800;
    assert(Visible>=3);
    assert(Hit(Housing,Eye,Ray(681,229))>800);
    assert(Hit(Housing,Eye,Ray(683,242))>800);
}

void CheckEstate(const fs::path& Root)
{
    const auto Bytes=Read(Root/"panels/saray_0.p35");
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Mesh;
    assert(!Parse(Bytes,Parts) && RefineBody(Parts,Mesh,6.));
    const auto Original=Mesh;
    assert(Tail::Lamps(0,Parts,Mesh));
    unsigned Changed=0;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& New=Mesh[K];
        assert(Original[K].Indices==New.Indices && Original[K].Vertices.size()==New.Vertices.size());
        for (std::size_t J=0;J<New.Vertices.size();++J)
        {
            const auto& A=Original[K].Vertices[J];
            const auto& B=New.Vertices[J];
            if (!std::memcmp(&A,&B,sizeof(FVertex))) continue;
            assert(Parts[K].Material==4 && A.Position[0]<-190.f && A.Color[0]<B.Color[0]);
            assert(!std::memcmp(A.Position,B.Position,sizeof(A.Position)));
            ++Changed;
        }
    }
    assert(Changed>100);
}

void Check(const fs::path& Root,int Model,const std::string& Name)
{
    const auto Data=Read(Root/"panels"/(Name+(Model ? "_0.p35" : "_14.p35")));
    std::vector<FSection> Parts;
    assert(!Parse(Data,Parts));
    std::vector<std::vector<FVertex>> Fit;
    Coachwork::SeatRails(Model,Parts,Fit);
    std::vector<FRefinedSection> Refined;
    FRefinedSection Arches;
    assert(Arch::Fit(Model,Parts,Arches));
    assert(RefineBody(Parts,Refined,6.,Arch::Detail(Model)));
    assert(Coachwork::Dress(Model,Name+(Model ? "_0" : "_14"),Parts,Refined));
    assert(Coachwork::ShapeBody(Model,Refined));
    assert(Coachwork::Finish(Model,Parts,Refined));
    Surface Housing,Lens,Windows;
    std::set<std::array<float,3>> Flange;
    std::vector<std::array<float,3>> Perimeter;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto Material=Parts[K].Material;
        const auto& S=Refined[K];
        if (Model && (Material==1 || Material==5)) for (const auto& V:S.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            if (X>-155) continue;
            if (Material==1) Flange.insert({X,Y,Z});
            else if (V.UV[0]==0 || V.UV[0]==1 || V.UV[1]==0 || V.UV[1]==1)
                Perimeter.push_back({X,Y,Z});
        }
        for (std::size_t I=0;I<S.Indices.size();I+=3)
        {
            const auto& A=S.Vertices[S.Indices[I]];
            if (A.Position[0]>-155) continue;
            Triangle T;
            for (int J=0;J<3;++J)
            {
                const auto& P=S.Vertices[S.Indices[I+J]].Position;
                T.P[J]={P[0],P[1],P[2]};
            }
            if (Model && Material==5) Lens.push_back(T);
            if (Model && Material==4) Windows.push_back(T);
            if (Model && Material==1 && A.Position[2]>58 && std::abs(A.Position[1])>29)
                for (auto C:{Tail::Optics::Amber,Tail::Optics::Clear,Tail::Optics::Smoke,Tail::Optics::Reflex})
                    if (std::abs(A.UV[0]+12.f+C.Rough)<.001f && std::abs(A.UV[1]+12.f+C.Metal)<.001f)
                        Windows.push_back(T);
            if (Model && Material==1 && A.Color[0]==3 && A.Color[2]==3 &&
                std::abs(A.UV[0]+12.35f)<.001f && std::abs(A.UV[1]+12.f)<.001f) Housing.push_back(T);
            if (!Model && (Material==0 || Material==2)) Lens.push_back(T);
        }
    }
    assert(!Lens.empty() && (!Model || !Housing.empty()));
    if (Model)
    {
        // Стёкла закрывают стоп-сигналы по всему периметру. Не принимаем
        // исчезновение ламп или возврат старых плоских полос за исправление.
        assert(Lens.size()==2*20*16*2 && Windows.size()>550);
        assert(Perimeter.size()==2*2*(20+16));
        for (const auto& P:Perimeter) assert(Flange.contains(P));
        for (const auto& T:Windows) for (const auto P:T.P)
        {
            const double Distance=Hit(Lens,{-250.,P.Y,P.Z},{1,0,0});
            assert(Distance+.15<P.X+250.);
        }
    }
    if (Model==5) CheckCorner(Housing,Lens);
    PosadkaSoft::Body B;
    PosadkaDamage::Field F;
    const auto Soft=Read(Root/"runtime"/(Name+".soft"));
    assert(B.Load(Soft) && F.Init(B.Rest()));
    for (int Speed:{0,10,30,70})
    {
        B.Reset();
        if (Speed)
        {
            B.Hit({-.54,.59,-2.10},{0,0,1},Speed/3.6,.22);
            for (int Step=0;Step<95;++Step) B.Step(1./180.);
        }
        assert(F.Update(B.Positions()));
        auto Dent=[&](Surface Old)
        {
            for (auto& T:Old) for (auto& P:T.P)
            {
                const auto D=F.At({P.X,P.Y,P.Z});
                P={P.X+D.X,P.Y+D.Y,P.Z+D.Z};
            }
            return Old;
        };
        const auto Outer=Dent(Lens),Inner=Dent(Housing);
        if (!Model)
        {
            // Зазор между стеклом и листом пятой двери универсала.
            for (int Y=-60;Y<=60;Y+=2)
                assert(Hit(Outer,{-250.,Y+.03,95.3},{1,0,0})<160.);
            continue;
        }
        for (double Side:{-1.,1.})
        {
            int Samples=0;
            for (int Y=30;Y<74;Y+=2) for (int Z=57;Z<99;Z+=2)
            {
                const Vec Eye{-250,Side*(Y+.2),Z+.3},Ray{1,0,0};
                const double Cover=Hit(Outer,Eye,Ray),Back=Hit(Inner,Eye,Ray);
                if (Cover>=160 || Back>=160) continue;
                ++Samples;
                assert(Cover<Back);
            }
            assert(Samples>20);
        }
    }
    std::cout<<Name<<" tail OK\n";
}
}
int main(int Count,char** Args)
{
    constexpr const char* Fleet[]={"saray","klassik","klin","torp","partner","granit","dps"};
    CheckEstate(Count>1 ? Args[1] : "unreal/Content/PosadkaData");
    for (int I=0;I<7;++I) Check(Count>1 ? Args[1] : "unreal/Content/PosadkaData",I,Fleet[I]);
}
