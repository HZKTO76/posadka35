// №54. Узкая полка остановки, см UE. Через смартфон Утюг спускает затвор
// регистратора, направленного на табличку «35». Печать та же, что в №49.
#pragma once
#include "PosadkaBusStopRun.h"
#include "PosadkaContractSet.h"

namespace PosadkaBusStop::Desk
{
using PosadkaStory::Handset::Mesh;
enum Part {Rail,Recorder,Handset,Paper,Timetable,Stamp,Plain,Unlocked,Search,Focus,Snapshot,Count};
inline constexpr double ShutterX=52.,ShutterY=20.,GlassZ=102.90,SheetZ=102.12;
inline constexpr double FingerX=52.,FingerY=-20.;
inline bool Show(const Take& V,int Item)
{
    const bool Snapped=V.Pick>1 && ((V.Now==Phase::Depart && V.T>=.68) || V.Now==Phase::Review);
    const bool Highlight=V.Now==Phase::Signal && V.Focus();
    switch (Item)
    {
    case Timetable:return V.Call;
    case Stamp:return !V.Call && V.Seal;
    case Plain:return !V.Call && !V.Seal;
    case Unlocked:return !Snapped && !Highlight && V.Now!=Phase::Signal;
    case Search:return V.Now==Phase::Signal && !Highlight;
    case Focus:return Highlight;
    case Snapshot:return Snapped;
    default:return Item>=0 && Item<Count;
    }
}

namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaContract::Set::Detail::Blue;
using PosadkaContract::Set::Detail::Red;
using PosadkaContract::Set::Detail::Carbon;
using PosadkaContract::Set::Detail::Signal;
using PosadkaContract::Set::Detail::Cold;
using PosadkaContract::Set::Detail::Form;
using PosadkaContract::Set::Detail::Ruling;
constexpr Finish Coat{0x174348,.57f,.27f},Metal{0x283434,.34f,.68f},Weathered{0x775238,.71f,.04f},
    Moss{0x2b4136,.79f,.012f},Warm{0xffc771,.28f,.01f},Diode{0x63ffee,.27f,.012f};

inline Mesh Shelf()
{
    Mesh M;
    // Листовой прокат на гнутых опорах, рама и сквозные анкеры.
    for (double S:{-1.,1.})
    {
        const double Y=58.*S;
        Tube(M,Coat,2.52,19,4.8,{{48.,Y,1.},{48.,Y,95.},{68.,Y,95.},{68.,Y,1.}});
        for (double X:{48.,68.})
        {
            Shell(M,{X,Y,0.},Axis::Top,9.8,9.8,.94,.8,Metal,4,.19);
            M.Part({X,Y,.82},Axis::Top,0.,0.,6,{{0.,3.,-75.,Steel},{.19,2.98,0.,Coat},{.49,2.53,62.,Metal}});
            for (double D:{-1.,1.})
            {
                const Point Hole{X+3.35*D,Y+3.35*D,.94};
                Plaque(M,Hole,1.7,1.7,.15,.85,Steel,4,Axis::Top);
                Plaque(M,Plus(Hole,{0.,0.,.15}),1.26,1.26,.58,.57,Trim,2,Axis::Top);
            }
            if (S<0.) Shell(M,{X,0.,94.95},Axis::Top,131.,3.44,4.05,.47,Coat,4,.18);
        }
        Shell(M,{58.,Y,97.5},Axis::Top,5.,24.,1.5,.39,Metal,3,.16);
    }
    // Две планки, потёртая передняя кромка и затёртое клеймо с номером.
    Noise G{540};
    for (double S:{-1.,1.})
    {
        const double X=58.+S*7.;
        Shell(M,{X,0.,99.},Axis::Top,136.,13.88,3.,.54,S<0 ? Weathered:Scratch,4,.25);
        Pen GrainPen{M,{X,0.,102.012},true};
        for (int I=0;I<77;++I)
        {
            const double U=111.*(G.Next()-.5),V=12.6*(G.Next()-.5);
            const double L=.71+10.7*G.Next(),H=.041+.105*G.Next();
            GrainPen.Line(.024+.054*G.Next(),I%5 ? Elm:Porcelain,
                {{U-L,V},{U-.13*L,V+H},{U+.39*L,V+.69*H},{U+L,V+.12*H}});
        }
        for (double D:{-1.,1.})
        {
            Plaque(M,{X,D*58.,102.},1.5,1.5,.126,.75,Metal,5,Axis::Top);
            Plaque(M,{X,D*58.,102.114},1.12,1.12,.153,.56,Steel,4,Axis::Top);
            Pen{M,{X,D*58.,102.278},true}.Line(.112,Wire,{{-.34,-.12},{.34,.12}});
        }
    }
    for (int I=0;I<48;++I)
    {
        const double U=121.*(G.Next()-.5);
        Pen{M,{44.045,U,101.854},false}.Line(.037+.085*G.Next(),I%3 ? Grain:Porcelain,{{0,0},{G.Next()+.13,.02}});
    }
    Plaque(M,{44.,-48.,100.5},11.,2.27,.12,.36,Metal,4);
    Type(M,{43.86,-48.,100.5},U"ОСТ 35",1.28,Porcelain,false);
    return M;
}

inline Mesh CameraHead()
{
    Mesh M;
    // Винт и две губки с резиновыми прокладками охватывают дальнюю кромку.
    for (double Z:{96.1,102.})
        Shell(M,{69.9,-43.,Z},Axis::Top,5.8,8.,1.03,.37,Metal,4,.11);
    Shell(M,{73.25,-43.,96.7},Axis::Top,5.8,1.3,5.97,.26,Metal,4);
    Tube(M,Nickel,.46,12,0.,{{70.8,-43.,92.8},{70.8,-43.,98.68}});
    Plaque(M,{70.8,-43.,98.61},2.35,2.35,.39,1.175,Rubber,5,Axis::Top);
    Tube(M,Steel,.24,10,0.,{{70.8,-45.5,93.25},{70.8,-40.5,93.25}});
    M.Part({70.,-43.,103.},Axis::Top,0.,0.,10,{{0.,2.32,-90.,Rubber},{.8,2.32,8.,Wire},
        {1.,1.84,54.,Nickel},{1.4,.96,24.,Steel},{6.32,.96,0.,Metal},{6.76,1.34,19.,Metal},
        {7.4,1.18,42.,Trim},{9.33,.98,9.,Metal}});
    Tube(M,Rubber,.18,9,.75,{{69.1,-43.,106.4},{68.,-43.,106.4},{67.12,-46.,104.4},
        {66.34,-46.42,106.2},{67.3,-46.83,111.76}});
    const auto Start=M.Vertices.size();
    Shell(M,{-1.58,0.,0.},Axis::Back,9.85,5.43,3.16,.84,Bakelite,6,.24);
    Shell(M,{-1.62,0.,0.},Axis::Face,7.2,4.,.083,.47,Glass,5);
    Type(M,{-1.73,0.,0.},U"СВЯЗЬ",.91,Cold,false);
    for (int I=0;I<9;++I) Stroke(M,{1.589,1.45+.27*I,-.02},.035,.094,2.91,Ebony);
    Plaque(M,{1.576,3.82,1.74},.4,.4,.08,.2,Scarlet,4,Axis::Back);
    M.Part({1.55,-1.68,.15},Axis::Back,0.,0.,11,{{0.,2.32,-89.,Rubber},
        {.7,2.31,-1.,Wire},{.75,2.27,36.,Steel},{1.71,2.24,1.,Wire},
        {1.81,2.21,64.,Trim},{1.91,2.18,81.,Trim},{1.91,1.91,91.,Nickel},
        {1.72,1.8,134.,Glass},{1.79,1.72,82.,Glass},{1.9,1.09,80.,Jade},{1.95,.81,88.,Glass}});
    // Ось объектива на уровне таблички (275, -4, 165).
    constexpr double V=.238;
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& Vertex=M.Vertices[I];
        for (auto* A:{Vertex.Position,Vertex.Normal})
        {
            const double X=A[0],Z=A[2];
            A[0]=float(X*std::cos(V)-Z*std::sin(V));
            A[2]=float(X*std::sin(V)+Z*std::cos(V));
        }
    }
    Yaw(M,Start,{70.,-43.,114.},11.2);
    return M;
}

