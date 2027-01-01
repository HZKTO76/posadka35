// №82. «Привал» у гаражей на Молодёжной. Сантиметры UE, фасад смотрит
// на −X. Защитное стекло и световой силуэт двигаются под неподвижной рамой.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaGift::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
constexpr Finish Spruce{0x0f3533,.54f,.05f},Wash{0x226560,.39f,.075f},
    Tar{0x091519,.72f,.01f},Hinge{0x364349,.41f,.48f},Rust{0x602e13,.79f,.22f},
    Flint{0x323843,.93f,.01f},Lime{0x797267,.94f,0.f},Clinker{0x782b17,.89f,.01f},
    Butter{0xffda8c,.22f,.01f},Clay{0xc96131,.51f,.015f},Glaze{0xddcda9,.36f,.046f},
    Moss{0x29453c,.65f,.01f},Navy{0x12222d,.37f,.013f},GoldLeaf{0xd28b34,.32f,.45f};

inline void Bolt(Mesh& M,double X,double Y,double Z)
{
    Plaque(M,{X,Y,Z},1.14,1.14,.35,.57,Steel,3);
    Stroke(M,{X-.356,Y,Z},.021,.68,.118,Tar);
}

inline Mesh Walls()
{
    Mesh M;
    // Старая кладка по сторонам пристройки. Сдвиг в полкирпича
    // с неполным рядом у косяков. Вода темнит цоколь под сливами.
    Stroke(M,{136.,0.,206.},20.,1410.,423.,Lime);
    Noise Pits{8201};
    for (double S:{-1.,1.})
    {
        for (int J=0;J<42;++J)
        {
            const double Z=37.+J*8.64;
            for (double Y=268.-(J%2)*13.;Y<708.;Y+=26.)
            {
                if (Y>393. && Z>103. && Z<234.) continue;
                const double D=1.27+.67*Pits.Next();
                const auto F=Shade(Clinker,(.58+.62*Pits.Next())*std::min(1.,.4+Z/163.));
                if (Y<335. || J<10)
                    Plaque(M,{126.27,Y*S,Z},25.27,7.76,D,.52,F,1);
                else Stroke(M,{126.21-D*.5,Y*S,Z},D,25.23,7.71,F);
            }
        }
        Shell(M,{126.1,S*483.,14.},Axis::Face,437.,36.,8.,1.,Flint,2,.39);
        Tube(M,Hinge,5.32,13,14.,{{105.,S*296.,14.},{115.,S*296.,31.},
            {115.,S*296.,304.},{99.,S*296.,326.},{99.,S*296.,390.}});
        for (double Z:{38.,144.,249.})
        {
            Shell(M,{115.,S*296.,Z},Axis::Top,11.9,11.9,2.4,5.95,Trim,4,.34);
            Stroke(M,{117.,S*296.,Z+1.},4.,15.,2.,Steel);
        }
        for (int J=0;J<2;++J)
        {
            const double Y=(457.+157.*J)*S;
            Shell(M,{126.1,Y,169.},Axis::Face,156.,142.,4.6,1.1,Hinge);
            for (double D:{-1.,1.})
            {
                Stroke(M,{121.,Y+D*37.,169.},2.,69.,133.,J ? Navy:Tar);
                Stroke(M,{119.7,Y+D*37.,206.},1.34,72.,4.9,Hinge);
            }
            Stroke(M,{117.,Y,96.},18.,161.,3.2,Steel);
        }
        const double Y=251.*S;
        Tube(M,Hinge,2.71,12,8.,{{-40.,Y,243.},{-40.,Y,257.},{119.,Y,257.}});
        Tube(M,Spruce,2.14,10,0.,{{115.,Y,206.},{-40.,Y,254.}});
    }
    // Жгут наружного питания в оцинковке. У распаечной коробки
    // отдельный отвод идёт к выключателю лампы.
    Tube(M,Tar,1.22,13,7.,{{106.,-307.,184.},{106.,-284.,186.},
        {110.,-236.,188.},{112.,-130.,182.},{112.,-130.,231.},{112.,-84.,231.}});
    Shell(M,{118.,-130.,188.},Axis::Face,20.,27.,11.,1.84,Hinge,4,.74);
    Shell(M,{107.,-130.,188.},Axis::Face,20.,27.,1.94,1.58,Trim,4,.51);
    Plaque(M,{104.93,-130.,188.},12.,12.,.31,1.19,Butter);
    Pen{M,{104.5,-130.,188.}}.Line(.85,Tar,{{1.,4.},{-2.,-.5},{2.,0.},{-.8,-4.}});
    for (double Y:{-137.,-123.}) for (double Z:{178.,198.}) Bolt(M,105.,Y,Z);
    // Нащельники, дощатые простенки и пристроенный козырёк.
    Stroke(M,{122.5,0.,138.},7.,531.,281.,Tar);
    Stroke(M,{122.,0.,50.},8.,210.,100.,Spruce);
    for (int J=-5;J<=5;++J)
        Plaque(M,{118.25,J*17.,48.},16.77,95.,1.1,.53,J%3 ? Wash:Spruce);
    for (int I=-17;I<=17;++I)
    {
        if (I>-7 && I<7) continue;
        const double Y=I*15.19;
        Plaque(M,{119.4,Y,131.},14.95,261.,1.+.33*Pits.Next(),.43,Shade(Spruce,.73+.49*Pits.Next()),2);
        for (int J=0;J<6;++J)
        {
            const double U=Y+11.*(Pits.Next()-.5),Z=Pits.Next()*187.+35.;
            Pen{M,{118.001,U,Z}}.Line(.09+.22*Pits.Next(),J%3 ? Moss:Tar,{{0.,-27.},{.41,-9.},{.22,22.}});
        }
    }
    Shell(M,{37.,0.,260.},Axis::Top,551.,162.,5.,1.3,Hinge,3,.81);
    for (int I=-23;I<=23;++I)
        Stroke(M,{37.,I*11.82,266.},161.,1.7,3.27,Trim);
    Shell(M,{-42.,0.,260.},Axis::Face,559.,14.,5.,1.4,Spruce,3,.61);
    Stroke(M,{39.,0.,257.},153.,548.,6.,Spruce);
    for (int I=-10;I<=10;++I)
        Plaque(M,{36.,I*25.,254.1},24.68,151.,1.7,.57,I%3 ? Elm:Ash,2,Axis::Bottom);
    return M;
}

