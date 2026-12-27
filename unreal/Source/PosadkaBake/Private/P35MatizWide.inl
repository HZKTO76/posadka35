// Облицовка Turbo. Каждая деталь строится в системе своей панели, чтобы
// при ударе на кузове не оставались винты от сорванного крыла или капота.
    void ArchTrim(int S,bool RearSide)
    {
        const double Hub=RearSide ? RearAxle : FrontAxle;
        const auto Section=[&](double U,double V,double Lift=0.)
        {
            const double Angle=Pi*U;
            const double Arch=std::sin(Angle);
            const double R=Opening+.22+V*(3.46+4.3*Arch);
            const double X=Hub+std::cos(Angle)*R,Z=HubZ+Arch*R;
            const double Heel=Smooth(0.,.16,Arch);
            const double Roll=(.54+.46*Heel)*(5.65-.45*Arch);
            const double Depth=.31+Roll*(1.-Smooth(.09,1.,V))+.35*std::sin(Pi*V);
            // Уплотнитель прячется в металл. На узком конце над бампером
            // сглаживаем изгиб, повторяя дугу у наружной кромки колеса.
            const double Tuck=(RearSide && X<RearAxle ? 3.1 : 1.35)*(1.-Heel);
            auto P=SkinPoint(S,X,Z,Depth+Lift-Tuck);
            if (RearSide) P.X=X;
            return P;
        };
        Grid(Paint,76,12,Right*S,[&](double U,double V){return Section(U,V);});
        Grid(Seal,76,3,Right*S,[&](double U,double T)
            {return Section(U,.943+.07*T,.075-.45*std::pow(T,4.));});
        Grid(Barrel,76,4,Up*-1.,[&](double U,double T)
        {
            auto P=Section(U,0.);
            P.Y=std::lerp(P.Y,56.*S,T);
            return P;
        });
        for (double EndSide:{0.,1.})
            Grid(Seal,12,2,Up*-1.,[&](double U,double T)
            {
                auto P=Section(EndSide,U);
                P.Y=std::lerp(P.Y,56.*S,T);
                return P;
            });
        // Тёмная опорная шайба, металлическая головка и утопленный шлиц.
        for (int I=0;I<10;++I)
        {
            const double U=.064+.872*I/9.;
            const auto Stud=[&](double A0,double B0,double D)
            {
                return Section(U+.006*A0,.633+.091*B0,D);
            };
            Oval(Black,Right*S,.007,1.,.31,.04,Stud,.07);
            Oval(Steel,Right*S,.01,.68,.44,.24,Stud,.04);
            Oval(Dark,Right*S,.012,.27,.47,.45,Stud);
        }
    }

    void TurboSill(int S)
    {
        // Чёрная нижняя кромка остаётся на пороге при открывании двери.
        constexpr double Path[][2]={{66.8,28.5},{71.4,28.4},{73.7,25.9},{74.6,22.8},
            {76.3,18.55},{77.65,17.55},{78.62,17.08},{78.83,15.6},{77.55,14.98},{65.,14.79}};
        const auto At=[&](double U,int J)
        {
            const double EndRise=std::pow(2.*U-1.,6.);
            return Vec{std::lerp(RearAxle+Opening+.65,FrontAxle-Opening-.65,U),
                       S*(Path[J][0]+EndRise*(J>1 ? 1.22 : .49)),Path[J][1]+EndRise*(J>3 ? 1.14 : 0.)};
        };
        for (int J=0;J<9;++J)
            Grid(J<5 ? Paint : Black,36,1,J==8 ? Up*-1. : Right*S,
                [&](double U,double T){return At(U,J+int(T));});
        for (double U:{0.,1.})
            Grid(Seal,1,9,Forward*(2.*U-1.),[&](double T,double V)
            {
                const int J=int(std::lround(9.*V));
                const auto P=At(U,J);
                return Vec{P.X,std::lerp(P.Y,S*63.,T),P.Z};
            });
    }

    void HoodVents()
    {
        for (int S:{-1,1}) for (bool Nose:{false,true})
        {
            // Нижняя поверхность и отдельные профили ламелей повторяют
            // поперечное сечение капота. Отступ учитывает толщину плёнки.
            const auto Slot=[&](double U,double V,double D)
            {
                const double X=std::lerp(Nose ? 135. : 99.,Nose ? 146. : 121.,V);
                const double Y=std::lerp(Nose ? 26. : 37.,Nose ? 22. : 31.,V);
                const double W=(Nose ? 4.08 : 6.42)*(.87+.13*std::sin(Pi*V));
                return Bonnet(X,S*(Y+(2.*U-1.)*W),D);
            };
            Grid(Dark,10,18,Up,[&](double U,double V){return Slot(U,V,.29);});
            for (double K:{0.,1.})
            {
                Grid(Seal,20,4,Up,[&](double V,double T)
                    {return Slot(K+(K-.5)*.117*T,V,.41*(1.-T)+.12*std::sin(Pi*T));});
                Grid(Seal,10,4,Up,[&](double U,double T)
                    {return Slot(U,K+(K-.5)*.067*T,.41*(1.-T)+.12*std::sin(Pi*T));});
            }
            const int Count=Nose ? 3 : 5;
            for (int I=0;I<Count;++I)
            {
                const auto Vane=[&](double U,double T)
                {
                    return Slot(.015+.97*U,(I+.12+.72*T)/Count,.35+.89*T+.16*std::sin(Pi*T));
                };
                Grid(Black,12,4,Up,Vane);
                Grid(Barrel,12,1,Forward,[&](double U,double T){return Vane(U,1.)-Up*(.34*T);});
            }
        }
    }
