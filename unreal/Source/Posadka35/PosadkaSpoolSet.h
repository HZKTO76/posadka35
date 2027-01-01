// №78 «Последний дубль». Знакомая аппаратная ДК без работающего
// микшера. Дека с открытым кассетоприёмником, приводом и клавишами.
#pragma once
#include "PosadkaSpoolProps.h"
#include "PosadkaApronSet.h"
#include "PosadkaStudioSet.h"

namespace PosadkaSpool::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
constexpr Finish Graphite{0x09141c,.38f,.12f},Alu{0x828579,.34f,.72f},
    Wick{0xd69752,.91f,.008f},Bone{0xc7af84,.47f,.009f},Dust{0x887865,.95f,.001f},
    Walnut{0x39170e,.49f,.008f},Rust{0x853418,.77f,.056f},Twine{0x3a4142,.87f,.005f};

inline void Abandoned(Mesh& M)
{
    // Старая рама у режиссёрского места, обесточенная стойка и
    // патч-корды, снятые с дальней пары мониторов.
    Interior(M);
    const auto Reverse=M.Vertices.size();
    Booth(M);
    const auto Sign=M.Vertices.size();
    OnAir(M);
    for (auto K=Sign;K<M.Vertices.size();++K)
    {
        auto& V=M.Vertices[K];
        for (int J=0;J<3;++J) V.Color[J]=std::uint8_t(V.Color[J]*.073);
    }
    Yaw(M,Reverse,{},180.);
    // От старых креплений мониторов остались свисающие шлейфы.
    // Задняя стенка осталась на месте. Пыль и шлейфы конденсата у вскрытого края.
    for (double S:{-1.,1.})
    {
        const double Y=S*143.;
        for (int K=-5;K<=5;++K)
        {
            const double Z=std::sin(3.37*K+S);
            Pen{M,{-219.87,Y+3.39*K,97.}}.Line(.7+.34*Z,Shade(Dust,.34+.24*Z),
                {{.21,25.},{.9,13.},{1.21,2.},{1.3,-27.-19.*Z}});
        }
        Tube(M,Twine,.63,7,5.5,{{-216.,Y-18.,122.},{-197.,Y-18.,96.},
            {-198.,Y-23.,72.},{-194.,Y-41.,56.},{-187.,Y-47.,23.}});
    }
    const auto Broken=M.Vertices.size();
    for (int J=0;J<3;++J)
    {
        const double U=J*2.4;
        Pen{M,{218.69+U*.024,-94.+U,186.-U}}.Line(.22,Shade(Dust,.72),
            {{-9.,12.},{5.,6.},{8.,2.},{21.,-2.3},{24.,-1.8},{42.,-19.}});
    }
    Yaw(M,Broken,{},180.);
    for (double Y:{-119.,119.})
    {
        Shell(M,{-198.,Y,0.},Axis::Top,61.,47.,79.,1.65,Walnut,5,.66);
        for (double Z:{12.,41.,70.}) Stroke(M,{-174.24,Y,Z},1.1,58.,1.41,Brass);
    }
    for (int J=0;J<5;++J)
    {
        const double Y=155.+6.*J;
        Tube(M,J%2 ? Rubber:Twine,.67,9,7.91,{{-217.,Y,172.},{-174.,Y,172.},
            {-174.,Y,68.+7.*J},{-125.,Y,68.+7.*J},{-125.,Y,1.1},{-84.,Y+18.,1.1}});
        M.Part({-84.,Y+18.,1.1},Axis::Back,0.,0.,4,{{0.,.88,-64.,Trim},{4.,1.03,0.,Rubber},
            {4.5,1.06,37.,Nickel},{5.,.31,81.,Nickel},{7.6,.31,0.,Brass}});
    }
    Shell(M,{-121.,-199.,0.},Axis::Top,47.,69.,83.,2.,Ash);
    for (int K=0;K<6;++K)
    {
        const double Z=87.+8.4*K;
        Shell(M,{-145.,-199.,Z},Axis::Back,43.,8.2,49.,.5,K%3 ? Steel:Panel,3,.25);
        for (int J=0;J<17;++J) Stroke(M,{-95.86,-211.+1.19*J,Z},.35,.63,5.,Ebony);
        for (double S:{-1.,1.})
            M.Part({-96.,-199.+S*16.,Z},Axis::Back,0.,0.,4,{{0.,1.76,-29.,Brass},
                {1.,1.74,0.,Trim},{2.,1.53,23.,Bakelite}});
    }
    Noise GrainNoise{78177};
    // Пыль легла вдоль плинтуса. Пятна не заходят в проход.
    for (int J=0;J<270;++J)
    {
        const double X=-172.+464.*GrainNoise.Next();
        const double Y=(J%2 ? 1.:-1.)*(191.+42.*GrainNoise.Next());
        Stroke(M,{X,Y,.024+J*.00007},.71+3.1*GrainNoise.Next(),.47+GrainNoise.Next(),.027,
            Shade(J%3 ? Dust:Grain,.47+.36*GrainNoise.Next()));
    }
}

