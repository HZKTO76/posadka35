// Из unreal/ — c++ -std=c++20 -O3 Tests/RingOrder.cpp -o Saved/RingOrder
// Saved/RingOrder Saved/Free56/Source/flex
#include "CutStock.h"
#include "../Source/Posadka35/PosadkaCasingMesh.h"
#include "../Source/Posadka35/PosadkaTyreHeel.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <numbers>
#include <numeric>
#include <random>
#include <string_view>

namespace
{
using namespace CutTest;
using PosadkaTyres::Casing;
using Triangle=std::array<std::array<float,9>,3>;

std::vector<Triangle> Surface(Cut::Mesh Shape,int Side,double Flange,const Casing& Cord,int Mode,bool Trail)
{
    // Переставляем всю секцию. Циклически сдвигаем кольца, риски и длинные штрихи.
    // Вне них обычный Clip может выбрать другую диагональ четырёхугольника.
    auto& Id=Shape.Indices;
    if (Mode)
    {
        const auto Source=Id;
        std::vector<size_t> Order(Id.size()/3);
        std::iota(Order.begin(),Order.end(),0);
        if (Mode==1) std::reverse(Order.begin(),Order.end());
        else std::shuffle(Order.begin(),Order.end(),std::mt19937(2114));
        int Rings=0,Marks=0,Letters=0;
        for (size_t J=0;J<Order.size();++J)
        {
            const auto* I=Source.data()+3*Order[J];
            const auto& A=Shape.Nodes[I[0]];
            const auto& B=Shape.Nodes[I[1]];
            const auto& C=Shape.Nodes[I[2]];
            const bool Slope=std::abs(std::min({A.U,B.U,C.U})+12.79)<.005 &&
                std::abs(std::max({A.U,B.U,C.U})+12.60)<.005;
            const double Span=std::max({(A.P-B.P).Length(),(A.P-C.P).Length(),(B.P-C.P).Length()});

            const double RA=std::hypot(A.P.X,A.P.Z),RB=std::hypot(B.P.X,B.P.Z),RC=std::hypot(C.P.X,C.P.Z);
            const bool Ring=Slope && Span>2.9 && (!Trail || std::max({RA,RB,RC})<23.1);
            const bool Mark=!Trail && Slope && Span>1.18 && Span<1.9 && std::min({RA,RB,RC})>24. &&
                std::max({RA,RB,RC})>25.28;
            const bool Glyph=!Trail && Slope && Span>.65 && std::min({RA,RB,RC})>20.1 &&
                std::max({RA,RB,RC})<22.5 && std::abs(A.P.X)<.46*RA &&
                std::abs(B.P.X)<.46*RB && std::abs(C.P.X)<.46*RC;
            if (Glyph) ++Letters;
            if (Ring) ++Rings;
            if (Mark) ++Marks;
            for (int K=0;K<3;++K) Id[3*J+K]=I[(K+((Ring || Mark || Glyph) ? Mode-1 : 0))%3];
        }
        if (Trail)
        {
            if (Rings!=48*4) throw std::runtime_error("unexpected MT pattern");
        }
        else if (Rings!=3*48*4 || Marks!=12*13*4 || Letters!=53*4) throw std::runtime_error("unexpected Samara pattern");
    }
    if (!Cut::OpenCasing(Shape,Side,Flange,Cord,true,false,Trail,true) || !Cut::SupportHeel(Shape,Side,Flange))
        throw std::runtime_error("failed to build reordered tyre");
    // Сравниваем геометрию и базис в float с учётом обхода и повторов, без зависимости от номеров вершин.
    std::vector<Triangle> Faces(Id.size()/3);
    for (size_t I=0;I<Faces.size();++I)
    {
        auto& Face=Faces[I];
        for (size_t K=0;K<3;++K)
        {
            const auto& V=Shape.Nodes.at(Id[3*I+K]);
            Face[K]={float(V.P.X),float(V.P.Y),float(V.P.Z),float(V.N.X),float(V.N.Y),
                     float(V.N.Z),float(V.T.X),float(V.T.Y),float(V.T.Z)};
            for (float Value:Face[K])
                if (!std::isfinite(Value)) throw std::runtime_error("invalid vertex");
        }
        std::rotate(Face.begin(),std::min_element(Face.begin(),Face.end()),Face.end());
    }
    std::sort(Faces.begin(),Faces.end());
    return Faces;
}
}

int main(int Argc,char** Argv)
try
{
    const bool Trail=Argc==3 && std::string_view(Argv[2])=="--trail";
    if (Argc!=2 && !Trail) return 2;
    std::cout<<"side,phase,tear,second,triangles\n";
    for (int Side:{-1,1})
    {
        const std::string Profile=Trail ? "stock_niva_trail" : "stock_samara";
        const Tyre T(fs::path(Argv[1])/(Profile+(Side<0 ? "_tyre_l.p35" : "_tyre_r.p35")));
        const auto Check=[&](double Phase,double Tear,double Second=0.)
        {
            Casing C;
            C.Angle=Phase;
            C.Tear=Tear;
            C.SecondAngle=std::remainder(Phase+Side*Casing::Separation,2.*std::numbers::pi);
            C.SecondTear=Second;
            const auto Base=Surface(T.Data,Side,T.Flange,C,0,Trail);
            for (int Mode:{1,2,3})
                if (Base!=Surface(T.Data,Side,T.Flange,C,Mode,Trail))
                    throw std::runtime_error("reordering changed the oriented triangles");
            std::cout<<Side<<','<<Phase<<','<<Tear<<','<<Second<<','<<Base.size()<<'\n';
        };
        if (Trail)
        {
            for (const double Degrees:{0.,.05,1.7,2.8,3.35,4.15,4.75,5.083,6.9,7.4,93.75,180.,273.75})
                Check(Degrees*std::numbers::pi/180.,1.);
            Check(Side*(std::numbers::pi-.003),1.,1.);
            continue;
        }
        // На границе отбора противоположные фаски имеют разные проекции оснований.
        Check(1.6*std::numbers::pi/180.,.60);
        Check(1.7*std::numbers::pi/180.,.635);
        Check(2.3*std::numbers::pi/180.,1.);
        Check(0.,1.);
        for (const double Degrees:{46.875,78.125,93.75,125.,258.125,273.75})
            Check(Degrees*std::numbers::pi/180.,1.);
        // Полный и частичный разрыв в опытах с ударом об арку.
        Check(1.397861264474689,1.);
        Check(1.747090978463308,.658042157523038);
        Check(Side*(std::numbers::pi-.003),.61212,1.);
    }
    return std::cout ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
