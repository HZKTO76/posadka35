// У жестянки видны двойной фальц, выштамповка крышки и проволочная дужка.
void ShelfTin(V P,double R,double H,Coat Paint,int Cell)
{
    Turned(P,AxisZ,52,{{0.,0.,Iron},{R,0.,Steel},{R+.16,.14,Steel},{R+.16,.46,Polished},
           {R,.6,Paint},{R,H-1.9,Label},{R,H-1.46,Paint},{R,H-.63,Steel},
           {R+.18,H-.51,Steel},{R+.18,H-.2,Polished},{R,H,Steel},{R-.48,H,Iron},
           {R-.64,H-.37,Steel},{R-1.1,H-.37,Polished},{R-1.38,H-.22,Paint},{0.,H-.22,Paint}});
    const double Size=std::min(H-4.,1.53*R);
    Mark(P+V{0,R+.065,H*.5-.53},Size,Size,Cell,R+.065);
    for(double S:{-1.,1.})
    {
        const auto Q=P+V{R*S,0,H-3.};
        Rod(Q-AxisX*(.2*S),Q+AxisX*(.56*S),1.05,Steel,10);
        Rod(Q+AxisX*(.56*S),Q+AxisX*(.94*S),.44,Iron,7);
    }
    std::vector<V> Bail;
    for(int I=0;I<=24;++I)
    {
        const double A=I*Circle/48.;
        Bail.push_back(P+V{(R+.72)*std::cos(A),-(R+.72)*std::sin(A),H-3.-1.48*std::sin(A)});
    }
    Pipe(Bail,.14,Steel,6,false);
}

// Прямоугольные банки. Сварной шов по периметру, складная ручка
// утоплена в верхней крышке. До соседней канистры остаётся место для пальцев.
void ShelfOil(V P,bool Solvent)
{
    const double W=Solvent ? 17. : 19.,D=Solvent ? 13. : 14.,H=Solvent ? 21. : 24.;
    const Coat Paint=Solvent ? Blue:Enamel;
    Box(P+AxisZ*(H*.5),{W,D,H-.42},Paint,1.12);
    for(double Z:{.27,H-.27})
        Box(P+AxisZ*Z,{W+.27,D+.27,.54},Steel,.18);
    for(double X:{-.421*W,.421*W})
        Box(P+V{X,D*.5,H*.5},{.26,.23,H-3.},Paint,.09);
    const double L=Solvent ? 13. : 15.;
    const V Front=P+V{0,D*.5,H*.5};
    Box(Front+AxisY*.021,{L+.4,.078,L+.4},Label);
    Mark(Front+AxisY*.11,L,L,Solvent ? 1 : 0);
    const V Cap=P+V{-W*.278,.47,H};
    Round(Cap,2.99,.48,Iron);
    Round(Cap+AxisZ*.48,2.45,1.17,Steel);
    Round(Cap+AxisZ*1.63,2.76,1.55,Solvent ? Black:Amber,24);
    for(int I=0;I<20;++I)
    {
        const double A=I*Circle/20.;
        Box(Cap+V{2.76*std::cos(A),2.76*std::sin(A),2.41},{.13,.19,1.23},Solvent ? Black:Amber,0.,A);
    }
    const V Handle=P+V{W*.187,0,H};
    for(double S:{-1.,1.})
        Box(Handle+V{0,3.41*S,.29},{2.33,.98,.65},Steel,.1);
    Pipe({Handle+V{0,-3.42,.39},Handle+V{2.86,-3.42,.61},Handle+V{3.52,-2.8,.76},
          Handle+V{3.52,2.8,.76},Handle+V{2.86,3.42,.61},Handle+V{0,3.42,.39}},.24,Polished,7);
}

