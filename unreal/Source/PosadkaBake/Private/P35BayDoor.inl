// Стена у карты. Локальный ноль Y совпадает с облицовкой, лицевая
// плоскость дверного полотна Y=9.35, наружная грань косяка Y=15.9 см.

// Формованная деталь с радиусом в плоскости XZ и меньшим радиусом
// завальцовки лицевой кромки. Задний торец прилегает к основанию.
void DoorPlate(V Back,double Width,double Height,double Depth,double Radius,Coat M,int Steps=4)
{
    const double R=std::min(Radius,.48*std::min(Width,Height));
    const double Lip=std::min(.63*R,.65*Depth);
    const int Count=4*(Steps+1);
    const Index Start=Index(Mesh.Vertices.size());
    for(int Row=0;Row<4;++Row)
    {
        const double Tilt=Row==0 ? 0. : (Row-1)*Circle/8.;
        const double Y=Row==0 ? 0. : Depth-Lip+Lip*std::sin(Tilt);
        for(int J=0;J<4;++J)
        {
            const V Corner{(J==0 || J==3 ? 1. : -1.)*(Width*.5-R),Y,(J<2 ? 1. : -1.)*(Height*.5-R)};
            for(int K=0;K<=Steps;++K)
            {
                const double A=(J+double(K)/Steps)*Circle*.25;
                const V Out{std::cos(A),0,std::sin(A)};
                Put(Back+Corner+Out*(R-Lip*(1.-std::cos(Tilt))),Out*std::cos(Tilt)+AxisY*std::sin(Tilt),M);
            }
        }
        if(Row==0) continue;
        for(int K=0;K<Count;++K)
        {
            const Index A=Start+Row*Count+K,B=Start+Row*Count+(K+1)%Count;
            Tri(A-Count,B-Count,B); Tri(A-Count,B,A);
        }
    }
    const Index Top=Start+3*Count,Centre=Put(Back+AxisY*Depth,AxisY,M);
    for(int K=0;K<Count;++K) Tri(Centre,Top+K,Top+(K+1)%Count);
}

void DoorScrew(V P,double R,double Angle)
{
    Rod(P-AxisY*.08,P+AxisY*.21,R,Steel,7);
    const V A{std::cos(Angle),0,std::sin(Angle)};
    Face(P+AxisY*.226,A*(R*.81),A.Cross(AxisY)*(R*.12),AxisY,Dark);
}

