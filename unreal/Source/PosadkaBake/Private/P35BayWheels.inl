// Только запас на полках шиномонтажа. Профиль шины замкнут изнутри:
// на четырёх угловых местах хранятся покрышки без дисков.
void SpareTyre(V P,double Offset)
{
    constexpr Coat Wall{0x333435,.78f,0},Shoulder{0x393a39,.87f,0},
                   Raised{0x414141,.77f,0},Groove{0x1c2022,.96f,0};
    Turned(P,AxisY,64,{
        {21.35,-8.6,Rubber},{21.65,-9.33,Wall},{24.3,-10.17,Wall},
        {28.6,-10.58,Wall},{32.7,-9.49,Shoulder},{34.68,-7.92,Shoulder},
        {35.4,-6.68,Groove},{35.4,-2.97,Dark},{34.97,-2.8,Dark},
        {34.97,-2.12,Dark},{35.9,-1.89,Shoulder},{35.9,1.89,Dark},
        {34.97,2.12,Dark},{34.97,2.8,Dark},{35.4,2.97,Groove},
        {35.4,6.68,Shoulder},{34.93,7.57,Shoulder},{33.59,9.,Wall},
        {32.42,9.67,Rubber},{31.92,10.07,Raised},{31.64,10.17,Wall},
        {30.8,10.32,Wall},{28.26,10.63,Wall},{26.01,10.57,Wall},
        {24.92,10.41,Raised},{24.43,10.5,Rubber},{23.96,10.19,Wall},
        {22.22,9.65,Rubber},{21.35,8.61,Dark},{21.35,7.17,Dark},
        {28.,6.58,Dark},{31.78,4.83,Dark},{31.78,-4.83,Dark},
        {28.,-6.58,Dark},{21.35,-7.17,Dark},{21.35,-8.6,Rubber}});

    // Два ряда косых шашек с открытыми промежутками. Направление
    // канавок меняется у центральной дорожки, а не через одну шашку.
    for(double Side:{-1.,1.}) for(int I=0;I<36;++I)
    {
        const double A=Circle*I/36.+Offset;
        const auto Point=[&](double Shift,double Depth,double R)
        {
            return P+V{R*std::cos(A+Shift),Side*Depth,R*std::sin(A+Shift)};
        };
        const auto Quad=[&](V B,V C,V D,V E,Coat Paint,V Out)
        {
            V N=(C-B).Cross(D-B).Unit();
            if(N.Dot(Out)<0.) N=N*(-1.);
            const Index Start=Put(B,N,Paint);
            Put(C,N,Paint); Put(D,N,Paint); Put(E,N,Paint);
            Tri(Start,Start+1,Start+2); Tri(Start,Start+2,Start+3);
        };
        const V Radial{std::cos(A),0,std::sin(A)},Tangent{-std::sin(A),0,std::cos(A)};
        // Подошва немного входит в сплошной пояс, перекрывая хорду.
        const V Upper[]={Point(0.,3.07,35.88),Point(.143,3.07,35.88),
                         Point(.195,6.7,35.66),Point(.052,6.7,35.66)};
        const V Lower[]={Point(0.,3.07,35.19),Point(.143,3.07,35.19),
                         Point(.195,6.7,35.19),Point(.052,6.7,35.19)};
        Quad(Upper[0],Upper[1],Upper[2],Upper[3],Shoulder,Radial);
        const V Out[]={AxisY*(-Side),Tangent,AxisY*Side,Tangent*(-1.)};
        for(int J=0;J<4;++J)
        {
            const int K=(J+1)%4;
            Quad(Upper[J],Upper[K],Lower[K],Lower[J],Rubber,Out[J]);
        }
    }
}

