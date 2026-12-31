// №71. Сторожка «Сосен». Перфоратор убран, с края стола на его место
// подтащили старый пульт дежурного. Все размеры в см UE.
#pragma once
#include "PosadkaRelayProps.h"
#include "PosadkaAirliftSet.h"
#include "PosadkaMidnightSet.h"

namespace PosadkaRelay::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaAirlift::Set::Detail;
using PosadkaAdvance::Set::Detail::Rim;

inline void Housing(Mesh& M)
{
    for (double X:{43.,78.}) for (double Y:{-14.,-47.})
        Plaque(M,{X,Y,100.},3.34,3.34,.65,1.57,Rubber,5,Axis::Top);
    Shell(M,{61.,-30.5,100.52},Axis::Top,39.,43.,3.92,1.71,Spruce,6,.63);
    Shell(M,{61.,-30.5,104.27},Axis::Top,39.22,43.22,.42,1.72,Nickel,6,.18);
    Shell(M,{61.,-30.5,104.53},Axis::Top,38.91,42.83,.47,1.68,Trim,6,.18);
    for (double X:{41.32,80.68}) for (double Y:{-12.8,-48.2}) Crosshead(M,{X,Y,105.});
    // Защитные дуги, ручка и ввод в оплётке у заднего края.
    for (double Y:{-47.6,-13.4})
    {
        Tube(M,Nickel,.46,8,1.48,{{59.,Y,104.91},{59.,Y,108.1},{75.,Y,108.1},{75.,Y,104.91}});
        for (double X:{59.,75.}) Plaque(M,{X,Y,105.},2.04,2.04,.38,1.,Steel,5,Axis::Top);
    }
    for (double Y:{-37.,-31.,-25.})
    {
        Tube(M,Wire,.29,8,2.14,{{82.41,Y,102.67},{88.,Y,102.67},{96.,Y-2.,100.4},
            {103.,Y-2.,100.4},{111.,Y-2.,100.4},{111.,Y-2.,58.}});
        for (int K=0;K<8;++K)
            Disk(M,{83.43+.53*K,Y,102.67},K==0 ? 1.28:.88,.51,K<2 ? Nickel:Rubber,6);
    }
    // Сетка динамика под перфорированной крышкой.
    Plaque(M,{50.,-43.77,105.},11.71,15.27,.13,1.12,Night,4,Axis::Top);
    for (int K=0;K<16;++K)
    {
        const double D=K-7.5,W=std::sqrt(1.-D*D/64.);
        Shell(M,{50.+D*.89,-43.77,105.12},Axis::Top,4.+6.5*W,.46,.32,.22,Panel,3,.074);
    }
    // Фиксатор передачи и шкала выбора канала.
    Rim(M,{49.,-17.,105.03},3.46,.217,Nickel,48);
    Rim(M,{49.,-31.,105.12},5.13,.22,Sage,52);
    Type(M,{55.,-17.,105.03},U"ПРД",1.9,Cold);
    const char32_t* Labels[]={U"1",U"2",U"3"};
    for (int J=0;J<3;++J)
    {
        const double Y=-39.+J*8.;
        Plaque(M,{63.,Y,105.},6.56,4.94,.16,.73,Night,5,Axis::Top);
        // Тёмная заводская маркировка читается под отражением окна.
        Type(M,{67.31,Y,105.04},Labels[J],2.57,Night);
        const double A=(J-1)*48.*Pi/180.;
        Stroke(M,{49.+6.29*std::cos(A),-31.+6.29*std::sin(A),105.07},.79,.69,.14,Caution);
    }
    // Горизонтальная частотная шкала, подвижный стрелочный указатель.
    Plaque(M,{73.,-31.,105.},25.82,6.67,.23,.93,Night,4,Axis::Top);
    for (int K=0;K<=40;++K)
    {
        const bool Major=!(K%5);
        Stroke(M,{71.12+(Major ? .66:0.),K*.54-41.8,105.255},Major ? 3.22:1.92,.115,.051,
            K>32 ? Rose:Major ? WarmWhite:Foil);
    }
    Type(M,{78.45,-31.,105.04},U"СОСНЫ   35",1.81,PosadkaStudio::Set::Detail::Dial);
    Type(M,{79.,-17.,105.04},U"УКВ",1.16,Cold);
    Noise G{71097};
    for (int J=0;J<18;++J)
    {
        const double X=42.+14.*G.Next();
        Stroke(M,{X,-23.-G.Next(),105.034},.27+G.Next(),.075,.038,Sage);
    }
}

inline void Selector(Mesh& M)
{
    // Ось в латунной втулке, насечка бакелита и утопленная светлая метка.
    M.Part({},Axis::Top,0.,0.,11,{{0.,4.39,0.,Nickel},{.62,4.34,6.,Steel},
        {.82,3.93,64.,Foil},{3.59,3.91,1.,Rubber},{3.89,3.67,37.,Trim},
        {4.11,3.37,67.,Nickel},{4.24,3.,68.,Panel}});
    for (int K=0;K<33;++K)
    {
        const double A=K*Pi*2./33.,X=3.91*std::cos(A),Y=3.91*std::sin(A);
        Tube(M,Panel,.128,5,0.,{{X,Y,.88},{X,Y,3.59}});
    }
    Stroke(M,{1.97,0.,4.278},2.2,.43,.081,WarmWhite);
    Plaque(M,{0.,0.,4.24},1.41,1.41,.05,.70,Steel,5,Axis::Top);
}
}

inline Mesh Piece(const Take&,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Hangar:Apron(M);break;
    case Desk:PosadkaProof::Set::Detail::Table(M);break;
    case Office:OfficeProps(M);Music(M);break;
    case Console:Housing(M);break;
    case Phone:PosadkaMidnight::Set::Detail::Phones(M,false);break;
    case Wheel:Selector(M);break;
    case Button:
        M.Part({},Axis::Top,0.,0.,9,{{-.81,3.11,0.,Trim},{1.07,3.11,0.,Carmine},
            {1.28,2.94,41.,RedInk},{1.51,2.58,58.,Rose}});
        break;
    case BandGlow:
        Plaque(M,{},5.44,3.81,.17,.56,Cold,5,Axis::Top);
        Plaque(M,{0.,0.,.16},4.74,2.91,.059,.27,Pass,4,Axis::Top);
        break;
    case Meter:Stroke(M,{0.,0.,.11},5.43,.29,.18,Cold);break;
    case Lamp:Rim(M,{0.,0.,1.38},2.92,.16,WarmWhite,48);break;
    case RecordLamp:Plaque(M,{0.,0.,-.052},2.26,2.26,.066,1.121,Rose,6,Axis::Top);break;
    default:break;
    }
    return M;
}
}
