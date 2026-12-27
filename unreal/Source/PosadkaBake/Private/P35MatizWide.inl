// Облицовка Turbo. Каждая деталь строится в системе своей панели, чтобы
// при ударе на кузове не оставались винты от сорванного крыла или капота.
    // Нижняя полка расширителя и порог используют одни и те же вершины.
    // Со стороны бампера накладка плавно сходит на нет, со стороны дверей
    // сохраняет ширину до самой линии разъёма.
    static constexpr int TrimRows=14;
    static Vec TurboArchPoint(int S,bool RearSide,double U,double V,double Lift=0.)
    {
        const double Hub=RearSide ? RearAxle : FrontAxle;
        const double Angle=Pi*U,Arch=std::sin(Angle);
        const bool ToSill=RearSide==(U<.5);
        const double Toe=Smooth(.4,0.,Arch);
        const double Width=std::lerp(3.46+4.3*Arch,6.,ToSill ? Toe : 0.);
        const double R=Opening+.22+V*Width;
        const double X=Hub+std::cos(Angle)*R,Z=HubZ+Arch*R;
        const double Tuck=ToSill ? 0. : Toe;
        const double Roll=(5.65-.45*Arch)*(1.-.86*Tuck);
        const double Depth=.31+Roll*(1.-Smooth(.09,1.,V))+.35*std::sin(Pi*V)-.42*Tuck;
        auto P=SkinPoint(S,X,Z,Depth+Lift);
        if (RearSide) P.X=X;
        return P;
    }

    void ArchTrim(int S,bool RearSide)
    {
        const auto Section=[&](double U,double V,double Lift=0.)
        {
            return TurboArchPoint(S,RearSide,U,V,Lift);
        };
        Grid(Paint,76,TrimRows,Right*S,[&](double U,double V){return Section(U,V);});
        Grid(Seal,76,3,Right*S,[&](double U,double T)
            {return Section(U,1.+.065*T,.064*std::sin(Pi*T)-.46*T*T);});
        Grid(Barrel,76,4,Up*-1.,[&](double U,double T)
        {
            auto P=Section(U,0.);
            P.Y=std::lerp(P.Y,56.*S,T);
            return P;
        });
        // Крыло может отделиться. Подгибаем его торец внутрь, чтобы он
        // не лежал в плоскости верхней полки порога при сборке.
        for (double EndSide:{0.,1.})
            Grid(Seal,TrimRows,4,Up*-1.,[&](double U,double T)
            {
                auto P=Section(EndSide,U);
                P.Y=std::lerp(P.Y,56.*S,T);
                P.Z+=.52*U*T;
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
        constexpr int Span=40,Steps=2*TrimRows+Span;
        const auto Joint=[&](bool RearSide,int J)
        {
            return TurboArchPoint(S,RearSide,RearSide ? 0. : 1.,double(J)/TrimRows);
        };
        const auto L=Joint(true,TrimRows),R=Joint(false,TrimRows);
        const auto Rim=[&](double U)
        {
            const int I=int(std::lround(Steps*U));
            if (I<=TrimRows) return Joint(true,I);
            if (Steps-I<=TrimRows) return Joint(false,Steps-I);
            const double T=.5-.5*std::cos(Pi*(I-TrimRows)/Span);
            return L*(1.-T)+R*T;
        };
        // Скруглённый профиль с узкой нижней губой. Книзу узкое плечо
        // арки переходит в более длинный и пологий раструб порога.
        struct Row {double Z,Width,Spread,Shoulder;};
        constexpr Row Path[]={
            {HubZ,0.,0.,1.}, {26.18,-.10,.0,1.}, {25.83,-.05,.03,.99},
            {25.46,.23,.12,.95}, {24.97,.90,.28,.84}, {24.50,1.44,.47,.74},
            {23.83,1.86,.69,.65}, {22.95,2.14,1.04,.56}, {21.35,2.35,1.52,.47},
            {20.26,2.56,1.89,.39}, {19.43,2.88,2.21,.31}, {18.78,3.38,2.49,.22},
            {18.34,3.95,2.66,.15}, {18.10,4.09,2.71,.13}, {17.86,4.05,2.74,.13},
            {17.63,3.77,2.77,.13}, {17.47,3.79,2.78,.13}, {17.21,4.83,2.78,.13},
            {16.98,5.35,2.78,.13}, {16.72,5.48,2.78,.13}, {15.63,5.45,2.78,.13},
            {15.31,5.18,2.78,.13}, {15.12,4.41,2.78,.13}};
        constexpr int Split=15,Bottom=int(std::size(Path))-1;
        const auto At=[&](double U,int J)
        {
            const auto P=Rim(U);
            const double Dist=std::min(P.X-RearAxle,FrontAxle-P.X)-Opening-.22;
            const auto& H=Path[J];
            return Vec{P.X,std::lerp(L.Y,P.Y,H.Shoulder)+S*(H.Width+H.Spread*Smooth(25.,0.,Dist)),H.Z};
        };
        Grid(Paint,Steps,Split,Right*S,[&](double U,double T)
            {return At(U,int(std::lround(Split*T)));});
        Grid(Black,Steps,Bottom-Split,Right*S,[&](double U,double T)
            {return At(U,Split+int(std::lround((Bottom-Split)*T)));});
        const auto Fold=[&](double U,int J,double T)
        {
            auto P=At(U,J);
            P.Y=std::lerp(P.Y,56.*S,T);
            return P;
        };
        // Замкнутые торцы и тыльная стенка видны при потере крыла.
        for (int J:{0,Bottom})
            Grid(Barrel,Steps,4,J ? Up*-1. : Up,[&](double U,double T){return Fold(U,J,T);});
        Grid(Barrel,Steps,Bottom,Right*(-S),[&](double U,double V)
            {return Fold(U,int(std::lround(Bottom*V)),1.);});
        for (double U:{0.,1.})
        {
            const auto N=Forward*(2.*U-1.);
            Grid(Seal,4,Bottom,N,[&](double T,double V)
                {return Fold(U,int(std::lround(Bottom*V)),T);});
            for (double Z:{18.8,22.4})
            {
                // Прижимная шайба и утопленная шестигранная головка.
                const Vec Center{Rim(U).X,S*73.6,Z};
                const auto Clip=[&](double V,double Size,double Lift)
                    {return Center+N*Lift+Vec{0.,Size*std::cos(2.*Pi*V),Size*std::sin(2.*Pi*V)};};
                Grid(Black,12,2,N,[&](double V,double T){return Clip(V,.19+.33*T,.13*(1.-T*T));});
                Grid(Barrel,6,2,N,[&](double V,double T){return Clip(V,.12+.21*T,.19-.10*T*T);});
                Grid(Dark,6,1,N,[&](double V,double T){return Clip(V,.01+.11*T,.13+.06*T);});
            }
        }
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