// На диагональных планах между боксом и торцом «Привала»
// видна вся улица. Несколько слоёв силуэтов на расстоянии 9–28 м.
inline void Fir(Mesh& M,Point P,double Scale,Noise& Seed)
{
    constexpr Finish Deep{0x081619,.87f,.004f},Needle{0x132223,.85f,.006f};
    const auto At=[&](double X,double Y,double Z){return Plus(P,{Scale*X,Scale*Y,Scale*Z});};
    Tube(M,Grain,6.31*Scale,8,0.,{At(0.,0.,0.),At(0.,0.,496.)});
    for (int J=0;J<23;++J)
    {
        const double Z=141.+16.43*J,L=(.41+.58*Seed.Next())*(121.-4.63*J);
        const double A=2.4*J+Seed.Next()*4.;
        for (int K=0;K<4;++K)
        {
            const double B=A+K*1.56,C=std::cos(B),S=std::sin(B);
            const double Rise=21.*Seed.Next(),Phase=13.28*Seed.Next();
            const auto F=Shade(K%2 ? Deep:Needle,.76+.55*Seed.Next());
            Drapery(M,17,4,[&](double U,double V)
            {
                const double Edge=.47+.21*std::sin(37.*U+Phase)+.085*std::cos(19.*U+K);
                const double Tail=U*(L+8.),W=(V-.5)*Edge*(1.1-U)*L*1.3;
                return At(Tail*C+W*S,Tail*S-W*C,Z+Rise-28.*U-1.09*std::abs(W)+13.*U*U*U+1.15*std::sin(17.*U+Phase));
            },[&](double U,double V){return Shade(F,.58+.51*U+.36*std::sin(V*Pi));});
        }
    }
}

