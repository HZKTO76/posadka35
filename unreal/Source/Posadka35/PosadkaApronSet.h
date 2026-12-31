// №73. Полевой пост звукооператора и поворотный знак на сетке «Сосен».
// Сетка неподвижна. Стрелка, контрольные огни и клавиша движутся отдельно.
#pragma once
#include "PosadkaApronProps.h"
#include "PosadkaStudioSet.h"

namespace PosadkaApron::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
constexpr Finish Yellow{0xffb604,.29f,.073f},Zinc{0x555f67,.45f,.54f},
    Night{0x030811,.91f,.008f},Tarmac{0x151e27,.66f,.014f},BlueLight{0x0b82fa,.23f,.08f},
    Rag{0x2e352b,.93f,.013f},Paint{0xdcdace,.69f,.015f},Cone{0xab2e05,.61f,.024f};

inline void Perimeter(Mesh& M)
{
    Noise R{7311};
    // Пропитанные влагой плиты, осевые линии. Две линии маркеров уходят к ангарам.
    Stroke(M,{0.,0.,-8.},3100.,4400.,9.,Night);
    for (int I=-4;I<=4;++I) for (int J=-6;J<=6;++J)
    {
        auto F=Shade(Tarmac,.78+.48*R.Next());
        F.Rough=float(.36+.48*R.Next());
        Stroke(M,{301.*I,301.*J,-2.},299.7,299.7,4.,F);
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{S*103.,0.,.027},6.,2230.,.054,Yellow);
        Stroke(M,{S*434.,0.,.026},11.,3730.,.052,Paint);
        if (S<0.) for (int J=-7;J<=7;++J)
        {
            const double Y=J*231.+S*69.;
            Stroke(M,{S*426.,Y,.018},46.,98.,.046,Paint);
            for (double U:{203.,399.})
            {
                const Point At{S*U,Y,0.};
                M.Part(At,Axis::Top,0.,0.,6,{{0.,8.6,-65.,Trim},{1.9,8.41,35.,Steel},
                    {3.1,4.58,59.,Zinc},{12.,3.96,5.,Yellow},{13.,5.21,-27.,Ebony},
                    {15.,5.23,19.,Steel},{15.4,4.17,44.,Ice},{21.2,4.15,0.,U<300. ? BlueLight:WarmWhite},
                    {24.,2.3,51.,Ice}});
            }
            Stroke(M,{S*987.,Y,66.},157.,167.,132.,Shade(Panel,.51+.62*R.Next()));
            for (int K=-2;K<=2;++K)
                Stroke(M,{S*907.,Y+K*26.,93.},3.4,22.,41.,R.Next()>.39 ? WarmWhite:Glass);
        }
        // Кромка сетки и частые скрутки между стойками.
        for (int J=-4;J<=4;++J)
        {
            const double Y=J*192.;
            Tube(M,Zinc,3.04,10,0.,{{S*229.,Y,0.},{S*229.,Y,219.}});
            for (double Z:{8.,97.,204.})
                Tube(M,Panel,3.41,9,0.,{{S*229.,Y,Z},{S*229.,Y,Z+4.}});
        }
        for (double Z:{7.,103.,209.})
            Tube(M,Steel,1.19,8,0.,{{S*226.,-766.,Z},{S*226.,766.,Z}});
        for (int I=-40;I<=40;++I)
            for (double D:{-1.,1.})
                Tube(M,Zinc,.193,5,0.,{{S*224.+D*.21,I*17.-D*86.,7.},{S*224.+D*.21,I*17.+D*86.,209.}});
    }
    // Ограждение перрона на тяжёлых основаниях и светоотражающие кольца.
    for (int J=-3;J<=3;++J)
    {
        const Point P{-142.,143.*J+54.,0.};
        Shell(M,P,Axis::Top,26.,26.,3.1,2.32,Rubber,3,.78);
        M.Part(P,Axis::Top,0.,0.,7,{{2.9,11.,-38.,Cone},{14.,8.4,11.,Cone},
            {22.,6.9,11.,Paint},{28.,5.6,11.,Cone},{34.,4.3,11.,Paint},{43.,2.4,11.,Cone},{44.,1.97,71.,Rubber}});
    }
    // Осветительная ферма и чехол разъёмов. На заднике дублируется номер поста.
    for (double S:{-1.,1.})
    {
        const double Y=179.*S;
        Tube(M,Steel,3.16,10,0.,{{81.,Y,0.},{81.,Y,246.}});
        Shell(M,{81.,Y,0.},Axis::Top,21.,21.,2.19,1.32,Zinc,4,.45);
        Tube(M,Wire,.69,7,9.,{{78.,Y,227.},{78.,Y,79.},{86.,Y,1.},{117.,Y+S*48.,1.}});
    }
    Tube(M,Steel,2.51,12,0.,{{81.,-187.,235.},{81.,187.,235.}});
    Shell(M,{81.,-75.,219.},Axis::Top,30.,23.,13.,1.18,Panel,4,.41);
    Shell(M,{81.,-75.,218.},Axis::Top,28.,21.,1.31,1.04,Frost,4,.29);
    const auto K=M.Vertices.size();
    Shell(M,{},Axis::Face,143.,32.,3.,1.49,Bank,4,.57);
    Plaque(M,{-3.,0.,0.},141.,30.,.32,.89,Cobalt);
    Type(M,{-3.4,0.,0.},U"СОСНЫ  35",12.8,Cream,false);
    Yaw(M,K,{-202.,-93.,175.},180.);
}

