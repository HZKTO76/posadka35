// Компоновка F8CV для M150. Сантиметры UE, +X вперёд, +Y к пассажиру.
// Моторный отсек остаётся в панели 4, нижние магистрали на остове.
#pragma once
#include "P35Niva.h"
#include <initializer_list>

namespace PosadkaBake::MatizMotor
{
using Niva::Vec;
using Niva::Surface;
using Niva::Forward;
using Niva::Right;
using Niva::Up;
using Niva::Steel;
using Niva::Black;
using Niva::Barrel;
using Niva::Dark;
using Niva::Seal;
using Niva::Pi;

constexpr Surface Alloy{1,0x6e6f6a,.52f,.71f},Iron{1,0x31302c,.6f,.68f},
    Zinc{1,0x88887a,.27f,.78f},Nickel{1,0xb1b8b6,.24f,.82f},
    Brass{1,0x80603a,.36f,.67f},Oxide{1,0x392317,.63f,.56f},
    Oil{1,0x161715,.59f,.19f},Tank{1,0xc9c5a6,.38f,.06f},
    Fluid{1,0x846334,.38f,.05f},Coolant{1,0x6a9689,.42f,.06f},
    Yellow{1,0xeb9a0a,.32f,.07f},Red{1,0x9a0a06,.38f,.07f},
    Blue{1,0x0e2549,.43f,.12f},Loom{1,0x111314,.56f,.12f};

struct Assembly
{
    // Общие примитивы мастерской, только секция MI_1, без растяжения базы.
    Niva::Car G{false,4};
    static double Length(Vec D) { return std::sqrt(D.Dot(D)); }
    static Vec Basis(Vec D) { return D.Cross(std::abs(D.Z)<.92 ? Up : Right).Unit(); }

    // Торец на видимых срезах болтов, штуцеров, шкивов и крышек.
    void End(Vec P,Vec N,double Radius,Surface Mat,int Sides)
    {
        const Vec X=Basis(N),Y=N.Cross(X);
        auto& M=G.Out[1];
        const auto First=std::uint32_t(M.Vertices.size());
        for (int K=-1;K<Sides;++K)
        {
            const double H=K*2.*Pi/Sides;
            const auto V=K<0 ? P : P+(X*std::cos(H)+Y*std::sin(H))*Radius;
            M.Vertices.push_back({{float(V.X),float(V.Y),float(V.Z)},{float(N.X),float(N.Y),float(N.Z)},
                {-12.f-Mat.R,-12.f-Mat.M},{std::uint8_t(Mat.RGB>>16),std::uint8_t(Mat.RGB>>8),
                std::uint8_t(Mat.RGB),255}});
            if (K>=0) M.Indices.insert(M.Indices.end(),{First,First+1+(K+1)%Sides,First+1+K});
        }
    }
    void Drum(Vec A,Vec B,double Radius,Surface Mat,int Sides=16)
    {
        G.Rod(A,B,Radius,Mat,Sides);
        End(A,(A-B).Unit(),Radius,Mat,Sides);
        End(B,(B-A).Unit(),Radius,Mat,Sides);
    }
    void Bolt(Vec P,Vec D,double R=.61)
    {
        Drum(P-D*.15,P+D*.06,R*1.28,Barrel,10);
        Drum(P+D*.05,P+D*(R*.73),R,Zinc,6);
    }
    void Cover(Vec P,double R,Surface Mat)
    {
        Drum(P-Up*.34,P+Up*.48,R*1.05,Seal);
        Drum(P+Up*.45,P+Up*1.61,R,Mat,24);
        Drum(P+Up*1.58,P+Up*1.74,R*.83,Mat,24);
        for (int K=0;K<12;++K)
        {
            const auto Q=P+Vec{std::cos(K*Pi/6.),std::sin(K*Pi/6.),0.}*R;
            G.Rod(Q+Up*.48,Q+Up*1.55,.123,Mat,6);
        }
    }

