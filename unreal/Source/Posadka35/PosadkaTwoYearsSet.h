// №93, «Два года спустя». Площадка вымышленной проходной. Сантиметры UE,
// +X на улицу. Ноль на рельсе под роликами, ход полотна 230 см вдоль +Y.
#pragma once
#include "PosadkaSummitDeck.h"

namespace PosadkaTwoYears
{
using PosadkaStory::Handset::Mesh;
namespace Yard
{
using namespace PosadkaSummit::Deck::Detail;
using PosadkaStarlet::Room::Craft::Pen;

constexpr Finish Paint{0x183838,.48f,.19f},Rail{0x102021,.42f,.43f},
    Oxide{0x4f2311,.83f,.065f},Lint{0x998b68,.93f,.013f},
    Celadon{0x31514a,.69f,.026f},Deep{0x081213,.54f,.14f},
    Cement{0x585548,.87f,.023f},Tar{0x262726,.79f,.025f},
    Pane{0x273d4b,.18f,.35f},Milk{0xf9e1b2,.27f,.03f},
    Grass{0x343917,.91f,.012f},Birch{0x88914c,.85f,.012f};

// Потёки с верхнего фальца и сколы от ударов. Светлые полоски по краям
// профиля — обнажившийся металл, ржавчина расходится от креплений.
inline void Tear(Mesh& M,Point P,double W,double H,Finish F)
{
    const auto K=Mesh::Index(M.Vertices.size());
    M.Add({P.X,P.Y-W,P.Z},{1,0,0},F);
    M.Add({P.X,P.Y+.17*W,P.Z-H},{1,0,0},Tone(F,.84));
    M.Add({P.X,P.Y+W,P.Z-.18*H},{1,0,0},F);
    M.Indices.insert(M.Indices.end(),{K,K+2,K+1});
}

inline void Bolt(Mesh& M,double X,double Y,double Z,double R)
{
    Tube(M,Frame,R*1.35,10,0.,{{X,Y,Z},{X+.24,Y,Z}});
    Tube(M,Zinc,R,6,0.,{{X+.24,Y,Z},{X+.77,Y,Z}});
}

inline void Leaf(Mesh& M)
{
    Noise N{520614};
    // Два катка с ребордами, ступицами и щёчками. Радиус по рельсу 7 см.
    for (double S:{-1.,1.})
    {
        const double Y=81.*S;
        Tube(M,Steel,7.,24,0.,{{-2.1,Y,7.},{2.1,Y,7.}});
        for (double D:{-1.,1.})
        {
            Tube(M,Trim,6.62,24,0.,{{D*2.1,Y,7.},{D*2.7,Y,7.}});
            Tube(M,Wire,4.61,20,0.,{{D*2.7,Y,7.},{D*3.1,Y,7.}});
            Stroke(M,{D*3.7,Y,10.},1.2,13.,13.,Rail);
        }
        Tube(M,Zinc,2.6,16,0.,{{-4.8,Y,7.},{4.8,Y,7.}});
        Bolt(M,4.8,Y,7.,1.74);
        Shell(M,{-4.5,S*109.,128.},Axis::Back,8.,228.,9.,.8,Rail,3,.29);
        Stroke(M,{4.52,S*112.3,128.},.071,.39,224.,Tone(Trim,.76));
    }
    for (double Z:{18.,129.,175.,238.})
    {
        Shell(M,{-4.4,0.,Z},Axis::Back,210.,8.,8.8,.75,Rail,3,.24);
        Stroke(M,{4.44,0.,Z+3.3},.09,208.,.31,Tone(Zinc,.48));
        for (int I=-2;I<=2;++I)
        {
            const double Y=I*47.5;
            Bolt(M,4.4,Y,Z,1.);
            Tear(M,{4.48,Y,Z-1.},.7,1.2+1.5*N.Next(),Oxide);
        }
    }
    for (int I=-7;I<=7;++I)
    {
        const double Y=14.*I;
        const auto Panel=[&](double Bottom,double Top)
        {
            const double H=Top-Bottom,Z=Bottom+.5*H;
            const auto Base=Tone(Paint,.83+.3*N.Next());
            Stroke(M,{0.,Y,Z},2.6,14.,H,Base);
            Stroke(M,{.15,Y-5.9,Z},4.89,2.1,H-.16,Tone(Base,.72));
            Stroke(M,{2.62,Y-5.3,Z},.09,.31,H-.28,Tone(Base,1.69));
            for (int J=0;J<11;++J)
            {
                const double U=N.Next(),V=N.Next();
                Tear(M,{1.34+J*.003,Y-4.6+U*11.,Top-H*(J<5 ? V*.13:V*.92)},
                    .19+.73*N.Next(),(.009+.068*N.Next())*H,
                    J%5 ? Tone(Base,.51+.93*N.Next()):Oxide);
            }
        };
        Panel(21.9,125.1);
        Panel(178.9,234.1);
        if (std::abs(I)>2) Panel(132.9,171.1);
    }
    // Сквозное окно на уровне глаз с двойной решёткой.
    for (double S:{-1.,1.}) Stroke(M,{.3,35.*S,152.},7.3,3.,38.,Rail);
    for (int I=-5;I<=5;++I)
        Tube(M,Trim,.97,10,0.,{{1.6,6.*I,132.},{1.6,6.*I,172.}});
    for (double Z:{142.,162.}) Tube(M,Wire,.96,10,0.,{{-.26,-34.,Z},{-.26,34.,Z}});
    // Приваренная скоба, ответная часть запора и протёртый низ полотна.
    for (double Z:{85.,117.})
    {
        Stroke(M,{3.4,-94.,Z},4.32,12.,7.,Rail);
        for (double Y:{-98.,-90.}) Bolt(M,5.56,Y,Z,.86);
    }
    Tube(M,Steel,1.54,14,3.7,{{5.55,-94.,85.},{14.,-94.,85.},{14.,-94.,117.},{5.55,-94.,117.}});
    for (int J=0;J<83;++J)
        Stroke(M,{4.515+.0005*J,N.Next()*194.-97.,15.+6.*N.Next()},
            .031,.5+11.*N.Next(),.08+.39*N.Next(),J%4 ? Oxide:Steel);
    for (double S:{-1.,1.}) for (double Z:{36.,222.})
    {
        Stroke(M,{4.59,S*109.,Z},.21,5.2,14.,Tone(Milk,.62));
        for (int I=-1;I<=1;++I) Stroke(M,{4.74,S*109.,Z+4.*I},.19,5.3,2.,Record);
    }
}

// Щербатый бетонный подход, старый асфальт, две тёмные колеи. Для актёров
// верх и у бетона, и у полотна дороги остаётся ровно в Z=0.
inline void Approach(Mesh& M,Noise& N)
{
    const auto Ground=[&](double X0,double X1,int Columns,double Y0,double Y1,int Rows,bool Road)
    {
        const auto Stride=Mesh::Index(Columns+1);
        for (int J=0;J<=Rows;++J) for (int I=0;I<=Columns;++I)
        {
            const double X=X0+(X1-X0)*I/Columns,Y=Y0+(Y1-Y0)*J/Rows;
            const double Track=Road ? std::exp(-.00136*std::pow(std::abs(X-644.)-73.,2)):
                std::exp(-.00022*Y*Y);
            const double Damp=std::clamp(.36+.28*std::sin(.021*X+.014*Y)
                +.29*std::sin(.018*Y-.017*X)+.12*std::cos(.053*X-.031*Y)+.19*N.Next(),0.,1.);
            const double Shade=.96+.19*N.Next()-.22*Track-.36*Damp;
            auto F=Tone(Road ? Tar:Cement,Shade*std::clamp(.63+X*.003,.43,1.));
            F.Rough=float(.81-.49*Damp+.08*N.Next());
            const auto K=Mesh::Index(M.Vertices.size());
            M.Add({X,Y,0.},Unit({.066*(N.Next()-.5),.066*(N.Next()-.5),1.}),F);
            if (I && J) M.Indices.insert(M.Indices.end(),{K-Stride-1,K-1,K,K-Stride-1,K,K-Stride});
        }
    };
    Ground(-615.,465.,54,-720.,720.,76,false);
    Ground(465.,1520.,52,-720.,720.,76,true);
    for (double S:{-1.,1.})
    {
        const double Y=2160.*S;
        Ground(-615.,465.,19,Y-1440.,Y+1440.,30,false);
        Ground(465.,1520.,24,Y-1440.,Y+1440.,30,true);
    }
    for (int J=-12;J<=12;++J)
    {
        const double Y=274.*J;
        for (int I=-2;I<=1;++I)
        {
            const double X=225.*I+127.5;
            Stroke(M,{X,Y+137.,.014},.83,274.,.029,Slate);
            Stroke(M,{X+.78,Y+137.,.018},.53,274.,.037,Tone(Cement,1.25));
        }
        Stroke(M,{-60.,Y+139.,.041},1050.,.68,.024,Mastic);
        if (J%2==0)
            for (int I=0;I<12;++I)
                Stroke(M,{1008.+N.Next(),Y-110.+20.*I,.031},9.+N.Next()*2.,19.92,.064,Tone(Chalk,.46+.33*N.Next()));
        Stroke(M,{1529.,Y,4.},18.,273.2,12.,Tone(Cement,.68+.44*N.Next()));
    }
    // Поперечные стыки чугунного лотка у кромки. Колёсный рельс утоплен заподлицо.
    Stroke(M,{0.,118.,.018},9.,490.,.037,Zinc);
    for (double S:{-1.,1.})
        Stroke(M,{S*3.9,118.,.057},1.1,490.,.066,Frame);
    for (int I=-6;I<=6;++I)
    {
        const double Y=112.*I;
        Stroke(M,{457.,Y,.022},15.7,111.,.051,Trim);
        for (int J=-8;J<=8;++J) Stroke(M,{457.,Y+6.4*J,.057},11.1,3.9,.024,Felt);
    }
    for (int I=0;I<96;++I)
    {
        const double X=18.+428.*N.Next(),Y=-432.+864.*N.Next();
        const Pen Crack{M,{X,Y,.089+.0005*I},true};
        Crack.Line(.07+.24*N.Next(),Tone(Slate,.38+.46*N.Next()),
            {{-11.,-2.},{-3.,1.},{0.,0.},{11.,-2.+7.*N.Next()},{21.,3.}});
    }
    Stroke(M,{0.,0.,-19.},13400.,13400.,34.,Tone(Grass,.67));
}

inline void Passage(Mesh& M)
{
    // Коридор уходит за шесть пар простенков. За дальней решёткой
    // подсвечена дверь, нижняя часть стен выкрашена моющейся краской.
    for (double S:{-1.,1.})
    {
        Stroke(M,{-269.,145.*S,132.},450.,24.,264.,Tone(Lint,.52));
        Stroke(M,{-269.,132.*S,63.},450.,2.,126.,Tone(Celadon,.67));
        Stroke(M,{-269.,130.*S,128.},450.,4.,4.,Ivory);
        Stroke(M,{-269.,130.*S,7.},450.,4.,14.,Deep);
        for (int I=0;I<6;++I)
        {
            const double X=-61.-85.*I;
            Stroke(M,{X,124.*S,128.},9.,15.,256.,Tone(Cement,.6));
            Stroke(M,{X,124.*S,63.},10.,16.,126.,Rail);
        }
        Tube(M,Trim,2.4,10,6.,{{-500.,110.*S,240.},{-98.,110.*S,240.},
            {-98.,128.*S,240.}});
    }
    Stroke(M,{-269.,0.,268.},450.,280.,20.,Tone(Cement,.72));
    Stroke(M,{-511.,0.,130.},22.,280.,260.,Tone(Celadon,.41));
    Stroke(M,{-498.,0.,108.},5.,151.,216.,Deep);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-494.,36.*S,107.},4.,69.,208.,Rail);
        Stroke(M,{-491.,36.*S,154.},3.,48.,78.,Tone(Milk,.58));
        for (double Z:{128.,154.,180.}) Stroke(M,{-489.,36.*S,Z},2.,50.,3.,Trim);
    }
    for (int I=-11;I<=11;++I)
        Tube(M,Trim,1.81,9,0.,{{-425.,I*10.,0.},{-425.,I*10.,256.}});
    for (double Z:{9.,87.,214.}) Stroke(M,{-425.,0.,Z},6.,247.,6.,Deep);
    for (double X:{-110.,-325.,54.})
    {
        const double Z=X>0. ? 270.:255.;
        Stroke(M,{X,0.,Z+1.},17.,98.,5.,Trim);
        for (double D:{-3.5,3.5}) Tube(M,Milk,2.15,12,0.,{{X+D,-46.,Z-2.},{X+D,46.,Z-2.}});
    }
}

