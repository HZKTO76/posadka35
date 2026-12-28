// Штамповка капота M150 и оптика. Включается внутри Matiz::Shell.
    static constexpr double Scuttle=86.84;
    static double HoodEdge(double X)
    {
        if (X<Scuttle) return std::lerp(Half(A,Waist)-.16,58.,(X-A)/(Scuttle-A));
        return 58.-11.*Smooth(125.,End,X);
    }
    static Vec Bonnet(double X,double Y,double Depth=0.)
    {
        const double Q=Y/HoodEdge(X);
        // Штамповка опускается от основания дворников без горба над мотором.
        // По центру лист чуть полнее, рёбра сходят на нет до проёмов фар.
        const double T=(X-A)/(End-A);
        const double Edge=Waist-29.85*T*T*(.84+.16*T);
        const double Arch=std::lerp(1.43,3.1,Smooth(Scuttle,137.,X));
        const double Rib=.26*Smooth(9.,1.,std::abs(std::abs(Y)-32.))*Smooth(91.,115.,X)*Smooth(158.,132.,X);
        const double Z=Edge+Arch*(1.-Q*Q)+Rib;
        // Скруглённый спуск к замку без ступени между скатом и носом.
        const double D=Smooth(139.,End,X);
        const double W=std::min(std::abs(Y),HoodEdge(End));
        const double Roll=66.15+3.1*(1.-W*W/(HoodEdge(End)*HoodEdge(End)));
        const double Z0=Z+(CutLine(Y)+.18-Roll)*D;
        // Заворот кромки к поперечине. В последних 60 мм касательная
        // приближается к вертикальной, а торец остаётся над прорезью.
        const double Curl=std::clamp((X-160.)/6.,0.,1.);
        const double Round=1.85*Smooth(141.,160.,X)*(1.-Curl*Curl*Curl);
        return Wrap(X,Y,Z0+Depth)+Forward*(D*(.81+.93*Depth)*Smooth(47.,43.,W)
                                                 +Round*Smooth(47.,40.,W));
    }
    // Две выемки огибают круглые указатели поворота. Оба листа получают
    // одинаковую линию раздела с технологическим зазором 3,6 мм.
    static double CutLine(double Y)
    {
        const auto W=std::abs(Y);
        return 63.26+1.12*std::pow(std::min(1.,W/35.),2.)
             +4.11*Smooth(24.5,39.7,W)-2.4*Smooth(40.6,47.,W);
    }
    static Vec NoseStrip(double Y,double Z,double D=0.)
    {
        return Wrap(End,Y,Z)+Forward*(D+.54*Smooth(56.5,63.,Z)*Smooth(47.,43.,std::abs(Y)));
    }
    static constexpr int HoodSteps=42,HoodRows=68;
    std::size_t LinerEnd=0;
    void HoodLeaf()
    {
        const double Wide=HoodEdge(End)-.16;
        for (int I=0;I<2;++I)
        {
            Grid(I ? Barrel : Paint,HoodSteps,HoodRows,I ? Up*-1. : Up,[&](double U,double T)
            {
                const double X=std::lerp(87.15,End,U);
                return Bonnet(X,(2.*T-1.)*(HoodEdge(X)-.16),-.83*I);
            });
        }
        LinerEnd=Out[Barrel.Id].Vertices.size();
        Grid(Paint,HoodRows,3,Forward,[&](double U,double T)
        {
            const auto P=Bonnet(End,(2.*U-1.)*Wide);
            const auto Q=Bonnet(End,(2.*U-1.)*Wide,-.83);
            return P*(1.-T)+Q*T+Up*(.35*T*(1.-T));
        });
        for (int S:{-1,1})
        {
            Grid(Paint,HoodSteps,1,Right*S,[&](double U,double T)
            {
                const double X=std::lerp(87.15,End,U);
                return Bonnet(X,S*(HoodEdge(X)-.16),-.83*T);
            });
            Box(Bonnet(102.,S*27.,.22),{2.4,1.7,1.12},Black,.51);
        }
        // Значок закреплён на капоте, а не на отрывной решётке.
        const auto Crest=[](double U,double V,double D)
        {
            return Bonnet(159.9-2.46*V,4.87*U*(1.+.22*V),D);
        };
        Oval(Chrome,Up,.01,1.,.46,.04,Crest,.12);
        Oval(Black,Up,.01,.865,.53,.42,Crest);
        for (int S:{-1,1})
        {
            Grid(Chrome,14,4,Up,[&](double U,double T)
            {
                const double Y=std::lerp(.045,.29,U)+.13*(1.-.65*U)*T;
                return Crest(S*Y,-.79+1.62*U,.62+.09*std::sin(Pi*T));
            });
            Grid(Chrome,16,3,Up,[&](double U,double T)
            {
                return Crest(S*(.13+.66*U),-.62+1.16*U+.11*T+.13*std::sin(Pi*U),.60+.075*T);
            });
        }
    }
    static Vec ScuttlePoint(double U,double T)
    {
        const double Q=2.*U-1.;
        const auto Base=ScreenPoint(false,U,0.);
        const auto TopEdge=Bonnet(Scuttle,Q*HoodEdge(Scuttle));
        auto P=Base*(1.-T)+TopEdge*T;
        const double X=std::lerp(A,Scuttle,T);
        const auto Corner=Bonnet(X,HoodEdge(X));
        // Корректируем только отклонение от хорды крыла. У стекла
        // и у петель остаются исходные кромки без прогиба посередине.
        const double Chord=std::lerp(Waist,Bonnet(Scuttle,HoodEdge(Scuttle)).Z,T);
        P.Z+=Q*Q*(Corner.Z-Chord)-.51*std::sin(Pi*T)*(1.-Q*Q);
        return P;
    }
    void Cowl()
    {
        Grid(Dark,36,10,Up,ScuttlePoint);
        Grid(Black,48,2,Up,[&](double U,double T)
            {return Bonnet(Scuttle+.54*T,(2.*U-1.)*58.,-.093);});
        for (int I=-32;I<=32;++I)
        {
            // Зазоры у осей щёток и поперечные прорези забора воздуха.
            const double U=.5+.013*I;
            if (std::abs(U-.405)<.04 || std::abs(U-.828)<.04) continue;
            Grid(Seal,1,4,Up,[&](double V,double T)
                {return ScuttlePoint(U+.005*V,.24+.53*T)+Up*.057;});
        }
        for (int S:{-1,1})
        {
            // В гнезде остаётся уплотнитель, у крыла видна тонкая
            // завальцовка даже в скользящем свете со стороны капота.
            Grid(Seal,42,2,Up,[&](double U,double T)
            {
                const double X=std::lerp(87.,End,U);
                return Bonnet(X,S*(HoodEdge(X)+.44*(T-.5)),-.058);
            });
            Grid(Dark,42,2,Up,[&](double U,double T)
            {
                const double X=std::lerp(87.,End,U);
                return Bonnet(X,S*(HoodEdge(X)-1.+2.*T),-.47);
            });
            Grid(Paint,8,8,Forward,[&](double U,double T)
            {
                const double Y=S*std::lerp(HoodEdge(End)+.16,Half(End,62.),U);
                return Wrap(End,Y,std::lerp(56.4,62.+4.15*(1.-U*U),T));
            });
        }
    }

    static constexpr double BeamY=51.9,BeamZ=73.1,BeamWidth=11.55,BeamHeight=10.5;
    // Единая параметризация гнезда штамповки, отражателя и стекла.
    static double Bucket(double U,double V)
    {
        return 153.68-10.1*V-4.9*U-1.1*U*U+1.7*U*V-1.9*V*V;
    }
    // Сечение гибкой ленты повторяет скос уплотнителя. Внутренний край
    // лежит за кромкой рассеивателя, наружный заходит на посадочный буртик.
    template<class ShellPoint>
    void Lashes(int S,int Type,const ShellPoint& At)
    {
        constexpr Surface LashMat{1,0x020204,.31f,.09f};
        struct ProfileData
        {
            int Count;
            double Start,Arc,Width,Length,Curl,Sweep;
        };
        constexpr ProfileData Models[]={
            {16,-.65,2.23,.095,15.8,.87,.305}, // длинный веер
            {15,-.57,2.09,.073, 9.9,.86,.120}, // пять пучков
            {30,-1.46,3.12,.069,10.7,.57,.077}, // полукруг
            {10,-1.03,2.63,.176,18.1,.44,.108}  // широкие лучи
        };
        const auto& M=Models[Type-1];
        const auto Base=[&](double Angle,double R,double D)
            {return At(R*std::sin(Angle),R*std::cos(Angle),D);};
        const auto Radial=[&](double A0){return Vec{0.,S*std::sin(A0),std::cos(A0)};};
        const auto Band=[&](double U,double V,double T)
        {
            const double Seat=.90-.65*V;
            const double Crown=1.39-.22*V+.17*std::sin(Pi*V);
            return Base(M.Start+M.Arc*U,.989+.054*V,std::lerp(Seat,Crown,T));
        };
        const int Steps=M.Count*4;
        for (double K:{0.,1.})
        {
            const double Sign=2.*K-1.;
            Grid(LashMat,Steps,4,Forward*Sign,[&](double U,double V){return Band(U,V,K);});
            Grid(LashMat,Steps,1,Radial(M.Start)*Sign,[&](double U,double T){return Band(U,K,T);});
            Grid(LashMat,4,1,Radial(M.Start+M.Arc*K+.5*Pi)*Sign,[&](double V,double T){return Band(K,V,T);});
        }
        for (int I=0;I<M.Count;++I)
        {
            const double U=(I+.5)/M.Count;
            const double Angle=M.Start+M.Arc*U+(Type==2 ? .041*(1-I%3) : 0.);
            const double Scale=Type==2 ? (I%3==1 ? 1. : .765) :
                               .68+.32*std::sin(Pi*U)+.036*std::sin(2.*Pi*I/3.);
            const double Length=M.Length*Scale;
            // Угол загиба зависит от расстояния до ленты. Так соседние
            // лепестки разной длины расходятся без перехлёста кончиков.
            const auto Blade=[&](double W,double D,double T)
            {
                const double H=T*Length,F=H/M.Length;
                const double Thin=1.-.962*std::pow(T,Type==4 ? 2.6 : 1.72);
                const double A0=Angle+(W-.5)*M.Width*Thin/(1.+H/11.);
                const double Arc=A0+M.Sweep*F*F*(1.-.74*std::sin(A0));
                const double Thick=.047+.104*Thin;
                const auto Foot=Base(A0,1.013,1.36+(D-.5)*Thick+.046*Thin*std::sin(Pi*W));
                return Foot+Vec{.40-M.Curl*F,S*.78*std::sin(Arc),.72*std::cos(Arc)+.12*F}*H;
            };
            for (double K:{0.,1.})
            {
                const double Sign=2.*K-1.;
                Grid(LashMat,2,16,Forward*Sign,[&](double W,double T){return Blade(W,K,T);});
                Grid(LashMat,1,16,Radial(Angle+.5*Pi)*Sign,[&](double D,double T){return Blade(K,D,T);});
            }
            Grid(LashMat,2,1,Radial(Angle),[&](double W,double D){return Blade(W,D,1.);});
        }
    }
    template<class ShellPoint>
    void Projector(Vec N,const ShellPoint& At)
    {
        // Чёрная маска, ступенчатая оправа и выпуклая линза модуля
        // под общим колпаком. Лампа сохраняет игровой материал фар.
        constexpr Surface Smoke{1,0x06080b,.21f,.42f},Rim{1,0x363c45,.18f,.76f};
        Oval(Smoke,N,.386,.97,-1.65,.96,At,.32);
        Oval(Rim,N,.826,.86,.92,1.09,At,.12);
        Oval(Black,N,.396,.62,1.32,-.43,At,.34);
        Oval(Steel,N,.425,.463,1.42,1.21,At,.09);
        Oval(Rim,N,.324,.431,1.22,1.47,At,.19);
        Oval(Chrome,N,.298,.329,1.43,1.31,At,.08);
        Oval(Surface{3,0x334054},N,.003,.301,2.98,1.40,At,.39);
        Oval(Surface{5,0x34455f},N,.003,.308,3.21,1.48,At,.41);
    }
    void RoundLight(int S,int Style=0)
    {
        const auto At=[&](double U,double V,double D)
        {
            return Vec{Bucket(U,V)+D,S*(BeamY+BeamWidth*U-.65*V),BeamZ+BeamHeight*V};
        };
        const Vec N{.76,.23*S,.63};
        Oval(Paint,N,1.036,1.133,.42,-5.68,At,.23);
        Oval(Seal,N,.006,1.054,-5.9,.36,At);
        Oval(Black,N,.925,1.024,1.21,.75,At,.17);
        const bool Smoked=PosadkaMatiz::DarkLamp(Style);
        const int Lash=PosadkaMatiz::LashType(Style);
        if (Smoked) Projector(N,At);
        else
        {
            Oval(Chrome,N,.865,.968,.6,1.22,At,.21);
            // Секторный отражатель. У каждой грани свой наклон и собственная
            // нормаль на стыке. Снаружи виден кант, в фокусе — экран лампы.
            constexpr int Segments=28;
            for (int I=0;I<Segments;++I)
                Grid(Lamp,4,12,N,[&](double U,double T)
                {
                    const double Angle=2.*Pi*(I+U)/Segments;
                    const double Radius=.11+.789*T;
                    const double Relief=(I%2 ? 1.64 : .82)*U*(1.-U)*Radius
                        +.18*std::sin(5.*Pi*T)*std::sin(Angle*3.);
                    return At(Radius*std::cos(Angle),Radius*std::sin(Angle),-3.3+5.*Radius*Radius+Relief);
                });
            Oval(Barrel,N,.01,.23,-.82,-2.64,At);
            Oval(Chrome,N,.018,.167,.53,-.84,At,.36);
            Oval(Steel,N,.003,.088,.78,.57,At,.08);
            Grid(Chrome,2,8,N,[&](double U,double T)
                {return At(.049*(2.*U-1.),-.84+.68*T,.81-.8*T);});
            // Нижние призмы стекла над отражателем.
            for (int K=-8;K<=8;++K)
                Grid(Chrome,2,4,N,[&](double U,double T)
                {
                    const double Q=(K+U*.24-.12)*.096;
                    const double V=(-.85+.16*T)*std::sqrt(1.-Q*Q/.78);
                    return At(Q,V,1.34+U*(1.-U)*.39);
                });
        }
        Oval(Smoked ? Surface{5,0x252e39} : Lens,N,.002,.98,4.71,1.25,At,1.03);
        if (Lash) Lashes(S,Lash,At);
        const auto TurnAt=[&](double U,double V,double D)
            {return NoseStrip(S*(38.6+4.05*U),62.60+4.07*V,D);};
        Oval(Seal,Forward,.01,1.085,.95,.11,TurnAt);
        Oval(Surface{1,0xc83300,.17f,.49f},Forward,.01,1.,1.53,.48,TurnAt,.27);
        Oval(Chrome,Forward,.96,1.,.71,.54,TurnAt);
        for (int K=-5;K<=5;++K)
            Grid(Surface{1,0xf95a04,.28f,.31f},2,7,Forward,[&](double U,double T)
            {
                const double X=(K+.36*U)*.154;
                const double Z=(2.*T-1.)*std::sqrt(.78-X*X);
                return TurnAt(X,Z,1.61-1.03*(X*X+Z*Z));
            });
        Oval(Lens,Forward,.01,1.,1.95,.65,TurnAt,.35);
    }
    void Intake()
    {
        Grid(Paint,72,11,Forward,[&](double U,double T)
        {
            const double Y=(2.*U-1.)*(HoodEdge(End)+.16);
            return NoseStrip(Y,std::lerp(56.52,CutLine(Y)-.18,T));
        });
        Grid(Dark,72,3,Forward,[&](double U,double T)
        {
            const double Y=(2.*U-1.)*(HoodEdge(End)+.16);
            return NoseStrip(Y,CutLine(Y)-.39+.83*T,-.66);
        });
        // Загнутые губы узкой прорези в цвет кузова с теневой полостью.
        const auto Slot=[](double U,double T,double Bevel)
        {
            const double Height=1.41+Bevel;
            const double Z=(2.*T-1.)*Height;
            const double Width=23.+Height*std::cos((T-.5)*Pi);
            const double D=.15+Bevel*.38;
            return NoseStrip((2.*U-1.)*Width,59.85+Z,D);
        };
        Grid(Dark,38,10,Forward,[&](double U,double T){return Slot(U,T,0.);});
        for (int S:{-1,1})
        {
            Grid(Paint,38,6,Forward,[&](double U,double T)
            {
                auto P=Slot(U,.5+.5*S,T*.91);
                P.X+=.39*std::sin(Pi*T)-.58*T;
                return P;
            });
            Grid(Paint,10,6,Forward,[&](double U,double T)
            {
                auto P=Slot(.5+.5*S,U,T*.91);
                P.X+=.39*std::sin(Pi*T)-.58*T;
                return P;
            });
        }
    }
    void Form()
    {
        for (auto& G:Out) for (auto& V:G.Vertices)
        {
            auto P=Profile(Point(V));
            const auto Y=std::abs(P.Y);
            if (P.X>120. && P.Z>52.)
            {
                const double T=(P.Z-BeamZ)/BeamHeight,U=(Y-BeamY+.65*T)/BeamWidth;
                const double Cut=Smooth(1.245,.75,std::hypot(U,T))*Smooth(122.,137.,P.X);
                const double Delta=std::max(0.,P.X-(Bucket(U,T)-4.85));
                P.X-=.92*Cut*Delta;
            }
            V.Position[0]=float(P.X); V.Position[1]=float(P.Y); V.Position[2]=float(P.Z);
        }
        // Две выштамповки по 6 мм за гнёздами фар. Формуем усилитель
        // после обжатия гнёзд, иначе высота меняет и вылет стенки Bucket.
        // На линии завальцовки обе кромки сохраняют прежние координаты.
        if (LinerEnd)
        {
            auto& Liner=Out[Barrel.Id].Vertices;
            const auto Start=LinerEnd-(HoodSteps+1)*(HoodRows+1);
            for (int I=1;I<HoodSteps;++I)
            {
                const double X=std::lerp(87.15,End,double(I)/HoodSteps);
                const double Depth=.60*Smooth(140.,155.,X)*Smooth(End,162.,X);
                if (!Depth) continue;
                for (int J=1;J<HoodRows;++J)
                {
                    auto& P=Liner[Start+J*(HoodSteps+1)+I].Position;
                    const double Y=std::abs(P[1]);
                    P[2]-=float(Depth*Smooth(31.,40.,Y)*Smooth(0.,3.,HoodEdge(X)-.16-Y));
                }
            }
        }
        // Пересчитываем блики только там, где изменена геометрия. Индексы
        // соседних штамповок не общие, так что складки и зазоры сохраняются.
        const auto Changed=[](Vec P,double Margin)
        {
            return P.Z>=116.-Margin || (P.X>=120.-Margin && P.Z>=52.-Margin)
                || (P.Z>=Waist-Margin && std::abs(P.Y)>=48.-Margin);
        };
        for (auto& G:Out)
        {
            std::vector<Vec> Normals(G.Vertices.size());
            for (std::size_t I=0;I<G.Indices.size();I+=3)
            {
                const auto* Face=G.Indices.data()+I;
                const auto P=Point(G.Vertices[Face[0]]);
                if (!Changed(P,10.)) continue;
                const auto N=(Point(G.Vertices[Face[2]])-P).Cross(Point(G.Vertices[Face[1]])-P).Unit();
                for (int J=0;J<3;++J) Normals[Face[J]]=Normals[Face[J]]+N;
            }
            for (std::size_t I=0;I<Normals.size();++I)
            {
                const auto N=Normals[I].Unit(),P=Point(G.Vertices[I]);
                if (N.Dot(N)<.99 || !Changed(P,0.)) continue;
                auto& R=G.Vertices[I].Normal;
                R[0]=float(N.X); R[1]=float(N.Y); R[2]=float(N.Z);
            }
        }
    }