    // Закругляем углы и переносим сечение вдоль шланга. Между креплениями
    // шаг не превышает 5 см, чтобы трубки гнулись при ударе вместе с полом.
    void Line(double R,Surface Mat,std::initializer_list<Vec> Anchors,int Sides=8)
    {
        std::vector<Vec> Points{*Anchors.begin()};
        const auto To=[&](Vec P)
        {
            const auto Q=Points.back();
            const int Steps=int(std::ceil(Length(P-Q)/5.));
            for (int K=1;K<=Steps;++K) Points.push_back(Q+(P-Q)*(double(K)/Steps));
        };
        for (auto It=Anchors.begin()+1;It+1!=Anchors.end();++It)
        {
            const auto P=*It,A=*(It-1)-P,B=*(It+1)-P;
            const double D=std::min({Length(A)*.42,Length(B)*.42,1.6+R*2.7});
            const auto L=A.Unit()*D,H=B.Unit()*D;
            To(P+L);
            for (double T:{.25,.5,.75,1.}) To(P+L*((1.-T)*(1.-T))+H*(T*T));
        }
        To(*(Anchors.end()-1));
        std::vector<Vec> X,Y;
        for (std::size_t K=0;K<Points.size();++K)
        {
            const auto N=(Points[K+(K+1<Points.size())]-Points[K-(K>0)]).Unit();
            const auto U=K ? (X.back()-N*X.back().Dot(N)).Unit() : Basis(N);
            X.push_back(U);
            Y.push_back(N.Cross(U));
        }
        const int Steps=int(Points.size())-1;
        G.Grid(Mat,Steps,Sides,X.front(),[&](double T,double U)
        {
            const auto K=std::size_t(std::lround(T*Steps));
            return Points[K]+(X[K]*std::cos(U*2.*Pi)+Y[K]*std::sin(U*2.*Pi))*R;
        });
    }

    static constexpr double Pitch=8.36;
    void Block()
    {
        // Поперечный рядный трёхцилиндровый мотор. Ось коленвала вдоль Y.
        G.Box({112,12,21.7},{18.5,30.,13.},Iron,2.);
        G.Box({112,12,27.8},{20.,31.,1.2},Oil,.48);
        G.Box({112,12,38.9},{19.8,30.,21.6},Iron,1.1);
        G.Box({112,12,50.},{21.,31.,1.},Oil);
        G.Box({112,12,54.8},{21.4,31.6,8.9},Alloy,.92);
        G.Box({112,12,59.4},{18.6,31.8,.89},Seal,.24);
        G.Box({112,12,62.4},{17.6,31.4,5.64},Alloy,2.25);
        for (int J=-2;J<=2;++J)
            G.Box({111.8+1.38*J,15.9,65.28},{.66,19.1,.48},Zinc,.14);
        for (double X:{104.79,119.21}) for (double Y:{-1.6,11.9,25.6}) Bolt({X,Y,64.8},Up);
        Cover({112.,2.1,65.2},3.03,Black);
        G.Box({112.,2.1,67.09},{1.18,4.46,.65},Seal,.22);
        // Штампованный кожух ремня ГРМ, крышка и привод вспомогательных агрегатов.
        G.Box({112,29.3,46.},{15.3,4.85,31.8},Black,1.85);
        for (double Z:{33.,57.})
        {
            Drum({112.,26.8,Z},{112.,31.9,Z},7.18,Black,24);
            Drum({112.,31.8,Z},{112.,32.18,Z},5.92,Seal);
            Bolt({112.,32.18,Z},Right,1.);
        }
        Drum({112.,32.,33.},{112.,35.6,33.},5.7,Barrel,24);
        Bolt({112.,35.6,33.},Right,1.2);
        Drum({126.5,19.,39.},{126.5,32.4,39.},6.4,Alloy,24);
        Drum({126.5,32.4,39.},{126.5,35.6,39.},3.2,Black);
        Bolt({126.5,35.6,39.},Right,.89);
        for (int I=0;I<12;++I)
        {
            const double X=126.5+6.36*std::cos(I*Pi/6.),Z=39.+6.36*std::sin(I*Pi/6.);
            G.Rod({X,22.,Z},{X,29.8,Z},.50,Barrel,6);
        }
        for (double S:{-1.,1.})
            for (double Y:{33.4,34.1,34.8})
                G.Rod({112.-S*2.18,Y,33.+S*5.25},{126.5-S*1.22,Y,39.+S*2.96},.44,Seal);
        // Коробка, рёбра картера сцепления, полуоси и внутренние ШРУСы.
        Drum({109.,-13.,34.},{109.,-2.,34.},14.3,Alloy,24);
        G.Box({104.,-22.2,30.7},{24.,21.7,21.9},Iron,2.54);
        for (int K=0;K<6;++K) G.Box({105.,-15.1-K*2.93,31.6},{24.7,.63,20.92},Alloy,.28);
        for (double S:{-1.,1.})
        {
            // На панели двигателя остаётся внутренний шарнир. Жёсткий
            // стержень не доходит до поворотного кулака на полном вывороте.
            const auto CV=[&](double Y){return Vec{105.75,S*Y,26.6};};
            G.Rod({105.75,-18.,26.6},CV(47.1),1.57,Barrel,12);
            Drum(CV(41.5),CV(42.3),3.66,Iron,20);
            G.Grid(Seal,30,20,Forward,[&](double U,double V)
            {
                const double R=3.35-1.12*U-.33*std::cos(10.*Pi*U);
                return CV(42.1+5.1*U)+Vec{R*std::cos(2.*Pi*V),0.,R*std::sin(2.*Pi*V)};
            });
            Drum(CV(47.0),CV(47.8),2.11,Barrel,20);
            Drum(CV(47.1),CV(47.47),2.23,Zinc,20);
        }
    }