inline void Window(Mesh& M,double Y,double Z,double W,double H,bool Bars)
{
    Stroke(M,{-10.,Y,Z},6.,W+4.,H+4.,Deep);
    for (double S:{-1.,1.})
    {
        const double C=Y+S*W*.25;
        Stroke(M,{-5.,C,Z},4.4,W*.5-5.,H-6.,Tone(Pane,1.+S*.11));
        Stroke(M,{-2.5,C,Z+.34*H},.74,W*.5-5.,.26*H,Tone(Pane,1.64));
        Stroke(M,{-2.,Y+S*(W*.5-2.),Z},10.4,5.,H,Chalk);
        Stroke(M,{-2.,Y,Z+S*(H*.5-2.)},10.,W,5.,Chalk);
    }
    Stroke(M,{-2.,Y,Z},10.,6.,H,Chalk);
    Stroke(M,{-1.,Y,Z+.2*H},10.,W,4.,Chalk);
    Stroke(M,{1.,Y,Z-H*.5-4.},26.,W+11.,5.,Zinc);
    if (!Bars) return;
    for (int I=-5;I<=5;++I)
    {
        const double C=Y+W*.083*I;
        Tube(M,Wire,1.33,8,0.,{{9.,C,Z-H*.5},{9.,C,Z+H*.5}});
    }
    for (double S:{-1.,1.})
    {
        const double T=Z+S*(H*.5-.9);
        Stroke(M,{10.,Y,T},4.,W,3.7,Trim);
        Stroke(M,{5.,Y+S*.47*W,Z},11.,4.,H,Trim);
    }
}