// На плите двери остаются хвостовик под цилиндр и основание нажимной
// ручки. Скоба возвращается к полотну, свободный край закруглён.
void ExitDoor()
{
    constexpr Coat Lock{0x494845,.41f,.47f},RedPrimer{0x763332,.59f,.24f};
    constexpr double X=-136.8,Z=111.9;
    DoorPlate({X,9.31,108.4},5.8,21.2,.63,1.9,Rubber);
    DoorPlate({X,9.78,108.4},5.45,20.65,1.02,1.73,Lock,6);
    for(double H:{99.95,116.9}) DoorScrew({X,10.8,H},.43,H);
    const V Stem{X,10.74,Z};
    Ring(Stem,Stem+AxisY*.84,2.23,1.53,Steel,14);
    Rod(Stem,Stem+AxisY*1.28,1.58,Black,12);
    Rod(Stem+AxisY,Stem+AxisY*2.67,1.47,Polished,12);
    std::vector<V> Handle{Stem+AxisY*2.55,Stem+AxisY*4.39};
    for(int I=0;I<=9;++I)
    {
        const double A=I*Circle/36.;
        Handle.push_back(Stem+V{2.25*(std::cos(A)-1.),4.91+2.25*std::sin(A),0});
    }
    for(int I=0;I<=7;++I)
    {
        const double A=I*Circle/32.;
        Handle.push_back(Stem+V{-12.55-1.8*std::sin(A),5.36+1.8*std::cos(A),0});
    }
    Handle.push_back(Stem+V{-14.35,4.87,0});
    Pipe(Handle,1.18,Steel,9);
    Rod(Stem+V{-12.5,7.16,0},Stem+V{-2.75,7.16,0},1.28,Polished,10);
    const V LockCentre{X,10.69,104.9};
    DoorPlate(LockCentre-AxisZ*.69,1.28,2.65,.64,.6,Brass);
    Rod(LockCentre,LockCentre+AxisY*.73,.92,Brass,12);
    Rod(LockCentre+AxisY*.71,LockCentre+AxisY*.85,.66,Steel,10);
    Face(LockCentre+AxisY*.87,AxisX*.135,AxisZ*.51,AxisY,Dark);

    for(double H:{35.25,199.25})
    {
        // Одна карта петли на раме, вторая на утопленной створке.
        DoorPlate({-235.65,15.82,H-2.86},6.1,5.2,.63,.55,Lock);
        DoorPlate({-226.58,9.29,H+2.86},10.45,5.2,.68,.65,Lock);
        for(double Shift:{-1.43,1.43})
        {
            DoorScrew({-236.83,16.45,H-2.86+Shift},.49,Shift);
            for(double D:{-224.1,-228.3}) DoorScrew({D,9.97,H+2.86+Shift},.49,Shift*D);
        }
        Box({-230.69,13.49,H+2.86},{1.35,7.28,4.3},Lock);
        Box({-232.44,16.45,H-2.86},{2.5,1.47,4.32},Lock);
        const V Pin{-231,17.16,H};
        Round(Pin-AxisZ*6.9,1.17,13.8,Steel,12);
        for(double Side:{-1.,1.})
        {
            Rod(Pin+AxisZ*(Side*.29),Pin+AxisZ*(Side*6.09),1.71,Iron,12);
            Round(Pin+AxisZ*(Side*5.93-.24),1.82,.48,RedPrimer,12);
            Round(Pin+AxisZ*(Side*6.4-.33),1.50,.66,Steel,12);
        }
        Round(Pin-AxisZ*.31,1.73,.62,Brass,12);
    }
    // Прижимная полоса у низа, утопленные головки заклёпок.
    for(double H:{3.5,14.2})
        for(int I=0;I<6;++I) DoorScrew({-228.+19.6*I,12.25,H},.48,.6*I);
    for(double D:{-205.4,-152.6}) for(double H:{180.5,197.7})
        DoorScrew({D,15.15,H},.39,H+D);
    for(double H:{19.,80.,159.,229.})
        for(double D:{-235.6,-122.4}) DoorScrew({D,15.9,H},.67,H-D);
}

void WallGland(V P,double Sign)
{
    // Обжимной сальник на вводе кабеля, край уходит в стенку коробки.
    Rod(P-AxisZ*(.13*Sign),P+AxisZ*(1.2*Sign),2.34,Iron,8);
    Rod(P+AxisZ*Sign,P+AxisZ*(3.09*Sign),1.92,Grey,6);
    Rod(P+AxisZ*(3.04*Sign),P+AxisZ*(4.04*Sign),1.54,Rubber,8);
}

void WallClip(V P)
{
    DoorPlate({P.X,-.08,P.Z},8.55,2.6,1.09,.68,Iron,2);
    Box({P.X,P.Y*.5,P.Z},{2.2,P.Y,1.8},Iron);
    Rod(P-AxisZ*1.14,P+AxisZ*1.14,1.66,Steel,8);
    for(double D:{-3.08,3.08}) DoorScrew({P.X+D,1.01,P.Z},.42,D+P.Z);
}