inline void Outskirts(Mesh& M)
{
    constexpr Finish Mist{0x334354,.87f,.012f},NightGlass{0x182935,.41f,.006f},
        Ice{0x93acbb,.34f,.013f},Lamps{0xec9542,.26f,.008f};
    Noise R{820353};
    for (double S:{-1.,1.})
    {
        // На краю настила сливная отбортовка, за ней гравий до обочины.
        Stroke(M,{-285.,1627.*S,-9.},1770.,1950.,13.,Flint);
        Stroke(M,{-428.,1631.*S,-2.1},346.,1718.,3.,Flint);
        Stroke(M,{-67.,707.*S,-2.},373.,5.,4.3,Steel);
        for (int I=0;I<7;++I)
        {
            const double Y=(984.+I*234.)*S;
            Stroke(M,{-336.,Y,-.52},9.,58.,.43,Lime);
            Shell(M,{-258.,Y-102.*S,-2.9},Axis::Top,233.,18.,4.66,1.22,Flint,3,.77);
        }
        for (int I=0;I<13;++I)
        {
            const double X=I*160.-1113.,Y=(2380.+33.*std::sin(.3*I))*S;
            const double Roof=590.+113.*std::sin(I*.24+S);
            Stroke(M,{X,Y,Roof*.5},165.,297.,Roof,Shade(Mist,.74+.16*R.Next()));
            Stroke(M,{X,Y,Roof},165.,321.,13.,Flint);
            for (int J=0;J<3;++J)
            {
                const double Z=93.+152.*J,D=Y-151.*S;
                const auto F=R.Next()>.61 ? (R.Next()>.34 ? Lamps:Ice):NightGlass;
                Stroke(M,{X,D,Z},104.,9.,104.,Hinge);
                for (double K:{-1.,1.})
                    Stroke(M,{X+23.*K,D-5.*S,Z},42.,2.7,97.,Shade(F,.71+.26*R.Next()));
                Stroke(M,{X,D-8.*S,Z+19.},98.,5.,4.16,Flint);
                Stroke(M,{X,D-9.*S,Z-52.},114.,17.,4.2,Mist);
            }
        }
        // Волнистый забор за ёлками. Сторона коробки дома развёрнута
        // к улице, чтобы при смене плеча был виден торец и профиль крыши.
        for (double D:{-1.,1.})
        {
            const double X=D<0. ? -640.:246.;
            Stroke(M,{X,1440.*S,83.},11.,1097.,187.,Moss);
            Stroke(M,{X,1440.*S,4.},36.,1097.,14.,Flint);
            for (int J=0;J<38;++J)
            {
                const double Z=91.+R.Next()*2.,Y=(909.+J*28.7)*S;
                Stroke(M,{X-7.*D,Y,Z},7.,2.9,2.*Z,Shade(Mist,.51+.11*R.Next()));
            }
            Stroke(M,{X,1439.*S,181.},18.,1101.,6.1,Hinge);
            Fir(M,{X+137.*D,1082.*S,-4.},.82+.21*R.Next(),R);
        }
        Fir(M,{-64.,1634.*S,-4.},1.1+.29*R.Next(),R);
        Fir(M,{101.,1739.*S,-4.},.83+.09*R.Next(),R);
        const double Y=S*944.;
        Tube(M,Hinge,6.41,10,0.,{{-223.,Y,-5.},{-223.,Y,437.}});
        Tube(M,Trim,2.12,9,34.,{{-223.,Y,368.},{-223.,Y,459.},{-337.,Y,459.}});
        Tube(M,Tar,1.,7,184.,{{-223.,Y,409.},{-421.,Y-S*250.,363.},{-559.,342.*S,382.}});
        Tube(M,Tar,1.,7,302.,{{-223.,Y,409.},{-231.,Y+S*587.,338.},{-281.,S*2231.,451.}});
        Shell(M,{-343.,Y,464.},Axis::Bottom,42.,84.,16.,13.,Steel,4,2.1);
        Shell(M,{-343.,Y,448.},Axis::Bottom,37.,79.,7.27,12.,Butter,6,3.);
        for (int J=-2;J<=2;++J)
            Stroke(M,{-343.+J*14.,Y,443.},2.,38.,5.,Steel);
        // Сетка ограждения на торце настила с частыми тёмными стойками.
        for (int J=0;J<5;++J)
        {
            const double X=-225.+77.*J;
            Tube(M,Hinge,2.7,9,0.,{{X,698.*S,0.},{X,698.*S,88.}});
            for (double D:{-1.,1.}) Stroke(M,{X,698.*S+D*2.,22.},4.,.74,16.,Rust);
        }
        for (double Z:{36.,87.}) Tube(M,Trim,2.3,10,0.,{{-231.,698.*S,Z},{91.,698.*S,Z}});
    }
}