inline Mesh Phone()
{
    auto M=PosadkaStory::Handset::Build();
    for (auto& Vertex:M.Vertices)
    {
        for (auto* P:{Vertex.Position,Vertex.Normal})
        {
            const float X=P[0],Y=P[1];
            P[0]=-Y; P[1]=P[2]; P[2]=-X;
        }
    }
    Yaw(M,0,{ShutterX+4.,ShutterY,102.47},0.);
    // Скруглённая кнопка, ободок, шкала сигнала и время на дисплее.
    const double X=ShutterX,Y=ShutterY,Z=GlassZ;
    M.Part({X,Y,Z-.028},Axis::Top,0.,0.,10,{{0.,1.26,-31.,Panel},{.019,1.24,17.,Cold},
        {.021,1.17,89.,Cold},{.023,1.16,99.,Panel},{.028,1.,87.,Cold}});
    for (int I=0;I<4;++I)
        Stroke(M,{X+9.61+.055*I,Y-2.47+.29*I,Z},.14+.11*I,.174,.012,Cold);
    for (double Side:{-1.,1.})
        for (double D:{-1.,1.})
            Pen{M,{X+4.8,Y,Z},true}.Line(.058,Signal,{{Side*2.41,D*.88},{Side*2.41,D*1.73},{Side*1.55,D*1.73}});
    return M;
}