void BreakerBoard()
{
    // Накладной шкаф, окантовка, резиновая прокладка под крышкой,
    // монтажные проушины с анкерами. Первые два автомата старого образца.
    constexpr Coat Cabinet{0x535f5f,.53f,.34f},Ceramic{0xddd6bb,.49f,.02f},
                   Ivory{0xaf9f7e,.56f,.04f},Lever{0x395e76,.39f,.09f};
    for(double X:{-81.,-45.})
    {
        DoorPlate({X,-.35,209},5.7,56,1.69,1.17,Iron);
        for(double H:{182.5,235.5}) DoorScrew({X,1.34,H},.89,H);
    }
    DoorPlate({-63,1.2,209},46.3,50.,18.9,2.35,Cabinet,6);
    DoorPlate({-63,20.03,209},46.45,49.6,.85,2.38,Rubber);
    DoorPlate({-63,20.8,209},46.85,50.2,3.36,2.31,Grey,6);
    DoorPlate({-63,24.08,206.1},36.5,22.8,1.4,1.1,Iron);
    DoorPlate({-63,25.38,206.1},34.3,20.9,.29,.83,Dark);
    for(double D:{-82.8,-43.2}) for(double H:{187.8,230.2})
        DoorScrew({D,24.16,H},.74,D+H);
    for(double H:{194.,223.})
    {
        Round({-86.23,21.3,H-3.51},1.19,7.02,Steel,9);
        Round({-86.23,21.3,H-.32},1.28,.64,Iron,9);
    }
    // Съёмный кожух шины, ряд автоматов и индивидуальные флажки.
    Box({-63,25.91,206},{33.96,.61,5.6},Steel);
    for(int I=0;I<6;++I)
    {
        const double X=-76.5+I*5.4;
        const bool Off=I==3;
        const Coat Key=I<2 ? Enamel:Lever;
        DoorPlate({X,25.58,206},5.16,18.96,3.84,.49,I<2 ? Ivory:Ceramic,3);
        DoorPlate({X,29.33,206},4.04,7.59,.39,.62,Black,3);
        for(double H:{198.94,213.06})
        {
            Rod({X,29.4,H},{X,29.51,H},.97,Dark,8);
            DoorScrew({X,29.54,H},.68,H-X);
        }
        const double Tip=Off ? 204.12:207.88;
        Rod({X,29.59,206},{X,31.23,Tip},1.19,Key,8);
        DoorPlate({X,31.,Tip},4.19,2.73,1.12,.47,Key,3);
        for(double D:{-.44,.18,.8})
            Face({X,32.138,Tip+D},AxisX*1.53,AxisZ*.086,AxisY,I<2 ? Oxide:Black);
        Box({X,29.49,211.08},{3.27,.23,.77},Off ? Teal:Enamel);
        // Лента для маркировки с разным числом коротких штрихов.
        Box({X,24.26,192.32},{4.77,.27,2.37},Label);
        for(int J=0;J<(I%3)+1;++J)
            Face({X+.52*(2*J-I%3),24.42,192.32},AxisX*.132,AxisZ*.6,AxisY,Black);
    }
    Rod({-42.42,24.11,206},{-42.42,24.87,206},1.59,Steel,10);
    Face({-42.42,24.91,206},AxisX*.24,AxisZ*.93,AxisY,Dark);
    for(int I=0;I<5;++I)
    {
        const double H=220.6+I*1.97;
        Face({-56.47,24.19,H},AxisX*9.21,AxisZ*.41,AxisY,Dark);
        DoorPlate({-56.47,24.13,H+.58},19.3,.92,.93,.43,Cabinet,3);
    }
    // Заводские таблички на шкафу и маркировка опасного напряжения.
    Mark({-74.4,24.24,224.7},11.6,10.8,12);
    DoorPlate({-63.,24.1,187.92},13.9,3.86,.23,.36,Iron,2);
    Mark({-63.,24.41,187.92},12.6,3.32,13);
    for(double X:{-74.,-53.})
        Rod({X,11,233.89},{X,11,235.46},2.94,Iron,8);
    WallGland({-63,6.2,184},-1.);
    WallGland({-76,12,184},-1.);
}