inline void Portico(Mesh& M,Noise& N)
{
    Passage(M);
    // Отлив и направляющая оставляют 6 см над полотном и свободный
    // наружный карман по +Y. Откат не проходит сквозь кладку.
    Stroke(M,{-35.,0.,309.},46.,220.,104.,Lint);
    Stroke(M,{0.,115.,253.},23.,486.,10.,Trim);
    Stroke(M,{10.,115.,245.},3.,486.,11.,Rail);
    for (double Y:{-121.,350.})
        Stroke(M,{0.,Y,129.},16.,10.,238.,Frame);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-34.,433.*S,182.},44.,646.,364.,Tone(Lint,1.+S*.045));
        Stroke(M,{-36.,434.*S,62.},49.,646.,124.,Celadon);
        Stroke(M,{-35.,434.*S,9.},49.,646.,18.,Rail);
        Stroke(M,{-35.,434.*S,125.},49.,646.,3.4,Ivory);
        Stroke(M,{-30.,120.*S,131.},39.,20.,262.,Trim);
        Stroke(M,{-32.,750.*S,178.},64.,42.,356.,Tone(Cement,1.32));
        for (int I=0;I<105;++I)
        {
            const double Y=S*(139.+591.*N.Next());
            Tear(M,{-11.9+.0008*I,Y,349.-16.*N.Next()},.8+4.*N.Next(),15.+79.*N.Next(),Tone(Lint,.72+.21*N.Next()));
            Tear(M,{-11.4+.0008*I,Y,122.-16.*N.Next()},.5+1.6*N.Next(),7.+64.*N.Next(),Tone(Celadon,.62+.2*N.Next()));
        }
        for (double Y:{462.,637.}) Window(M,Y*S,188.,131.,144.,true);
        // Стальная водосточная труба с хомутами и коленом у земли.
        Tube(M,Zinc,6.,14,9.,{{38.,S*740.,8.},{9.,S*740.,22.},{9.,S*740.,339.},{47.,S*740.,361.}});
        for (double Z:{47.,166.,306.})
        {
            Tube(M,Trim,6.6,12,0.,{{9.,S*740.,Z},{9.,S*740.,Z+4.}});
            Stroke(M,{1.,S*740.,Z+2.},13.,4.,4.,Trim);
        }
    }
    Stroke(M,{-233.,0.,368.},565.,1575.,17.,Cement);
    Stroke(M,{-231.,0.,380.},587.,1593.,7.,Slate);
    Stroke(M,{55.,0.,354.},14.,1577.,16.,Zinc);
    // Козырёк с фальцами и эмалированный номер поста.
    Stroke(M,{34.,0.,278.},110.,412.,10.,Rail);
    Stroke(M,{34.,0.,284.},117.,419.,3.,Trim);
    for (int I=-7;I<=7;++I) Stroke(M,{34.,29.*I,286.},116.,2.,2.,Zinc);
    for (double S:{-1.,1.})
        Tube(M,Trim,2.15,10,0.,{{-14.,S*187.,338.},{83.,S*187.,279.}});
    Shell(M,{-12.,0.,319.},Axis::Back,162.,44.,4.,2.4,Paint,3,.66);
    Shell(M,{-8.,0.,319.},Axis::Back,158.,40.,.67,1.8,Ivory);
    Shell(M,{-7.33,0.,319.},Axis::Back,155.,37.,.69,1.2,Paint);
    const auto Start=M.Vertices.size();
    Pen{M,{0.,-47.,0.}}.Text(U"К",21.,Milk);
    for (double Y:{-22.,3.})
        Pen{M,{0.,Y,0.}}.Line(2.65,Milk,{{-6.4,-11.},{-6.4,10.},{6.4,10.},{6.4,-11.}});
    Pen{M,{0.,47.,0.}}.Text(U"2",21.,Milk);
    Yaw(M,Start,{-6.49,0.,319.},180.);
    for (double S:{-1.,1.}) for (double Z:{304.,334.}) Bolt(M,-6.64,S*72.,Z,.83);
    // Слева от прохода — переговорное устройство, защищённый фонарь и кабель.
    Tube(M,Trim,1.31,9,6.,{{-7.,-181.,151.},{-7.,-181.,230.},{-7.,-265.,230.},{-7.,-265.,358.}});
    Shell(M,{-13.,-181.,149.},Axis::Back,29.,47.,12.,3.1,Rail,3,.86);
    Shell(M,{-1.,-181.,149.},Axis::Back,26.,44.,2.,1.8,Zinc);
    for (int J=-3;J<=3;++J) Stroke(M,{1.,-181.,158.+1.8*J},.4,17.,.81,Deep);
    for (double Y:{-186.,-176.})
        Tube(M,Y<-181. ? Cherry:Steel,3.31,16,0.,{{1.,Y,138.},{3.,Y,138.}});
    Shell(M,{-12.,-265.,242.},Axis::Back,18.,34.,6.,3.,Trim);
    Shell(M,{-6.,-265.,242.},Axis::Back,15.,31.,9.,7.,Tone(Milk,.79));
    for (int I=-2;I<=2;++I) Stroke(M,{2.,-265.,242.+5.*I},3.,17.,1.,Trim);
}