inline Mesh Status(int Item)
{
    Mesh M;
    const auto Colour=Item==Snapshot || Item==Focus ? Diode:Item==Search ? Warm:Cold;
    const auto Text=Item==Snapshot ? U"СНЯТО":Item==Search ? U"ПОИСК":Item==Focus ? U"ФОКУС":U"СВЯЗЬ";
    Type(M,{ShutterX+4.8,ShutterY,GlassZ+.004},Text,.78,Colour);
    for (int I=0;I<4;++I)
        Plaque(M,{ShutterX+2.05,ShutterY+(I-1.5)*1.28,GlassZ-.009},1.09,.159,.02,.067,
            Item==Search && I>0 ? Panel:Colour,3,Axis::Top);
    return M;
}

inline Mesh Sheet()
{
    Mesh M;
    Shell(M,{58.,-20.,102.},Axis::Top,20.7,25.64,.12,.109,Form,4,.03);
    const Pen N{M,{58.,-20.,SheetZ+.007},true};
    N.Line(.065,Ruling,{{-9.64,-12.05},{-9.64,12.05},{9.64,12.05},{9.64,-12.05},{-9.62,-12.05}});
    for (double Z:{-10.41,10.36,2.82,-3.58})
        N.Line(.065,Ruling,{{-9.62,Z},{9.62,Z}});
    Type(M,{69.2,-20.,SheetZ+.01},U"ХАРОВСК 35",.75,Carbon);
    Type(M,{46.66,-20.,SheetZ+.01},U"БПАН",.69,Carbon);
    return M;
}

inline Mesh RecordOfCall(int Item)
{
    Mesh M;
    const double Z=GlassZ,Y=ShutterY,X=ShutterX,A=SheetZ+.02;
    if (Item==Timetable)
    {
        Type(M,{X+8.25,Y,Z},U"16 35",1.08,Cold);
        for (double D:{-.23,.23}) Plaque(M,{X+8.25+D,Y,Z-.008},.19,.19,.02,.095,Cold,4,Axis::Top);
    }
    else Type(M,{X+8.25,Y,Z},U"БПАН",1.05,Cold);
    // Приложение Антона и смета за звук исключают друг друга.
    if (Item==Stamp)
    {
        Type(M,{65.,-20.,A},U"ПРОСТОЙ",2.41,Carbon);
        Type(M,{59.6,-20.,A},U"ЗА СЧЁТ",1.43,Blue);
        Type(M,{56.3,-20.,A},U"АНТОНА",2.38,Blue);
        Type(M,{51.6,-24.,A},U"ЛИСТ 02",1.14,Carbon);
        auto SealM=PosadkaContract::Set::Seal();
        Yaw(SealM,0,{51.,-15.,A},0.);
        const auto K=Mesh::Index(M.Vertices.size());
        M.Vertices.insert(M.Vertices.end(),SealM.Vertices.begin(),SealM.Vertices.end());
        for (auto I:SealM.Indices) M.Indices.push_back(I+K);
    }
    else
    {
        Type(M,{65.,-20.,A},U"СМЕТА",2.21,Carbon);
        Type(M,{59.5,-20.,A},U"ЗВУК",1.56,Carbon);
        Type(M,{56.25,-20.,A},U"50 000",2.32,Red);
        Type(M,{51.6,-20.,A},U"ГАРАЖ",1.28,Carbon);
    }
    return M;
}
}

inline Mesh Piece(int Item)
{
    switch (Item)
    {
    case Rail:return Detail::Shelf();
    case Recorder:return Detail::CameraHead();
    case Handset:return Detail::Phone();
    case Paper:return Detail::Sheet();
    case Timetable:case Stamp:case Plain:return Detail::RecordOfCall(Item);
    case Unlocked:case Search:case Focus:case Snapshot:return Detail::Status(Item);
    default:return {};
    }
}
}
