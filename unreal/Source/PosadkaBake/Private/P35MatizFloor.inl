    // M150. Пол с двумя выштамповками под внутренние шарниры.
    // Продольный усилитель обходит шарнир изнутри с сохранением ширины.
    void RunningFloor(int Side)
    {
        const bool Rail=Side!=0;
        const double BackX=Rail ? Side*6.-120. : -158.;
        const double FrontX=Rail ? Side*6.+120. : 130.;
        constexpr double Bend=5.1;
        const int RearRows=int(std::ceil((FrontAxle-Bend-BackX)/5.8));
        const int EndRows=int(std::ceil((FrontX-FrontAxle-Bend)/5.8));
        constexpr int Arc=10;
        const int Along=RearRows+2*Arc+1+EndRows,Across=Rail ? 1 : 17,Height=Rail ? 2 : 1;
        const auto Section=[&](int I,double V,double T)
        {
            // Мелкий шаг только на двух загибах. Все шесть поверхностей
            // получают одинаковые опоры, включая торцы.
            double X;
            if (I<=RearRows) X=std::lerp(BackX,FrontAxle-Bend,double(I)/RearRows);
            else if (I<=RearRows+Arc) X=FrontAxle-Bend+.18*(I-RearRows);
            else if (I<=RearRows+2*Arc+1) X=FrontAxle+3.3+.18*(I-RearRows-Arc-1);
            else X=std::lerp(FrontAxle+Bend,FrontX,double(I-RearRows-2*Arc-1)/EndRows);
            if (Rail) return Vec{X,Side*(43.-9.1*Smooth(84.,102.,X)+V*6.),17.5+7.*T};
            const double Edge=40.8+9.7*Smooth(3.3,Bend,std::abs(X-FrontAxle));
            return Vec{X,Edge*(V*2.-1.),22.+3.*T};
        };
        const auto Row=[&](double U){return int(std::lround(U*Along));};
        for (int J:{0,1})
        {
            const int S=J*2-1;
            Grid(Barrel,Along,Across,Up*S,[&](double U,double V){return Section(Row(U),V,J);});
            Grid(Barrel,Along,Height,Right*(S*(Rail ? Side : 1)),
                [&](double U,double V){return Section(Row(U),J,V);});
            Grid(Barrel,Across,Height,Forward*S,[&](double U,double V){return Section(J*Along,U,V);});
        }
    }