void ShelfCarton(V P,double W,double D,double H,int Cell)
{
    // Разворот целой коробки вместе с лентой и складскими наклейками.
    const V Origin=Base,Right=Along;
    const double A=(UnitNoise()-.5)*.084;
    Base=Origin+World(P);
    Along=World({std::cos(A),std::sin(A),0});
    P={};
    const Coat Kraft{UnitNoise()>.5 ? 0xad7848u:0x926139u,.89f,0};
    constexpr Coat Tape{0xc4925b,.38f,0},Fiber{0x6a492f,.96f,0};
    Box(P+AxisZ*((H-.37)*.5),{W,D,H-.37},Kraft,.42);
    for(double S:{-1.,1.})
    {
        Box(P+V{W*.25*S,0,H-.2},{W*.5-.19,D-.13,.4},Kraft,.09);
        Box(P+V{(W*.5-.54)*S,D*.5,H*.5},{.17,.045,H-.6},Fiber);
        Box(P+V{0,(D*.5-.66)*S,H+.03},{W-.9,.17,.06},Fiber);
    }
    // Плёнка перекинута через стык клапанов и загнута на лицевую стенку.
    const double Fold=std::min(9.,H*.45);
    Box(P+V{0,0,H+.045},{4.8,D+.13,.09},Tape);
    Box(P+V{0,D*.5+.046,H-Fold*.5},{4.8,.092,Fold},Tape);
    Box(P+V{0,D*.5+.097,H-Fold*.5},{.105,.02,Fold-.24},Fiber);
    const double L=std::min({W*.37,H-.96,12.});
    Mark(P+V{W*.275,D*.5+.075,H*.5},L,L,Cell);
    for(int I=0;I<4;++I)
        Box(P+V{-.29*W,D*.5+.047,H*.66-I*.75},{(I==3?.074:.15)*W,.095,I?.23:.47},Fiber);
    Base=Origin;
    Along=Right;
}

void ShelfSupplies(V P)
{
    // Открытый лоток — в прорези между клапанами виден второй ряд аэрозолей.
    constexpr Coat Brown{0xad774a,.84f,0},Cut{0xd1a573,.84f,0};
    Box(P+V{0,0,.3},{33.,24.,.6},Brown);
    for(double S:{-1.,1.})
    {
        Box(P+V{16.25*S,0,8.35},{.48,23.,15.5},Brown);
        Box(P+V{0,11.75*S,8.35},{33.,.5,15.5},Brown);
        Box(P+V{0,11.75*S,16.17},{33.,.51,.16},Cut);
    }
    Box(P+V{0,-11.75,19.68},{33.,.42,6.9},Brown);
    Box(P+V{0,12.31,13.73},{32.6,.56,5.04},Cut);
    Mark(P+V{4.56,12.044,5.76},9.1,9.1,2);
    Mark(P+V{-8.43,12.044,5.76},8.7,8.7,3);
    Aerosol(P+V{-10.9,-6.1,.6},Grey,Enamel,false,19.4);
    Aerosol(P+V{-2.4,-5.3,.6},Enamel,Black,true,17.3);
    Aerosol(P+V{8.1,-5.9,.6},Label,Blue,true,19.7);
    Aerosol(P+V{-8.6,4.71,.6},Blue,Amber,true,16.1);
    Aerosol(P+V{6.52,4.75,.6},Grey,Black,false,17.8);
}

void ShelfToolbox(V P,Coat Paint)
{
    Box(P+V{0,0,8.36},{45.,22.,16.72},Paint,.87);
    Box(P+V{0,0,16.92},{45.18,22.18,.43},Black,.15);
    Box(P+V{0,0,19.75},{45.26,22.26,5.26},Paint,1.16);
    for(double S:{-1.,1.})
    {
        for(double Z:{3.36,12.3})
            Box(P+V{0,11.*S,Z},{40.,.65,.93},Paint,.29);
        const auto A=P+V{13.46*S,11.33,16.77};
        Box(A,{4.25,.42,6.81},Steel,.21);
        Box(A+V{0,.47,-.89},{3.2,.78,4.6},Iron,.19);
        Rod(A+V{-2.25,.71,1.6},A+V{2.25,.71,1.6},.46,Polished,8);
        Box(P+V{8.3*S,0,22.71},{3.1,4.17,.85},Iron,.27);
    }
    Pipe({P+V{-8.31,0,22.81},P+V{-8.31,0,26.17},P+V{-7.44,0,27.31},
          P+V{7.44,0,27.31},P+V{8.31,0,26.17},P+V{8.31,0,22.81}},.49,Steel,8);
    Rod(P+V{-6.,0,27.31},P+V{6.,0,27.31},1.18,Rubber,12);
}