    void Manifolds()
    {
        Drum({92.5,-6.,55.},{92.5,25.,55.},4.26,Alloy);
        G.Box({111.,-8.1,55.},{12.,9.4,10.},Black,1.4);
        for (int I=-1;I<=1;++I)
        {
            const double Y=12.+Pitch*I;
            // Полуэллипс даёт один плавный поворот без пережатия трубы на вершине.
            G.Grid(Alloy,16,12,Forward,[&](double T,double U)
            {
                const double A=Pi*T,B=2.*Pi*U;
                const Vec C{97.25+4.75*std::cos(A),Y,55.+7.2*std::sin(A)};
                const Vec N=Vec{7.2*std::cos(A),0.,4.75*std::sin(A)}.Unit();
                return C+(N*std::cos(B)+Right*std::sin(B))*2.36;
            });
            Drum({99.5,Y,56.4},{102.2,Y,54.7},3.,Iron,12);
            Drum({101.,Y,54.7},{102.,Y,54.7},3.2,Zinc,12);
            // Свеча, колпачок и отдельный высоковольтный провод от трамблёра.
            Drum({121.8,Y,56.7},{124.6,Y,59.6},1.07,Seal,10);
            Line(.43,Blue,{{124.,Y,59.},{124.8,Y,64.+I},{121.8,Y-1.,65.85+I*.62},
                {121.2,-6.+I,65.85+I*.62},{116.,-8.+I*2.,61.}},8);
            Drum({116.,-8.+I*2.,58.2},{116.,-8.+I*2.,61.5},.91,Dark,8);
            // Три коротких патрубка сходятся в коллектор под передним экраном.
            Line(1.86,Oxide,{{121.,Y,51.8},{127.,Y,51.8},{130.,8.+4.1*I,45.},
                {128.,8.+I,37.}},12);
        }
        G.Box({129.8,8.8,48.3},{1.25,18.,8.9},Zinc,.54);
        for (double Y:{2.,8.6,15.2}) Bolt({130.43,Y,50.3},Forward,.57);
        Line(2.76,Oxide,{{128.,8.,37.},{127.,8.,23.},{119.,6.,15.1},{84.,6.,15.1}},12);
        // Корпус фильтра со стяжками, патрубок за дросселем и гофры.
        G.Box({137.,15.,51.},{13.2,25.7,12.4},Black,1.33);
        G.Box({137.,15.,53.5},{13.95,26.4,.93},Seal,.38);
        for (int J=-4;J<=4;++J) G.Box({137.,15.+J*2.52,57.36},{11.5,.83,.88},Loom,.34);
        for (double Y:{6.,24.}) G.Box({143.9,Y,53.7},{.62,2.1,2.92},Zinc,.18);
        Line(3.22,Seal,{{137.,4.,52.},{137.,-14.,52.},{131.,-16.,54.},
            {123.,-16.,58.},{95.,-16.,58.},{92.5,-12.,55.},{92.5,-4.,55.}},14);
        for (int J=0;J<=13;++J)
            Drum({102.+J*1.26,-16.,58.},{102.6+J*1.26,-16.,58.},3.57,J==0 || J==13 ? Zinc : Black,14);
        Line(1.23,Seal,{{104.,1.,61.},{97.,1.,66.},{96.,-9.,66.},{100.,-16.,58.}},10);
    }

