// Штатный комплект игрока и общий расчёт положения кузовных панелей.
#pragma once
#include "HubTyre.h"
#include "DamageSampling.h"

namespace HubAssembly
{
using namespace ReleaseMesh;
struct Assembly
{
    PanelMesh Rubber,Wheel,Brake;
    bool Split=false;

    void ReadMeshes(const fs::path& Wheels,const fs::path& Brakes,int Id,int Corner)
    {
        using namespace PosadkaLineup;
        Split=SplitRims(Id);
        HubTyre::Load(Rubber,Wheels,Id,Corner);
        const int Size=PosadkaFactory::Diameter(true);
        const auto Name=!Split ? HubTyre::Name(Id,Corner) :
            Offroad(Id) ? PosadkaNiva::Rim(Corner,Size) :
            Id==Matiz ? PosadkaFactory::Compact(Corner,Size) :
            DaewooCover(Id) ? PosadkaFactory::Daewoo(Id==Tico,Corner,Size) :
            Rim14(Id) ? PosadkaFactory::TwelveRim(Corner) : PosadkaFactory::Samara(Corner,Size);
        Wheel.Load(Wheels/(Name+".p35"));
        if (!Id)
        {
            // HubTyre достраивает посадочную кромку Сарая. Этих граней
            // в целом P35M нет, вычитать её пересечения из суммы нельзя.
            // Для обода берём секции после штатной шины (материал 13).
            const auto Bytes=Read(Wheels/(Name+".p35"));
            std::vector<PosadkaBake::FSection> Parts;
            if (const auto* Error=PosadkaBake::Parse(Bytes,Parts)) throw std::runtime_error(Error);
            const auto Skip=Parts.at(0).NumVertices;
            std::erase_if(Wheel.Faces,[&](Triangle F){ return F[0]<Skip; });
            if (Wheel.Faces.empty()) throw std::runtime_error("missing wagon rim");
            Wheel.Tree.clear();
            Wheel.Split(0,unsigned(Wheel.Faces.size()));
            Split=true;
        }
        else
            Brake.Load(Brakes/(PosadkaFactory::Brake(Bodies::File(Cars[Id].Base),Corner)+".p35"));
        for (auto* Mesh:{&Wheel,&Brake}) for (auto& P:Mesh->Rest)
            P={P.X*WheelScale(Id),P.Y*WheelWidthScale(Id),P.Z*WheelScale(Id)};
    }

    using Counts=std::array<std::array<unsigned,3>,15>;
    Counts Measure(Point C,double Angle,const Collection& BodyMeshes)
    {
        Pose T;
        T.Origin=Vec{-C.Y,C.Z,C.X}*.01;
        T.Spin({0,1,0},-Angle);
        for (auto* Mesh:{&Rubber,&Wheel,&Brake}) if (!Mesh->Faces.empty()) Mesh->Update(nullptr,T);
        Counts R{};
        for (int K=0;K<15;++K)
        {
            const auto& P=BodyMeshes[K];
            const auto Tyre=Rubber.Count(P),Whole=Wheel.Count(P);
            // В цельном заводском колесе покрышка HubTyre — подмножество
            // исходных треугольников. Остаток включает обод и его крепёж.
            if (!Split && Whole<Tyre) throw std::runtime_error("tyre outside whole wheel");
            R[K]={Tyre,Split ? Whole : Whole-Tyre,Brake.Faces.empty() ? 0u : Brake.Count(P)};
        }
        return R;
    }
};

// Пустая маска сохраняет исходную проверку трёх наружных панелей.
// Для смешанных секций передаём признак металлической ветви каждой вершины.
using Masks=std::array<std::vector<bool>,15>;

inline void Place(Bodies& Car,Collection& Meshes,const Frame& Road,int Tick,bool Folds,
                  Field& Core,Field& Scratch,const Masks& Metal={})
{
    auto& Rack=Car.Panels();
    const Field& Base=Rack.Foundation(Car.Grid,Core);
    for (int K=0;K<15;++K)
    {
        const int I=K==4 ? -1 : K<4 ? K-1 : K-2;
        const Field* Grid=I>=0 ? Rack.Frozen(I):&Base;
        if (!Grid) Grid=Rack.BuildLive(I,Car.Grid,Scratch) ? &Scratch : &Base;
        if (I==3 || I==4 || !Tick) Grid=nullptr;
        const auto T=Tick && I>=0 ? Rack.Get(I,Road) : Pose{};
        auto& M=Meshes[K];
        if (Folds && Grid && (!Metal[K].empty() || K==2 || K==8 || K==9))
        {
            Field Half=*Grid;
            DamageSampling::ToHalf(Half);
            auto Rest=M.Rest;
            for (std::size_t J=0;J<M.Rest.size();++J)
            {
                const auto P=Rest[J];
                M.Rest[J]=P+(Metal[K].empty() || Metal[K][J] ? DamageSampling::Metal(Half,P) : Half.At(P));
            }
            M.Update(nullptr,T);
            M.Rest.swap(Rest);
        }
        else M.Update(Grid,T);
    }
}
}
