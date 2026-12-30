// «Кубена». Дальний план за героями, локальные сантиметры UE.
// Один компонент MI_1. Окно и плафоны принимают свет сцены.
#pragma once
#include "PosadkaFirstDeck.h"

namespace PosadkaCafe
{
namespace StreetDetail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;

constexpr Finish Tar{0x131716,.81f,.0f},Mortar{0x51483b,.91f,.0f},Rust{0x512413,.78f,.14f},
    Oxide{0x2b221c,.65f,.31f},Zinc{0x535853,.43f,.69f},Putty{0x817457,.63f,.0f};

inline void Asphalt(Mesh& M)
{
    // Колеи перед воротами темнее и глаже грубого заполнителя.
    constexpr int W=80,H=32;
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
    {
        const double X=-800.+1900.*I/W,Y=-160.+810.*J/H;
        const double Grit=std::sin(X*1.36+Y*.16)*std::cos(Y*.94);
        const double Rut=std::abs(std::remainder(X-95.+.024*Y,340.))-70.;
        const double Damp=.5+.26*std::cos(X*.043+Y*.015)+.23*std::sin(Y*.08-X*.019);
        const double Wet=std::clamp(Damp*Damp+.49*std::exp(-Rut*Rut*.0014),0.,1.);
        const unsigned A=unsigned(24.+7.*Grit-13.*Wet);
        const Finish Road{A*65536u+(A+1)*256u+A+2,float(.85-.59*Wet),.0f};
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({X,Y,-1.25-.18*Grit-.45*Wet},Unit({-.03*Grit,.02*Damp,1}),Road);
        if (I && J) M.Indices.insert(M.Indices.end(),{K-W-2,K-1,K,K-W-2,K,K-W-1});
    }
}

inline void Gate(Mesh& M,double X,double W,Finish Paint)
{
    Stroke(M,{X,579,108},W+14,12,222,Oxide);
    Stroke(M,{X,571,108},W+6,5,217,Felt);
    for (double D:{-1.,1.})
    {
        const double Edge=X+D*(W*.5-2.);
        Stroke(M,{X+D*W*.25,566,107},W*.5-1.1,7,213,Paint);
        for (int I=1;I<9;++I)
        {
            const double R=X+D*(I-.5)*W/16.;
            Stroke(M,{R,561.4,107},3.8,2.32,209,Paint);
            Stroke(M,{R+.82,560.13,107},1.55,.26,208.7,Paint);
        }
        for (double H:{6.,106.,209.})
            Stroke(M,{X+D*W*.25,558.7,H},W*.5-1.4,3,5.6,H<10. ? Rust:Paint);
        for (double H:{31.,179.})
        {
            Stroke(M,{Edge-D*7.,558.8,H},22,3.7,8,Oxide);
            M.Part({Edge,556.5,H},Axis::Top,0,0,3,{
                {-7.,1.7,-90,Rust},{-6.7,2.2,-35,Oxide},{-.5,2.2,0,Oxide},
                {0.,1.92,0,Zinc},{.5,2.2,0,Oxide},{6.6,2.2,0,Oxide},{7.,1.65,64,Zinc}});
            for (double T:{4.,14.})
                Tube(M,Zinc,.93,6,.1,{{Edge-T*D,557.2,H},{Edge-T*D,556.16,H}});
        }
        Stroke(M,{X+D*4,556.1,105.5},7.8,3.6,12.4,Rust);
        Stroke(M,{X+D*1.8,551.1,105.5},1.,7.,6.,Oxide);
    }
    // Накладной засов, дужка с полукруглым верхом, тяжёлый корпус.
    Tube(M,Zinc,1.2,10,2.,{{X-26,554,114},{X+19,554,114},{X+19,554,108}});
    for (double T:{-20.,-10.,7.}) Stroke(M,{X+T,554,114},3.2,4.6,4.6,Oxide);
    Tube(M,Steel,.65,10,2.5,{{X-3,548,101},{X-3,548,107},{X+3,548,107},{X+3,548,101}});
    Shell(M,{X,548,95},Axis::Top,4.6,8.4,6.7,1.3,Zinc,3,.42);
    Stroke(M,{X,545.6,98.8},.65,.3,2.1,Felt);
    Stroke(M,{X,572,224},W+25,19,5.8,Mortar);
}

inline void WindowBay(Mesh& M)
{
    Stroke(M,{520,576,153},121,8,118,Oxide);
    Stroke(M,{520,571.5,153},107,1,104,{0xffbc67,.28f,.01f});
    for (double X:{464.,504.,576.}) Stroke(M,{X,568,153},5.,9.,112.,Putty);
    for (double H:{99.,178.,207.}) Stroke(M,{520,567.7,H},117.,9.,4.,Putty);
    Stroke(M,{520,562,96},126.,26.,3.,Zinc);
    for (double X:{478.,530.,562.})
        Tube(M,Wire,.92,8,6.,{{X,576,92},{X,555,92},{X,555,214},{X,576,214}});
    for (double H:{115.,168.}) Tube(M,Wire,1.,8,.1,{{477,554,H},{563,554,H}});
    Stroke(M,{353,579,104},116,14,213,Oxide);
    Stroke(M,{353,568,102},106,9,205,{0x243232,.57f,.23f});
    for (int I=-4;I<=4;++I) Stroke(M,{353.+I*11.,562,102},3.2,3.4,202,Panel);
    Tube(M,Steel,1.26,10,4.,{{394,565,96},{394,554,96},{394,554,115},{394,565,115}});
    Stroke(M,{353,551,224},151,62,6,Zinc);
    for (double X:{291.,415.})
        Tube(M,Wire,1.6,8,2.,{{X,580,191},{X,529,222}});
}

inline void Lamp(Mesh& M,double X,Finish Lens)
{
    Tube(M,Zinc,1.6,10,9.,{{X,586,235},{X,579,254},{X,538,254},{X,538,247}});
    M.Part({X,538,237},Axis::Top,0,0,6,{
        {-3.,3.2,-90,Lens},{-2.,6.8,-44,Lens},{.3,8.2,-16,Lens},
        {.6,12.4,-83,Steel},{1.9,12.4,0,Zinc},{5.6,6.,52,Zinc},
        {8.3,4.2,25,Oxide},{11.,3.6,14,Oxide},{11.4,2.,81,Oxide}});
}

inline void Utility(Mesh& M)
{
    M.Part({-134,423,0},Axis::Top,0,0,4,{
        {-2.,12.6,-90,Mortar},{-1.9,13.,0,Mortar},{68.,12.,0,Mortar},{70.,12.,0,Tar},
        {112.,11.,0,Tar},{114.,11.,0,Mortar},{493.,7.,0,Mortar},{494.,6.,60,Mortar}});
    for (double H:{134.,282.,448.})
        Shell(M,{-134,423,H},Axis::Top,25.,25.,4.,12.5,Zinc,4);
    Stroke(M,{-134,423,454},10.,84.,7.,Wire);
    for (double Y:{388.,440.})
    {
        M.Part({-134,Y,457},Axis::Top,0,0,3,{
            {0.,1.9,-90,Wire},{.2,2.,0,Wire},{7.,2.,0,Wire},{8.,6.,0,Putty},{10.,4.,22,Putty},
            {12.,5.,-15,Putty},{14.,3.,40,Putty},{18.,2.4,0,Putty},{18.2,2.2,90,Putty}});
        // Пролёты стыкуются на шейке изолятора без скругления в точке подвеса.
        Tube(M,Tar,.86,8,106.,{{-799,Y+11,443},{-484,Y+5,419},{-134,Y,474}});
        Tube(M,Tar,.86,8,150.,{{-134,Y,474},{208,Y+29,412},{638,Y+52,388},{1099,Y+78,436}});
    }
    Tube(M,Tar,1.26,8,64.,{{-134,423,444},{-48,485,332},{99,545,288},{135,582,277}});
    Tube(M,Wire,1.22,8,8.,{{135,582,254},{135,573,270},{478,573,260},
        {769,573,270},{769,582,254}});
}
}