    void Ancillary()
    {
        // Корзина аккумулятора, планка, клеммы и провода массы/стартера.
        G.Box({131.,-31.,39.8},{19.,23.,1.91},Barrel,.5);
        G.Box({131.,-31.,49.8},{17.3,21.7,18.9},Black,1.04);
        G.Box({131.,-31.,59.},{17.6,22.,1.9},Seal,.55);
        G.Box({131.,-31.,60.13},{2.3,23.1,.75},Barrel,.29);
        for (double S:{-1.,1.})
        {
            const double Y=-31.+S*7.55;
            const double EndY=-31.+S*11.28;
            G.Rod({131.,EndY,40.},{131.,EndY,60.5},.24,Zinc);
            Bolt({131.,EndY,60.4},Up,.42);
            Drum({135.4,Y,59.8},{135.4,Y,61.4},.97,Zinc);
            G.Box({135.4,Y,61.4},{3.4,3.5,1.81},S>0 ? Red : Black,.56);
            Bolt({135.4,Y,62.2},Up,.45);
        }
        Line(.49,Red,{{135.4,-23.45,61.},{140.,-24.,61.},{141.,-19.,56.},{135.,-17.,44.},{115.,-19.,38.}});
        Line(.61,Black,{{135.4,-38.55,61.},{135.4,-43.,61.},{112.,-43.,56.},{108.,-43.,39.},
            {108.,-32.,37.}});
        G.Box({115.,-33.7,50.4},{11.4,15.7,9.3},Dark,.73);
        G.Box({115.,-33.7,55.4},{11.88,16.11,1.25},Loom,.54);
        for (int J=0;J<5;++J)
            G.Box({115.,-37.+J*1.74,56.1},{8.85,.35,.34},Seal);
        // Стык двух половин расширительного бачка и обратная магистраль.
        G.Box({96.,39.,54.},{13.7,11.1,9.6},Coolant,1.98);
        G.Box({96.,39.,61.3},{13.7,11.1,6.8},Tank,1.93);
        G.Box({96.,39.,58.35},{14.1,11.55,.75},Tank,.29);
        Cover({96.,39.,64.65},2.42,Yellow);
        Line(.87,Seal,{{101.,39.,55.},{116.,41.,51.},{139.,41.,45.},{146.,36.,42.}});
        Line(.51,Black,{{96.,33.9,62.},{96.,30.,64.},{99.,27.,64.},{105.,24.,62.}});
        G.Box({87.,39.,54.},{5.7,8.1,14.},Barrel,.85);
        // Щуп с цветным кольцом.
        G.Rod({123.,-2.,36.},{126.,-2.,58.},.38,Steel);
        Drum({126.,-2.,56.},{126.,-2.,58.8},.76,Yellow);
        G.Grid(Yellow,22,8,Forward,[&](double U,double V)
        {
            const double A=2.*Pi*U,B=2.*Pi*V;
            return Vec{126.,-2.,59.91}+(Right*std::cos(A)+Up*std::sin(A))*(1.22+.33*std::sin(B))+
                   Forward*(.33*std::cos(B));
        });
    }