inline Mesh Porch()
{
    Mesh M;
    Stroke(M,{-247.,0.,-12.},741.,1416.,18.,Flint);
    Noise Sand{824};
    for (int J=0;J<22;++J)
    {
        const double X=110.-J*16.71;
        const double End=J%2 ? 314.:-173.;
        for (double S:{-1.,1.})
        {
            const double Y=(S*706.+End)*.5;
            const auto GrainTone=Shade(Scratch,(.32+.39*Sand.Next())*(X<-151. ? .57:1.));
            Shell(M,{X,Y,-4.},Axis::Top,std::abs(End-S*706.)-.41,16.51,4.,.36,GrainTone,1,.22);
        }
        if (X<-241.) continue;
        for (int K=0;K<49;++K)
        {
            const double H=54.*Sand.Next()+1.,Z=.012+.001*K;
            const double Y=370.*(Sand.Next()*2.-1.);
            Pen{M,{X+(Sand.Next()-.5)*14.5,Y,Z},true}.Line(.071+.19*Sand.Next(),K%3 ? Grain:Scratch,
                {{-H,.1},{-.62*H,-.17},{.11*H,.09},{H,.12}});
        }
        for (int K=-2;K<=2;++K)
            Plaque(M,{X+4.,K*89.,.002},.91,.91,.068,.455,Hinge,2,Axis::Top);
    }
    Stroke(M,{-408.,0.,-6.4},522.,1598.,10.2,Flint);
    // Тёмные боксы за плечами в обратном плане. Свет дежурки,
    // торцы крыши и провисание воздушной линии.
    Stroke(M,{-620.,0.,140.},19.,1780.,284.,Navy);
    for (int I=-2;I<=2;++I)
    {
        const double Y=I*334.;
        Stroke(M,{-606.,Y,137.},10.,329.,264.,Hinge);
        for (double S:{-1.,1.})
        {
            Plaque(M,{-601.,Y+S*78.,128.},155.,242.,2.9,1.43,I%2 ? Moss:Tar,2,Axis::Back);
            for (int J=1;J<=7;++J) Stroke(M,{-597.,Y+S*19.3*J,128.},2.41,2.1,229.,Panel);
        }
        Stroke(M,{-593.,Y,265.},18.,334.,6.,Steel);
        Shell(M,{-586.,Y,258.},Axis::Bottom,45.,12.,2.,1.2,I%3 ? Flint:Butter,3,.47);
    }
    for (double S:{-1.,1.}) Tube(M,Tar,.81,6,132.,{{-583.,S*847.,364.},
        {-589.,S*356.,303.},{-580.,0.,331.}});
    Outskirts(M);
    // По другую сторону дороги свет остаётся только в нескольких квартирах.
    // Цвет ламп, закрытые форточки, шторы и высота домов не синхронизированы.
    constexpr Finish BlueNight{0x06101c,.8f,.01f},Mist{0x23333e,.93f,.01f},
        Dawn{0x5c808d,.3f,.02f},Warm{0xf1a54d,.4f,.007f};
    for (int K=-1;K<=1;++K)
    {
        const double X=-986.+53.*K,Y=K*835.,Top=681.+67.*K;
        Stroke(M,{X-59.,Y,Top*.5},118.,844.,Top,BlueNight);
        Stroke(M,{X+4.,Y,Top},53.,846.,27.,Hinge);
        for (int I=-3;I<=3;++I)
        {
            for (int J=0;J<2;++J)
            {
                const double Z=Top-96.-139.*J,U=Y+I*113.;
                Stroke(M,{X+1.,U,Z},13.,87.,99.,Mist);
                const double Lit=Sand.Next();
                const auto Tint=Lit<.44 ? Tar:Lit<.67 ? Dawn:Lit<.89 ? Clay:Warm;
                for (double S:{-1.,1.})
                    Stroke(M,{X+8.7,U+20.*S,Z},4.,36.,91.,Shade(Tint,.65+.41*Sand.Next()));
                Stroke(M,{X+14.,U,Z+22.},4.,85.,3.9,Mist);
                Stroke(M,{X+14.,U,Z-44.},14.,96.,5.6,Mist);
            }
        }
    }
    // Гусиные шейки у ворот, растяжка, провод в изоляторах.
    for (double S:{-1.,1.})
    {
        const double Y=342.*S;
        Tube(M,Hinge,5.6,12,0.,{{-559.,Y,-3.},{-559.,Y,433.}});
        Tube(M,Steel,2.47,11,47.,{{-559.,Y,386.},{-559.,Y,461.},{-482.,Y,461.},{-482.,Y,438.}});
        Stroke(M,{-559.,Y,322.},17.,33.,5.6,Hinge);
        M.Part({-482.,Y,443.},Axis::Bottom,0.,0.,7,{{0.,3.,-55.,Steel},
            {4.,4.,-9.,Hinge},{13.,20.,-53.,Wash},{15.,20.,5.,Spruce},
            {15.2,15.,81.,Glaze},{17.,8.,54.,Butter},{19.,5.4,46.,Butter},{19.6,3.24,67.,Butter}});
    }
    // Пыльные стыки асфальта и тёмные следы колёс на подъезде к воротам.
    for (int J=-4;J<=4;++J)
    {
        const double Y=J*171.,X=-387.+32.*Sand.Next();
        Stroke(M,{-429.,Y,-.9},353.,170.67,1.8,Shade(Flint,.54+.11*Sand.Next()));
        for (int I=0;I<16;++I)
        {
            const double D=Y+151.*(Sand.Next()-.5);
            Pen{M,{X+54.*std::sin(I),D,.021+.004*I},true}.Line(.2+.62*Sand.Next(),Tar,
                {{-13.,.2},{2.,.8},{7.,-3.5},{24.,-1.4}});
        }
    }
    for (int I=-3;I<=3;++I)
    {
        const double Y=246.*I;
        Shell(M,{-258.,Y,-2.},Axis::Top,245.4,17.5,4.2,1.12,Flint,3,.82);
        Stroke(M,{-336.,Y,.046},9.,57.,.051,Shade(Lime,.62));
    }
    return M;
}

