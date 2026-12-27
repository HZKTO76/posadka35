// Стеклянная трубка и обратный провод идут в разные секции. Пока
// собираем MI_1, оставляем на торцах фарфоровые колпачки с изолятором.
// Во втором проходе MI_29 получает относительную яркость в V.
void GlassRun(const std::vector<V>& Points,Coat Tint,double R,bool Lit,float Gain)
{
    if(!Lit)
    {
        for(V End:{Points.front(),Points.back()})
        {
            Rod({End.X,6,End.Z},End-AxisY*.8,.8,Black);
            Rod(End-AxisY*3.,End-AxisY*.56,1.72,Iron,10);
        }
        return;
    }
    const auto First=Mesh.Vertices.size();
    Pipe(Points,R,Tint,10);
    for(auto I=First;I<Mesh.Vertices.size();++I)
    {
        Mesh.Vertices[I].UV[0]=.5f;
        Mesh.Vertices[I].UV[1]=Gain;
    }
}

void Club(bool Lit)
{
    constexpr Coat Ice{0x62eaff,.28f,0},Cherry{0xff2757,.31f,0};
    Base={-94,-878,0}; Along=AxisX;
    if(!Lit)
    {
        // Рама из трубы, опоры букв и трансформатор под правой стойкой.
        for(double H:{384.,411.,438.})
            Box({0,4,H},{339,3,3},Black,.38);
        for(double X:{-164.,-111.,-58.,-5.,54.,110.,164.})
        {
            Box({X,1.25,411},{3.5,2.5,67},Iron,.3);
            for(double H:{380.,442.}) Rod({X,2.4,H},{X,4.3,H},1.46,Steel,6);
        }
        Box({152,5,367.5},{31,10,12},Black,.82);
        for(int J=0;J<7;++J)
            Box({142.+3.*J,10.08,367.5},{1.1,.28,7},Dark);
        Cable({136,5,368},{98,7,370},{65,13,358},{29,9,339},.8);
        Cable({168,6,368},{187,4,366},{181,5,406},{165,5,411},.7);
    }
    // Оригинальный наклонный шрифт. Смягчаем каждый изгиб трубки,
    // оставляем небольшой зазор между выводами соседних цепей.
    const auto Stroke=[&](double Offset,std::initializer_list<std::array<double,2>> Nodes,bool Number=false)
    {
        std::vector<V> Path;
        for(const auto& Pair:Nodes)
        {
            auto [X,Z]=Pair;
            Path.push_back({Offset+X+.146*Z,11.,386+Z});
        }
        std::vector<V> Bend{Path.front()};
        for(std::size_t I=1;I+1<Path.size();++I)
        {
            const V P=Path[I],D=Path[I-1]-P,E=Path[I+1]-P;
            const double L=std::min({4.4,.44*std::sqrt(D.Dot(D)),.44*std::sqrt(E.Dot(E))});
            for(int K=0;K<=4;++K)
            {
                const double T=K*.25;
                Bend.push_back(P+(D.Unit()*((1-T)*(1-T))+E.Unit()*(T*T))*L);
            }
        }
        Bend.push_back(Path.back());
        GlassRun(Bend,Number ? Ice:Cherry,1.42,Lit,Number ? 8.f:12.f);
    };
    Stroke(-159,{{36,50},{0,50},{0,0},{27,0},{36,6},{36,19},{29,25},{6,25}});
    Stroke(-109,{{0,0},{0,50},{35,50},{35,0}});
    Stroke(-62,{{0,0},{16,50},{24,50},{40,0}});
    Stroke(-62,{{10,17},{30,17}});
    Stroke(-10,{{0,0},{0,50}});
    Stroke(-10,{{36,0},{36,50}});
    Stroke(-10,{{5,25},{31,25}});
    Stroke(59,{{0,50},{27,50},{35,44},{35,33},{28,26},{36,19},{36,7},{29,0},{0,0}},true);
    Stroke(59,{{13,26},{24,26}},true);
    Stroke(112,{{36,50},{1,50},{1,27},{28,27},{36,20},{36,7},{28,0},{0,0}},true);

    // Свет над шиномонтажом. Линия крыши и арок заниженного универсала.
    Base={1000,-144,0}; Along=AxisY;
    if(!Lit)
    {
        for(double H:{381.,414.,446.}) Box({0,5,H},{346,3,3},Black,.35);
        for(double X:{-155.,-92.,0.,95.,155.}) Box({X,2,413},{4,4,78},Iron,.41);
        Box({-132,6,363},{26,12,11},Iron,.72);
        Cable({-145,8,363},{-184,9,363},{-178,7,397},{-145,6,414},.65);
    }
    GlassRun({{-154,11,389},{-155,11,409},{-146,11,438},{-142,11,442},{-135,11,443},
              {-50,11,445},{7,11,444},{20,11,441},{66,11,414},{127,11,410},
              {148,11,406},{153,11,399},{154,11,386}},Ice,1.63,Lit,8.f);
    GlassRun({{-131,11,413},{42,11,413}},Ice,1.17,Lit,7.f);
    GlassRun({{-70,11,382},{67,11,382}},Cherry,1.51,Lit,11.f);
    for(double S:{-1.,1.})
    {
        std::vector<V> Wheel;
        for(int I=0;I<=36;++I)
        {
            const double A=Circle*(.025+.95*I/36.);
            Wheel.push_back({98*S+22*std::sin(A),11.,382.-22*std::cos(A)});
        }
        GlassRun(Wheel,Ice,1.4,Lit,7.f);
        GlassRun({{130*S,11,382},{152*S,11,382}},Cherry,1.51,Lit,11.f);
    }
}