inline void Shelf(Mesh& M)
{
    Trestles(M);
    // Пыль сдёрнута в местах, где переставили деку и телефон.
    Noise Speck{7809};
    for (int J=0;J<510;++J)
    {
        const double Y=-87.+174.*Speck.Next(),X=37.+72.*Speck.Next();
        if ((Y> -5. && Y<49. && X<79.) || (Y> -30. && Y<0. && X<65.)) continue;
        const double W=.11+2.73*Speck.Next();
        Pen{M,{X,Y,100.027+J*.000031},true}.Line(.084+.19*Speck.Next(),Shade(Dust,.44+.52*Speck.Next()),
            {{0.,0.},{W,.13},{W*1.32,.17}});
    }
    for (double Z:{.0,.27,.48})
        for (int K=0;K<23;++K)
        {
            const double A=K*.2669;
            Pen{M,{89.+Z,-20.+Z,100.048+Z*.024},true}.Line(.13,Shade(Walnut,.91+Z),
                {{4.21*std::sin(A),4.21*std::cos(A)},{4.21*std::sin(A+.28),4.21*std::cos(A+.28)}});
        }
    for (double X:{76.,102.}) for (double Y:{-75.,-9.})
    {
        Shell(M,{X,Y,100.01},Axis::Top,2.27,2.27,.064,1.09,Shade(Dust,.49),4);
        Shell(M,{X,Y,100.06},Axis::Top,1.66,1.66,.084,.83,Bakelite,5);
        Stroke(M,{X+.51,Y+.32,100.16},.82,.39,.13,Scratch);
    }
    PosadkaApron::Set::Detail::Headset(M);
    // Снятые ручки и витая пара рядом с инструментом после ремонта.
    for (int I=0;I<3;++I)
    {
        const double X=45.+5.7*I,Y=67.+2.46*I;
        M.Part({X,Y,100.},Axis::Top,0.,0.,7,{{0.,1.41,-41.,Steel},{.3,1.48,0.,Steel},
            {.35,1.33,54.,Rubber},{1.63,1.31,0.,Bakelite},{1.82,1.11,61.,Trim}});
        Stroke(M,{X+.81,Y,101.83},.69,.17,.047,Cream);
    }
    const auto Loose=M.Vertices.size();
    PosadkaStudio::Set::Detail::Cassette(M);
    Yaw(M,Loose,{23.,13.,.01},0.);
    // В правой втулке первой кассеты остался карандаш Царёва.
    M.Part({79.589,-38.95,101.26},Axis::Top,0.,0.,2,{{0.,.361,-31.,Nickel},
        {.71,.362,0.,Nickel},{.76,.36,5.,Amber},{12.9,.36,0.,Amber},
        {13.,.36,4.,Bone},{14.39,.089,11.,Birch},{14.41,.08,10.,Graphite},{14.74,.01,13.,Graphite}});
    // Старая ведомость и дата сеанса в выцветшем штампе.
    for (int J=0;J<5;++J)
    {
        const auto A=M.Vertices.size();
        Shell(M,{},Axis::Top,19.,24.,.069,.18,J%2 ? Paper:Bone);
        if (J==4)
        {
            Type(M,{9.,0.,.082},U"РАДИО ДК",1.54,Maroon);
            Type(M,{6.44,0.,.083},U"АРХИВ  35",1.09,Bank);
            for (int K=0;K<8;++K) Stroke(M,{4.-1.84*K,0.,.079},.041,16.4,.008,Seam);
            for (double Y:{-6.,3.}) Stroke(M,{-2.4,Y,.081},12.88,.048,.009,Seam);
        }
        Yaw(M,A,{89.+.31*J,49.-.46*J,100.02+.078*J},21.-7.*J);
    }
    Tube(M,Wire,.39,8,3.8,{{71.,21.,104.},{82.,21.,104.},{83.,23.,100.51},{106.,23.,100.51},
        {119.,23.,100.51},{119.,23.,.57},{196.,45.,.57}});
    Tube(M,Rubber,.26,8,4.6,{{52.,.46,103.69},{52.,-3.,103.69},{66.,-3.,100.45},
        {72.,-27.,100.46},{53.,-27.,100.46},{53.,-29.,101.57}});
}