// Зернистое стекло рисуется одним матовым слоем. Размытая проекция
// силуэта собирается из зон полутени. Неровности стекла меняют контур.
inline Mesh Frost()
{
    Mesh M;
    Drapery(M,145,73,[](double U,double V)
    {
        return Point{118.68+.014*std::sin(247.*U+5.*V)+.021*std::cos(114.*V),216.*U-108.,103.+103.*V};
    },[](double U,double V)
    {
        const double Y=216.*U-108.,Z=103.+103.*V;
        const double X=Y-20.+1.15*std::sin(.53*Z)+.84*std::sin(Y*.84+Z*.39);
        const double Head=std::hypot(X/12.6,(Z-165.-.11*X)/16.3);
        const double Shoulder=std::hypot((X+5.)/34.,(Z-123.-.16*X)/25.);
        const double Neck=std::hypot((X+1.)/10.,(Z-145.)/17.);
        const double Fog=.5+.5*std::tanh(4.34*(std::min({Head,Shoulder,Neck})-1.));
        const double Fall=std::clamp(1.-std::hypot(Y*.0047,(Z-175.)*.0064),0.,1.);
        const double Flaw=.045*std::sin(244.*U+Z*.47)+.021*std::cos(Z*.96-Y*2.);
        return Shade(Butter,(.39+.56*Fall+Flaw)*(.14+.86*Fog));
    });
    return M;
}

