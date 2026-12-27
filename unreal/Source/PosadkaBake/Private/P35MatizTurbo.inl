// Matiz Turbo. На верхней кромке остаются штатные точки крепления.
// Низ передней маски выступает вперёд, открывая сердцевину интеркулера.
    static Vec TurboFace(double Q,double Z)
    {
        const double Rise=Smooth(39.,21.,Z);
        return Lip(false,Q,Z)+Forward*(Rise*(8.7-2.8*Q*Q));
    }

    void TurboIntake()
    {
        constexpr Surface Alloy{1,0x9a9c98,.28f,.78f},Rubber{1,0x15161a,.63f,.09f};
        // Центральное окно и боковые каналы имеют сквозную горловину.
        // Рёбра между ними опираются на те же ряды, что и кромки каналов.
        for (int K=-3;K<=3;++K)
        {
            const int Part=std::abs(K),S=K<0 ? -1 : 1;
            constexpr int Index[]={0,20,23,30,32};
            const int W=Part ? Index[Part+1]-Index[Part] : 40;
            const auto Span=[&](double U,double V)
            {
                const double H=2.*V-1.,R=std::pow(H,6.);
                const double Border[]={0.,.646-.033*H-.036*R,.713-.024*H+.035*R,.954-.031*R,1.};
                return Part ? S*std::lerp(Border[Part],Border[Part+1],U) : (2.*U-1.)*Border[1];
            };
            const auto Station=[&](double U)
                {return Part ? S*(Index[Part]+W*U)/32. : (2.*U-1.)*20./32.;};
            Grid(Paint,W,4,Forward,[&](double U,double T)
                {return TurboFace(std::lerp(Station(U),Span(U,0.),T),15.+3.*T);});
            Grid(Paint,W,5,Forward,[&](double U,double T)
                {return TurboFace(std::lerp(Span(U,1.),Station(U),T),35.+3.6*T);});
            if (Part==1 || Part==3)
            {
                Grid(Paint,W,20,Forward,[&](double U,double V)
                    {return TurboFace(Span(U,V),18.+17.*V);});
                continue;
            }
            const auto Throat=[&](double U,double V,double T)
            {
                const double R=std::sin(.5*Pi*std::min(1.,3.*T));
                const double H=std::lerp(V,.5,.12*R);
                const double Q=Span(std::lerp(U,.5,(Part ? .156 : .028)*R),H);
                return TurboFace(Q,18.+17.*H)-Forward*(6.9*T);
            };
            for (int J:{0,1}) for (int L:{0,1})
            {
                const double Sign=1.-2.*J;
                const auto Depth=[&](double T){return L ? .24+.76*T : .24*T;};
                const auto Material=L ? Seal : Paint;
                Grid(Material,W,4,Up*Sign,[&](double U,double T){return Throat(U,J,Depth(T));});
                Grid(Material,20,4,Right*(Sign*S),[&](double U,double T){return Throat(J,U,Depth(T));});
            }
            Grid(Dark,W,20,Forward,[&](double U,double V){return Throat(U,V,1.);});
            if (Part)
            {
                for (int I=0;I<3;++I)
                    Grid(Black,W,6,Forward,[&](double U,double T)
                        {return Throat(U,.17+.263*I+.123*T,.54+.24*T-.18*std::sin(Pi*T));});
                continue;
            }
            Grid(Barrel,W,18,Forward,[&](double U,double V)
                {return Throat(.142+.716*U,.055+.89*V,.827);});
            for (int I=0;I<14;++I)
                Grid(Alloy,W,3,Forward,[&](double U,double V)
                {
                    return Throat(.14+.72*U,.074+.064*I+.022*V,.82-.063*std::sin(Pi*V));
                });
            for (int I=1;I<62;++I)
                Grid(Steel,2,16,Forward,[&](double U,double V)
                    {return Throat(.14+.72*I/62.+.0016*U,.055+.89*V,.82-.021*std::sin(Pi*U));});
            for (int Side:{-1,1})
            {
                // Боковые бачки и резиновые патрубки под хомутами.
                const auto Tube=[&](double U,double V,double T)
                    {return Throat(.5+Side*(U-.5),V,T);};
                Grid(Alloy,8,16,Forward,[&](double U,double V)
                    {return Tube(.848+.061*U,.046+.91*V,.8-.34*std::sin(Pi*U));});
                const Vec P=Tube(.89,.5,.66),Q=Tube(.992,.5,.62);
                Rod(P,Q,2.21,Rubber,18);
                Rod(P+(Q-P)*.26,P+(Q-P)*.39,2.32,Chrome,18);
            }
        }
        // Усилитель между нижними воздухозаборниками и фарами.
        Grid(Black,64,16,Forward,[&](double U,double V)
            {return TurboFace(2.*U-1.,std::lerp(38.6,53.7,V));});
        Grid(Paint,64,4,Forward,[&](double U,double V)
            {return TurboFace(2.*U-1.,std::lerp(53.7,ApronTop,V));});
        for (int S:{-1,1})
        {
            for (int J=0;J<3;++J)
            {
                const auto Bore=[&](double U,double V,double D)
                    {return TurboFace(S*(.516+.122*J+.046*U),45.2+2.86*V)+Forward*D;};
                Oval(Dark,Forward,.003,.88,.12,.23,Bore);
                Oval(Barrel,Forward,.88,1.045,.23,.018,Bore,.28);
            }
        }
        // Буксировочная петля закреплена на отдельном резьбовом пальце.
        constexpr Surface Tow{1,0xcd1016,.24f,.48f};
        Rod({166.,32.,42.},{175.,32.,42.},.93,Steel,12);
        Grid(Tow,36,10,Forward,[&](double U,double V)
        {
            const double R=3.38+.72*std::cos(2.*Pi*V);
            return Vec{175.+.72*std::sin(2.*Pi*V),32.+R*std::cos(2.*Pi*U),38.62+R*std::sin(2.*Pi*U)};
        });
        Box({172.25,0.,42.6},{2.7,52.,11.8},Seal,.37);
        Number(false,174.75,42.6);
    }
    void TurboDiffuser()
    {
        for (int J=0;J<2;++J)
        {
            const auto Tip=[&](double U,double V,double D)
                {return Vec{-180.15+D,-36.8-8.6*J+3.58*U,17.94+3.58*V};};
            Grid(Chrome,10,40,Right,[&](double U,double V)
            {
                const double R=1.-.25*Smooth(.42,1.,U);
                return Tip(R*std::cos(2.*Pi*V),R*std::sin(2.*Pi*V),12.2*U);
            });
            Oval(Chrome,Forward*-1.,.855,1.,0.,0.,Tip,.24);
            Oval(Barrel,Forward*-1.,.726,.855,5.91,0.,Tip);
            Oval(Black,Forward*-1.,.005,.726,6.28,5.91,Tip);
        }
        // Парный выпуск удерживается общей скобой внутри выреза юбки.
        Box({-174.3,-41.1,17.94},{2.48,3.9,1.84},Steel,.31);
        for (double Y:{-36.8,-45.4})
            Box({-173.4,Y,21.96},{2.6,2.38,2.34},Barrel,.29);
        for (int I=-2;I<=2;++I)
        {
            const double Y=13.2*I;
            for (int S:{-1,1})
                Grid(Barrel,14,6,Right*S,[&](double U,double V)
                {
                    const double Z=std::lerp(12.02+5.*U*U,23.45,V);
                    return Vec{-178.2+8.7*U+1.6*V,Y+.41*S,Z};
                });
            Grid(Seal,14,1,Up*-1.,[&](double U,double T)
                {return Vec{-178.2+8.7*U,Y+.82*(T-.5),12.02+5.*U*U};});
            Grid(Seal,1,6,Forward*-1.,[&](double U,double V)
                {return Vec{-178.2+1.6*V,Y+.82*(U-.5),std::lerp(12.02,23.45,V)};});
        }
    }

    void TurboApron(bool RearSide)
    {
        const double Sign=RearSide ? -1. : 1.,High=RearSide ? 60.7 : ApronTop;
        const auto N=Forward*Sign;
        const auto Bottom=[&](double Q)
        {
            if (!RearSide) return 15.;
            const double S=Q*55.04;
            return 15.3+7.7*Smooth(14.3,8.1,std::abs(S+41.1));
        };
        const auto Face=[&](double Q,double Z)
        {
            if (!RearSide) return TurboFace(Q,Z);
            const double Recess=Smooth(40.,26.,Z)*Smooth(.89,.52,std::abs(Q));
            return Lip(true,Q,Z)+N*(6.5*Smooth(31.,15.,Z)-2.45*Recess);
        };
        const auto Flank=[&](int S,double U,double Z)
        {
            const double V=1.-U;
            if (!RearSide) return FrontCorner(S,U,Z,true)+N*(5.9*Smooth(39.,21.,Z)*V*V);
            const auto P=Face(S,Z);
            const auto D=(P-Face(S*.998,Z)).Unit();
            const double X=RearCut(Z);
            const auto Side=SkinPoint(S,X,Z,.55+.14*BeltRoll(true,Z));
            const Vec Tail{X,S*std::min(74.58,std::abs(Side.Y)),Z};
            return P*(V*V*V)+(P+D*9.06)*(3.*U*V*V)
                 +(Tail+N*((Tail.X-P.X)*.54))*(3.*U*U*V)+Tail*(U*U*U);
        };
        if (!RearSide) TurboIntake();
        else
        {
            Grid(Paint,64,24,N,[&](double U,double T)
                {return Face(U*2.-1.,std::lerp(41.,High,T));});
            Grid(Black,64,22,N,[&](double U,double T)
                {return Face(U*2.-1.,std::lerp(Bottom(U*2.-1.),41.,T));});
            TurboDiffuser();
        }
        Grid(Paint,64,5,Up,[&](double U,double T)
        {
            const double Q=U*2.-1.,V=1.-std::cos(.5*Pi*T);
            const double Edge=RearSide ? 57.4/Half(Back,High+.11) : 1.;
            return Face(Q,High)*(1.-V)+Fascia(RearSide,Q*Edge,High+.11)*V+Up*((RearSide ? .54 : .21)*std::sin(Pi*T));
        });
        for (int S:{-1,1})
        {
            const auto Stripe=[&](double A0,double B0,int Rows,Surface Mat)
                {Grid(Mat,18,Rows,Right*S,[&](double U,double T){return Flank(S,U,std::lerp(A0,B0,T));});};
            if (RearSide)
            {
                Stripe(Bottom(S),41.,22,Black);
                Stripe(41.,High,24,Paint);
            }
            else
            {
                Stripe(Bottom(S),18.,4,Paint);
                Stripe(18.,35.,20,Paint);
                Stripe(35.,38.6,5,Paint);
                Stripe(38.6,53.7,16,Black);
                Stripe(53.7,High,4,Paint);
            }
            Grid(Seal,4,22,Right*(-S),[&](double U,double T)
                {return Flank(S,1.,std::lerp(Bottom(S),High,T))-Right*(S*U*9.);});
            Grid(Paint,18,RearSide ? 4 : 5,Up,[&](double U,double T)
            {
                const auto P=Flank(S,U,High);
                const double V=1.-std::cos(.5*Pi*T);
                if (RearSide) return P+Vec{3.26*(1.-U*U),-S*2.6*U,.11}*V+Up*(.54*std::sin(Pi*T));
                return P*(1.-V)+FrontCorner(S,U,High+.11,false)*V+Up*(.21*std::sin(Pi*T)*(1.-U*U));
            });
        }
        // Двойная губа с возвратом в сторону подрамника.
        const auto Foot=[&](int I)
        {
            if (I<18) return Flank(-1,(18-I)/18.,Bottom(-1.));
            if (I>82) return Flank(1,(I-82)/18.,Bottom(1.));
            const double Q=(I-50)/32.;
            return Face(Q,Bottom(Q));
        };
        const auto Edge=[&](int I,double Width,double Depth)
        {
            const auto P=Foot(I);
            const auto Tangent=Foot(std::min(I+1,100))-Foot(std::max(0,I-1));
            const auto Axis=Tangent.Cross(Up).Unit()*Sign;
            const double Lift=RearSide ? Smooth(14.6,8.3,std::abs(P.Y+41.1)) : 0.;
            const double Fade=Smooth(0.,11.,std::min(I,100-I));
            return P+Axis*(Width*(.26+.74*Fade))-Up*(Depth*(1.-.82*Lift));
        };
        if (!RearSide) for (int S:{-1,1})
        {
            // Регулируемая тяга от перемычки воздухозаборника до кромки
            // сплиттера. Обе опоры привязаны к поверхности бампера.
            const auto Base=TurboFace(S*.664,35.86)-Forward*.25;
            const auto Toe=Edge(50+S*23,3.9,.75);
            const auto V=Toe-Base;
            Rod(Base,Toe,.277,Barrel,10);
            Rod(Base,Base+V*.156,.51,Steel,8);
            Rod(Toe-V*.156,Toe,.51,Steel,8);
            Rod(Base+V*.45,Base+V*.55,.42,Chrome,6);
            Rod(Base-Forward*.35,Base+Forward*.53,.83,Black,12);
            Rod(Toe-Up*.59,Toe+Up*.24,.78,Black,12);
        }
        constexpr double LipLine[][2]={{0.,0.},{.74,.2},{3.9,.75},{4.36,1.12},{4.36,2.21},{3.8,2.49},{-4.4,2.49}};
        for (int J=0;J<6;++J)
            Grid(J==1 ? Barrel : Seal,100,1,J<2 ? Up : J>3 ? Up*-1. : N,[&](double U,double V)
            {
                const auto& L=LipLine[J+int(V)];
                return Edge(int(std::lround(100*U)),L[0],L[1]);
            });
    }

    void TurboSpoiler()
    {
        // Выступающий козырёк с загнутой хвостовой кромкой и тёмным торцом.
        const auto Blade=[&](double U,double V,double T)
        {
            const double Q=2.*U-1.,R=std::pow(Q,6.);
            const double W=(2.+32.*U)/36.;
            const auto Root=HatchRail(W,T);
            const Vec Tip=HatchRail(W,0.)+Vec{-22.1+4.3*R,2.74*Q,3.96-2.27*T-.76*R};
            return Root*(1.-V)+Tip*V+Up*(1.57*std::sin(Pi*V)*(1.-.71*T)-1.39*std::sin(Pi*V)*V);
        };
        for (int J:{0,1})
        {
            Grid(Paint,32,18,Up*(1.-2.*J),[&](double U,double V){return Blade(U,V,J);});
            Grid(Paint,18,5,Right*(2.*J-1.),[&](double U,double V){return Blade(J,U,V);});
        }
        Grid(Seal,32,6,Forward*-1.,[&](double U,double V)
            {return Blade(U,1.,V)-Forward*(.68*std::sin(Pi*V));});
    }