    void Servo()
    {
        // Вакуумный усилитель на щите перед водителем, ГТЦ с двумя выходами.
        const Vec Hub{82.,-33.,53.};
        Drum(Hub-Forward*2.2,Hub+Forward*7.3,9.86,Black,32);
        Drum(Hub+Forward*3.87,Hub+Forward*4.41,10.2,Barrel,32);
        Drum(Hub+Forward*7.3,Hub+Forward*8.51,6.3,Seal,24);
        Drum(Hub+Forward*8.44,Hub+Forward*10.2,4.07,Alloy,18);
        Drum(Hub+Forward*9.96,Hub+Forward*25.7,2.31,Alloy,14);
        Bolt(Hub+Forward*25.7,Forward,1.13);
        for (double S:{-1.,1.})
        {
            Bolt(Hub+Forward*10.2+Right*(3.22*S),Forward,.66);
            const double X=99.5+S*3.42;
            Drum({X,-33.,54.3},{X,-33.,58.2},1.26,Seal,10);
            Drum({X,-33.,57.3},{X,-33.,58.5},1.01,Tank,10);
            Drum({X,-31.6,53.},{X,-29.9,53.},.91,Brass,6);
            G.Rod({X,-30.,53.},{X,-28.82,53.},.5,Steel,8);
        }
        G.Box({99.5,-33.,60.2},{11.2,6.1,4.9},Fluid,1.);
        G.Box({99.5,-33.,64.1},{11.2,6.1,3.71},Tank,1.);
        G.Box({99.5,-33.,62.4},{11.7,6.44,.54},Tank,.2);
        Cover({99.5,-33.,65.94},2.09,Black);
        G.Box({99.5,-33.,67.76},{2.87,.47,.23},Yellow);
        Line(.86,Seal,{{88.,-27.,57.},{91.,-24.,64.},{86.,-16.,64.},{86.,3.,58.},{92.5,3.,56.}},10);
        // Два контура от ГТЦ к распределителю и передним суппортам.
        G.Box({84.,-23.5,40.},{5.6,6.52,8.6},Iron,.64);
        for (double S:{-1.,1.})
        {
            const double X=99.5+S*3.42,Y=-23.5+S*1.9;
            Line(.248,Zinc,{{X,-29.1,53.},{X,Y,53.},{X,Y,46.},{84.,Y,46.},{84.,Y,43.8}});
            Drum({84.,Y,44.},{84.,Y,45.},.62,Brass,6);
            Line(.251,Zinc,{{85.,Y,40.},{88.,Y,40.},{88.,42.*S,40.},{93.,45.*S,40.}});
            Drum({92.,45.*S,40.},{94.,45.*S,40.},.71,Brass,6);
            // Неподвижная магистраль заканчивается на скобе кузова.
            // Гибкий участок не запекаем сквозь поворотный тормоз.
            Line(.52,Dark,{{93.8,45.*S,40.},{99.,41.*S,39.},{104.2,38.6*S,32.3},{104.2,41.2*S,32.3}});
            // Отогнутый верх входит в лонжерон SX, низ — в пол M150.
            // Стойка проходит позади гофры, на плече вынесен штуцер.
            G.Box({101.2,41.75*S,34.3},{1.42,.58,19.4},Iron,.12);
            G.Box({101.2,40.48*S,43.55},{1.42,3.16,.9},Iron,.12);
            G.Box({103.05,41.75*S,32.3},{4.15,.58,2.38},Iron,.12);
            Drum({104.2,40.72*S,32.3},{104.2,42.72*S,32.3},.72,Zinc,6);
            for (double Z:{26.6,40.2}) Bolt({101.2,42.06*S,Z},Right*S,.54);
            Line(.248,Zinc,{{84.,Y,36.1},{84.,Y,30.},{83.,-34.+S*.99,24.},{79.,-34.+S*.99,20.}});
        }
    }

    void Mount(double S)
    {
        // Лапы на картере рядом с опорами. Снаружи остаётся ход для шланга и покрышки.
        const double X=106.8;
        G.Box({X,36.2*S,40.75},{7.,9.8,2.77},Iron,.67);
        Drum({X,37.5*S,40.65},{X,37.5*S,44.3},3.57,Seal);
        Bolt({X,37.5*S,44.3},Up,1.07);
    }

    void Cooling()
    {
        // Сердцевина, бачки и обжимные крышки радиатора перед агрегатами.
        G.Box({146.5,0.,38.8},{3.2,69.,35.8},Barrel,.44);
        for (int K=-21;K<=21;++K)
            G.Box({148.22,0.,38.8+K*.801},{.32,69.,.32},Iron);
        for (double S:{-1.,1.})
        {
            G.Box({146.5,37.37*S,38.8},{4.5,6.71,37.12},Black,1.3);
            G.Box({146.3,41.3*S,39.2},{3.9,3.22,2.94},Steel,.42);
            G.Box({146.35,0.,38.8+18.2*S},{4.35,73.5,1.51},Black,.44);
            for (int K=-7;K<=7;++K)
                G.Box({146.5,34.43*S,38.8+K*2.17},{4.63,.84,.53},Alloy);
            Mount(S);
        }
        Cover({146.3,37.4,57.36},2.12,Steel);
        Line(1.56,Seal,{{146.,-37.,27.},{136.,-37.,23.},{120.,-17.,21.},{120.,-8.,33.},{119.,-1.,37.}},10);
        Line(1.48,Seal,{{146.,37.,50.},{137.,35.,55.},{126.,35.,57.},{125.,24.,59.},{119.,24.,58.}},10);
        // Пять лопастей с закруткой, кожух, четыре спицы и корпус мотора.
        const Vec C{142.5,-3.,33.8};
        const auto Radial=[](double T){return Right*std::cos(T)+Up*std::sin(T);};
        for (double R:{12.18,12.63})
            G.Grid(Loom,36,1,Right*(R>12.4 ? 1. : -1.),[&](double U,double V){
                return C+Radial(U*2.*Pi)*R+Forward*(4.1*V-1.64);
            });
        G.Grid(Loom,36,1,Forward*(-1.),[&](double U,double V){
            return C+Radial(U*2.*Pi)*(12.18+.45*V)-Forward*1.64;
        });
        Drum(C-Forward*5.8,C+Forward*1.45,3.61,Black,20);
        for (int I=0;I<5;++I)
        {
            const auto Blade=[&](double U,double V)
            {
                const double H=2.*Pi*I/5.-.32*U+.42*V;
                return C+Radial(H)*(3.38+8.35*U)+Forward*(1.63*V-.6);
            };
            G.Grid(Seal,5,3,Forward,Blade);
            G.Grid(Seal,5,3,Forward*(-1.),Blade);
        }
        for (int I=0;I<4;++I)
        {
            const Vec O=C-Forward*1.51;
            G.Rod(O,O+Radial(Pi*.5*I+.79)*12.45,.61,Black);
        }
        Line(.55,Loom,{{138.,-3.,34.},{136.,-3.,38.},{136.,-15.,42.},{134.,-22.,42.}});
    }