// Магнитола под плафоном. Боковая розетка, провод и светящаяся подложка
// шкалы (MI_29) уже присутствуют в P35M и остаются на своих местах.
void ShelfRadio(V P)
{
    constexpr Coat Body{0x333431,.53f,.09f},Trim{0xb1aa94,.34f,.56f},
                   Cone{0x42423e,.82f,0},MeshWire{0x272928,.47f,.51f};
    Box(P,{81.2,23.2,32.},Body,1.76);
    Box(P+V{0,11.8,0},{79.6,1.76,30.56},Trim,.82);
    Box(P+V{0,12.74,0},{24.5,.56,27.5},Black,.24);
    Box(P+V{0,13.12,6.56},{21.4,1.51,8.89},Dark,.51);
    // MI_29 находится в Y=15, а игла вынесена ещё на 5 мм вперёд.
    for(int I=-17;I<=17;++I)
    {
        const double H=I%5==0 ? 2.78 : I%2==0 ? 1.58 : .97;
        Box(P+V{I*.529,15.09,3.51+H*.5},{.12,.14,H},Dark);
    }
    for(double S:{-1.,1.})
    {
        Box(P+V{0,14.06,6.63+3.57*S},{19.99,1.48,.45},Steel,.14);
        Box(P+V{9.94*S,14.06,6.63},{.47,1.48,6.81},Steel,.14);
        Box(P+V{26.*S,0,-17.},{9.,14.,2.},Rubber,.45);
        for(double Z:{-13.,13.})
        {
            const V Screw=P+V{37.*S,12.59,Z};
            Rod(Screw,Screw+AxisY*.27,.46,Steel,8);
            for(int J:{-1,1}) Box(Screw+AxisY*.29,{J==1?.13:.58,.08,J==1?.58:.13},Dark);
        }
        // Диффузор, мягкий подвес и пылезащитный колпачок под штампованной сеткой.
        const V Centre=P+V{25.54*S,12.43,0};
        Turned(Centre,AxisY,64,{
            {13.,0.,Dark},{13.39,.36,Black},{13.42,1.56,Black},{13.11,2.06,Steel},
            {12.68,2.06,Black},{12.43,1.72,Dark},{12.14,.88,Rubber},{11.23,1.46,Rubber},
            {10.45,1.28,Cone},{9.95,1.14,Cone},{4.39,.41,Dark},{4.04,.62,Steel},
            {3.63,1.11,Steel},{2.57,1.37,Polished},{1.2,1.49,Polished},{0,1.5,Steel}});
        for(int J=-16;J<=16;++J)
        {
            const double Z=.735*J,L=std::sqrt(12.61*12.61-Z*Z);
            Box(Centre+V{0,1.85,Z},{L*2.,.17,.19},MeshWire);
            if(J%2==0) Box(Centre+V{Z,1.67,0},{.14,.13,L*2.},MeshWire);
        }
        // Ручки подстройки, выключатель, боковые жалюзи и штифты дужки.
        const V Dial=P+V{9.01*S,13.24,-3.06};
        Turned(Dial,AxisY,48,{{2.54,-.26,Steel},{2.54,.38,Black},{2.16,.51,Iron,0,.098},
               {2.12,2.04,Trim,0,.091},{1.9,2.25,Trim},{1.53,2.35,Black},{0,2.35,Black}});
        Box(Dial+V{0,2.39,1.3},{.18,.09,.82},Label);
        for(int J=0;J<9;++J)
            Box(P+V{40.62*S,-4.1+J*1.37,-2.56},{.18,.55,13.7},Dark);
        Box(P+V{22.6*S,0,19.93},{2.54,3.61,10.2},Black,.84);
        const auto H=P+V{22.6*S,1.71,19.1};
        Rod(H,H+AxisY*.36,.74,Steel,9);
        for(int J=0;J<3;++J)
            Box(P+V{(26.57+3.05*J)*S,4.77,16.89},{2.57,5.,1.91},J ? Black:Grey,.37);
    }
    Box(P+V{0,0,24.63},{47.72,3.8,2.96},Black,1.11);
    Box(P+V{0,0,24.59},{27.32,4.04,3.33},Rubber,1.31);
    // Кассетная дека с приёмной катушкой и клавишами разной высоты.
    Box(P+V{0,13.31,-3.1},{12.45,1.27,7.84},Iron,.43);
    Box(P+V{0,14.,-3.1},{10.61,.24,5.71},Dark,.1);
    for(double S:{-1.,1.})
    {
        const auto Q=P+V{2.67*S,14.06,-3.21};
        Rod(Q,Q+AxisY*.17,S>0 ? 1.49:1.95,Cone,12);
        Ring(Q+AxisY*.17,Q+AxisY*.35,1.19,.63,Trim,13);
        for(int J=0;J<6;++J)
            Box(Q+V{.84*std::cos(Circle*J/6),.395,.84*std::sin(Circle*J/6)},{.17,.11,.16},Dark);
    }
    Box(P+V{0,13.62,-9.92},{21.81,.92,4.97},Dark,.23);
    for(int I=-3;I<=3;++I)
    {
        const auto Q=P+V{2.89*I,I==-2?14.24:14.67,-9.89};
        Box(Q,{2.63,2.21,3.94},I==-3 ? Enamel:Trim,.29);
        const auto A=Q+AxisY*1.14;
        if(I==-3) Rod(A-AxisY*.09,A+AxisY*.04,.48,Dark,8);
        else if(I==-2)
        {
            const Index K=Put(A+V{-.5,0,-.66},AxisY,Dark);
            Put(A+V{-.5,0,.66},AxisY,Dark);
            Put(A+V{.6,0,0},AxisY,Dark);
            Tri(K,K+1,K+2);
        }
        else Box(A,{.92,.1,I==2?1.04:.31},Dark);
    }
    // Составное телескопическое колено. При подъёме оно проходит перед плафоном.
    const V Root=P+V{34.,-7.72,16.};
    const V Direction=V{-.58,0,.815}.Unit();
    Round(Root-AxisZ*.51,1.63,2.21,Steel,14);
    for(int I=0;I<3;++I)
    {
        const auto A=Root+Direction*(I*28.3);
        Rod(A,A+Direction*28.3,.56-I*.108,Polished,9);
        Rod(A+Direction*27.65,A+Direction*28.43,.63-I*.104,Iron,9);
    }
    Rod(Root+Direction*84.8,Root+Direction*86.1,.69,Black,10);
}