inline Mesh Hatch()
{
    Mesh M;
    // Перемычки, направляющие, резинки. Левая секция закрыта,
    // у правой роллета опущена на четверть поверх рифлёного стекла.
    for (double S:{-1.,1.})
    {
        Shell(M,{119.,S*96.,156.},Axis::Face,8.,107.,8.,.69,Steel,3,.38);
        Stroke(M,{110.96,S*95.,156.},.29,2.19,104.,Rubber);
        for (double Z:{109.,150.,201.}) Bolt(M,110.86,S*98.,Z);
        Tube(M,Hinge,1.43,12,8.,{{116.,S*86.,47.},{116.,S*86.,96.},{66.,S*86.,96.}});
        Tube(M,Steel,1.01,9,0.,{{116.,S*86.,53.},{72.,S*86.,96.}});
    }
    // Перекрываем восемь сантиметров скольжения матового стекла по краям.
    for (double S:{-1.,1.}) Stroke(M,{118.24,S*107.,156.},.66,25.,107.,Spruce);
    Shell(M,{118.4,-55.,156.},Axis::Face,79.,105.,4.,.91,Tar);
    for (int I=0;I<20;++I)
    {
        const double Z=106.65+5.13*I;
        const bool Full=I>=16;
        const double Y=Full ? 0.:-55.;
        const double W=Full ? 189.:75.;
        Shell(M,{114.69,Y,Z},Axis::Face,W,4.98,1.12,.45,Shade(Hinge,1.+.056*std::cos(I*5.)),2,.29);
        Stroke(M,{113.48,Y,Z+1.67},.35,W-.23,.73,Steel);
    }
    Shell(M,{116.,-17.,156.},Axis::Face,4.2,105.,5.6,.58,Spruce);
    Shell(M,{116.,36.,185.69},Axis::Face,111.,4.,4.17,.46,Hinge);
    Stroke(M,{114.,0.,211.},10.,203.,11.,Spruce);
    // Шляпки на прижимной кромке роллеты.
    for (int I=0;I<5;++I)
    {
        const double Y=-9.+I*23.;
        Bolt(M,111.77,Y,185.7);

    }
    // Капли на внешней кромке. На середине сухой след от резинового скребка.
    Noise Rain{8251};
    for (int J=0;J<115;++J)
    {
        const double Y=88.*Rain.Next();
        const double Z=111.+69.*Rain.Next();
        if (Y<71. && Z>123. && J%8) continue;
        const double R=.083+.174*Rain.Next();
        Plaque(M,{118.59,Y,Z},2.*R,2.*R*(1.+Rain.Next()),R,R,J%3 ? Glaze:Hinge,2);
    }
    // Настил из бука, потемневшие следы горячих кружек и выбитый лак.
    Shell(M,{92.,0.,98.},Axis::Top,200.,54.,5.92,1.46,Elm,5,.57);
    Drapery(M,226,62,[](double U,double V){return Point{65.44+53.12*V,198.*U-99.,104.};},
        [](double U,double V)
    {
        const double Y=198.*U-99.,X=65.44+53.12*V;
        const double R=std::abs(std::hypot(Y+57.,X-81.)-4.27);
        const double Vein=V*180.+.48*std::cos(Y*.18)+.88*std::sin(Y*.074+V*15.);
        const double Wear=std::exp(-14.*V)*(.5+.39*std::sin(U*32.)+.24*std::sin(Y*6.35));
        const double Split=std::pow(std::abs(std::sin(13.6*V+.04*std::sin(U*21.))),42.);
        const double K=.87+.22*std::sin(Vein)+.12*std::cos(2.11*Vein)-.54*std::exp(-5.*R*R)
            -.28*Split+.44*Wear+.125*std::cos(74.*Y+16.*X)+.16*std::sin(17.*V+.09*Y);
        return Shade(Finish{0x703419,float(.51+.17*Wear),.028f},K);
    });
    // Истёртая передняя кромка, тёмные штрихи ножа, светлая щепа.
    Noise Nicks{8263};
    for (int K=0;K<382;++K)
    {
        const double U=(Nicks.Next()-.5)*163.;
        const double V=66.+48.*std::pow(Nicks.Next(),2.);
        const double R=.41+std::pow(Nicks.Next(),2.)*12.;
        const double T=Nicks.Next()*.076+.032;
        Pen{M,{V,U,104.007+.000041*K},true}.Line(T,K%4 ? Grain:Paper,
            {{-R,.11},{-.42*R,-.08},{R*.61,.15},{R,-.19}});
    }
    for (int I=0;I<16;++I)
    {
        const double U=-5.+Nicks.Next()*7.,V=67.+Nicks.Next()*6.;
        const double L=.41+Nicks.Next()*3.;
        Pen{M,{V,U,104.027+.0001*I},true}.Line(.052,I%5 ? Elm:Scratch,{{-L,1.1},{1.,.1},{L+1.4,-.4}});
    }
    // Оборванные кольца под стаканами, капли чая между ними.
    for (double S:{-1.,1.})
    {
        const double Y=S*37.,X=S>0 ? 88.14:84.66;
        for (int I=0;I<42;++I)
        {
            const double A=2.*Pi*I/42.,B=A+.16;
            if (Nicks.Next()<.26) continue;
            Pen{M,{X,Y,104.044},true}.Line(.21*Nicks.Next()+.09,Shade(Grain,.96+.43*Nicks.Next()),
                {{3.99*std::cos(A),3.99*std::sin(A)},{4.*std::cos(B),4.*std::sin(B)}});
        }
        for (int I=0;I<21;++I)
        {
            const double R=Nicks.Next()*.26+.037;
            Plaque(M,{X-3.-Nicks.Next()*9.,Y-S*Nicks.Next()*6.,104.003},2.*R,2.*R,.049,R,Lacquer,2,Axis::Top);
        }
    }
    Shell(M,{65.15,0.,100.74},Axis::Face,198.,3.6,.44,.55,Trim);
    for (int T=-4;T<=4;++T) Bolt(M,64.71,23.*T,100.7);
    return M;
}
}
}