// Вытяжка со швами обечаек, подвесами, переходом в стену и решёткой.
void Extractor()
{
    Base={0,-878,0}; Along=AxisX;
    constexpr Coat Zinc{0x8e9a99,.49f,.64f};
    Rod({-741,50,506},{328,50,506},22,Zinc,32);
    for(int I=0;I<10;++I)
    {
        const double X=-720+I*114;
        Rod({X-1.1,50,506},{X+1.1,50,506},22.86,Steel,32);
        if(I%2) continue;
        Rod({X-3,50,506},{X+3,50,506},23.48,Iron,32);
        Box({X,50,482},{7,60,2},Steel);
        for(double Y:{23.,77.})
        {
            Rod({X,Y,479},{X,Y,678},.81,Iron);
            Rod({X,Y,479.4},{X,Y,481},1.57,Steel,6);
            Box({X,Y,677.8},{8,8,3},Grey);
        }
    }
    Box({-762,50,506},{44,52,52},Iron,2.1);
    Box({-762,77,506},{40,4,47},Black,1.2);
    for(int I=-4;I<=4;++I)
        Box({-762,81,506.+I*4.7},{36,6,1.34},Steel,.42);
    std::vector<V> Bend;
    for(int I=0;I<=20;++I)
    {
        const double A=I*Circle/80;
        Bend.push_back({328+50*std::sin(A),50*std::cos(A),506});
    }
    Pipe(Bend,22,Zinc,32,false);
    for(int I:{1,6,11,16,19})
    {
        const V D=(Bend[I+1]-Bend[I-1]).Unit();
        Rod(Bend[I]-D*.7,Bend[I]+D*.7,22.84,Steel,32);
    }
    Box({378,1.2,506},{60,2.4,60},Iron);
    for(double X:{354.,402.}) for(double H:{482.,530.})
        Rod({X,2,H},{X,4,H},1.79,Steel,6);
}

// Накладные рабочие линейки под навесами, провод и независимые клипсы.
void ServiceStrips(bool Lit)
{
    Base={0,1000,0}; Along=AxisX*(-1.);
    for(double X:{-765.,-465.,-158.})
    {
        if(!Lit)
        {
            Box({X,106,309},{204,18,5},Iron,.8);
            for(double S:{-1.,1.})
            {
                Box({X+S*99,106,306},{5,15,9},Label,.75);
                Rod({X+S*83,4,344},{X+S*83,106,312},1.43,Steel);
                Box({X+S*83,3,344},{9,6,15},Grey);
                Box({X,106+S*8,305},{197,1.3,4.5},Steel,.35);
            }
            Cable({X-80,100,312},{X-81,70,328},{X-117,46,295},{X-108,22,321},.76);
        }
        else
        {
            for(double Y:{102.,110.})
                GlassRun({{X-97,Y,304.5},{X+97,Y,304.5}},{0xffdaa1,.55f,0},1.45,true,4.f);
        }
    }
}
