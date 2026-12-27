// Matiz Turbo. На верхней кромке остаются штатные точки крепления.
// Низ передней маски выступает вперёд, открывая сердцевину интеркулера.
    static Vec TurboFace(double Q,double Z)
    {
        const double Rise=Smooth(39.,21.,Z);
        return Lip(false,Q,Z)+Forward*(Rise*(8.7-2.8*Q*Q));
    }

    // Шайба с утопленной головкой и шестигранным гнездом.
    void TurboBolt(Vec P,double R)
    {
        const auto Head=[&](Surface Mat,int N,double R0,double R1,double H0,double H1)
        {
            Grid(Mat,N,1,Forward,[&](double U,double T)
            {
                const bool Mid=int(std::lround(U*N))%2!=0;
                const auto Hex=[&](double D){return D<.25 && Mid ? D*.8660254 : D;};
                const double D=R*std::lerp(Hex(R0),Hex(R1),T);
                return P+Vec{R*std::lerp(H0,H1,T),D*std::cos(U*2.*Pi),D*std::sin(U*2.*Pi)};
            });
        };
        Head(Barrel,12,.66,1.,.11,-.23);
        Head(Steel,12,.51,.66,.54,.11);
        Head(Chrome,12,.20,.51,.54,.54);
        Head(Seal,12,.01,.20,.40,.54);
    }

    void TurboCore()
    {
        constexpr Surface Alloy{1,0x959994,.39f,.68f},Cast{1,0x6b6d6c,.49f,.63f};
        constexpr Surface Fin{1,0x414649,.47f,.61f},Coupler{1,0x16191e,.68f,.045f};
        // Плоские трубки сердцевины. Между ними лента, сложенная в гармошку.
        for (int I=0;I<=12;++I)
        {
            const double Z=20.95+.925*I;
            Grid(Alloy,18,4,Forward,[&](double U,double V)
            {
                const double A0=Pi*V;
                return Vec{166.76+.32*std::sin(A0),49.6*U-24.8,Z-.127*std::cos(A0)};
            });
            if (I==12) continue;
            Grid(Fin,236,1,Up,[&](double U,double V)
            {
                const bool Crest=int(std::lround(236.*U))%2!=0;
                return Vec{166.82-.55*V,49.6*U-24.8,Z+(Crest ? .817 : .108)};
            });
            Grid(Cast,236,1,Forward,[&](double U,double V)
            {
                const bool Crest=int(std::lround(236.*U))%2!=0;
                return Vec{166.82,49.6*U-24.8,Z+(Crest ? .817 : .108)+.065*V};
            });
        }
        for (int S:{-1,1})
        {
            // Верхняя и нижняя рейки с опорными лапками за кромкой окна.
            const double Z=26.5+5.98*S;
            Box({165.64,0.,Z},{3.61,49.75,.79},Alloy,.18);
            for (int Side:{-1,1})
            {
                const double Y=Side*21.7;
                Box({167.45,Y,Z+.55*S},{.61,2.34,2.76},Cast,.25);
                TurboBolt({167.75,Y,Z-.07*S},.66);
            }
            // Бачки и нахлёст отбортовки по линии пайки.
            Box({165.12,26.66*S,26.5},{5.94,4.01,13.28},Cast,1.62);
            Box({166.37,24.74*S,26.5},{2.66,.76,13.34},Alloy,.24);
            Rod({167.55,25.31*S,20.14},{167.55,25.31*S,32.86},.179,Steel,10);
            // Алюминиевое колено изгибается за перегородкой. Муфта
            // соединяет прямые участки между валиками под хомутами.
            const auto Pipe=[&](double Y){return Vec{165.18,Y*S,26.5};};
            Rod(Pipe(27.95),Pipe(32.95),2.12,Alloy,24);
            Grid(Alloy,10,24,Forward,[&](double U,double V)
            {
                const double A0=Pi*.5*U,B0=Pi*2.*V;
                const double R=3.75+2.12*std::cos(B0);
                return Vec{161.43+R*std::cos(A0),S*(32.95+R*std::sin(A0)),26.5+2.12*std::sin(B0)};
            });
            Rod(Pipe(28.68),Pipe(32.83),2.39,Coupler,24);
            for (int Side:{-1,1})
            {
                const double LipY=Side<0 ? 28.68 : 32.83;
                const auto Rim=[&](double U,double T)
                {
                    const double A0=2.*Pi*U;
                    return Pipe(LipY+.09*Side*std::sin(Pi*T))+
                           Vec{std::cos(A0),0.,std::sin(A0)}*(2.09+.30*T);
                };
                Grid(Coupler,24,3,Right*(Side*S),Rim);
            }
            for (double Y:{29.31,32.18})
            {
                Grid(Steel,4,24,Forward,[&](double U,double V)
                {
                    const double R=2.36+.14*Smooth(0.,.25,std::min(U,1.-U));
                    return Pipe(Y-.39+.78*U)+Vec{R*std::cos(Pi*2.*V),0.,R*std::sin(Pi*2.*V)};
                });
                Box(Pipe(Y)+Forward*2.43,{.65,.82,1.52},Alloy,.19);
                Rod(Pipe(Y)+Vec{2.57,0.,-.86},Pipe(Y)+Vec{2.57,0.,.85},.224,Chrome,8);
                TurboBolt(Pipe(Y)+Forward*2.77,.25);
            }
        }
    }

    void TurboBand()
    {
        constexpr Surface Trim{1,0x111317,.51f,.095f},Inner{1,0x0c0f12,.49f,.31f};
        for (int S:{-1,1})
        {
            // Общая сетка наружной накладки и трёх пробитых отверстий.
            const auto Strip=[&](double I,double J)
            {
                const double Z=std::lerp(38.6,53.7,J/16.);
                const double T=std::min(J,16.-J);
                return TurboFace(S*I/32.,Z)+Forward*(.34*Smooth(0.,1.,T)*Smooth(32.,29.,I));
            };
            const auto Sheet=[&](int I,int J,int W,int H)
            {
                Grid(Trim,W,H,Forward,[&](double U,double V){return Strip(I+U*W,J+V*H);});
            };
            Sheet(0,0,17,16);
            Sheet(29,0,3,16);
            Sheet(17,0,12,4);
            Sheet(17,12,12,4);
            for (int I:{19,23,27})
            {
                // Основание горловины совпадает с границей выреза 4 × 8 ячеек.
                // Радиус завальцовки 3 мм.
                const auto Loop=[&](double U,double Radius,double Depth)
                {
                    const double K=24.*U;
                    const double X=K<4. ? K-2. : K<12. ? 2. : K<16. ? 14.-K : -2.;
                    const double Y=K<4. ? -4. : K<12. ? K-8. : K<16. ? 4. : 20.-K;
                    if (!Radius) return Strip(I+X,8.+Y);
                    const double T=Radius/std::hypot(X*1.93,Y*.944);
                    return Strip(I+X*T,8.+Y*T)-Forward*Depth;
                };
                Grid(Trim,24,2,Forward,[&](double U,double V)
                    {return Loop(U,0.,0.)*(1.-V)+Loop(U,3.16,0.)*V;});
                Grid(Barrel,24,6,Right*(-S)-Up,[&](double U,double V)
                    {return Loop(U,2.86+.30*std::cos(Pi*V),-.30*std::sin(Pi*V));});
                Grid(Inner,24,4,Right*S+Up,[&](double U,double V)
                    {return Loop(U,2.56-.26*V,3.9*V);});
                Grid(Dark,24,2,Forward,[&](double U,double V)
                    {return Loop(U,2.3-2.27*V,3.9+.26*V);});
                Grid(Dark,1,1,Forward,[&](double U,double V)
                    {return Strip(I+.1*U-.05,8.+.2*V-.1)-Forward*4.24;});
                for (double Offset:{-1.,0.,1.})
                    Grid(Black,6,2,Forward,[&](double U,double V)
                        {
                            const double J=Offset+.23*V;
                            const double Span=std::sqrt(2.46*2.46-.944*.944*J*J)/1.93;
                            return Strip(I+(2.*U-1.)*Span,8.+J)-Forward*(3.2+.31*V);
                        });
            }
        }
    }

    void TurboIntake()
    {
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
                const double Turn=std::min(1.,T/.22);
                const double R=std::sin(.5*Pi*Turn);
                const double H=std::lerp(V,.5,.128*R);
                const double Q=Span(std::lerp(U,.5,(Part ? .166 : .029)*R),H);
                const auto P=TurboFace(Q,18.+17.*H);
                const double Drop=1.07*(1.-std::cos(.5*Pi*Turn));
                const double Depth=Part ? 6.8 : P.X-162.29;
                return P-Forward*(Drop+std::max(0.,T-.22)/.78*(Depth-Drop));
            };
            for (int J:{0,1}) for (int L:{0,1})
            {
                const double Sign=1.-2.*J;
                const auto Depth=[&](double T){return L ? .22+.78*T : .22*T;};
                const auto Material=L ? Seal : Paint;
                // Завальцовка начинается касательно передней плоскости,
                // стенка канала — перпендикулярно ей.
                Grid(Material,W,6,L ? Up*Sign : Forward,[&](double U,double T){return Throat(U,J,Depth(T));});
                Grid(Material,20,6,L ? Right*(Sign*S) : Forward,[&](double U,double T){return Throat(J,U,Depth(T));});
            }
            Grid(Dark,W,20,Forward,[&](double U,double V){return Throat(U,V,1.);});
            if (!Part) continue;
            // Лопатки с тонкой завальцованной передней кромкой.
            for (int I=0;I<3;++I)
            {
                const auto Vane=[&](double U,double T)
                {
                    const double A0=Pi*T;
                    return Throat(U,.203+.257*I+.083*T-.032*std::cos(A0),.49+.31*T-.17*std::sin(A0));
                };
                Grid(Barrel,W,4,Forward,[&](double U,double T){return Vane(U,.31*T);});
                Grid(Black,W,4,Forward,[&](double U,double T){return Vane(U,.31+.69*T);});
            }
        }
        TurboCore();
        TurboBand();
        Grid(Paint,64,4,Forward,[&](double U,double V)
            {return TurboFace(2.*U-1.,std::lerp(53.7,ApronTop,V));});
        // Буксировочная петля закреплена на отдельном резьбовом пальце.
        constexpr Surface Tow{1,0xcd1016,.24f,.48f};
        Rod({166.,32.,42.},{174.74,32.,42.},.93,Steel,16);
        Rod({169.,32.,42.},{171.3,32.,42.},1.82,Seal,20);
        TurboBolt({171.21,32.,42.},1.98);
        Rod({173.91,32.,42.},{175.,32.,42.},1.13,Tow,16);
        TurboBolt({175.68,32.,42.},1.16);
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
                Stripe(38.6,53.7,16,{1,0x111317,.51f,.095f});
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
