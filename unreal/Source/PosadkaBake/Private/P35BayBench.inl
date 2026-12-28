// Детали верстака в локальных сантиметрах Builder. Профиль идёт от
// донышка к верхней кромке и внутрь. Материал задан для следующего пояса.
    struct ProfilePoint
    {
        double Radius,Height;
        Coat Paint;
        double Tilt=0,Knurl=0;
    };

    void Turned(V P,V Axis,int Steps,std::initializer_list<ProfilePoint> Profile)
    {
        const V U=(std::abs(Axis.Z)>.99 ? AxisY.Cross(Axis) : Axis.Cross(AxisZ)).Unit();
        const V W=Axis.Cross(U);
        const auto* Rows=Profile.begin();
        const int Last=int(Profile.size())-1;
        for(int I=0;I<Last;++I)
        {
            const auto A=Rows[I],B=Rows[I+1];
            const Index Start=Index(Mesh.Vertices.size());
            for(int K=0;K<Steps;++K)
            {
                const double T=Circle*K/Steps;
                const V D=U*std::cos(T)+W*std::sin(T);
                const auto Point=[&](ProfilePoint R)
                {
                    return D*(R.Radius+(K%2 ? R.Knurl : 0.))+Axis*(R.Height+R.Tilt*D.X);
                };
                const auto Slope=[&](int J)
                {
                    const V Delta=Point(Rows[J+1])-Point(Rows[J]);
                    return (D*Delta.Dot(Axis)-Axis*Delta.Dot(D)).Unit();
                };
                const V N=Slope(I);
                const auto Blend=[&](int J)
                {
                    if(J<0 || J>=Last) return N;
                    const V Other=Slope(J);
                    return Other.Dot(N)>.38 ? (Other+N).Unit() : N;
                };
                Put(P+Point(A),Blend(I-1),A.Paint);
                Put(P+Point(B),Blend(I+1),A.Paint);
            }
            for(int K=0;K<Steps;++K)
            {
                const Index J=Start+K*2,L=Start+2*((K+1)%Steps);
                if(A.Radius>0.) Tri(J,L,J+1);
                if(B.Radius>0.) Tri(J+1,L,L+1);
            }
        }
    }

    // Выдувной корпус. Пояса задают высоту, полуширину и полуглубину,
    // радиус скругления вертикальных рёбер и смещение плеча к горловине.
    void JugShell(V P,Coat Paint,double Scale=1.)
    {
        struct Contour { double Z,X,Y,R,Shift=0; };
        constexpr Contour Rows[]={
            {0,8.17,5.16,1.42},{.11,8.53,5.48,1.68},{.43,8.82,5.77,1.81},
            {1.03,8.97,6,1.91},{1.6,8.97,6,1.91},{1.89,8.84,5.83,1.93},
            {2.15,8.84,5.83,1.93},{2.45,8.97,6,1.91},{4.1,8.97,6,1.91},
            {4.67,8.94,5.94,1.96},{19.87,8.94,5.94,1.96},{20.34,8.98,6,1.89},
            {20.7,8.98,6,1.89},{21.03,8.91,5.9,2.04},{21.69,8.68,5.55,2.48,-.19},
            {22.86,8.09,4.12,2.66,-.58},{23.49,7.82,3.24,2.18,-.77},
            {23.67,7.56,2.82,1.98,-.87}};
        const int Corners=Scale>1. ? 4 : 6,Count=4*Corners;
        const Index Start=Index(Mesh.Vertices.size());
        for(int I=0;I<int(std::size(Rows));++I)
        {
            for(int K=0;K<Count;++K)
            {
                const int Q=K/Corners;
                const double A=Circle*.25*(Q+double(K%Corners)/(Corners-1));
                const V D{std::cos(A),std::sin(A),0};
                const auto Corner=[&](Contour L)
                {
                    return D*L.R+V{(Q==0 || Q==3 ? 1.:-1.)*(L.X-L.R)+L.Shift,
                                    (Q<2 ? 1.:-1.)*(L.Y-L.R),L.Z};
                };
                const V Rise=Corner(Rows[std::min(I+1,int(std::size(Rows))-1)])-Corner(Rows[std::max(0,I-1)]);
                Put(P+Corner(Rows[I])*Scale,(D*Rise.Z-AxisZ*Rise.Dot(D)).Unit(),Paint);
            }
            if(I>0) for(int K=0;K<Count;++K)
            {
                const Index J=Start+Count*I+K,L=Start+Count*I+(K+Count-1)%Count;
                Tri(J-Count,L-Count,J); Tri(J,L-Count,L);
            }
        }
        // Торцы с отдельной нормалью. В центре крышки остаётся ровная площадка.
        for(int I:{0,int(std::size(Rows))-1})
        {
            const V N=AxisZ*(I ? 1. : -1.);
            const Index Centre=Put(P+AxisZ*(Rows[I].Z*Scale),N,Paint);
            for(int K=0;K<Count;++K)
            {
                auto Vertex=Mesh.Vertices[Start+Count*I+K];
                Vertex.Normal[0]=0; Vertex.Normal[1]=0; Vertex.Normal[2]=float(N.Z);
                Mesh.Vertices.push_back(Vertex);
            }
            for(int K=0;K<Count;++K)
                Tri(Centre,Centre+1+K,Centre+1+(K+1)%Count);
        }
    }

    void Can(V P,Coat Paint,Coat Accent)
    {
        JugShell(P,Paint);
        const int Grade=Accent.RGB==Enamel.RGB ? 6 : Paint.RGB==Amber.RGB || Accent.RGB==Amber.RGB ? 8 : 7;
        Mark(P+V{-.42,6.035,12.26},12.,14.,Grade);
        // Мерная полоска на закруглении корпуса и отлитые вместе с ним риски.
        Face(P+V{6.47,6.02,12.41},AxisX*.39,AxisZ*6.99,AxisY,{0xa4a68a,.48f,0});
        for(int I=0;I<9;++I)
            Face(P+V{6.48,6.13,6.1+1.56*I},AxisX*(I%2 ? .22:.43),AxisZ*.067,AxisY,Iron);
        for(int I=-2;I<=2;++I)
            Pipe({P+V{3.*I-.62,5.79,2.51},P+V{3.*I-.48,5.89,2.84},
                  P+V{3.*I+.39,5.89,3.77},P+V{3.*I+.6,5.74,4.06}},.27,Paint,6,false);
        // У рукоятки широкие пятки и зауженный хват. Между ней и
        // крышкой 5 мм зазора, пальцы проходят под поперечиной.
        Pipe({P+V{-1.23,0,22.6},P+V{-1.22,0,24.86},P+V{-1.10,0,25.89},
              P+V{-.84,0,26.63},P+V{-.40,0,27.23},P+V{.29,0,27.59},
              P+V{1.1,0,27.68},P+V{4.85,0,27.68},P+V{5.68,0,27.56},
              P+V{6.23,0,27.19},P+V{6.66,0,26.58},P+V{6.94,0,25.69},
              P+V{7.12,0,24.38},P+V{6.91,0,21.39}},1.11,Paint,14,false);
        for(double X:{-1.23,6.92})
            Turned(P+AxisX*X,AxisZ,16,{{1.55,21.52,Paint},{1.59,23.46,Paint},
                   {1.40,23.84,Paint},{1.12,24.32,Paint},{1.01,24.46,Paint}});
        const V Mouth=P-AxisX*5.35;
        Turned(Mouth,AxisZ,24,{{2.56,23.45,Paint},{2.42,23.81,Paint},{2.06,24.13,Paint},
               {1.96,24.36,Paint},{1.96,24.68,Black},{2.31,24.73,Black},{2.31,25.2,Black},
               {2.13,25.26,Paint},{2.13,25.41,Paint}});
        Turned(Mouth,AxisZ,40,{{2.13,25.32,Black},{2.32,25.5,Black,0,.13},
               {2.32,27.12,Black,0,.13},{2.27,27.32,Black},{2.02,27.41,Rubber},
               {1.89,27.32,Rubber},{0,27.32,Rubber}});
    }

    // Ряд сменных головок. Чёрный паз утоплен за шестигранным зевом.
    void SocketRail(double X)
    {
        Box({X,35.7,132.4},{62,10,4},Black,.3);
        for(int I=0;I<16;++I)
        {
            const V P{X-28.5+3.8*I,40.6,132.4};
            const double R=.99+I*.05,H=4.48+I*.076;
            Turned(P,AxisY,16,{{R*.87,0,Iron},{R*.88,1.32,Steel},{R,1.57,Steel},
                   {R,H-.72,Iron},{R*.96,H-.59,Steel},{R,H-.42,Polished},{R,H-.14,Polished},
                   {R*.91,H,Polished},{R*.71,H,Dark},{R*.71,H-.87,Dark},{0,H-.87,Dark}});
            Turned(P,AxisY,6,{{R*.87,H-.08,Steel},{R*.87,H+.05,Polished},
                   {R*.56,H+.05,Iron},{R*.56,H-.68,Iron}});
        }
    }

    void BenchEdge(double X)
    {
        // Защитная оковка свеса столешницы. Два возврата на кромках,
        // смежные профили вокруг каждого из двух ящиков и в центре.
        for(int I=-1;I<=1;++I)
        {
            const double Width=I ? 100.46 : 281.84;
            const V P{X+191.34*I,127.,93.75};
            Box(P,{Width,1.31,10.62},I ? Iron:Steel,.51);
            Box(P+V{0,.51,-4.2},{Width-.57,.62,.68},Iron,.21);
            for(double Side:{-1.,1.})
            {
                const V A=P+V{Side*(.5*Width-3.5),.6,.41};
                Turned(A,AxisY,12,{{.98,0,Iron},{.98,.26,Steel},{.84,.41,Polished},{0,.41,Polished}});
                Face(A+AxisY*.51,AxisX*.54,AxisZ*.095,AxisY,Dark);
            }
        }
    }

    void BenchFasteners(double X)
    {
        for(int I=0;I<4;++I)
        {
            // Колёсные болты стоят на шестигранных головках у диска.
            const V P{X+86.+4.8*I,80.+UnitNoise()*6.,99.5};
            Turned(P,AxisZ,6,{{1.02,0,Polished},{1.24,.17,Polished},{1.24,1.02,Steel},{1.05,1.24,Steel}});
            Turned(P,AxisZ,12,{{1.1,1.16,Steel},{1.4,1.32,Steel},{1.36,1.59,Steel},{.70,2.,Steel},
                   {.70,4.27,Polished},{.55,4.38,Steel},{0,4.38,Steel}});
        }
        // Мелкий крепёж разложен двумя рядами в стороне от кабеля лампы.
        for(int I=0;I<4;++I)
        {
            const double Angle=.31+.84*I;
            // Ось болта наклонена, на плите лежат грань шляпки и конец резьбы.
            const V AlongTable{std::cos(Angle),std::sin(Angle),0};
            const V D=(AlongTable-AxisZ*.087).Unit();
            const V P{X+123.+10.2*I,74.+1.4*(I%2),100.347};
            const V A=P-AlongTable*2.44;
            Rod(A-D*.88,A,.85,Polished,6);
            Turned(A,D,10,{{.64,-.08,Iron},{.61,.19,Steel},{.44,.31,Steel},
                   {.44,4.71,Steel},{.32,4.92,Steel},{0,4.92,Steel}});
            const V Centre=P+V{.7,9.,-.847};
            if(I%2) Ring(Centre,Centre+AxisZ*.23,1.36,.56,Steel,16);
            else Ring(Centre,Centre+AxisZ*.93,1.04,.47,Iron,6);
        }
    }

    // У крупной тары сохраняем марку и тип продукта. Полоса с фасовкой
    // 4 л или 2,5 кг внизу исходной ячейки относится только к мелкой таре.
    void BulkLabel(V P,double Width,int Cell,double Radius=0.)
    {
        if(!Labels) return;
        const auto First=Labels->Vertices.size();
        constexpr float Printed=.73f;
        Mark(P,Width,Width*Printed,Cell,Radius);
        // Mark добавляет пары верхней и нижней вершин для каждого столбца.
        const float Top=Labels->Vertices[First].UV[1];
        for(auto I=First+1;I<Labels->Vertices.size();I+=2)
        {
            float& Bottom=Labels->Vertices[I].UV[1];
            Bottom=Top+Printed*(Bottom-Top);
        }
    }

    // Запас масла 10–20 л на северной стене. Тот же профиль, что у
    // канистры на столе, с более крупным хватом и широкой горловиной.
    void StockJug(V P,double Scale,Coat Paint,int Cell)
    {
        JugShell(P,Paint,Scale);
        BulkLabel(P+V{-.46,6.02,12.24}*Scale,12.*Scale,Cell);
        Face(P+V{6.39,6.025,12.19}*Scale,AxisX*(.44*Scale),AxisZ*(6.55*Scale),AxisY,Grey);
        for(int I=0;I<7;++I)
            Face(P+V{6.39,6.11,6.72+1.81*I}*Scale,AxisX*((I%2?.21:.43)*Scale),AxisZ*.15,AxisY,Black);
        std::vector<V> Grip;
        for(const V Offset:{V{-1.24,0,22.11},V{-1.21,0,25.49},V{-.89,0,26.75},
                           V{-.16,0,27.49},V{.91,0,27.77},V{5.22,0,27.7},V{6.23,0,27.28},
                           V{6.90,0,26.45},V{7.13,0,25.41},V{7.1,0,21.34}})
            Grip.push_back(P+Offset*Scale);
        Pipe(Grip,1.22*Scale,Paint,8,false);
        const auto Lid=Cell==6 ? Enamel : Cell==8 ? Black : Blue;
        Turned(P-AxisX*(5.42*Scale),AxisZ,20,{
            {2.63*Scale,23.39*Scale,Paint},{2.13*Scale,24.05*Scale,Paint},
            {2.10*Scale,24.53*Scale,Black},{2.36*Scale,24.61*Scale,Black},
            {2.34*Scale,25.10*Scale,Lid},{2.43*Scale,25.25*Scale,Lid,0,.21},
            {2.43*Scale,27.13*Scale,Lid,0,.21},{2.21*Scale,27.35*Scale,Lid},
            {1.89*Scale,27.27*Scale,Lid},{0,27.27*Scale,Lid}});
    }

    // Жестяное ведро с закатанными кромками. На этикетке стенка прямая,
    // выше неё остаётся место под штампованные уши и шарниры дужки.
    void StockPail(V P,double R,double H,Coat Paint,int Cell,bool Raised)
    {
        Turned(P,AxisZ,24,{{0,.28,Iron},{R-.93,.28,Steel},{R-.54,0,Steel},
               {R-.09,0,Steel},{R+.08,.36,Steel},{R-.14,.78,Paint},{R-.14,2.37,Paint},
               {R,2.72,Paint},{R,H-6.34,Steel},{R+.26,H-6.,Steel},{R+.26,H-5.57,Paint},
               {R,H-5.23,Paint},{R,H-.85,Steel},{R+.39,H-.61,Polished},
               {R+.44,H-.15,Steel},{R+.24,H,Steel},{R-.62,H,Steel},
               {R-.94,H-.54,Paint},{R-2.,H-.54,Paint},{R-2.45,H-.89,Paint},{0,H-.89,Paint}});
        const double Size=std::min(H-10.,1.44*R);
        BulkLabel(P+V{0,R+.08,H*.5-1.73},Size,Cell,R+.08);
        const V Hub=P+AxisZ*(H-3.);
        for(double Side:{-1.,1.})
        {
            const auto D=AxisX*Side;
            Turned(Hub+D*(R-.13),D,12,{{1.68,0,Steel},{1.49,.46,Steel},{.58,.46,Iron},
                   {.58,1.16,Iron},{.72,1.19,Steel},{.72,1.47,Steel},{0,1.47,Steel}});
        }
        // Дужка на одном ведре поднята, на другом опущена к задней стенке.
        const V Up=Raised ? V{0,.31,.951} : V{0,-.984,-.178};
        std::vector<V> Bail;
        for(int I=0;I<=18;++I)
        {
            const double A=Circle*I/36.;
            Bail.push_back(Hub+(AxisX*std::cos(A)+Up*std::sin(A))*(R+.87));
        }
        Pipe(Bail,.19,Steel,6,false);
        if(Raised) Pipe({Bail[7],Bail[8],Bail[9],Bail[10],Bail[11]},.68,Rubber,7);
    }

    void NorthSupplies()
    {
        // 3 секции, две полки по семь мест. Нули — занятые коробками
        // ячейки исходного P35M. Остальные числа — области Mark на упаковке.
        constexpr int Slots[3][2][7]={
            {{7,0,6,6,4,5,0},{0,8,8,7,4,5,5}},
            {{4,4,0,7,6,0,8},{5,0,7,7,8,6,4}},
            {{8,6,0,4,5,7,0},{6,6,8,8,4,5,0}}};
        constexpr double First[]={61.4,363.4,668.4};
        const V Origin=Base,Forward=Along;
        for(int Row=0;Row<3;++Row) for(int Level=0;Level<2;++Level)
            for(int I=0;I<7;++I)
            {
                const int Cell=Slots[Row][Level][I];
                if(!Cell) continue;
                const double Angle=(UnitNoise()-.5)*.22;
                Base=Origin+World({-First[Row]-39.6*I,57.+UnitNoise()*10.,Level ? 179.6:96.6});
                Along=World({std::cos(Angle),std::sin(Angle),0});
                if(Cell<=5)
                {
                    const double Radius=12.25+UnitNoise()*2.37;
                    const double Height=26.5+UnitNoise()*7.36;
                    StockPail({},Radius,Height,Cell==4 ? Iron:Blue,Cell,(I+Level+Row)%3==0);
                }
                else
                {
                    const Coat Paint=Cell==6 ? Grey:Cell==7 ? Teal:Amber;
                    StockJug({},1.34+UnitNoise()*.38,Paint,Cell);
                }
                Base=Origin;
                Along=Forward;
            }
    }

    void EastSupplies()
    {
        // Восточный пролёт примыкает к шинам. Четыре места на полках
        // заняты заводскими коробками, под них оставляем по 36,1 см.
        struct Supply { int Level,Slot,Cell; double X,Angle,Size; Coat Paint; };
        constexpr Supply Stock[]={
            {0,0,7,935.,-.09,1.62,Blue},  {0,1,7,938., .04,1.51,Teal},
            {0,3,4,933.,-.06,14.2,Iron},  {0,5,7,940.,-.11,1.48,Grey},
            {0,6,6,937., .08,1.68,Enamel},
            {1,0,4,934., .11,12.9,Grey},  {1,1,7,941., .08,1.52,Blue},
            {1,2,7,936.,-.12,1.65,Teal},  {1,4,8,939.,-.07,1.47,Amber},
            {1,6,5,935., .05,13.6,Blue}};
        const V Origin=Base,Forward=Along;
        const auto PreviousSeed=Seed;
        for(const auto& S:Stock)
        {
            Base={S.X,-280.+39.6*S.Slot,S.Level ? 179.6:96.6};
            Along={-std::sin(S.Angle),std::cos(S.Angle),0};
            if(S.Cell<=5)
                StockPail({},S.Size,2.25*S.Size,S.Paint,S.Cell,S.Level==0);
            else
                StockJug({},S.Size,S.Paint,S.Cell);
        }
        Seed=PreviousSeed;
        Base=Origin;
        Along=Forward;
    }