inline void Perimeter(Mesh& M,Noise& N)
{
    // Сборные плиты ограды, заглублённые швы, бетонные стаканы,
    // консоли и три нити над верхним поясом.
    for (double S:{-1.,1.})
    {
        Stroke(M,{-40.,S*2184.,158.},32.,2880.,316.,Slate);
        for (int I=0;I<12;++I)
        {
            const double Y=S*(864.+I*240.);
            const auto Base=Tone(Cement,1.+.35*N.Next());
            Stroke(M,{-20.,Y,158.},14.,231.,309.,Base);
            Stroke(M,{-19.,Y,310.},23.,238.,16.,Tone(Base,.8));
            for (double Z:{52.,153.,254.})
            {
                Stroke(M,{-12.,Y,Z},7.,213.,86.,Tone(Base,.87));
                Stroke(M,{-9.,Y,Z},4.,192.,66.,Tone(Base,.74));
            }
            const double P=Y+S*120.;
            Stroke(M,{-27.,P,158.},40.,16.,324.,Base);
            Stroke(M,{-23.,P,17.},73.,61.,34.,Tone(Base,.85));
            Tube(M,Wire,2.4,7,0.,{{-27.,P,315.},{3.,P,389.}});
            for (int J=0;J<3;++J)
                Tube(M,Trim,.68,5,0.,{{-17.+9.*J,P-S*240.,339.+22.*J},{-17.+9.*J,P,339.+22.*J}});
        }
    }
    // Вентиляция над постом и решётки боковых стен.
    Stroke(M,{-311.,0.,308.},377.,1512.,72.,Tone(Lint,.67));
    for (double S:{-1.,1.})
    {
        Stroke(M,{-90.,680.*S,171.},68.,148.,342.,Tone(Lint,.75));
        Stroke(M,{-144.,S*480.,408.},133.,99.,50.,Slate);
        for (int I=0;I<5;++I)
            Stroke(M,{-76.,S*480.,391.+9.*I},7.,89.,4.,Trim);
        Stroke(M,{-144.,S*480.,438.},154.,112.,10.,Trim);
    }
    Tube(M,Zinc,2.9,9,0.,{{-122.,-616.,383.},{-122.,-616.,590.}});
    for (int I=0;I<5;++I)
        Stroke(M,{-122.,-616.,523.+I*14.},3.,141.-I*18.,3.,Steel);
}

