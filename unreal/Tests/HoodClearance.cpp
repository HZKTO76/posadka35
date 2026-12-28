// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/HoodClearance.cpp -o HoodClearance
// ./HoodClearance unreal/Content/PosadkaData/runtime <корень экспортов Coachwork>
// Нужны 24 каталога 0..23 с <source>_1.p35 после формовки. На каждую модель
// сценарий corner из CrashFields, три удара ImpactExport и три дополнительных скорости M150. 120 Гц.
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include "DamageSampling.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using PosadkaDamage::Point;
using PosadkaSoft::Vec;
namespace fs=std::filesystem;

std::vector<std::uint8_t> Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

struct Face
{
    Point A,B,C;
    double MinX,MaxX,MinY,MaxY,MinZ,MaxZ;

    Face(Point P,Point Q,Point R):A(P),B(Q),C(R),
        MinX(std::min({A.X,B.X,C.X})),MaxX(std::max({A.X,B.X,C.X})),
        MinY(std::min({A.Y,B.Y,C.Y})),MaxY(std::max({A.Y,B.Y,C.Y})),
        MinZ(std::min({A.Z,B.Z,C.Z})),MaxZ(std::max({A.Z,B.Z,C.Z})) {}

    // Пересечение с открытым отрезком. Касание в его конце допустимо.
    bool Cuts(Point P,Point Q) const
    {
        const auto D=Q-P,E=B-A,F=C-A,H=D.Cross(F);
        const double Den=E.Dot(H);
        if (std::abs(Den)<1.e-10) return false;
        const auto T=P-A,K=T.Cross(E);
        const double U=T.Dot(H)/Den,V=D.Dot(K)/Den,L=F.Dot(K)/Den;
        return U>=0. && V>=0. && U+V<=1. && L>0. && L<1.;
    }
    bool Crosses(const Face& R) const
    {
        if (MinX>=R.MaxX || MaxX<=R.MinX || MinY>=R.MaxY || MaxY<=R.MinY ||
            MinZ>=R.MaxZ || MaxZ<=R.MinZ) return false;
        return Cuts(R.A,R.B) || Cuts(R.B,R.C) || Cuts(R.C,R.A) ||
               R.Cuts(A,B) || R.Cuts(B,C) || R.Cuts(C,A);
    }
};

using Triangle=std::array<unsigned,3>;

// Сетка замыкающего торца имеет общие координаты с изнанкой. После
// сглаживания её наклонные грани нельзя отделить порогом по нормали.
// Используем связанные индексы, независимо от порядка треугольников.
std::vector<bool> LargestPatch(const PosadkaBake::FSection& S)
{
    std::vector<unsigned> Parent(S.NumVertices),Size(S.NumVertices,1);
    std::iota(Parent.begin(),Parent.end(),0u);
    const auto Root=[&](unsigned I)
    {
        while (Parent[I]!=I) I=Parent[I];
        return I;
    };
    for (unsigned I=0;I<S.NumIndices;I+=3)
        for (unsigned J:{1u,2u})
        {
            auto A=Root(S.IndexAt(I)),B=Root(S.IndexAt(I+J));
            if (A==B) continue;
            if (Size[A]<Size[B]) std::swap(A,B);
            Size[A]+=Size[B];
            Parent[B]=A;
        }
    const unsigned Main=unsigned(std::max_element(Size.begin(),Size.end())-Size.begin());
    std::vector<bool> Keep(S.NumVertices);
    for (unsigned I=0;I<S.NumVertices;++I) Keep[I]=Root(I)==Main;
    return Keep;
}

struct Mesh
{
    std::vector<Point> Rest;
    std::vector<Triangle> Outer,Inner;