    void Rails()
    {
        // Парные трубки под днищем и гофрированный жгут на левой стороне.
        constexpr double Floor=22.,Z=Floor-1.41;
        for (double S:{-1.,1.})
        {
            const double Y=-34.+S*.99;
            Line(.248,Zinc,{{79.2,Y,20.},{71.,Y,Z},{-94.,Y,Z},{-102.,Y,Z+2.},
                {-105.,Y,26.},{-111.+S*1.8,Y,27.},{-111.+S*1.8,45.*S,27.}},6);
            Drum({-111.+S*1.8,44.*S,27.},{-111.+S*1.8,46.*S,27.},.62,Brass,6);
            Line(.485,Black,{{-111.+S*1.8,45.7*S,27.},{-117.,46.*S,29.},{-127.,50.*S,33.},
                {-128.75,S*53.7,27.}});
            G.Box({-128.75,S*51.4,24.48},{2.4,6.1,.54},Iron,.12);
            G.Box({-128.75,S*54.14,26.18},{2.14,.58,3.5},Iron,.12);
            Drum({-128.75,S*53.12,27.},{-128.75,S*55.58,27.},.72,Zinc,6);
        }
        Line(.63,Loom,{{86.,-37.,29.},{74.,-37.,Z},{-90.,-37.,Z},{-99.,-36.,26.},{-109.,-32.,34.}});
        for (double X:{-88.,-58.,-28.,2.,32.,62.})
        {
            G.Box({X,-35.,Z-.69},{2.04,8.26,.51},Barrel,.21);
            G.Box({X,-35.,Floor-.33},{2.,8.26,.68},Seal,.18);
            for (double Y:{-38.55,-31.45})
            {
                G.Rod({X,Y,Z-.86},{X,Y,Floor+.85},.34,Steel,6);
                Bolt({X,Y,Z-.89},Up*(-1.),.43);
            }
            for (double DX:{-1.7,1.7})
                G.Rod({X+DX-.38,-37.,Z},{X+DX+.38,-37.,Z},.754,Black);
        }
    }
};

inline bool Build(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
    if (Panel!=-1 && Panel!=0 && Panel!=4) return true;
    Assembly A;
    if (Panel!=4) A.Rails();
    if (Panel!=0)
    {
        A.Block();
        A.Manifolds();
        A.Ancillary();
        A.Servo();
        A.Cooling();
    }
    auto& New=A.G.Out[1];
    if (!A.G.Valid || New.Indices.empty()) return false;
    std::size_t K=0;
    while (K<Parts.size() && Parts[K].Material!=1) ++K;
    if (K==Parts.size())
    {
        Storage.emplace_back(std::move(New));
        Parts.push_back(Storage.back().View(1));
    }
    else
    {
        auto& M=Storage[K];
        const auto Start=std::uint32_t(M.Vertices.size());
        M.Vertices.insert(M.Vertices.end(),New.Vertices.begin(),New.Vertices.end());
        M.Indices.reserve(M.Indices.size()+New.Indices.size());
        for (auto I:New.Indices) M.Indices.push_back(Start+I);
        Parts[K]=M.View(1);
    }
    return true;
}
}