// Поздняя осень. На берёзах остались отдельные жёлтые листья. Пучки
// тонких веток видны сквозь крону, их концы опускаются под своим весом.
constexpr Finish Twig{0x28180e,.94f,.014f},Ochre{0xbd701a,.87f,.005f};

inline void Sprig(Mesh& M,Noise& N,Point Start,Point End,double R,Finish F)
{
    // У тонкой ветки треугольное сечение. К концу толщина уменьшается.
    const Point D=Unit(Minus(End,Start));
    const Point A=Unit(Cross(D,std::abs(D.X)<.9 ? Point{1.,0.,0.}:Point{0.,1.,0.}));
    const auto B=Cross(D,A);
    const auto K=Mesh::Index(M.Vertices.size());
    for (unsigned I=0;I<3;++I)
    {
        const double T=2.*Pi*I/3.;
        const Point W=Plus(Scale(A,std::cos(T)),Scale(B,std::sin(T)));
        M.Add(Plus(Start,Scale(W,R)),W,Tone(F,.79));
        M.Add(Plus(End,Scale(W,R*.27)),W,F);
        const auto U=K+I*2,V=K+(I+1)%3*2;
        M.Indices.insert(M.Indices.end(),{U,U+1,V,V,U+1,V+1});
    }
    if (R>1.7) return;
    const double Phase=N.Next()*Pi*2.;
    const auto Dye=Tone(N.Next()>.3 ? Ochre:Birch,.36+.84*N.Next());
    for (int I=0;I<7;++I)
    {
        const double T=Phase+I*2.41,Len=6.+6.*N.Next();
        const auto P=Plus(Start,Scale(Minus(End,Start),.21+.116*I+.07*N.Next()));
        const Point Q{Len*std::cos(T),Len*std::sin(T),Len*(N.Next()-1.04)};
        const Point Half{-.37*Q.Y,.37*Q.X,2.*(N.Next()-.5)};
        const auto C=Plus(P,Scale(Q,.39)),AxisN=Unit(Cross(Q,Half));
        const auto V=Mesh::Index(M.Vertices.size());
        const auto L=Tone(Dye,.67+.73*N.Next());
        M.Add(P,AxisN,Tone(L,.65));M.Add(Plus(C,Half),AxisN,L);
        M.Add(Plus(P,Q),AxisN,Tone(L,1.32));M.Add(Minus(C,Half),AxisN,L);
        M.Indices.insert(M.Indices.end(),{V,V+1,V+2,V,V+2,V+3});
    }
}