void ShelfDetails()
{
    // Передняя кромка полки X=-788,5. Опорные поверхности в исходном
    // P35M расположены на высоте 19, 59, 99 и 232,5 см.
    Base={-840,37,0};
    Along=AxisY*(-1.);
    ShelfCarton({-105,20,19},43,35,27.2,3);
    ShelfCarton({-58,23,19},41,34,14.1,2);
    ShelfCarton({-59,21,33.2},36,28,12.84,3);
    ShelfTin({-14,25,19},12.,26.1,Iron,4);
    ShelfToolbox({31,24,19},Teal);
    ShelfTin({77,26,19},13.,26.7,Blue,5);
    ShelfCarton({111,18,19},32,33,24.,2);

    ShelfTin({-116,25,59},10.41,22.25,Blue,5);
    ShelfToolbox({-77,23,59},Enamel);
    ShelfCarton({-33,24,59},33.,28.,22.,2);
    ShelfTin({1,25,59},11.59,23.6,Enamel,4);
    ShelfTin({31,21,59},9.17,18.1,Teal,5);
    ShelfCarton({68,20,59},41.,34.,23.,3);
    ShelfTin({110,25,59},12.04,26.3,Iron,4);

    ShelfTin({-116,26,99},10.5,22.2,Blue,5);
    ShelfSupplies({-85.,23.,99});
    ShelfOil({-54.,27.,99.},false);
    ShelfOil({-29.,29.,99.},true);
    ShelfTin({-5,40,99},7.32,14.5,Iron,4);
    ShelfRadio({61,36,117});
    ShelfTin({121,32,99},8.75,20.82,Teal,5);

    ShelfCarton({-116.,17.,232.5},30.64,35.,24.6,2);
    ShelfCarton({-83.,15.,232.5},31.,32.,36.5,3);
    ShelfCarton({-46.,18.,232.5},30.,36.,28.5,2);
}