// Спица с утолщённой пяткой, выгибом и фасками на обеих кромках.
void SpareSpoke(V P,double Angle,double Width,double Sweep,Coat Paint)
{
    const V R{std::cos(Angle),0,std::sin(Angle)},L{-R.Z,0,R.X};
    struct Rib { double Radius,Half,Front,Slide; };
    const Rib Rows[]={{6.45,Width,8.6,0.},{10.5,Width*.73,7.47,.34*Sweep},
                      {17.5,Width*.68,6.78,Sweep},{20.78,Width*.96,7.92,Sweep}};
    V Before[6]{};
    for(const auto& Row:Rows)
    {
        const V Centre=P+R*Row.Radius+L*Row.Slide+AxisY*Row.Front;
        const double W=Row.Half,B=.24;
        const V Loop[]={Centre-L*W-AxisY*2.45,Centre-L*W-AxisY*B,
                        Centre-L*(W-B),Centre+L*(W-B),
                        Centre+L*W-AxisY*B,Centre+L*W-AxisY*2.45};
        if(Row.Radius>Rows[0].Radius)
        {
            const V Out[]={L*(-1.),AxisY-L,AxisY,AxisY+L,L,AxisY*(-1.)};
            for(int J=0;J<6;++J)
            {
                const int K=(J+1)%6;
                V N=(Before[K]-Before[J]).Cross(Loop[J]-Before[J]).Unit();
                if(N.Dot(Out[J])<0.) N=N*(-1.);
                const Coat Tint=J==2 ? Paint : J==1 || J==3 ? Polished:Iron;
                const Index First=Put(Before[J],N,Tint);
                Put(Before[K],N,Tint); Put(Loop[K],N,Tint); Put(Loop[J],N,Tint);
                Tri(First,First+1,First+2); Tri(First,First+2,First+3);
            }
        }
        for(int I=0;I<6;++I) Before[I]=Loop[I];
    }
}

void SpareRim(V P,int Style,double Angle)
{
    constexpr Coat Satin{0xb4b9bc,.36f,.72f},Graphite{0x5b6064,.34f,.67f};
    const Coat Paint=Style==1 ? Graphite:Satin;
    Turned(P,AxisY,56,{
        {21.18,-8.,Iron},{21.58,-8.,Iron},{21.6,8.47,Steel},
        {21.91,9.4,Polished},{21.75,9.72,Polished},{21.07,9.72,Steel},
        {20.41,9.31,Paint},{20.03,8.45,Paint},{19.91,7.86,Iron},
        {19.87,4.45,Iron},{20.32,2.34,Iron},{20.32,-7.45,Steel},{21.18,-8.,Steel}});
    const int Count=Style==1 ? 10 : Style==2 ? 6:5;
    const double Width=Count==10 ? 1.68 : Count==6 ? 2.61:3.28;
    for(int I=0;I<Count;++I)
        SpareSpoke(P,Angle+I*Circle/Count,Width,Style==2 ? 0.:Style==1 ? .87:-1.27,Paint);
    // Колесо снято. Посадочное отверстие открыто, вокруг него четыре
    // утопленных крепления с шестигранником.
    Turned(P,AxisY,36,{{3.04,3.2,Iron},{6.46,3.2,Iron},{7.66,6.12,Paint},
        {7.55,8.05,Paint},{6.84,8.92,Paint},{3.93,8.92,Steel},{3.52,9.26,Polished},
        {3.07,9.26,Iron},{2.79,8.78,Dark},{2.79,3.61,Iron},{3.04,3.2,Iron}});
    for(int J=0;J<4;++J)
    {
        const double A=Angle+J*Circle/4.;
        const V Q=P+V{5.21*std::cos(A),8.89,5.21*std::sin(A)};
        Rod(Q,Q+AxisY*.16,1.29,Dark,9);
        Rod(Q+AxisY*.15,Q+AxisY*.64,.91,Steel,6);
        Rod(Q+AxisY*.64,Q+AxisY*.71,.47,Black,6);
    }
    const double Stem=Angle+Circle/(Count*2.);
    const V Tip=P+V{20.45*std::cos(Stem),9.11,20.45*std::sin(Stem)};
    Rod(Tip-AxisY*.84,Tip+AxisY*.99,.38,Rubber,6);
    Rod(Tip+AxisY*.99,Tip+AxisY*1.62,.42,Brass,8);
}

void SpareWheels()
{
    Base={922,149,0};
    Along=AxisY;
    // Несущие полки MI_1 имеют верх 13,6, 96,6 и 179,6 см. При радиусе
    // 35,9 см центральный пояс касается каждой полки в нижней точке.
    for(int Row=0;Row<3;++Row) for(int Column=0;Column<3;++Column)
    {
        const V P{85.*(Column-1),0.,49.5+Row*83.};
        const double Phase=.21*Row+.73*Column;
        SpareTyre(P,Phase);
        if(Row==1 || Column==1) SpareRim(P,(Column+Row*2)%3,Phase);
    }
}