void DoorStation(double X)
{
    constexpr Coat Shell{0x525753,.46f,.19f},Button{0x99483c,.44f,.03f};
    DoorPlate({X,-.18,121.6},12.35,19.3,9.41,1.75,Shell);
    DoorPlate({X,9.08,121.6},12.12,19.,.78,1.68,Rubber);
    DoorPlate({X,9.8,121.6},12.45,19.29,2.18,1.72,Grey);
    for(double Side:{-1.,1.}) for(double H:{113.6,129.6})
        DoorScrew({X+Side*4.48,11.98,H},.49,X-H);
    for(double H:{117.97,125.23})
    {
        const bool Stop=H>120.;
        const V P{X,11.89,H};
        Rod(P,P+AxisY*.81,3.28,Rubber,10);
        Ring(P+AxisY*.73,P+AxisY*1.44,3.03,2.38,Steel,12);
        Rod(P+AxisY*.62,P+AxisY*1.91,2.31,Stop ? Button:Teal,11);
        if(Stop)
        {
            Rod(P+AxisY*1.9,P+AxisY*2.94,2.73,Enamel,12);
            Ring(P+AxisY*2.91,P+AxisY*3.,1.02,.75,Label,10);
        }
        else Face(P+AxisY*1.94,AxisX*.15,AxisZ*.89,AxisY,Label);
    }
    WallGland({X,6.2,131.25},1.);
    // Левый спуск идёт в шкаф, правый в коробку над картой.
    Rod({X,6.2,133.3},{X,6.2,X<0. ? 182.:326.},1.24,Black,9);
    WallClip({X,6.2,154});
    if(X>0.)
    {
        WallGland({X,6.2,324.},-1.);
        WallClip({X,6.2,235});
        WallClip({X,6.2,309});
    }
    else
    {
        WallGland({X,6.2,111.95},-1.);
        // Петля кабеля имеет непрерывную касательную в нижней точке.
        Cable({-76,12,180.35},{-76,12,141},{-83,12,88},{-70,10,88},1.12,Black,16);
        Cable({-70,10,88},{-62,8.77,88},{-63,6.2,100},{-63,6.2,108.35},1.12,Black,9);
    }
}

void TwinOutlet()
{
    constexpr Coat Bakelite{0xbfc2ac,.44f,.02f};
    DoorPlate({123,-.13,119},25.8,14.2,6.28,2.1,Grey,5);
    DoorPlate({123,6.,119},26.1,14.4,.91,1.98,Black);
    DoorPlate({123,6.85,119},26.3,14.6,1.98,2.01,Bakelite,5);
    for(double X:{116.8,129.2})
    {
        const V P{X,8.76,119};
        Ring(P,P+AxisY*1.88,5.18,4.34,Bakelite,16);
        Ring(P+AxisY*.01,P+AxisY*1.78,4.39,4.08,Iron,16);
        Rod(P,P+AxisY*.51,4.12,Black,14);
        for(double D:{-1.,1.})
        {
            const V A=P+V{D*1.45,.49,0};
            Ring(A,A+AxisY*.13,.72,.48,Grey,7);
            Rod(A,A+AxisY*.065,.49,Dark,7);
            Box(P+V{0,1.03,D*3.72},{1.44,1.03,.27},Brass);
        }
        DoorScrew(P+AxisY*.52,.34,X);
    }
    for(double X:{111.62,134.38}) for(double H:{114.16,123.84})
        DoorScrew({X,8.83,H},.39,X+H);
    // Поднятая защита от брызг и ось с двумя возвратными пружинами.
    DoorPlate({123,7.82,131.13},26.57,10.84,1.42,1.37,Teal);
    DoorPlate({123,9.17,131.13},24.87,9.33,.56,1.12,Iron);
    Mark({123,9.8,131.49},8.5,3.06,14);
    Rod({109.4,9.22,126.41},{136.6,9.22,126.41},.68,Steel,8);
    for(double X:{113.,133.})
    {
        Rod({X-1.95,9.22,126.41},{X+1.95,9.22,126.41},1.19,Teal,9);
        for(int I=0;I<4;++I)
            Rod({X-1.42+I*.85,9.22,126.41},{X-1.14+I*.85,9.22,126.41},1.29,Brass,7);
    }
    WallGland({123,3.5,111.98},-1.);
    Rod({123,3.5,0},{123,3.5,108.54},1.16,Iron,9);
    for(double H:{12.,92.}) WallClip({123,3.5,H});
}

void DoorHardware()
{
    Base={0,-878,0};
    Along=AxisX;
    ExitDoor();
    BreakerBoard();
    DoorStation(-63.);
    DoorStation(195.);
    TwinOutlet();
}