inline void Shrub(Mesh& M,Noise& N,Point Base)
{
    for (int I=0;I<8;++I)
    {
        const double T=2.4*I+N.Next()*.74,W=34.+68.*N.Next();
        const auto P=Plus(Base,{W*std::cos(T),W*std::sin(T),45.+88.*N.Next()});
        Sprig(M,N,Base,P,1.45,Twig);
        const auto Q=Plus(Base,Scale(Minus(P,Base),.54));
        Sprig(M,N,Q,Plus(P,{N.Next()*84.-42.,N.Next()*96.-48.,18.}),.71,Twig);
    }
}

inline void Sapling(Mesh& M,Noise& N,Point P,double H)
{
    const double Lean=(N.Next()-.5)*113.;
    const auto Bark=Tone(Chalk,.49+.33*N.Next());
    const auto At=[&](double Z){return Plus(P,{Lean*Z,0.,Z*H});};
    Tube(M,Bark,9.8,9,0.,{At(0.),At(.39)});
    Sprig(M,N,At(.39),At(1.),10.,Bark);
    Tube(M,Twig,10.2,9,0.,{At(0.),At(.085)});
    for (int J=0;J<12;++J)
    {
        const double V=.10+.022*J+.011*N.Next();
        Tube(M,Tone(Slate,.56+N.Next()),9.92,9,0.,{At(V),At(V+.005*N.Next()+.002)});
    }
    for (int J=0;J<15;++J)
    {
        const double A=J*2.408+P.Y*.31,T=.27+.043*J;
        const double L=H*(.25+.14*N.Next())*(1.-T*.82);
        const Point Tip=Plus(At(T),{L*std::cos(A),L*std::sin(A),H*(.075+.132*N.Next())});
        Sprig(M,N,At(T),Tip,(1.-T)*4.+1.25,Twig);
        for (int I=0;I<4;++I)
        {
            const double B=A+(I%2 ? 1.:-1.)*(.32+N.Next());
            const auto Start=Plus(At(T),Scale(Minus(Tip,At(T)),.4+.2*I));
            const double S=32.+L*.28;
            const auto Bend=Plus(Start,{S*std::cos(B),S*std::sin(B),21.+67.*N.Next()});
            Sprig(M,N,Start,Bend,1.24,Twig);
            for (double Side:{-1.,1.})
            {
                const double C=B+.47*Side;
                const auto End=Plus(Bend,{S*.68*std::cos(C),S*.68*std::sin(C),-9.-69.*N.Next()});
                Sprig(M,N,Bend,End,.64,Twig);
            }
        }
    }
}