inline void Reel(Mesh& M,double R)
{
    // Отдельные диски, риски на слоях оксида, шесть радиальных зубьев
    // и единственная заводская метка, по которой видна скорость намотки.
    M.Part({},Axis::Top,0.,0.,13,{{0.,R-.047,-51.,Oxide},{.22,R,0.,Oxide},
        {.26,R-.06,63.,Leather},{.267,.83,92.,Walnut},{.22,.77,144.,Walnut}});
    for (double W=.92;W<R-.06;W+=.073)
        M.Part({0.,0.,.262},Axis::Top,0.,0.,10,{{0.,W,0.,Walnut},
            {.011,W-.016,72.,Oxide},{.012,W-.035,99.,Oxide}});
    M.Part({},Axis::Top,0.,0.,9,{{0.,.84,-33.,Bakelite},{.26,.844,0.,Bone},
        {.33,.79,46.,Cream},{.34,.582,91.,Bone},{.17,.54,162.,Rubber}});
    for (int J=0;J<6;++J)
    {
        const auto Begin=M.Vertices.size();
        Shell(M,{0.,.517,.179},Axis::Top,.31,.116,.145,.04,J ? Bone:Amber,3,.017);
        Yaw(M,Begin,{},60.*J);
    }
    M.Part({0.,0.,.18},Axis::Top,0.,0.,6,{{0.,.25,-10.,Steel},{.19,.25,0.,Trim},{.24,.17,67.,Nickel}});
    Stroke(M,{0.,0.,.426},.056,.212,.026,Bakelite);
    Stroke(M,{.723,0.,.349},.17,.103,.036,Rust);
    for (int K=0;K<6;++K)
    {
        const double A=K*Pi/3.+.42;
        Shell(M,{.698*std::sin(A),.698*std::cos(A),.343},Axis::Top,.096,.096,.012,.047,Oxide,3);
    }
}

