// Включается в BulletinWorld.cpp. Контроль чистого объёма над стойкой
// и перед её кромкой по всем граням комнаты. Размеры в см, оси UE.
static void ShiftClearance()
{
    const auto Room=Story::Cafe::Room();
    const auto Clear=[&](std::array<double,3> Low,std::array<double,3> High)
    {
        for (size_t K=0;K<Room.Indices.size();K+=3)
        {
            const auto* P=Room.Vertices[Room.Indices[K]].Position;
            const auto* Q=Room.Vertices[Room.Indices[K+1]].Position;
            const auto* R=Room.Vertices[Room.Indices[K+2]].Position;
            bool Outside=false;
            for (int I=0;I<3;++I)
                if (std::max({P[I],Q[I],R[I]})<=Low[I] || std::min({P[I],Q[I],R[I]})>=High[I])
                    Outside=true;
            assert(Outside);
        }
    };
    Clear({-38.,-26.,105.04},{53.,26.,127.});
    Clear({-38.,14.,.2},{0.,26.,127.});
}

// Самый тесный вертикальный кадр получается при ширине 2,39×720.
// Отдельно учитываем каше при 1280×720. Все промежуточные соотношения
// линейны по ширине, более высокие холсты только отодвигают плашку.
static double ShiftExtent(const Shift::Take& S,int I,const PosadkaStory::Handset::Mesh& Shape,double Panel)
{
    const auto Item=Shift::Placement(S,I);
    if (!Item.Visible) return 1.e6;
    constexpr double Rad=std::numbers::pi/180.;
    const auto View=Shift::Camera(S);
    const auto Axis=At(View.Target)-At(View.Eye);
    const double H=std::hypot(Axis.X,Axis.Y),D=std::sqrt(Axis.SizeSquared());
    const double F=.5/std::tan(View.Fov*Rad*.5);
    const double C=std::cos(Item.Pitch*Rad),A=std::sin(Item.Pitch*Rad);
    const double U=std::cos(Item.Yaw*Rad),B=std::sin(Item.Yaw*Rad);
    double Low=0.,High=1.e9,Margin=1.e6;
    for (const auto& V:Shape.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const double Front=C*X-A*Z;
        const FVector P{Item.P.X+U*Front-B*Y,Item.P.Y+B*Front+U*Y,Item.P.Z+A*X+C*Z};
        assert(P.X>-38. && P.X<53. && P.Z>.2 && P.Z<127.);
        if (I<3)
            assert(std::abs(P.Y-Shift::Lane(I))<5.5 && P.Z>105.04);
        else
        {
            assert(P.Y>14. && P.Y<26.);
            // Отделяем даже наклонённый подстаканник от всей стойки
            // одной плоскостью через край X=0, Z=105.04 с уклоном >=0.
            if (P.X<0.) Low=std::max(Low,(P.Z-105.04)/P.X);
            else if (P.X>0.) High=std::min(High,(P.Z-105.04)/P.X);
            else assert(P.Z>105.04);
        }
        if (Panel<=0.) continue;
        const auto R=P-At(View.Eye);
        const double Base=R.X*Axis.X+R.Y*Axis.Y;
        const double Depth=(Base+R.Z*Axis.Z)/D;
        assert(Depth>10.);
        const double Side=F*(R.Y*Axis.X-R.X*Axis.Y)/(H*Depth);
        const double Up=F*(R.Z*H-Base*Axis.Z/H)/(D*Depth);
        Margin=std::min({Margin,1280.*(.5-std::abs(Side)),
            1280.*(.5/2.39-std::abs(Up)),360.-Panel+1720.8*Up});
    }
    assert(Low<High);
    return Margin;
}

static void CheckShiftFraming()
{
    using Shift::Phase;
    ShiftClearance();
    Shift::Take S;
    double Search=1.e6,Inspect=1.e6,Slide=1.e6,Address=1.e6;
    for (int I=0;I<3;++I)
    {
        const auto Ticket=Shift::Props::Ticket(34+I);
        S.Selected=I;
        S.Cut(Phase::Search);
        Search=std::min(Search,ShiftExtent(S,I,Ticket,116.));
        S.Cut(Phase::Inspect);
        Inspect=std::min(Inspect,ShiftExtent(S,I,Ticket,94.));
        if (I!=1) continue;
        S.Choice=1;
        S.Cut(Phase::Address);
        for (int K=0;K<=408;++K)
        {
            S.T=K/120.;
            const bool Visible=Shift::Camera(S).Cut==10;
            if (Visible) assert(Shift::Turn(S)==1.);
            const auto Margin=ShiftExtent(S,I,Ticket,Visible ? 88.:0.);
            if (Visible) Address=std::min(Address,Margin);
        }
    }
    assert(Address<1.e6);
    const auto Glass=Shift::Props::Glass();
    for (bool Caught:{false,true})
    {
        S.Cut(Phase::Slide);
        S.Caught=Caught;
        for (int K=0;K<=180;++K)
        {
            S.T=K/120.;
            Slide=std::min(Slide,ShiftExtent(S,3,Glass,104.));
        }
        S.Cut(Caught ? Phase::Catch:Phase::Spill);
        for (int K=0;K<=276;++K)
        {
            S.T=K/120.;
            ShiftExtent(S,3,Glass,0.);
        }
    }
    std::fprintf(stderr,"ShiftWorld: HUD clearance (720) search %.2f, inspect %.2f, slide %.2f, address %.2f\n",
                 Search,Inspect,Slide,Address);
    assert(std::min({Search,Inspect,Slide,Address})>0.);
}