inline void Neighbourhood(Mesh& M,Noise& N)
{
    // Старая штукатурка трёхэтажек за палисадниками.
    for (int I=-2;I<=2;++I)
    {
        const double X=3110.+533.*N.Next(),Y=I*1670.,H=I%2 ? 935.:635.;
        const auto Base=Tone(I%2 ? Lint:Celadon,.71+.31*N.Next());
        Stroke(M,{X+430.,Y,H*.5},860.,1470.,H,Base);
        Stroke(M,{X+430.,Y,H+14.},920.,1510.,29.,Slate);
        Stroke(M,{X+250.,Y-472.,H+69.},157.,144.,119.,Cement);
        Stroke(M,{X+250.,Y-472.,H+130.},178.,163.,12.,Trim);
        for (int J=-2;J<=2;++J) for (int K=0;K<(I%2 ? 3:2);++K)
        {
            const double Z=175.+K*302.,W=Y+J*281.;
            Stroke(M,{X-4.,W,Z},8.,175.,162.,Chalk);
            Stroke(M,{X-9.,W,Z},3.,160.,146.,Tone(Pane,.43+.88*N.Next()));
            Stroke(M,{X-12.,W+20.,Z},5.,9.,150.,Chalk);
            Stroke(M,{X-12.,W,Z+39.},5.,163.,7.,Chalk);
            Stroke(M,{X-18.,W,Z-80.},36.,186.,8.,Tone(Cement,.83));
        }
    }
    for (double S:{-1.,1.})
    {
        for (int I=0;I<4;++I)
            Sapling(M,N,{222.+I*434.,S*(2520.+610.*N.Next()),-2.},726.+314.*N.Next());
        for (int I=0;I<13;++I)
            Shrub(M,N,{I*184.,S*(2040.+240.*N.Next()),-2.});
    }
    for (int I=-6;I<=6;++I)
    {
        const double Y=I*594.+151.;
        Sapling(M,N,{1800.+280.*N.Next(),Y,-2.},656.+425.*N.Next());
        for (int J=0;J<3;++J)
            Shrub(M,N,{1764.+331.*N.Next(),Y+187.*J,-2.});
    }
    // На ближней кромке травы отдельные сухие стебли.
    for (int I=0;I<400;++I)
    {
        const double X=1541.+211.*N.Next(),Y=(N.Next()-.5)*3920.;
        const auto K=Mesh::Index(M.Vertices.size());
        const auto F=Tone(Grass,.5+.82*N.Next());
        M.Add({X,Y,-2.},{-1.,0.,0.},F);
        M.Add({X,Y+4.,-2.},{-1.,0.,0.},F);
        M.Add({X+3.,Y-5.+19.*N.Next(),12.+32.*N.Next()},{-.8,0.,.6},Tone(F,1.85));
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2});
    }
    for (int I=-1;I<=1;++I)
    {
        const double Y=350.+2140.*I;
        Tube(M,Trim,9.,10,0.,{{1610.,Y,0.},{1610.,Y,697.}});
        Stroke(M,{1610.,Y,674.},23.,128.,9.,Trim);
        Tube(M,Steel,4.5,8,34.,{{1610.,Y,541.},{1520.,Y,615.},{1390.,Y,615.}});
        Shell(M,{1392.,Y,621.},Axis::Bottom,31.,88.,16.,10.,Zinc,3,3.);
        if (I==1) continue;
        for (int J=0;J<2;++J) for (int L=0;L<9;++L)
        {
            const auto Span=[&](double U){return Point{1610.,Y+2140.*U,660.+J*26.-215.*U*(1.-U)};};
            Tube(M,Wire,1.12,5,0.,{Span(L/9.),Span((L+1.)/9.)});
        }
    }
}

