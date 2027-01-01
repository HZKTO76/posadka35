// №93. Прежний кабинет Гоши. Диск лежит этикеткой вверх, как в №83.
// У настенных часов есть собственный подвес, укрытый за циферблатом.
#pragma once
#include "PosadkaDiscStage.h"
#include "PosadkaGraceScene.h"
#include "PosadkaWharfScene.h"

namespace PosadkaDisc
{
namespace Regulator
{
using namespace PosadkaGrace::Interior;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Mesh;

// Разметка фарфорового кольца. На старых часах четыре часа обозначают
// четырьмя штрихами. Низ каждой цифры обращён к центру циферблата.
inline void ChapterRing(Mesh& M)
{
    constexpr std::u32string_view Hours[]={U"XII",U"I",U"II",U"III",U"IIII",U"V",
        U"VI",U"VII",U"VIII",U"IX",U"X",U"XI"};
    const Pen Print{M,{-9.02,0.,19.}};
    for (int I=0;I<60;++I)
    {
        const double A=I*Pi/30.,C=std::cos(A),S=std::sin(A);
        const auto Mark=[&](double W,double X,double Z,double U,double V)
        {
            Print.Line(W,Belt,{{X*C+Z*S,Z*C-X*S},{U*C+V*S,V*C-U*S}});
        };
        Mark(I%5 ? .135:.32,0.,I%5 ? 18.96:18.42,0.,19.89);
        if (I%5) continue;
        const auto Hour=Hours[I/5];
        const auto Width=[](char32_t Letter){return Letter==U'I' ? 1.14:2.88;};
        double H=0.;
        for (char32_t Letter:Hour) H-=.5*Width(Letter);
        for (char32_t Letter:Hour)
        {
            const double W=Width(Letter);
            H+=W*.5;
            if (Letter==U'I')
            {
                Mark(.46,H,13.6,H,17.64);
                for (double Z:{13.6,17.64}) Mark(.15,H-.48,Z,H+.48,Z);
            }
            else
            {
                Mark(.5,H-1.14,17.64,H+(Letter==U'V' ? 0.:1.14),13.6);
                Mark(.24,H+1.14,17.64,H-(Letter==U'V' ? 0.:1.14),13.6);
            }
            H+=W*.5;
        }
    }
}

inline void Dial(Mesh& M)
{
    // Точёный рант с тёмным пазом и светлой внутренней кромкой.
    M.Part({-7.7,0.,19.},Axis::Face,0.,0.,28,{
        {0.,22.82,-81.,Lacquer},{.65,23.12,-12.,Brass},{1.3,23.07,23.,Bronze},
        {1.92,22.56,61.,Gilt},{1.98,22.26,85.,Gilt},{1.77,21.9,116.,Brass},
        {1.54,21.66,127.,Belt},{1.85,21.39,46.,Bronze},{1.89,21.21,86.,Gilt},
        {1.42,20.72,136.,Brass},{1.3,20.51,99.,Ivory},{1.3,20.34,90.,Ivory}});
    ChapterRing(M);
    Disk(M,{-9.,0.,19.},12.37,.12,Bronze,23);
    Disk(M,{-9.12,0.,19.},12.02,.08,Milk,23);
    Pen{M,{-9.22,0.,10.8}}.Text(U"СЕВЕР",1.4,Dull,.04);
    // Две скважины для завода хода и боя.
    for (double S:{-1.,1.})
    {
        const double Y=5.49*S;
        Disk(M,{-9.2,Y,13.6},1.1,.14,Bronze,11);
        Disk(M,{-9.34,Y,13.6},.82,.08,Belt,10);
        Shell(M,{-9.42,Y,13.6},Axis::Face,.65,.65,.2,.065,Brass);
    }
    // Три часа. Воронёные стрелки разведены по высоте на оси.
    for (bool Minute:{false,true})
    {
        const double X=Minute ? -10.14:-9.58,L=Minute ? 18.73:12.34;
        const double R=Minute ? .32:.46;
        const auto Stem=M.Vertices.size();
        M.Part({X,0.,0.},Axis::Top,0.,0.,7,{
            {-3.91,.23,-67.,Belt},{-3.41,.93,-9.,Belt},{-3.06,.88,31.,Belt},
            {-2.01,R,7.,Belt},{L-6.,R,0.,Belt},{L-4.71,1.16,-21.,Belt},
            {L-4.12,1.18,14.,Belt},{L-2.49,.31,12.,Belt},{L,.055,73.,Belt}});
        for (auto K=Stem;K<M.Vertices.size();++K)
        {
            auto& V=M.Vertices[K];
            V.Position[0]=float(X+.15*(V.Position[0]-X));
            if (!Minute)
            {
                for (auto* P:{V.Position,V.Normal})
                {
                    const float Y=P[1];
                    P[1]=P[2];P[2]=-Y;
                }
            }
            V.Position[2]+=19.f;
            const auto N=Unit({V.Normal[0]/.15,V.Normal[1],V.Normal[2]});
            V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
        }
        Disk(M,{X-.16,Minute ? 0.:L-4.41,Minute ? L+14.59:19.},.58,.056,Gilt,8);
    }
    Disk(M,{-9.19,0.,19.},.71,1.24,Bronze,10);
    Disk(M,{-10.43,0.,19.},1.21,.37,Brass,11);
    Disk(M,{-10.8,0.,19.},.76,.19,Gilt,9);
    Pen{M,{-11.01,0.,19.}}.Line(.16,Dull,{{-.52,-.3},{.52,.3}});
}

// Здесь X направлен в стену. В конце разворачиваем весь корпус к комнате.
// Дверца под часами открыта спереди, за линзой видна пара латунных гирь.
inline Mesh Cabinet()
{
    Mesh M;
    Shell(M,{11.5,0.,-14.},Axis::Face,53.,120.,3.6,1.74,Plum,6,.53);
    Shell(M,{7.91,0.,-37.},Axis::Face,45.,71.,.63,.8,Shade(Teak,.29),4,.18);
    Shell(M,{-4.6,0.,19.},Axis::Face,51.,51.,3.2,1.83,Teak,6,.53);
    // К заднику прикручен механизм с обеими цепями и осью подвеса.
    Shell(M,{7.91,0.,2.},Axis::Face,33.,10.,5.66,.91,Graphite,4,.21);
    for (double S:{-1.,1.})
    {
        const double U=24.*S,Y=13.6*S;
        Shell(M,{8.,U,-14.},Axis::Face,4.8,120.,14.55,.97,Plum,4,.56);
        Shell(M,{-6.5,U,-39.6},Axis::Face,5.6,66.6,2.33,.78,Teak,4,.33);
        M.Part({-8.86,U,-72.9},Axis::Top,0.,0.,10,{
            {0.,2.18,-82.,Brass},{1.4,2.17,9.,Brass},{1.91,1.63,62.,Gilt},
            {2.4,1.92,-21.,Teak},{3.51,1.84,39.,Teak},{4.13,1.44,49.,Plum},
            {61.7,1.44,0.,Teak},{62.21,1.87,-54.,Teak},{63.1,1.96,16.,Teak},
            {64.2,1.63,41.,Teak},{65.1,2.12,-23.,Gilt},{66.59,2.13,76.,Brass}});
        for (int J=-1;J<=1;++J)
            Tube(M,Grain,.136,9,0.,{{-10.24+.14*J*J,U+.64*J,-68.8},{-10.24+.14*J*J,U+.64*J,-11.21}});
        const double Top=-18.+3.8*S;
        Tube(M,Brass,.13,12,0.,{{4.7,Y,Top},{4.7,Y,6.}});
        M.Part({4.7,Y,Top-22.},Axis::Top,0.,0.,10,{
            {0.,.47,-75.,Brass},{.41,.82,-24.,Gilt},{.72,1.53,-48.,Brass},
            {1.4,1.64,4.,Gilt},{1.8,1.57,27.,Dull},{20.,1.57,0.,Bronze},
            {20.44,1.65,-31.,Gilt},{21.14,1.54,29.,Gilt},{21.78,.54,61.,Brass},
            {22.,.42,71.,Gilt}});
    }
    // Карниз, цоколь, шпон с латунной жилкой и навершие.
    for (double Z:{-77.,44.5})
    {
        Shell(M,{-.54,0.,Z},Axis::Top,56.,22.7,4.11,1.4,Teak,5,.62);
        Shell(M,{-.54,0.,Z+1.54},Axis::Top,56.28,22.94,.74,1.44,Bronze,5,.18);
        Shell(M,{-.54,0.,Z+(Z>0. ? 4.11:-2.85)},Axis::Top,60.4,23.46,2.85,1.43,Plum,5,.8);
    }
    Shell(M,{-6.6,0.,-6.66},Axis::Face,54.8,3.18,4.97,1.13,Plum,5,.42);
    Shell(M,{-11.56,0.,-6.66},Axis::Face,53.1,.49,.47,.22,Bronze);
    for (double Y:{-24.,0.,24.})
    {
        M.Part({-5.3,Y,51.46},Axis::Top,0.,0.,11,{
            {0.,2.46,-81.,Teak},{.94,2.68,12.,Teak},{1.58,2.17,61.,Bronze},
            {2.,1.21,59.,Gilt},{2.64,1.14,3.,Teak},{4.27,2.33,-14.,Teak},
            {5.23,2.27,21.,Teak},{6.7,.94,54.,Teak},{7.84,.51,21.,Brass},
            {8.56,.12,68.,Gilt}});
    }
    Dial(M);
    Yaw(M,0,{208.,382.,176.},90.);
    return M;
}

// Длина от оси до центра линзы 56 см даёт период около 1,50 с.
// На конце стержня под линзой — регулировочная гайка с насечкой.
inline Mesh Bob()
{
    Mesh M;
    Disk(M,{2.25,0.,0.},1.23,3.35,Bronze,12);
    Tube(M,Bronze,.53,18,0.,{{0.,0.,0.},{0.,0.,-68.}});
    M.Part({1.7,0.,-56.},Axis::Face,0.,0.,23,{
        {0.,1.3,-81.,Dull},{.6,7.93,-65.,Brass},{1.05,8.76,-44.,Bronze},
        {1.72,9.02,1.,Gilt},{2.24,8.82,44.,Bronze},{2.42,8.61,69.,Brass},
        {2.51,8.34,84.,Gilt},{2.37,8.05,112.,Dull},{2.57,7.72,60.,Bronze},
        {3.04,6.83,66.,Gilt},{3.46,5.6,73.,Gilt},{3.93,3.28,82.,Gilt},{4.12,.36,89.,Gilt}});
    M.Part({0.,0.,-66.7},Axis::Top,0.,0.,12,{
        {0.,1.41,-75.,Brass},{.19,1.63,1.,Bronze},{1.48,1.63,6.,Bronze},{1.74,1.39,69.,Gilt}});
    for (int I=0;I<30;++I)
    {
        const double T=Pi*I/15.,X=1.6*std::cos(T),Y=1.6*std::sin(T);
        Tube(M,Brass,.092,7,0.,{{X,Y,-66.51},{X,Y,-65.23}});
    }
    Yaw(M,0,{},90.);
    return M;
}
}

inline PosadkaStory::Handset::Mesh Part(int I)
{
    switch (I)
    {
    case Suite:return PosadkaGrace::Part(PosadkaGrace::Suite);
    case City:return PosadkaGrace::Part(PosadkaGrace::City);
    case Gallery:return PosadkaGrace::Part(PosadkaGrace::Gallery);
    case Table:return PosadkaGrace::Part(PosadkaGrace::Table);
    case Lamps:return PosadkaGrace::Part(PosadkaGrace::Lamps);
    case Host:return PosadkaGrace::Part(PosadkaGrace::Host);
    case Drive:return PosadkaWharf::Part(PosadkaWharf::Drive);
    case ClockCase:return Regulator::Cabinet();
    case Pendulum:return Regulator::Bob();
    default:return {};
    }
}
}