    Mesh(int Id,const fs::path& File)
    {
        const auto Bytes=Read(File);
        std::vector<PosadkaBake::FSection> Sections;
        if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(Error);
        const bool Compact=Id==PosadkaLineup::Matiz || Id==PosadkaLineup::Tico || Id==PosadkaLineup::Lanos;
        const bool Niva=PosadkaLineup::Offroad(Id);
        unsigned Crossbars=0,Rails=0;
        for (const auto& S:Sections)
        {
            const bool Paint=S.Material==0 || S.Material==17 || (S.Material>=19 && S.Material<=23);
            if (!Paint && S.Material!=1) continue;
            // У 2170 подкладка и крепление хромированной накладки имеют
            // одинаковую отделку. Накладка выходит наружу по конструкции.
            const bool Main=Paint ? Compact : Id==PosadkaLineup::Priora;
            const auto Keep=Main ? LargestPatch(S) : std::vector<bool>{};
            const unsigned Offset=unsigned(Rest.size());
            for (unsigned I=0;I<S.NumVertices;++I)
            {
                const auto V=S.Vertex(I);
                Rest.push_back({V.Position[0],V.Position[1],V.Position[2]});
            }
            for (unsigned I=0;I<S.NumIndices;I+=3)
            {
                const unsigned K=S.IndexAt(I);
                if (Main && !Keep[K]) continue;
                const Triangle Indices{Offset+K,Offset+S.IndexAt(I+1),Offset+S.IndexAt(I+2)};
                if (Paint)
                {
                    // У Нивы верх разбит на секции вокруг воздухозаборника.
                    // Вертикальные стенки по контуру сходятся с нижним листом.
                    const auto A=Rest[Indices[0]];
                    const auto N=(Rest[Indices[2]]-A).Cross(Rest[Indices[1]]-A);
                    if (Niva && N.Z<=.25*N.Length()) continue;
                    Outer.push_back(Indices);
                    continue;
                }
                const auto V=S.Vertex(K);
                const auto Match=[&](unsigned R,unsigned G,unsigned B,float Rough,float Metal)
                {
                    return V.Color[0]==R && V.Color[1]==G && V.Color[2]==B &&
                           std::abs(V.UV[0]+12.f+Rough)<.001f && std::abs(V.UV[1]+12.f+Metal)<.001f;
                };
                // Только нижний лист, шумоизоляция и рёбра. Петли, эмблемы,
                // уплотнители и форсунки не обязаны оставаться под обшивкой.
                if (Id==PosadkaLineup::Tico) { if (!Match(12,13,16,.59f,.13f)) continue; }
                else if (Compact || Niva) { if (!Match(25,27,32,.42f,.68f)) continue; }
                else if (Id==PosadkaLineup::Kalina) { if (!Match(21,22,26,.87f,.01f)) continue; }
                else if (PosadkaLineup::TenFamily(Id) || Id==PosadkaLineup::Fifteen)
                {
                    if (!Match(11,12,14,.48f,.02f)) continue;
                }
                else if (Match(16,19,20,.53f,.41f)) ++Crossbars;
                else if (Match(9,10,11,.59f,.36f)) ++Rails;
                else continue;
                Inner.push_back(Indices);
            }
        }
        const bool Stamped=!Compact && !Niva && Id!=PosadkaLineup::Kalina &&
                           !PosadkaLineup::TenFamily(Id) && Id!=PosadkaLineup::Fifteen;
        if (Outer.size()<1000 || Inner.empty() || (Stamped && (!Crossbars || !Rails)))
            throw std::runtime_error("missing formed hood or ribs in "+File.string());
    }
};

struct Panel
{
    std::vector<Face> Skin,Ribs;
    bool Folds;

    Panel(const Mesh& M,const PosadkaDamage::Field& Grid,const PosadkaPanels::Pose& Pose,bool Metal=false)
        : Folds(Metal)
    {
        auto Vertices=M.Rest;
        for (auto& P:Vertices)
        {
            P=P+(Folds ? DamageSampling::Metal(Grid,P):Grid.At(P));
            const Vec Q=Pose.Origin*100.+Pose.Apply({-P.Y,P.Z,P.X});
            if (!std::isfinite(Q.Dot(Q))) throw std::runtime_error("non-finite hood");
            P={float(Q.Z),float(-Q.X),float(Q.Y)};
        }
        const auto Fill=[&](auto& Faces,const auto& Indices)
        {
            Faces.reserve(Indices.size());
            for (auto [A,B,C]:Indices) Faces.emplace_back(Vertices[A],Vertices[B],Vertices[C]);
        };
        Fill(Skin,M.Outer);
        Fill(Ribs,M.Inner);
    }