inline void DeskTop(Mesh& M)
{
    // Раскладной кофр с уголками, накладной ручкой и замками.
    for (double S:{-1.,1.})
    {
        const double Y=56.*S;
        Tube(M,Steel,1.83,10,4.,{{41.,Y,1.},{41.,Y,84.},{92.,Y,84.},{92.,Y,1.}});
        for (double X:{41.,92.})
            Tube(M,Rubber,2.31,9,0.,{{X,Y,0.},{X,Y,4.}});
        Stroke(M,{67.,Y,22.},55.,4.12,5.,Trim);
    }
    Shell(M,{66.,0.,84.},Axis::Top,129.,64.,15.77,2.31,Panel,5,.71);
    for (double Z:{85.,96.,99.})
        Shell(M,{66.,0.,Z},Axis::Top,129.5,64.5,.86,2.31,Zinc,5,.29);
    Shell(M,{66.,0.,99.66},Axis::Top,128.,63.,.34,1.87,Rag,4,.13);
    for (double S:{-1.,1.})
    {
        Plaque(M,{97.94,41.*S,91.},11.11,9.69,1.39,1.01,Steel,3,Axis::Back);
        Plaque(M,{99.18,41.*S,91.},6.11,7.79,.47,.79,Trim,3,Axis::Back);
        Shell(M,{99.54,41.*S,90.9},Axis::Back,3.43,5.36,1.29,.51,Brass,4,.21);
        if (S<0.) for (int J=-7;J<=7;++J)
            Tube(M,Nickel,.31,6,0.,{{97.8,J*8.42,96.44},{98.67,J*8.42,96.44}});
    }
    Tube(M,Rubber,1.12,11,2.,{{97.,-12.,91.},{105.,-12.,91.},{105.,12.,91.},{97.,12.,91.}});
}