inline void Transport(Mesh& M)
{
    Shell(M,{WheelX,CentreY,108.25},Axis::Top,12.8,9.43,1.27,.65,Graphite,6,.16);
    Shell(M,{WheelX,CentreY,109.44},Axis::Top,10.04,6.36,.413,.38,Bakelite,5,.071);
    for (double S:{-1.,1.})
    {
        for (double K:{-1.,1.}) Crosshead(M,{WheelX+S*2.768,CentreY+4.52*K,109.858});
        M.Part({54.71,CentreY+4.15*S,109.858},Axis::Top,0.,0.,7,
            {{0.,.45,-34.,Steel},{.31,.46,0.,Bone},{.34,.42,61.,Porcelain}});
        Stroke(M,{WheelX,CentreY+5.61*S,109.52},4.78,.61,.25,Trim);
        Stroke(M,{WheelX,CentreY+5.61*S,109.68},3.8,.18,.08,Steel);
    }
    // Фиксаторы открытой крышки и высечка номера стороны.
    for (double S:{-1.,1.})
    {
        const double Y=22.+5.79*S;
        for (int J=0;J<13;++J) Stroke(M,{55.33+.27*J,Y,109.789},.064,.26,.079,Nickel);
        Tube(M,Steel,.111,8,0.,{{60.71,Y-1.57,109.49},{60.71,Y+1.57,109.49}});
        Stroke(M,{60.79,Y,109.41},.39,1.79,.52,Trim);
        for (int K=0;K<3;++K)
            Stroke(M,{54.32+.15*K,22.+3.26*S,109.88},.054,.226,.057,Dust);
    }
    for (int K=-5;K<=5;++K)
        Stroke(M,{57.+K*.19,22.,109.88},.043,K%5 ? .36:.56,.043,Bone);
    Type(M,{58.66,22.,109.909},U"Б",.51,Bone);
    Type(M,{59.74,17.93,109.88},U"35",.31,Bone);
    // Выносная магнитная головка, две направляющие и тонкая перемычка ленты.
    Tube(M,Oxide,.059,7,.49,{{56.99,17.985,110.03},{54.69,17.393,110.03},
        {54.22,17.912,110.03},{54.19,26.13,110.03},{54.69,26.612,110.03},{56.99,25.68,110.03}});
    Shell(M,{53.764,CentreY,109.49},Axis::Top,2.05,.91,.88,.19,Alu,6,.065);
    Stroke(M,{53.77,CentreY,110.38},.81,.33,.051,Ebony);
    Plaque(M,{59.58,CentreY,109.851},7.75,.96,.035,.09,Bone,4,Axis::Top);
    Type(M,{59.58,CentreY,109.898},U"ДУБЛЬ  35",.596,Maroon);
}
inline void Machine(Mesh& M)
{
    // Деревянные щёки, шасси, съёмная крышка и щель транспорта.
    for (double X:{42.,69.}) for (double Y:{4.,42.})
        Shell(M,{X,Y,100.},Axis::Top,2.7,2.7,.76,1.18,Rubber,5);
    Shell(M,{56.,22.,100.7},Axis::Top,43.,35.,6.34,1.09,Graphite,7,.39);
    Shell(M,{56.,22.,106.98},Axis::Top,42.7,34.55,1.06,.82,Alu,7,.24);
    Shell(M,{56.,22.,107.88},Axis::Top,41.67,33.82,.39,.71,Panel,6,.13);
    for (double S:{-1.,1.})
    {
        Shell(M,{56.,22.+21.33*S,100.51},Axis::Top,1.95,35.16,8.23,.72,Walnut,5,.16);
        for (double X:{40.,72.}) Crosshead(M,{X,22.+S*19.55,108.28});
        for (int J=0;J<13;++J)
            Stroke(M,{69.,22.+S*(2.+J*1.27),108.292},4.67,.46,.062,Ebony);
        for (int I=0;I<2;++I)
        {
            const double Y=22.+S*(10.1+6.53*I);
            const auto N=M.Vertices.size();
            DialKnob(M,56.,Y,S+I*.56,I ? Aquamarine:Trim);
            Yaw(M,N,{0.,0.,7.27},0.);
        }
    }
    Plaque(M,{46.,22.,108.258},37.,6.12,.29,.89,Ebony,5,Axis::Top);
    for (int I=-2;I<=2;++I)
    {
        if (!I) continue;
        const double Y=22.+7.25*I;
        Shell(M,{46.,Y,108.42},Axis::Top,6.66,4.86,.94,.317,Trim,4,.154);
        Type(M,{46.,Y,109.378},I==-2 ? U"СТОП":I==-1 ? U"ПУСК":I==1 ? U"ПАУЗА":U"СБРОС",.94,Cream);
    }
    Stroke(M,{50.,22.,108.37},1.38,6.59,.29,Glass);
    Stroke(M,{50.,22.,108.54},.46,5.88,.088,Aquamarine);
    Type(M,{62.59,22.,108.31},U"П О С А Д К А   3 5",1.02,Bone);
    for (double S:{1.,-1.})
    {
        const double Y=22.+S*6.94;
        for (int K=0;K<15;++K)
            Stroke(M,{53.5+.42*K,Y,108.29},.097,K%5 ? .49:.72,.039,K%5 ? Foil:Amber);
        for (double K:{-3.,3.}) Crosshead(M,{57.+K,Y,108.301});
    }
    Transport(M);
}
inline Mesh Button()
{
    Mesh M;
    Shell(M,{},Axis::Top,6.69,4.91,1.72,.327,Record,6,.13);
    Shell(M,{0.,0.,1.62},Axis::Top,6.41,4.62,.191,.26,Carmine,4,.046);
    Type(M,{0.,0.,1.824},U"МЕТКА",1.022,Cream);
    for (double S:{-1.,1.}) for (int J=-3;J<=3;++J)
        Stroke(M,{1.67*S,.71*J,1.81},.23,.39,.071,Russet);
    return M;
}
}
inline Mesh Piece(const Take&,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Room:Abandoned(M);break;
    case Desk:Shelf(M);break;
    case Deck:Machine(M);break;
    case Cell:
        M=PosadkaStory::Handset::Build();
        for (auto& V:M.Vertices) for (auto* P:{V.Position,V.Normal})
        {
            const auto Old=P[0];P[0]=P[2];P[2]=-Old;
        }
        break;
    case SourceCard:case VoiceLine:
        Type(M,{1.,0.,.456},I==SourceCard ? U"ДЮША":U"ЗВУКАЧ",1.03,Ice);
        for (int K=-9;K<=9;++K)
            Stroke(M,{-.66,K*.55,.457},.235+.61*std::abs(std::sin(K*1.59)),.155,.025,Amber);
        Type(M,{-2.22,0.,.448},U"СВЯЗЬ",.62,Cream);
        break;
    case CueKey:return Button();
    case Supply:case TakeUp:Reel(M,I==Supply ? LeftRadius:RightRadius);break;
    case Marker:Shell(M,{0.,0.,.351},Axis::Top,5.93,.58,.145,.28,Ice,7,.032);break;
    }
    return M;
}
}
