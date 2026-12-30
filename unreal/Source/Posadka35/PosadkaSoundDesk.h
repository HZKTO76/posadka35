// «Третий стул». Пульт со стороны Каспера, сантиметры UE. Начало в точке
// контакта пальца с красной клавишей открытого канала. Стол опирается на Z=-108.
#pragma once
#include "PosadkaFirstDeck.h"

namespace PosadkaStory::SoundDesk
{
using Handset::Mesh;
namespace Detail
{
using namespace FirstDeck::Detail;
using Handset::Axis;
using Handset::Finish;
constexpr Finish Sea{0x06292b,.49f,.15f},Blue{0x0c4675,.46f,.015f},
    Paint{0x0b1217,.55f,.23f},Cream{0xbaab88,.62f,.01f},
    Mint{0x36f662,.21f,.01f},Smoke{0x0a170e,.18f,.01f},Rust{0x562714,.64f,.23f};
constexpr double Plate=-1.39;

inline void Screw(Mesh& M,double X,double Y,double H)
{
    Shell(M,{X,Y,H-.06},Axis::Top,.69,.69,.18,.345,Steel,4);
    Stroke(M,{X,Y,H+.12},.111,.46,.032,Felt);
}

inline void Case(Mesh& M)
{
    // Два гнутых козла под фанерой, разновысокие диагонали и пятки.
    for (double Side:{-1.,1.})
    {
        const double Y=Side*26.;
        Tube(M,Trim,1.43,16,5.4,{{-11.,Y,-106.},{-9.,Y,-14.},{24.,Y,-14.},{26.,Y,-106.}});
        Tube(M,Lip,1.12,14,0.,{{-10.35,Y,-74.},{25.35,Y,-74.}});
        Tube(M,Steel,.71,12,0.,{{25.4+Side*1.21,Y,-85.},{24.3+Side*1.21,-Y,-22.}});
        for (double X:{-11.,26.})
        {
            Shell(M,{X,Y,-108.},Axis::Top,3.45,3.45,4.1,1.725,Rubber,5,.37);
            Shell(M,{X,Y,-104.5},Axis::Top,3.58,3.58,.66,1.79,Ebony,5);
            Shell(M,{X+(X<0. ? 6.:-6.),Y,-15.68},Axis::Top,5.,3.6,3.18,.52,FramePaint);
        }
    }
    Shell(M,{7.5,0.,-12.67},Axis::Top,65.,43.,2.8,.96,Welt,5,.22);
    Shell(M,{7.5,0.,-12.3},Axis::Top,65.25,43.25,2.2,.98,Lip,5,.23);
    Shell(M,{7.5,0.,-9.87},Axis::Top,63.6,41.6,7.68,.84,Ebony,5,.19);
    Shell(M,{7.5,0.,-2.42},Axis::Top,63.67,41.68,.65,.85,Trim,5,.12);
    Shell(M,{7.5,0.,-1.92},Axis::Top,61.5,39.6,.53,.59,Paint,5,.11);
    // Крышка снята. Чашки защёлок и отполированные углы выступают из борта.
    for (double S:{-1.,1.})
    {
        Shell(M,{7.5,S*31.,-5.9},Axis::Top,2.54,42.2,5.3,.68,Lip,4,.3);
        for (double X:{-11.3,26.3})
        {
            Shell(M,{X,S*31.,-5.94},Axis::Top,2.66,5.15,5.42,.76,Steel,5,.22);
            Screw(M,X,S*31.,-.52);
        }
        const double Y=S*19.55;
        Shell(M,{-13.17,Y,-6.18},Axis::Face,7.2,5.41,.42,.57,Trim,4);
        Shell(M,{-13.5,Y,-6.18},Axis::Face,6.52,4.81,.16,.51,Ebony,4);
        Tube(M,Nickel,.23,12,.54,{{-13.61,Y-1.94,-6.2},{-13.69,Y-1.96,-4.38},
            {-13.69,Y+1.96,-4.38},{-13.61,Y+1.94,-6.2}});
        Shell(M,{-13.56,Y,-6.89},Axis::Face,4.28,2.44,.39,.47,Steel);
        Disk(M,{-13.81,Y,-6.93},.79,.27,Lip);
        Stroke(M,{-14.061,Y,-6.93},.14,2.14,.28,Nickel);
        for (double X:{-10.,1.,15.,25.}) Screw(M,X,S*29.2,Plate);
        for (int K=0;K<22;++K)
            Stroke(M,{-9.6+1.56*K,S*27.46,Plate+.003},.36,1.42,.036,Felt);
        // Затёртые кромки у защёлок и старые оксидные следы под заклёпками.
        for (int I=1;I<=10;++I)
        {
            const double U=std::sin(31.*I+S*13.);
            Stroke(M,{-13.34,Y+.742*(I-5.)+.08*U,-2.15+.072*U},.04,.39+.25*U,.06,
                   U>.36 ? Nickel:Rust);
        }
    }
}

inline void Handle(Mesh& M,double X,double Y,bool Main)
{
    // Ползунок под резиновой насадкой, насечки для пальца и светлая риска.
    Shell(M,{X,Y,-1.35},Axis::Top,.35,.98,.59,.14,Trim,2);
    const auto Surface=Main ? Record:Trim;
    Shell(M,{X,Y,-1.04},Axis::Top,2.36,1.72,.98,.25,Surface,4,.17);
    for (double S:{-1.,1.}) for (double D:{.32,.535})
        Stroke(M,{X+S*D,Y,-.063},.087,1.92,.074,Main ? Scarlet:Lip);
    Shell(M,{X,Y,-.077},Axis::Top,2.05,.194,.077,.091,Ivory,2,.021);
}

inline void Track(Mesh& M,double Y)
{
    // Тёмная щель под штоком. Риски и окна индикаторов заподлицо.
    Stroke(M,{-3.,Y,Plate+.01},7.49,.44,.057,Felt);
    for (int K=0;K<=12;++K)
    {
        const double W=K%2 ? .37:.69;
        for (double S:{-1.,1.})
            Stroke(M,{-.5*K,Y+S*(1.97-.5*W),Plate+.003},K ? .069:.137,W,.05,K ? Steel:Ivory);
    }
}

inline void Dial(Mesh& M,double X,double Y,Finish Collar,double Angle)
{
    M.Part({X,Y,Plate-.06},Axis::Top,0.,0.,5,{
        {0.,1.056,-90,Felt},{.145,1.14,0,Ebony},{.23,1.03,52,Lip},
        {.26,.97,85,Lip},{.31,.917,44,Collar},{.56,.896,4,Collar},
        {.61,.845,46,Rubber},{1.81,.785,3,Rubber},{1.925,.715,62,Collar},{1.96,.64,90,Collar}});
    for (int I=-4;I<=4;++I)
    {
        const double A=.55*I;
        Stroke(M,{X+1.374*std::cos(A),Y+1.374*std::sin(A),Plate+.003},.117,.111,.044,I ? Steel:Ivory);
    }
    Tube(M,Ivory,.071,8,0.,{{X,Y,Plate+1.9},{X+.635*std::cos(Angle),Y+.635*std::sin(Angle),Plate+1.9}});
}

inline void Jack(Mesh& M,double X,double Y,bool Plug)
{
    M.Part({X,Y,Plate-.035},Axis::Top,0.,0.,6,{
        {0.,1.09,-90,Lip},{.16,1.18,0,Lip},{.25,1.08,57,Nickel},{.25,.86,90,Nickel},
        {.265,.71,90,Ebony},{.19,.584,123,Felt}});
    if (!Plug) return;
    M.Part({X,Y,Plate+.138},Axis::Top,0.,0.,6,{
        {0.,.565,-90,Nickel},{.445,.71,0,Nickel},{.58,.838,-36,Trim},
        {2.64,.835,0,Trim},{2.78,.723,43,Rubber},{3.88,.46,14,Rubber},{4.03,.393,90,Rubber}});
    for (int K=0;K<4;++K)
        Shell(M,{X,Y,Plate+.943+.34*K},Axis::Top,1.73,1.73,.104,.865,Steel,5);
    // От разъёма кабель переваливает через заднюю стенку в боковую нишу.
    const double S=Y<0. ? -1.:1.;
    Tube(M,Rubber,.35,12,2.18,{{X,Y,Plate+4.05},{X,Y,4.05},
        {X+3.3,Y+S*.69,3.61},{29.92,Y+2.5*S,1.16},{31.+.32*S,Y+2.45*S,-4.6},
        {30.,Y+S*2.48,-14.},{26.,Y,-19.},{24.49,Y,-12.02}});
}

// Надпись на полоске малярной ленты читается со стороны оператора.
inline void ChannelName(Mesh& M)
{
    constexpr unsigned Ink[4][7]={{31,16,16,16,16,16,16},{30,17,17,30,16,16,16},
        {14,17,17,17,17,17,14},{17,27,21,21,17,17,17}};
    Stroke(M,{-9.5,0.,-1.393},2.68,7.9,.041,Cream);
    for (int G=0;G<4;++G) for (int I=0;I<7;++I)
        for (int K=0;K<5;++K) if (Ink[G][I]&(16u>>K))
            Stroke(M,{-8.73-I*.255+.017*G,(G-1.5)*1.657+(K-2.)*.253-.012*I,-1.369},
                   .249,.246,.031,Felt);
}

inline void Controls(Mesh& M)
{
    constexpr double Presets[]={-4.36,-2.83,-5.88,-1.5,-.68,-2.15,-5.4,-3.32};
    for (int I=0;I<8;++I)
    {
        const double Y=I<4 ? -7.5-5.35*I:7.5+5.35*(I-4);
        Stroke(M,{5.,Y-2.595,Plate+.001},32.,.052,.043,Lip);
        Track(M,Y);
        Handle(M,Presets[I],Y,false);
        Shell(M,{3.3,Y,Plate-.056},Axis::Top,2.45,1.33,.39,.23,Ebony,2);
        Shell(M,{3.3,Y,Plate+.282},Axis::Top,2.09,1.03,.42,.18,I%3 ? Cream:Record,2);
        Dial(M,8.,Y,Blue,std::sin(I*2.14)*1.33);
        Dial(M,12.,Y,Sea,std::cos(I*.83)*.94);
        Dial(M,16.,Y,Lip,std::sin(I*1.64)*.42);
        Jack(M,21.,Y,I==1 || I==6);
        // Репетиционная маркировка цветной изолентой и точки номера.
        Stroke(M,{-9.5,Y,Plate+.011},1.88,3.95,.037,I<4 ? Blue:Sea);
        for (int K=0;K<=I%4;++K)
            Stroke(M,{-9.5,Y+.56*(K-(I%4)*.5),Plate+.031},1.12,.167,.029,Ivory);
    }
    Track(M,0.);
    ChannelName(M);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-.46,S*3.6,Plate-.02},10.59,1.62,.064,Glass);
        Dial(M,9.,S*2.,Record,.5*S);
        Dial(M,14.,S*2.,Blue,.22*S);
        Jack(M,21.,S*2.,false);
        for (int K=0;K<7;++K)
            Stroke(M,{24.08,S*(2.21+3.65*K),Plate+.007},.24,3.14,.049,Steel);
    }
}
}

inline Mesh BuildStatic()
{
    Mesh M;
    M.Vertices.reserve(42000);
    M.Indices.reserve(145000);
    Detail::Case(M);
    Detail::Controls(M);
    return M;
}

inline Mesh BuildMoving(double Slide)
{
    using namespace Detail;
    Mesh M;
    M.Vertices.reserve(1100);
    M.Indices.reserve(2850);
    const double S=std::clamp(Slide,0.,1.);
    Handle(M,-6.*S,0.,true);
    // При закрытии мастера гаснут сначала пики, затем весь уровень.
    // Изменяем цвет, не перестраивая индексы обновляемой секции.
    for (double Side:{-1.,1.})
    {
        for (int I=0;I<14;++I)
        {
            const bool On=(1.-S)*(Side<0. ? 13.:11.)>I;
            const auto Glow=I<9 ? Mint:(I<12 ? Amber:Scarlet);
            Stroke(M,{-5.25+.674*I,3.6*Side,Plate+.026},.431,1.14,.028,On ? Glow:Smoke);
        }
        Stroke(M,{4.08,3.6*Side,Plate+.026},.47,1.23,.028,S>.984 ? Scarlet:Record);
    }
    return M;
}
}
