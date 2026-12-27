// Фрагмент Matiz::Shell. Край пятой двери и внутренний край фонаря
// проходят по одной кривой. На линии стекла шов попадает в узел 31/36.
    static double HatchEdge(double Z)
    {
        return Half(Back,Waist)*13./18.-3.6*Smooth(Waist,64.,Z);
    }
    static Vec HatchPoint(double Y,double Z,double Lift=0.)
    {
        const double T=(Z-61.)/(Waist-61.);
        const double Bulge=1.37*std::sin(Pi*T)*Smooth(42.,29.,std::abs(Y));
        auto P=Fascia(true,Y/Half(Back,Z),Z,Bulge);
        // Плоское дно ниши под рамку с вытяжкой к наружному листу.
        const double Stamp=Smooth(32.,27.,std::abs(Y))*Smooth(10.8,7.2,std::abs(Z-77.));
        P.X=std::lerp(P.X,-167.25,Stamp)-Lift;
        return P;
    }
    void HatchMarks()
    {
        // Хромированная «Т» и индекс M150, привязанные к штамповке.
        const auto Badge=[](double U,double V,double D)
            {return HatchPoint(35.8+4.11*U,86.15+1.8*V,D);};
        Oval(Black,Forward*-1.,.02,1.,.34,.05,Badge);
        Oval(Chrome,Forward*-1.,.78,1.,.51,.02,Badge,.17);
        const auto Stroke=[&](double Y,double Z,double EndY,double EndZ,double H=.22)
            {Rod(HatchPoint(Y,Z,H),HatchPoint(EndY,EndZ,H),.24,Chrome);};
        Stroke(33.36,86.77,38.24,86.77,.46);
        Stroke(35.8,86.77,35.8,85.2,.46);
        constexpr double Letters[][4]={
            {0.,0.,0.,2.32},{0.,2.32,1.34,.7},{1.34,.7,2.68,2.32},{2.68,2.32,2.68,0.},
            {3.5,1.54,4.3,2.32},{4.3,2.32,4.3,0.},{7.56,2.32,5.5,2.32},{5.5,2.32,5.5,1.16},
            {5.5,1.16,7.56,1.16},{7.56,1.16,7.56,0.},{7.56,0.,5.5,0.},
            {8.64,0.,8.64,2.32},{8.64,2.32,10.71,2.32},{10.71,2.32,10.71,0.},{10.71,0.,8.64,0.}};
        for (auto [Y0,Z0,Y1,Z1]:Letters) Stroke(-40.41+Y0,85.+Z0,-40.41+Y1,85.+Z1);
    }
    void Trunk()
    {
        Glazing(true);
        const auto Rearward=Forward*-1.;
        Grid(Paint,52,32,Rearward,[&](double U,double T)
        {
            const double Z=std::lerp(61.,Waist,T),Y=(2.*U-1.)*HatchEdge(Z);
            return HatchPoint(Y,Z);
        });
        Number(true,-168.4,77.);
        HatchMarks();
        // Планка с приподнятым центром и двумя плафонами подсветки.
        Grid(Black,36,14,Rearward,[&](double U,double V)
        {
            const double Q=2.*U-1.,A0=std::pow(Q,6.);
            const double Z=85.86-.81*A0+(2.*V-1.)*(2.46-.72*A0);
            return Vec{-167.-(5.-1.6*A0)*std::pow(std::sin(Pi*V),.29),29.1*Q,Z};
        });
        for (int S:{-1,1})
        {
            Box({-169.42,28.73*S,85.07},{2.47,1.05,3.12},Black,.49);
            Box({-169.64,12.8*S,83.42},{1.31,5.57,.48},White,.2);
        }
        const auto Lock=[](double U,double V,double D){return Vec{-170.-D,U*1.41,91.32+V*1.33};};
        Oval(Black,Rearward,.02,1.,1.45,-.12,Lock,.25);
        Oval(Chrome,Rearward,.02,.62,1.56,1.3,Lock);
        Box({-171.58,0.,91.32},{.11,1.05,.25},Seal);
        Grid(Seal,26,1,Rearward,[&](double U,double T)
            {return Fascia(true,(2.*U-1.)*HatchEdge(61.)/Half(Back,61.),60.55+.64*T,-.22);});
    }
    void RearCheek(int S)
    {
        const auto At=[&](double U,double Z)
        {
            const double W=Half(Back,Z),Y=std::lerp(HatchEdge(Z)+.36,W,U);
            return Fascia(true,S*Y/W,Z);
        };
        Grid(Paint,10,32,Forward*-1.,[&](double U,double T)
            {return At(U,std::lerp(60.7,Waist,T));});
        // Резиновый уплотнитель и завальцовка остаются на кузове.
        Grid(Seal,3,30,Forward*-1.,[&](double U,double T)
        {
            const auto P=At(0.,std::lerp(60.7,Waist,T));
            return P+Forward*(.05+.86*U)+Right*(-1.24*S*U);
        });
    }

    // Развёртка общей линзы с плавным поворотом от задней панели на крыло.
    // Интеграл smoothstep даёт касание без излома на обоих концах дуги.
    static Vec TailPoint(int S,double W,double Z,double Depth)
    {
        constexpr double Radius=7.;
        const double Side=W-Half(Back,Z);
        const auto Bend=[](double T)
        {
            if (T<=-Radius) return 0.;
            if (T>=Radius) return T;
            const double F=.5+.5*T/Radius;
            return Radius*F*F*F*(2.-F);
        };
        const double X=Back+Bend(Side),H=Half(X,Z),Y=H-Bend(-Side);
        const double Angle=.5*Pi*Smooth(-Radius,Radius,Side);
        auto P=Wrap(X,Y*S,Z);
        P.X-=3.*(1.-Y*Y/(H*H))*Smooth(57.,Waist,Z)+Depth*std::cos(Angle);
        P.Y+=S*Depth*std::sin(Angle)*(1.-.5*Smooth(5.,19.,Side));
        return P;
    }
    void CornerLamp(int S)
    {
        const Vec N{-1.,double(S),0.};
        // Заострённый внутренний угол у заднего хода, длинный скос снизу,
        // закруглённый торец на боку над задней аркой.
        const auto Skin=[&](double U,double V,double D)
        {
            const double T=.64*Smooth(0.,1.,V)+.36*V;
            const double Left=HatchEdge(69.4+24.*T)+.48+7.1*std::pow(V,5.);
            const double EndW=86.-7.7*std::pow(2.*V-1.,4.);
            const double W=std::lerp(Left,EndW,U),Q=(W-42.)/44.;
            const double Z=std::lerp(69.4+11.3*std::pow(Q,2.55),
                93.4-1.56*Q-5.4*std::pow(Q,6.),T);
            return TailPoint(S,W,Z,D);
        };
        for (int K=0;K<4;++K)
        {
            const auto Normal=K==0 ? Up*-1. : K==1 ? Forward : K==2 ? Up : Right*(-S);
            Grid(Seal,K%2 ? 16 : 40,2,Normal,[&](double U,double T)
            {
                const double F=(K==0 || K==3) ? 0. : 1.;
                return Skin(K%2 ? F : U,K%2 ? U : F,2.23*T-.06);
            });
        }
        Grid(Seal,40,16,N,[&](double U,double V){return Skin(U,V,2.17);});
        constexpr Surface Ruby{1,0x880003,.115f,.31f},Tint{5,0x630103},Garnet{1,0x310000,.18f,.37f};
        Grid(Ruby,40,16,N,[&](double U,double V){return Skin(.014+.972*U,.048+.904*V,2.34);});
        // Круглая секция стоп-сигнала, янтарный поворотник и белая
        // секция заднего хода под единым поликарбонатным колпаком.
        const auto Brake=[&](double U,double V,double D)
            {return TailPoint(S,58.48+7.7*U,82.7+7.34*V,D);};
        Oval(Garnet,N,.87,1.05,2.48,2.42,Brake,.21);
        Oval(Stop,N,.014,.95,2.74,2.63,Brake,.16);
        Oval(Garnet,N,.52,.65,2.91,2.83,Brake,.08);
        Oval(Surface{1,0xad2001,.16f,.48f},N,.013,.52,3.,2.89,Brake,.07);
        const auto Reverse=[&](double U,double V,double D)
            {return TailPoint(S,48.4+4.12*U,75.3+3.94*V,D);};
        Oval(Chrome,N,.87,1.,2.92,2.64,Reverse,.12);
        Oval(White,N,.018,.89,3.,2.94,Reverse);
        // Тиснёные вертикальные призмы поверх отражателей.
        for (int I=-6;I<=6;++I) for (bool Clear:{false,true})
            Grid(Clear ? Steel : Amber,2,4,N,[&](double U,double V)
            {
                const double Q=(I+.49*U-.245)/7.;
                const double T=(2.*V-1.)*std::sqrt(1.-Q*Q);
                const double D=3.06+.32*U*(1.-U);
                return Clear ? Reverse(.84*Q,.84*T,D) : Brake(.47*Q,.47*T,D);
            });
        Grid(Tint,40,16,N,[&](double U,double V)
            {return Skin(.01+.98*U,.025+.95*V,3.24+.45*std::sin(Pi*U)*std::sin(Pi*V));});
    }