inline PosadkaStory::Handset::Mesh Street()
{
    using namespace StreetDetail;
    Mesh M;
    M.Vertices.reserve(36000);
    M.Indices.reserve(90000);
    Asphalt(M);
    Stroke(M,{150,616,140},1898,62,286,Mortar);
    // Перевязка кирпича в простенках, швы и следы старой кладки.
    for (int J=0;J<36;++J) for (int I=0;I<72;++I)
    {
        const double X=-778.+25.8*I+12.9*(J%2),Z=J*7.8+3.;
        if (X<0 || (Z<210. && std::abs(X-353.)<42.) || (Z>100. && Z<204. && std::abs(X-520.)<45.)) continue;
        if (Z<226. && (std::abs(X-95.)<144. || std::abs(X-800.)<143.)) continue;
        const unsigned A=unsigned(78.+24.*std::cos(X*.46+Z*.73)+9.*std::sin(X*.052));
        Stroke(M,{X,583.8,Z},24.9,3.3,7.1,{A*65536u+(A*6/10)*256u+A*4/10,.92f,.0f});
    }
    Stroke(M,{150,608,285},1899,81,9,Tar);
    Stroke(M,{150,565,285},1898,6.4,12.,Zinc);
    Gate(M,-602,286,{0x353934,.58f,.18f});
    Gate(M,-254,293,{0x211e1c,.69f,.22f});
    Gate(M,95,298,{0x193431,.61f,.14f});
    Gate(M,800,296,{0x37231a,.64f,.19f});
    WindowBay(M);
    Lamp(M,135,{0xd6f1ff,.21f,.0f});
    Lamp(M,769,{0xffd69f,.21f,.0f});
    Utility(M);
    return M;
}
}
