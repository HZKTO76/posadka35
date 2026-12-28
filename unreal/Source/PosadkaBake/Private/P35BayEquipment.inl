// Продолжение Builder. Геометрия опирается на размеры двух разных
// верстаков и прокатных стеллажей из garage.p35. Единицы — сантиметры.
    void TaskLamp()
    {
        constexpr Coat Green{0x365648,.36f,.18f}, White{0xe8dfc3,.37f,.07f};
        const V Foot{149,106,99.5}, Elbow{163,106,136}, Pivot{114,106,162};
        Turned(Foot,AxisZ,36,{{0,.34,Rubber},{8.51,.34,Rubber},{8.64,0,Rubber},
               {9.74,0,Rubber},{9.95,.17,Rubber},{10,.79,Black},{9.89,1.04,Green},
               {9.99,1.23,Green},{9.90,1.89,Green},{9.58,2.56,Green},{9.01,3.11,Green},
               {8.42,3.48,Green},{7.64,3.74,Green},{5.51,3.93,Green},{4.07,4.10,Iron},
               {3.69,4.31,Iron},{3.45,4.87,Iron},{3.31,8.28,Green},{3.12,8.54,Green},{0,8.54,Green}});
        const V Button=Foot+V{0,6.3,3.68};
        Turned(Button,AxisZ,16,{{1.51,0,Black},{1.56,.64,Black},{1.41,.83,Black},
               {1.04,.83,Enamel},{.97,1.45,Enamel},{.75,1.56,Enamel},{0,1.58,Enamel}});
        const V Shoe=Foot+AxisZ*9.;
        for(V P:{Shoe,Elbow,Pivot})
        {
            Turned(P,AxisY,20,{{0,-3.43,Steel},{1.3,-3.43,Steel},{1.67,-3.06,Green},
                   {2.48,-2.89,Green},{2.71,-2.51,Green},{2.71,2.51,Green},
                   {2.48,2.89,Green},{1.91,2.89,Steel},{1.9,3.23,Steel},{0,3.24,Steel}});
            Rod(P+AxisY*3.16,P+AxisY*4.12,1.32,Polished,6);
            Rod(P+AxisY*4.08,P+AxisY*4.37,.79,Iron,12);
        }
        for(double Side:{-1.,1.})
        {
            const V Offset=AxisY*Side*1.55;
            Rod(Shoe+Offset,Elbow+Offset,.87,Iron,12);
            Rod(Elbow+Offset,Pivot+Offset,.87,Green,12);
        }
        // Две натяжные пружины на скобах. Ось каждой параллельна рычагу,
        // концевые витки переходят в проушины на поперечных пальцах.
        auto Spring=[&](V A,V B,double Gap,double Start,double Stop)
        {
            const V AlongArm=(B-A).Unit(),Out=AxisY.Cross(AlongArm);
            const V Pin=A+AlongArm*Start,Other=A+AlongArm*Stop;
            for(const V Q:{Pin,Other})
            {
                Rod(Q-AxisY*1.55,Q+AxisY*1.55,.49,Iron,8);
                Rod(Q,Q+Out*Gap,.40,Green,8);
                Rod(Q+Out*Gap-AxisY*1.26,Q+Out*Gap+AxisY*1.26,.42,Polished,8);
            }
            const V Anchor=Pin+Out*Gap;
            std::vector<V> Path{Anchor,Anchor+AlongArm*.92+Out*.44};
            constexpr int Turns=13,Steps=12*Turns;
            for(int I=0;I<=Steps;++I)
            {
                const double T=double(I)/Steps,K=Circle*Turns*T;
                Path.push_back(Anchor+AlongArm*(1.41+(Stop-Start-2.82)*T)+
                               (Out*std::cos(K)+AxisY*std::sin(K))*.77);
            }
            Path.push_back(Other+Out*(Gap+.44)-AlongArm*.92);
            Path.push_back(Other+Out*Gap);
            Pipe(Path,.135,Steel,6,false);
        };
        Spring(Shoe,Elbow,-3.22,5.8,23.85);
        Spring(Elbow,Pivot,-3.35,6.4,26.18);
        Cable(Elbow,V{149,104,133},V{127,104,148},Pivot,.42);
        Cable(Shoe,{145,104,100},{177,95,100},{169,66,101},.43);
        Cable({169,66,101},{162,48,102},{193,48,104},{193,42,125},.43);
        Box({193,35,125},{12,7,10},Label,.54);
        Rod({193,38,125},{193,43,125},3,Black);
        // Внешняя эмаль, завальцованный обод и светлый отражатель —
        // один непрерывный профиль. Передний край находится на 2 см
        // позади центра Rect Light из PosadkaBayLight.h по оси абажура.
        const V Axis=V{-.35,0,-1}.Unit(),Top{113,106,159};
        Turned(Top,Axis,36,{{0,-1.,Black},{3.11,-1.,Black},{3.78,-.42,Black},{3.94,.21,Black},
               {3.94,2.51,Green},{4.48,2.69,Green},{5.09,3.26,Green},{5.38,4.16,Green},
               {5.42,5.55,Green},{5.73,6.54,Green},{6.39,7.67,Green},{8.76,11.52,Green},
               {10.41,13.81,Green},{10.94,14.07,Green},{11.07,14.37,Green},
               {10.98,14.69,Steel},{10.71,14.84,Steel},{10.39,14.70,White},
               {10.23,14.27,White},{8.49,11.75,White},{6.08,7.93,White},{5.27,6.75,White},
               {4.88,5.52,White},{4.69,4.14,White},{0,4.14,White}});
        Turned(Top,Axis,24,{{2.6,4.,Grey},{2.49,6.18,Brass},{2.33,6.54,Label},
               {2.22,7.53,Label},{2.78,8.42,White},{3.11,9.67,White},
               {2.97,10.92,White},{2.42,12.04,White},{1.52,12.78,White},{0,13.23,White}});
    }

    void Vise(double X,bool Occupied)
    {
        // Фибровая подкладка под литыми станинами, насечки сменных губок,
        // резьба ходового винта между ползуном и неподвижной головкой.
        const V Centre{X,80,114.8};
        Box({X,80,99.8},{44.4,42,.6},Rubber);
        for(double D:{-1.,1.})
        {
            Box({X+D*7.92-.3,80,121.5},{1.4,24.4,7.4},Steel,.22);
            for(double S:{-1.,1.})
            {
                const V P{X+D*18,80+S*17,108.3};
                Round(P,1.82,.46,Black,8);
                Round(P+AxisZ*.46,1.3,1.3,Steel,6);
            }
        }
        Rod(Centre-AxisX*9.,Centre+AxisX*9.,2.1,Iron);
        for(int I=-8;I<=8;++I)
        {
            const V P=Centre+AxisX*(I*.93);
            Rod(P,P+AxisX*.49,2.38,Steel,9);
        }
        for(double D:{-1.,1.})
            Round(Centre+V{35.4,0,D*10.8-1.6},1.93,2.42,Iron,10);
        if(Occupied)
        {
            Box({X-.3,86,126},{14.44,8,15},Oxide,.3);
            Box({X,86,133.2},{13.73,8.8,1.3},Steel,.26);
            Box({X,86,135},{11,8.1,2.6},Iron,.18);
            Rod({X,90,128},{X,90.3,128},2.4,Dark);
        }
    }

    void Battery(V P)
    {
        Box(P+AxisZ*8.5,{30,17.5,17},Black,.48);
        Box(P+AxisZ*16.7,{30.6,18,2.2},Rubber,.34);
        Box(P+V{0,8.8,8.2},{22,.25,10.3},Label);
        Box(P+V{0,8.98,10},{21,.15,6},Blue);
        for(int I=0;I<6;++I)
            Round(P+V{I*4.3-10.75,-2,17.8},1.81,.82,Dark,9);
        for(double D:{-1.,1.})
        {
            const V A=P+V{D*11,5,17.8};
            Round(A,1.95,.8,D<0?Enamel:Blue);
            Round(A+AxisZ*.8,1.17,2.1,Grey,10);
        }
        Pipe({P+V{-15,0,14},P+V{-17,0,20},P+V{-14,0,24},P+V{14,0,24},
              P+V{17,0,20},P+V{15,0,14}},.75,Black,6);
    }

    void ShelfStock()
    {
        // Сварные укосины в задней плоскости, на фасаде сквозной крепёж
        // стоек и сменные бирки на завальцованном крае полок.
        constexpr Coat Paper{0xb19a73,.89f,0};
        for(double X:{-180.,-482.,-787.})
        {
            for(double D:{-1.,1.})
            {
                const double Y=15.+D*1.6;
                Rod({X-145*D,Y,9.55},{X+145*D,Y,258.55},1.45,Iron,6);
                for(double H:{9.55,92.55,175.55,258.55})
                {
                    const V P{X+D*145,95,H};
                    if(H<15 || H>240)
                        Rod({P.X,11,H},{P.X,18,H},2.36,Steel,6);
                    Rod(P,P+AxisY*.8,2.5,Iron,10);
                    Rod(P+AxisY*.8,P+AxisY*2.,1.75,Steel,6);
                }
            }
            for(double H:{9.55,92.55,175.55})
            {
                Box({X,95.4,H+3.52},{280,1.7,.92},Steel);
                const V P{X+90,95,H};
                Box(P+AxisY*.5,{24,1.1,6},Iron);
                Box(P+AxisY*1.1,{22,.3,5},Paper);
                Box(P+V{1.,1.35,.35},{13,.22,.9},Black);
            }
        }
        // Поверхность нижних коробок находится в 84 см от стены.
        for(int I=0;I<7;++I)
        {
            const double X=-61.4-39.6*I;
            Box({X,84.15,28},{4.1,.42,28},Paper);
            if(I%3)
            {
                Box({X-8,84.28,24},{10,.61,7},Label);
                for(int K=0;K<2;++K)
                    Box({X-8,84.7,25.-2*K},{7.-K*1.3,.25,.65},Black);
            }
        }
        NorthSupplies();
    }

    void Heating()
    {
        // Кронштейны и фланцы и боковые пробки девятисекционной батареи под окном.
        Base={-304.9,-862.3,0}; Along=AxisX;
        for(double X:{-27.9,27.9})
        {
            Box({X,-13.9,44},{5.2,4,55},Iron,.32);
            for(double Z:{16.,63.4})
                Box({X,-6,Z},{3.6,16,4.2},Iron);
        }
        for(double Z:{20.8,68.2})
        {
            Rod({-45,0,Z},{-40,0,Z},4.37,Grey,6);
            Rod({-46,0,Z},{-45,0,Z},2.7,Oxide,8);
            for(int I=-4;I<=4;++I)
            {
                if(Z>60 && I<0) continue; // Слева свисают перчатки.
                const V A{I*9.3,5,Z};
                Rod(A,A+AxisY*5.28,3.82,Coat{I==-4 ? 0xb2a68cU:0xc1baa1U,.71f,.11f},10);
            }
        }
        for(double Z:{11.,28.,78.,84.})
            Round({59.9,-.2,Z},Z==11 ? 4.2:3.04,2.,Z==28 ? Oxide:Brass,8);
        Rod({48,0,67.3},{52,0,67.3},2.73,Iron,6);
        Rod({59.9,1.,68.55},{59.9,11,68.55},1.24,Brass,8);
        Ring({59.9,9,68.55},{59.9,11,68.55},6.2,4.96,Enamel,14);
        for(int I=0;I<3;++I)
        {
            const double T=Circle*I/3.;
            const V Hub{59.9,10,68.55};
            Rod(Hub,Hub+V{5.38*std::cos(T),0,5.38*std::sin(T)},.68,Enamel,7);
        }
    }

    void Equipment()
    {
        Heating();
        Base={0,1000,0}; Along=AxisX*(-1.);
        ShelfStock();
        TaskLampAtNorth();
        Vise(143,false);
        Vise(555,true);
        // Снятый аккумулятор и запас масла на полке под столешницей.
        Box({349,72,16},{281.7,82,4},Iron,.52);
        for(double D:{-1.,1.})
        {
            Box({349+134*D,72,13},{14.5,80,2},Black);
            Box({349+140*D,72,9},{2.4,80,7},Black);
        }
        Battery({256,90,18});
        for(int I=0;I<3;++I) Can({382.+I*23,89.+I*4,18},I==1 ? Teal:Grey,I ? Blue:Enamel);
        Base={1000,0,0}; Along=AxisY;
        Vise(373,true);
        Vise(761,false);
        Battery({566,108,99.5});
    }

    void TaskLampAtNorth()
    {
        Base={-349,1000,0};
        TaskLamp();
        const V P{44,111,99.5};
        constexpr Coat Cream{0xe5dbc1,.31f,.04f},Lip{0x1d5471,.32f,.06f},Tea{0x512a17,.16f,0};
        // Эмалированный стакан с подштамповкой донышка. Загнутый борт,
        // внутренняя стенка и мениск чая имеют независимые блики.
        Turned(P,AxisZ,36,{{0,.22,Cream},{3.51,.22,Iron},{3.78,0,Iron},{4.08,0,Lip},
               {4.28,.12,Lip},{4.41,.39,Cream},{4.34,.62,Cream},{4.28,1.01,Cream},
               {4.45,9.17,Lip},{4.65,9.31,Lip},{4.72,9.51,Lip},{4.67,9.71,Lip},
               {4.53,9.87,Lip},{4.32,9.95,Lip},{4.13,9.89,Lip},{4.02,9.74,Lip},
               {4.04,9.54,Cream},{4.21,9.25,Cream},{4.04,.77,Cream},{0,.77,Cream}});
        Turned(P,AxisZ,32,{{4.18,7.43,Tea},{4.05,7.28,Tea},{3.89,7.25,Tea},{0,7.25,Tea}});
        for(double Z:{2.37,7.94})
            Turned(P+V{4.07,0,Z},AxisX,16,{{.87,0,Cream},{.86,.41,Cream},{.67,.68,Cream},{.49,.79,Cream}});
        Pipe({P+V{4.46,0,7.94},P+V{5.83,0,7.94},P+V{6.64,0,7.81},
              P+V{7.27,0,7.39},P+V{7.65,0,6.77},P+V{7.8,0,5.95},
              P+V{7.8,0,4.68},P+V{7.64,0,3.81},P+V{7.22,0,3.09},
              P+V{6.58,0,2.63},P+V{5.86,0,2.37},P+V{4.41,0,2.37}},.54,Cream,14,false);
        Base={0,1000,0};
    }

    // Сушат пару брезентовых краг. На исходных прямоугольниках остаётся
    // изнанка, ладонь и пальцы выступают перед ней на 1–2 см.
    void DryingRack()
    {
        Base={-304.9,-862.3,0}; Along=AxisX;
        constexpr Coat Cast{0xaba38b,.71f,.09f}, Seam{0x706555,.84f,0};
        for(int I=-4;I<=4;++I)
        {
            const double X=I*9.3;
            for(double Z:{20.8,68.2})
            {
                if(Z>60 && I<0) continue;
                const V A{X,10.18,Z};
                Ring(A,A+AxisY*.46,3.59,2.87,Cast,12);
                Rod(A,A+AxisY*.28,2.42,Cast,10);
            }
            // Продольное ребро литья. Под сохнущими крагами его не видно.
            Box({X,9.48,I<0 ? 40. : 44.5},{1.74,1.08,I<0 ? 31. : 40.},Cast,.46);
        }
        for(int I=0;I<2;++I)
        {
            const double X=I ? -14.6 : -28.1,H=I ? 57.8 : 59.7;
            constexpr Coat Canvas{0x87653b,.92f,0},Leather{0x67422b,.82f,0};
            Box({X,12.61,H+7.2},{10.97,2.7,14.7},Canvas,1.3);
            Box({X,12.3,73.35},{11.48,4.1,3.47},Leather,.83);
            Box({X,14.28,72.18},{10.34,.37,.46},Seam,.15);
            for(int J=0;J<4;++J)
            {
                const double U=X-3.97+J*2.53,L=J==0 ? 5.2 : J==2 ? 8.2 : 7.1;
                const V Tip{U+.31*I,13.53,H-L};
                Pipe({{U,12.8,H+2.7},{U,13.1,H-1.},Tip},1.23,J ? Canvas:Leather,8);
                Rod(Tip,Tip+AxisZ*1.35,1.27,Leather,8);
            }
            Pipe({{X+3,13.5,H+6},{X+5.1,14.36,H+2.2},{X+5.3,14.91,H-2.56}},1.57,Leather,9);
        }
    }