inline void Mixing(Mesh& M)
{
    // Защищённый мастер с отдельной кнопкой сброса и рядом индикаторов.
    Shell(M,{54.,0.,100.},Axis::Top,59.,37.,3.18,1.28,Bakelite,5,.44);
    Shell(M,{54.,0.,103.02},Axis::Top,58.54,36.61,.43,1.28,Zinc,5,.17);
    Shell(M,{54.,0.,103.36},Axis::Top,57.86,35.91,.14,1.13,Bank,5,.06);
    for (double S:{-1.,1.}) for (double X:{37.79,68.1})
        Crosshead(M,{X,S*26.31,103.5});
    for (int I=0;I<4;++I)
    {
        const double Y=-22.+7.16*I;
        Plaque(M,{47.,Y,103.5},.78,13.24,.047,.34,Felt,3,Axis::Top);
        for (int J=-5;J<=5;++J)
            Stroke(M,{47.+1.23*J,Y+1.98,103.527},.11,J%5 ? .68:1.24,.044,Paint);
        const auto Begin=M.Vertices.size();
        DialKnob(M,62.,Y,.38*I-.92,I%2 ? BlueLight:Record);
        Yaw(M,Begin,{0.,0.,2.5},0.);
        const double X=42.+2.34*I;
        Shell(M,{X,Y,103.54},Axis::Top,3.96,2.33,1.29,.39,Foil,4,.14);
        Stroke(M,{X,Y,104.84},.26,3.49,.046,Record);
        for (double U:{-.68,.68})
            Stroke(M,{X+U,Y,104.84},.14,3.17,.059,Steel);
        Type(M,{38.04,Y,103.53},I==0 ? U"1":I==1 ? U"2":I==2 ? U"3":U"4",1.12,Cream);
    }
    Stroke(M,{57.,-3.,103.505},1.31,21.88,.01,Glass);
    Type(M,{65.34,16.3,103.53},U"БПАН  35",2.49,Cream);
    Type(M,{57.49,18.,103.53},U"МУЗЫКА",2.13,Paint);
    Stroke(M,{51.,18.,103.571},2.97,11.74,.12,Ebony);
    for (int J=0;J<8;++J)
        Stroke(M,{51.,13.38+J*1.32,103.636},1.89,.96,.012,J%2 ? Russet:Maroon);
    Shell(M,{43.,18.,103.5},Axis::Top,11.75,7.69,.64,.72,Ebony,4,.28);
    // Переговорная «гусиная шея» с ветрозащитой.
    M.Part({82.,-29.,100.},Axis::Top,0.,0.,8,{{0.,5.68,-49.,Rubber},{.92,5.76,22.,Zinc},{1.51,4.34,61.,Trim}});
    Tube(M,Bakelite,.74,10,8.,{{82.,-29.,101.},{82.,-29.,136.},{64.,-21.,144.}});
    Tube(M,Foam,2.24,14,0.,{{64.,-21.,144.},{56.,-18.,147.}});
    for (int J=0;J<7;++J)
        Tube(M,Steel,.96,10,0.,{{82.,-29.,103.+.54*J},{82.,-29.,103.31+.54*J}});
    for (double S:{-1.,1.})
    {
        const double Y=17.*S;
        Tube(M,Wire,.31,9,5.,{{71.,Y,101.41},{79.,Y,101.41},{88.,Y+S*2.,100.47},
            {102.,Y+S*2.,100.47},{106.,Y*2.,78.},{106.,Y*2.,4.},{161.,Y*2.,1.}});
        for (int J=0;J<7;++J)
            Disk(M,{73.+.5*J,Y,101.41},J ? .78:.87,.38,J==1 ? Nickel:Rubber,4);
    }
}

inline void Headset(Mesh& M)
{
    // На столе вторая пара сложенных закрытых мониторов, левый кабель в пульте.
    const auto A=M.Vertices.size();
    for (double S:{-1.,1.})
    {
        const double Y=S*5.37;
        M.Part({0.,Y,0.},Axis::Top,0.,.92,12,{{0.,3.71,-63.,Foam},{.58,4.61,-19.,Foam},
            {1.58,4.74,0.,Foam},{2.16,4.39,47.,Rubber},{2.43,4.58,-28.,Zinc},{2.72,4.51,21.,Trim},
            {3.98,4.16,15.,Panel},{4.47,3.49,51.,Bakelite},{4.66,3.22,71.,Nickel},{4.73,3.,85.,Glass}});
        for (int J=-6;J<=6;++J)
        {
            const double U=std::sqrt(7.8-.173*J*J);
            Stroke(M,{J*.416,Y,4.784},.116,2.*U,.103,Trim);
        }
        Tube(M,Steel,.34,8,1.81,{{-5.28,Y,2.57},{-5.28,Y+S*5.,2.57},
            {5.28,Y+S*5.,2.57},{5.28,Y,2.57}});
        Shell(M,{4.57,Y+S*4.89,1.47},Axis::Top,2.81,4.69,2.57,.91,Bakelite,5,.31);
        Type(M,{4.57,Y+S*4.89,4.06},S<0 ? U"1":U"2",1.43,Paint);
        for (double Z:{2.02,3.41})
            Tube(M,Nickel,.26,9,0.,{{6.84,Y+S*4.89,Z},{10.9,Y+S*4.89,Z}});
    }
    Tube(M,Leather,1.62,12,8.,{{10.6,-10.26,2.71},{23.,-10.26,2.71},{23.,10.26,2.71},{10.6,10.26,2.71}});
    Tube(M,Foam,1.27,11,7.,{{11.3,-9.05,2.72},{21.36,-9.05,2.72},{21.36,9.05,2.72},{11.3,9.05,2.72}});
    Yaw(M,A,{47.,-46.,100.},-3.);
    Tube(M,Wire,.33,8,3.26,{{42.,-40.,102.},{38.,-40.,101.},{38.,-35.,100.38},
        {52.,-35.,100.38},{53.,-30.,101.57},{53.,-29.,101.57}});
}