inline void Morning(Mesh& M)
{
    // Светлее у восточной кромки, холоднее к зениту.
    constexpr int Segments=76;
    for (int J=0;J<=14;++J) for (int I=0;I<=Segments;++I)
    {
        const double A=I*2.*Pi/Segments,T=J*.115-.13;
        const Point D{std::cos(A)*std::cos(T),std::sin(A)*std::cos(T),std::sin(T)};
        const double Warm=std::exp(5.*(.59*D.X-.79*D.Y+.16*D.Z-1.));
        const double Cloud=.17*std::sin(7.*A+4.*T)+.11*std::cos(13.*A-9.*T);
        const double Pale=std::exp(-6.*T*T)*(1.+T*Cloud);
        const unsigned R=unsigned(std::min(255.,51.+128.*Pale+78.*Warm));
        const unsigned G=unsigned(std::min(255.,96.+102.*Pale+28.*Warm));
        const unsigned B=unsigned(155.+56.*Pale-22.*Warm);
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(Scale(D,6600.),Scale(D,-1.),{(R<<16)+(G<<8)+B,.97f,.001f});
        if (I && J) M.Indices.insert(M.Indices.end(),{K-Segments-2,K-Segments-1,K,K-Segments-2,K,K-1});
    }
    const auto Top=Mesh::Index(M.Vertices.size());
    M.Add({0.,0.,6600.},{0.,0.,-1.},{0x33609b,.97f,.001f});
    for (int I=0;I<Segments;++I) M.Indices.insert(M.Indices.end(),{Top-I-2,Top-I-1,Top});
}
}

inline Mesh Set()
{
    Mesh M;
    Yard::Noise N{930724};
    Yard::Approach(M,N);
    Yard::Portico(M,N);
    Yard::Perimeter(M,N);
    Yard::Neighbourhood(M,N);
    Yard::Morning(M);
    return M;
}

inline Mesh Slide()
{
    Mesh M;
    Yard::Leaf(M);
    return M;
}
}