    // Видимое через штатный зазор или снизу ребро само по себе не дефект.
    // Для диагностики считаем, сколько пересекающих обшивку треугольников
    // имеют центр, не закрытый листом от камеры. Прочие панели здесь не участвуют.
    unsigned Check(int Id,double Speed,int Step,int Mode,bool Half,bool Corner) const
    {
        unsigned Pairs=0,Exposed[2]{};
        constexpr Point Cameras[]={{490,-432,219},{424,-342,177}};
        // Проецируем грани в сетку с шагом 5 см. Если пара занимает
        // несколько ячеек, проверяем только первую общую.
        const auto X=[](double V){return std::clamp(int((V+80.)*.2),0,63);};
        const auto Y=[](double V){return std::clamp(int((V+120.)*.2),0,47);};
        std::vector<std::vector<const Face*>> Bins(64*48);
        for (const auto& F:Skin)
            for (int J=Y(F.MinY);J<=Y(F.MaxY);++J)
                for (int I=X(F.MinX);I<=X(F.MaxX);++I) Bins[I+J*64].push_back(&F);
        for (const auto& R:Ribs)
        {
            const unsigned Before=Pairs;
            for (int J=Y(R.MinY);J<=Y(R.MaxY);++J)
                for (int I=X(R.MinX);I<=X(R.MaxX);++I)
                    for (const auto* F:Bins[I+J*64])
                        if (I==X(std::max(R.MinX,F->MinX)) && J==Y(std::max(R.MinY,F->MinY)))
                            Pairs+=F->Crosses(R);
            if (Before==Pairs) continue;
            const Point Center=(R.A+R.B+R.C)*(1./3.);
            for (int I=0;I<2;++I)
                if (std::none_of(Skin.begin(),Skin.end(),[&](const auto& F){return F.Cuts(Cameras[I],Center);}))
                    ++Exposed[I];
        }
        std::cout<<Id<<','<<Speed<<','<<Step<<','<<Mode<<','<<(Half ? 16 : 32)<<','
                 <<Pairs<<','<<Exposed[0]<<','<<Exposed[1]<<','<<(Corner ? "corner" : "export")
                 <<','<<(Folds ? "folds" : "base")<<'\n';
        return Pairs;
    }
};

unsigned Inspect(const fs::path& Runtime,const fs::path& Exports,int Id,double Speed,bool Corner)
{
    const auto& Entry=PosadkaLineup::Cars[Id];
    const int Model=PosadkaPanels::Profile(Id,Entry.Base);
    const std::string Name=PosadkaDamage::Bodies::File(Entry.Source);
    const std::string Base=PosadkaDamage::Bodies::File(Entry.Base);
    const Mesh Hood(Id,Exports/std::to_string(Id)/(Name+"_1.p35"));
    PosadkaDamage::Bodies Car;
    if (!Car.Load(Entry.Base,Read(Runtime/(Base+".soft"))) || !Car.Select(Entry.Base,Id))
        throw std::runtime_error("body");
    unsigned Failures=Panel(Hood,Car.Grid,{}).Check(Id,Speed,0,0,false,Corner);
    const bool Wagon=!Corner && Id==0;
    const double Front=PosadkaPanels::Shapes[Model].FrontBumper;
    const Vec P=Corner ? Vec{-.59,.45,Front-.05} : Wagon ? Vec{.22,.58,2.15} : Vec{.59,.45,2.02};
    const Vec N=Corner ? Vec{.6,0,-.8} : Wagon ? Vec{0,0,-1} : Vec{-.6,0,-.8};
    const double Width=Wagon ? .16 : .19,Slide=Corner ? 6. : Wagon ? -12. : 0.;
    using PosadkaPanels::Frame;
    const auto Road=Corner ? Frame{1.,-2.,.4,.31,6.,-3.} : Frame{};
    Car.Shell().Hit(P,N,Speed,Width,Slide);
    Car.Panels().Hit(Model,P,N,Speed,Width,Slide);
    PosadkaDamage::Field Live;
    for (int I=1;I<=24;++I)
    {
        Car.Shell().Step(PosadkaDrive::StepTime);
        Car.Panels().Step(PosadkaDrive::StepTime,Car.Shell(),Road);
        if (!Car.Refresh()) throw std::runtime_error("damaged shell");
        if (const auto* Frozen=Car.Panels().Frozen(0)) Live=*Frozen;
        else if (!Car.Panels().BuildLive(0,Car.Grid,Live)) throw std::runtime_error("live hood");
        const auto Pose=Car.Panels().Get(0,Road);
        if (!Corner && I==6 && Pose.Mode!=(Speed>10. ? 1 : 0)) throw std::runtime_error("unexpected hood latch");
        Failures+=Panel(Hood,Live,Pose).Check(Id,Speed,I,Pose.Mode,false,Corner);
        DamageSampling::ToHalf(Live);
        Failures+=Panel(Hood,Live,Pose).Check(Id,Speed,I,Pose.Mode,true,Corner);
        Failures+=Panel(Hood,Live,Pose,true).Check(Id,Speed,I,Pose.Mode,true,Corner);
    }
    return Failures;
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3) return 2;
    std::cout<<"model,normal_mps,step,mode,field_bits,crossing_pairs,exposed_mid,exposed_close,scenario,layer\n";
    unsigned Failures=Inspect(argv[1],argv[2],0,16.,false);
    for (double Speed:{9.,13.}) Failures+=Inspect(argv[1],argv[2],3,Speed,false);
    for (int Id=0;Id<PosadkaLineup::Count;++Id) Failures+=Inspect(argv[1],argv[2],Id,13.,true);
    for (double Speed:{7.,19.,24.}) Failures+=Inspect(argv[1],argv[2],PosadkaLineup::Matiz,Speed,true);
    return Failures ? 1 : 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