inline void Direction(Mesh& M)
{
    // Моторная ось, пластина с двумя раздельными огнями и номерами калиток.
    Tube(M,Steel,3.78,12,0.,{{199.,-83.,0.},{199.,-83.,212.}});
    Shell(M,{197.,-83.,149.},Axis::Face,141.,109.,5.,6.7,Trim,6,.91);
    Plaque(M,{192.,-83.,149.},139.,107.,.76,5.88,Yellow,5);
    Plaque(M,{191.3,-83.,149.},136.,104.,.44,5.33,Bank,5);
    Type(M,{190.76,-83.,189.},U"ВЫХОД",11.,Paint,false);
    Disk(M,{191.,-83.,149.},9.41,4.85,Zinc,8);
    Disk(M,{186.61,-83.,149.},6.11,2.23,Trim,7);
    for (double S:{-1.,1.})
    {
        const double Y=-83.+S*53.;
        Type(M,{190.76,Y,171.},S<0. ? U"1":U"2",12.71,Yellow,false);
        Disk(M,{191.,Y,149.},7.26,1.29,Steel,7);
        Disk(M,{189.77,Y,149.},6.28,1.17,Bakelite,7);
        Disk(M,{188.66,Y,149.},5.54,.52,Glass,7);
        for (double D:{-1.,1.}) Disk(M,{191.,-83.+S*61.,149.+D*46.},1.44,1.1,Steel,4);
    }
}

inline void Arrow(Mesh& M)
{
    // Ось локальной Y смотрит из плоскости знака. Указатель не исчезает между тактами.
    Stroke(M,{15.,0.,0.},39.,3.,9.41,Yellow);
    for (double S:{-1.,1.})
        Tube(M,Yellow,4.42,16,0.,{{21.,0.,14.*S},{37.,0.,0.}});
    Tube(M,Yellow,4.23,16,0.,{{36.,-3.03,0.},{36.,3.03,0.}});
    Tube(M,Steel,6.62,21,0.,{{0.,-1.64,0.},{0.,2.38,0.}});
    Tube(M,Trim,4.62,19,0.,{{0.,2.35,0.},{0.,3.27,0.}});
    Tube(M,Nickel,2.78,8,0.,{{0.,3.21,0.},{0.,3.68,0.}});
    for (int J=0;J<6;++J)
        Tube(M,WarmWhite,.68,9,0.,{{9.+4.34*J,1.43,0.},{9.+4.34*J,1.69,0.}});
}
}

inline Mesh Piece(const Take&,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Field:Perimeter(M);break;
    case Desk:DeskTop(M);break;
    case Controls:Mixing(M);break;
    case Phones:Headset(M);break;
    case Gate:Direction(M);break;
    case Button:
        Shell(M,{},Axis::Top,10.62,6.75,1.25,.67,Record,5,.21);
        Type(M,{0.,0.,1.28},U"СТОП",1.71,Paint);
        break;
    case Lamp:
        for (int J=0;J<8;++J) Stroke(M,{0.,-4.62+J*1.32,.07},1.93,.98,.12,J>5 ? WarmWhite:Rose);
        break;
    case Level:
        for (int J=0;J<20;++J) Stroke(M,{0.,-9.69+J*1.02,.034},1.07,.84,.06,J>16 ? Rose:J>13 ? Lemon:Ice);
        break;
    case Pointer:Arrow(M);break;
    case GuideLamp:Disk(M,{},5.24,.43,Ice,6);break;
    default:break;
    }
    return M;
}
}
