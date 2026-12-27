    // За задним молдингом выштампована площадка. Пластик остаётся
    // в габарите бампера, у перехода на боковины выборка сходит на нет.
    static Vec StockFace(bool RearSide,double Q,double Z)
    {
        auto P=Lip(RearSide,Q,Z);
        if (RearSide)
            P.X+=.75*Smooth(44.45,47.8,Z)*Smooth(60.7,59.4,Z)*Smooth(.99,.72,std::abs(Q));
        return P;
    }
    template<class Corner>
    void RubStrip(bool RearSide,Corner Return)
    {
        constexpr Surface Trim{1,0x101113,.64f,.035f};
        const auto N=Forward*(RearSide ? -1. : 1.);
        const auto At=[&](double U,double T,double Depth)
        {
            const int S=U<.5 ? -1 : 1;
            const double Q=std::abs(2.*U-1.)*47./32.;
            const double V=std::max(0.,(Q-1.)*32./15.);
            // Передний кант резко сужается к арке. На корме концы шире,
            // торцы скруглены в плане и по высоте.
            const double EndRound=std::pow(2.*T-1.,4.);
            const double Span=RearSide ? .84 : .77;
            const double K=Span*V
                -(RearSide ? .132 : .051)*EndRound*Smooth(.63,1.,V);
            const double Fade=std::pow(K/Span,RearSide ? 3. : 2.25);
            const double Low=RearSide ? 48.+2.65*Fade : 45.17+2.54*Smooth(.57,.39,Q)+7.76*Fade;
            const double High=RearSide ? 59.4-1.68*Fade : 55.9-1.37*Fade;
            const double Z=std::lerp(Low,High,T);
            const auto Sample=[&](double D)
            {
                return Q<=1. ? StockFace(RearSide,S*(Q+D),Z) : Return(S,K+D,Z);
            };
            const auto Outward=(Sample(.001)-Sample(-.001)).Cross(Up).Unit()*(S*(RearSide ? -1. : 1.));
            const double Roll=Smooth(0.,.15,T)*Smooth(1.,.85,T);
            const double Relief=.32+.43*Roll-.115*Smooth(.098,0.,std::abs(T-.19));
            return Sample(0.)+Outward*std::lerp(-.18,Relief*(1.-.49*Fade),Depth);
        };
        Grid(Trim,94,20,N,[&](double U,double T){return At(U,T,1.);});
        for (double I:{0.,1.})
        {
            Grid(Trim,94,2,Up*(2.*I-1.),[&](double U,double T){return At(U,I,T);});
            Grid(Trim,2,20,Right*(2.*I-1.),[&](double D,double T){return At(I,T,D);});
        }
    }

    // Кромка каждой ниши совпадает с узлами прямоугольного участка
    // между решёткой и углом. Отражатель и сетка утоплены в вырез.
    template<class SectionWidth>
    void FactoryPocket(int S,double Bottom,double Top,SectionWidth Width)
    {
        const auto Pocket=[&](double U,double V,double D)
        {
            return Lip(false,S*(.824+.126*U),30.25+3.72*V+.55*U)+Forward*D;
        };
        for (int I=0;I<4;++I)
        {
            const int W=I%2 ? 16 : 13;
            const auto Edge=[&](double T,double Radius,double D,double Blend=1.)
            {
                const double X=I%2 ? (I==1 ? 1. : 0.) : T;
                const double H=I%2 ? T : (I==2 ? 1. : 0.);
                const double Q=std::lerp(Width(H),1.,X),Z=std::lerp(Bottom,Top,H);
                const double U=(Q-.824)/.126,V=(Z-30.25-.55*U)/3.72;
                const double R=std::lerp(1.,Radius/std::hypot(U,V),Blend);
                return Pocket(U*R,V*R,D);
            };
            Grid(Paint,W,6,Forward,[&](double U,double T){return Edge(U,1.14,0.,T);});
            Grid(Paint,W,7,Forward,[&](double U,double T)
                {return Edge(U,1.14-.19*T,.16*std::sin(Pi*T)-2.54*T*T*T);});
            Grid(Dark,W,2,Forward,[&](double U,double T){return Edge(U,.95-.94*T,-2.54);});
        }
        constexpr Surface Lattice{1,0x131415,.53f,.09f};
        for (int J:{-1,1}) for (int I=-6;I<=6;++I)
            Grid(Lattice,14,1,Forward,[&](double U,double T)
            {
                const double D=I*.144+.029*(T-.5);
                const double H=(2.*U-1.)*std::sqrt(.89-D*D);
                return Pocket(.91*D+.41*H,J*(.41*D-.91*H),-2.08+.074*J);
            });
        const auto Spot=[&](double U,double V,double D){return Pocket(.19+.326*U,.68*V,D);};
        Oval(Seal,Forward,.88,1.12,-.75,-2.32,Spot);
        Oval(Chrome,Forward,.01,.91,-1.77,-.79,Spot,.12);
        Oval(White,Forward,.008,.26,-1.01,-1.55,Spot);
        Oval(Lens,Forward,.002,.914,-.39,-.75,Spot,.075);
    }
    // Штатный воздухозаборник. Боковины и кромки выреза используют
    // общие узлы с окрашенной панелью. Шаг рядов совпадает с боковинами.
    void FactoryFront(double Low,double High,bool Stock)
    {
        const double Bottom=Low+2.4,Top=Low+15.2;
        const auto Width=[](double V)
        {
            const double H=V*2.-1.;
            return .597+.048*H-.049*std::pow(H,8.);
        };
        const auto Throat=[&](double U,double V,double Depth)
        {
            const double Roll=std::sin(.5*Pi*std::min(1.,Depth/1.5));
            const double Q=(U*2.-1.)*(Width(V)-.016*Roll);
            const double Z=std::lerp(Bottom+.85*Roll,Top-.85*Roll,V);
            return Lip(false,Q,Z)-Forward*Depth;
        };
        for (int K:{-1,0,1})
        {
            const int W=K ? 13 : 38;
            const auto Span=[&](double U,double R)
                {return K ? K*std::lerp(R,1.,U) : (2.*U-1.)*R;};
            Grid(Paint,W,3,Forward,[&](double U,double T)
                {return Lip(false,Span(U,std::lerp(19./32.,Width(0.),T)),std::lerp(Low,Bottom,T));});
            Grid(Paint,W,25,Forward,[&](double U,double T)
                {return Lip(false,Span(U,std::lerp(Width(1.),19./32.,T)),std::lerp(Top,High,T));});
            if (K && Stock) FactoryPocket(K,Bottom,Top,Width);
            else if (K) Grid(Paint,W,16,Forward,[&](double U,double V)
                {return Lip(false,Span(U,Width(V)),std::lerp(Bottom,Top,V));});
        }
        for (int I:{0,1})
        {
            Grid(Paint,38,6,Up*(1.-2.*I),[&](double U,double T){return Throat(U,I,T*3.6);});
            Grid(Paint,16,6,Right*(1.-2.*I),[&](double V,double T){return Throat(I,V,T*3.6);});
        }
        Grid(Dark,38,16,Forward,[&](double U,double V){return Throat(U,V,3.6);});
        for (int I=1;I<=4;++I)
            Grid(Barrel,38,5,Forward,[&](double U,double T)
            {
                return Throat(U,.2*I+.065*(T-.5),2.85-1.44*std::sin(Pi*T));
            });
    }

// Три сквозных выреза в передней части. Границы наружного листа и
// завальцовки строятся по одним сечениям, в проёмах нет слоя краски.
    static Vec DeepFace(double Q,double Z)
    {
        return Lip(false,Q,Z)+Forward*(5.75*Smooth(38.,22.,Z)*Smooth(1.,.72,std::abs(Q)));
    }
    void DeepFront(double Low,double High)
    {
        const auto Map=[&](int Section,double U,double V,double Depth)
        {
            // Между нижней и верхней строчками 17 интервалов по 8 мм.
            const double H=V*2.-1.,K=std::pow(H,8.);
            const double Edges[]={0.,.659-.023*H-.032*K,.714-.023*H+.021*K,.977-.041*K,1.};
            const int A0=std::abs(Section);
            const double Q=Section ? std::lerp(Edges[A0],Edges[A0+1],U)*(Section<0 ? -1. : 1.) :
                (2.*U-1.)*Edges[1];
            return DeepFace(Q,Low+.8+13.6*V)-Forward*Depth;
        };
        for (int K=-3;K<=3;++K)
        {
            const int Part=std::abs(K);
            const int Index[]={0,20,22,31,32};
            const int W=K ? Index[Part+1]-Index[Part] : 40;
            const auto Base=[&](double U)
            {
                return K ? (K<0 ? -1. : 1.)*(Index[Part]+W*U)/32. : (2.*U-1.)*20./32.;
            };
            Grid(Paint,W,1,Forward,[&](double U,double T)
                {return T ? Map(K,U,0.,0.) : DeepFace(Base(U),Low);});
            Grid(Paint,W,26,Forward,[&](double U,double T)
            {
                const double Q=std::lerp(Map(K,U,1.,0.).Y/(Half(End,Low+14.4)+2.2),Base(U),T);
                return DeepFace(Q,std::lerp(Low+14.4,High,T));
            });
            if (Part==1 || Part==3)
            {
                Grid(Paint,W,17,Forward,[&](double U,double V){return Map(K,U,V,0.);});
                continue;
            }
            const auto Inside=[&](double U,double V,double D)
            {
                const double Inset=Smooth(0.,1.6,D);
                return Map(K,std::lerp(U,.5,(K ? .167 : .038)*Inset),std::lerp(V,.5,.121*Inset),D);
            };
            for (int I:{0,1})
            {
                const auto Vertical=Up*(1.-2.*I);
                const auto Side=Right*((1.-2.*I)*(K<0 ? -1. : 1.));
                Grid(K && I ? Black : Paint,W,6,Vertical,[&](double U,double T)
                    {return Inside(U,I,T*3.48);});
                Grid(Paint,17,6,Side,[&](double V,double T){return Inside(I,V,T*3.48);});
            }
            Grid(Dark,W,17,Forward,[&](double U,double V){return Inside(U,V,3.48);});
            if (K)
            {
                for (int I=1;I<=3;++I)
                    Grid(Black,W,4,Forward,[&](double U,double V)
                        {return Inside(.012+.976*U,.232*I+.074*V,2.31-.59*std::sin(Pi*V));});
                continue;
            }
            // Два ряда ромбической просечки с разносом по глубине.
            constexpr Surface Mesh{1,0x15171a,.49f,.61f};
            for (int Side:{-1,1}) for (int I=-7;I<28;++I)
            {
                const double L=std::max(.001,(-I-.42)/7.),R=std::min(.999,(27.42-I)/7.);
                Grid(Mesh,int(std::ceil(29.*(R-L))),2,Forward,[&](double U,double V)
                {
                    const double T=std::lerp(L,R,U);
                    const double H=(I+.5+T*7.+.117*(V-.5))/28.;
                    return Inside(Side<0 ? 1.-H : H,T,2.45+.15*Side-.079*std::sin(Pi*V));
                });
            }
        }
    }

    // Хромированная насадка охватывает штатный патрубок Ø44,6 мм.
    // На сорванной юбке остаётся только насадка, труба закреплена на кузове.
    void TailTrim()
    {
        const auto EndTip=[](double U,double V,double D)
            {return Vec{-178.72+D,-36.8+3.43*U,17.94+3.43*V};};
        Grid(Chrome,8,44,Right,[&](double U,double V)
        {
            const double R=1.-.22*Smooth(.49,1.,U);
            return EndTip(R*std::cos(Pi*2.*V),R*std::sin(Pi*2.*V),10.6*U);
        });
        Oval(Chrome,Forward*-1.,.84,1.,.0,.0,EndTip,.16);
        Oval(Barrel,Forward*-1.,.70,.84,5.42,0.,EndTip);
        Oval(Black,Forward*-1.,.004,.70,5.66,5.42,EndTip);
    }

// Варианты M150. Продолжаем нижнюю кромку штатной панели от арки
// до арки, чтобы юбка деформировалась вместе с бампером даже по углам.
    template<class Corner>
    void Skirt(bool RearSide,int Style,double Low,Corner Return)
    {
        const bool Sprint=Style==2 || Style==3;
        const double Sign=RearSide ? -1. : 1.;
        const auto Rim=[&](int I)
        {
            if (I<18) return Return(-1,(18-I)/18.,Low);
            if (I>82) return Return(1,(I-82)/18.,Low);
            return !RearSide && Style==3 ? DeepFace((I-50)/32.,Low) : Lip(RearSide,(I-50)/32.,Low);
        };
        struct Station { Vec Point,Normal; double Height,Scale; };
        std::array<Station,101> Row{};
        for (int I=0;I<=100;++I)
        {
            const auto P=Rim(I);
            const auto Tangent=Rim(std::min(I+1,100))-Rim(std::max(I-1,0));
            const auto Normal=I==0 ? Right*-1. : I==100 ? Right : Tangent.Cross(Up).Unit()*Sign;
            const double Shoulder=Smooth(23.,50.,std::abs(P.Y));
            const double EndFade=Smooth(8.,0.,std::min(I,100-I));
            const double Drop=(Sprint ? 7.15 : 4.35)+1.04*Shoulder;
            // Слева под бампером выходит труба Ø44,6 мм. Над ней оставляем
            // не менее 12 мм от металла до выреза даже у глубокой юбки.
            const double Cut=RearSide ? Smooth(9.,3.5,std::abs(P.Y+36.8)) : 0.;
            const double Height=std::lerp(Drop,Style==3 ? .68 : 1.34,Cut)-EndFade*1.6;
            const double Scale=(1.-.73*EndFade)*(1.-.52*Cut)*(1.+.28*Shoulder);
            Row[I]={P,Normal,Height,Scale};
        }
        // Профиль в координатах нормали к кромке. У первого варианта
        // округлый кант, у второго полка и чёрный отворот сплиттера.
        struct Line { double Depth,Round,Blade; };
        constexpr Line ProfileLine[]={{0.,0.,0.},{.047,.12,.13},{.082,.31,.37},
            {.18,.68,1.12},{.32,1.04,1.63},{.5,1.32,1.75},{.64,1.48,1.68},
            {.70,1.53,1.86},{.74,1.56,2.23},{.79,1.58,3.95},{.84,1.59,4.36},
            {.90,1.61,4.49},{.97,1.54,4.42},{1.,1.31,4.19}};
        constexpr int Last=int(std::size(ProfileLine))-1;
        const auto PointAt=[&](int I,int J,double Inside)
        {
            const auto& R=Row[I];
            const auto P=ProfileLine[J];
            double Offset=Sprint ? P.Blade : P.Round;
            if (Style==3 && !RearSide) Offset*=.76;
            if (Sprint && RearSide)
            {
                // Формованные вертикальные рёбра в матовой вставке.
                const double Ridge=Style==3 ? (I%8==2 ? 1.4 : 0.) : (I==37 || I==45 || I==55 || I==63) ? 2.4 : 0.;
                const double Fade=Smooth(.17,.7,P.Depth);
                Offset=Offset*.64+(Ridge-.89)*Fade*Smooth(34.,25.,std::abs(R.Point.Y));
            }
            const double Lift=R.Height*P.Depth+.12*Inside*(1.-P.Depth);
            return R.Point+R.Normal*std::lerp(Offset*R.Scale,-.84,Inside)-Up*Lift;
        };
        // Торцы у арок, наружная поверхность и изнанка используют одинаковые
        // сечения. Узкая чёрная полоса сверху имитирует резиновый уплотнитель.
        for (int J=0;J<Last;++J)
        {
            const bool Shadow=J<1 || J>=(Style==3 ? 10 : Sprint ? 8 : 11);
            const auto Band=[&](int L,int R,Surface Material,double BackFace)
            {
                Grid(Material,R-L,1,Row[L].Normal*(1.-2.*BackFace),[&](double U,double T)
                {
                    return PointAt(L+int(std::lround((R-L)*U)),J+int(T),BackFace);
                });
            };
            if (Sprint && RearSide && !Shadow && J>=3)
            {
                Band(0,32,Paint,0.);
                Band(32,68,Barrel,0.);
                Band(68,100,Paint,0.);
            }
            else Band(0,100,Shadow ? Seal : Paint,0.);
            Band(0,100,Dark,1.);
            for (int I:{0,100})
                Grid(Shadow ? Seal : Paint,2,1,Forward*(-Sign),[&](double U,double T)
                    {return PointAt(I,J+int(T),U);});
        }
        for (int J:{0,Last})
            Grid(Dark,100,2,Up*(J ? -1. : 1.),[&](double U,double T)
                {return PointAt(int(std::lround(U*100)),J,T);});
    }

    // Низкие продольные рейлинги M150. Подошвы повторяют вершины
    // резинового канала из Top(), в середине между дугой и крышей просвет.
    void RoofRails()
    {
        constexpr Surface Alloy{1,0x101113,.38f,.56f};
        for (int S:{-1,1})
        {
            const auto Channel=[&](int I,double V)
            {
                auto P=Canopy(.018+.966*(I/36.),.5+S*(.426+.014*V));
                P.Z+=.09+.22*std::sin(Pi*V);
                return Profile({float(P.X),float(P.Y),float(P.Z)});
            };
            const auto Rail=[&](int I,double V,double T)
            {
                const double EndGap=std::min(I-1,35-I);
                const double Free=Smooth(3.,5.,EndGap),Q=2.*V-1.;
                const double Rise=Smooth(-.55,5.25,EndGap);
                const auto Base=Channel(I,.5);
                const double Width=(2.37-.32*Free)*(.56+.44*Smooth(0.,2.,EndGap));
                const double Round=1.-.18*Smooth(.56,1.,T)-.18*Smooth(.27,0.,T);
                const Vec Bottom=Channel(I,V)*(1.-Free)+
                    (Base+Vec{0.,S*Q*Width*.82,5.56+.14*Q*Q})*Free;
                const Vec P{Base.X,Base.Y+S*Q*Width*Round,
                            Base.Z+1.47+7.74*Rise-.37*Q*Q};
                return Bottom*(1.-T)+P*T+Right*(S*Q*.2*std::sin(Pi*T));
            };
            for (int Part=0;Part<3;++Part)
            {
                const int Start=Part==0 ? 1 : Part==1 ? 7 : 29;
                const int Steps=Part==1 ? 22 : 6;
                const auto Section=[&](double U){return Start+int(std::lround(U*Steps));};
                const auto Mat=Part==1 ? Alloy : Black;
                Grid(Mat,Steps,6,Up,[&](double U,double V){return Rail(Section(U),V,1.);});
                for (int K:{0,1})
                    Grid(Mat,Steps,6,Right*(S*(2.*K-1.)),[&](double U,double T)
                        {return Rail(Section(U),K,T);});
            }
            Grid(Dark,28,6,Up*-1.,[&](double U,double V)
                {return Rail(4+int(std::lround(U*28.)),V,0.);});
            for (int I:{1,35})
                Grid(Black,6,6,Forward*(I==1 ? -1. : 1.),[&](double V,double T){return Rail(I,V,T);});
        }
    }

    // Верхняя полоса окрашенного проёма из Glazing(true). Те же 36
    // интервалов и обе кривые проёма, уже после профилирования крыши.
    static Vec HatchRail(double U,double T)
    {
        // Form() работает с уже упакованной сеткой, включая округление float.
        const auto Formed=[](Vec P){return Profile({float(P.X),float(P.Y),float(P.Z)});};
        const auto Edge=Formed(RearAperture(U,1.,-1.,0.));
        const auto SealPt=Formed(RearAperture(U,1.,0.,0.));
        return Edge*(1.-T)+SealPt*T;
    }
    void HatchSpoiler(int Style)
    {
        const bool Sprint=Style==2;
        // Передняя кромка и ширина крыла следуют рамке пятой двери.
        // Хвост остаётся перед габаритом бампера, верх ниже антенны.
        const auto Crown=HatchRail(.5,0.);
        const double Width=HatchRail(1.,0.).Y+2.1;
        const double Length=std::min(20.,Crown.X+174.75-3.8-.55-.25);
        const double Height=std::min(Crown.Z+6.5,148.4);
        // На низком козырьке обе поверхности начинаются прямо на раме.
        // Отдельное крыло приподнято над крышей с зазором под обдув.
        const auto Blade=[&](double U,double T,double Bottom)
        {
            const double Q=2.*U-1.,Tip=std::pow(Q,6.);
            const double Camber=std::sin(Pi*T);
            if (!Sprint)
            {
                const double V=(2.+32.*U)/36.;
                const auto Start=HatchRail(V,Bottom);
                const auto EndPoint=HatchRail(V,0.)+Vec{-15.8+4.2*Tip,-2.1*Q,1.48-1.58*Bottom};
                const double Bevel=(2.*Bottom-1.)*.26*Smooth(.91,1.,T);
                return Start*(1.-T)+EndPoint*T+Up*((1.5-.94*Bottom)*Camber+Bevel);
            }
            return Vec{Crown.X-3.8+3.*Q*Q-T*(Length-4.35*Tip),Width*Q*(1.-.026*T),
                        Height-2.82*Q*Q+2.84*T+(.96-1.01*Bottom)*Camber-1.39*Bottom};
        };
        constexpr int Span=32;
        const int Chord=Sprint ? 12 : 16;
        // Вдоль пятна контакта стойки на нижней стороне нет промежуточных
        // узлов. Под нагрузкой край не отойдёт от плоскости крепления.
        const auto Along=[&](double U)
        {
            const auto I=int(std::lround(U*Chord));
            return (Sprint && I>4 ? I+4 : I)/16.;
        };
        for (int I:{0,1})
        {
            Grid(I && Sprint ? Barrel : Paint,Span,Chord,Up*(1.-2.*I),[&](double U,double T)
                {return Blade(U,Along(T),I);});
            Grid(Paint,Chord,Sprint ? 5 : 1,Right*(2.*I-1.),[&](double U,double V)
                {return Blade(I,Along(U),V)+Right*((2.*I-1.)*.33*std::sin(Pi*V)*std::sin(Pi*U));});
            if (I || Sprint)
                Grid(Paint,Span,Sprint ? 5 : 1,Forward*(1.-2.*I),[&](double U,double V)
                    {return Blade(U,I,V)+Forward*((1.-2.*I)*.55*std::sin(Pi*V)*(1.-std::pow(2.*U-1.,8.)));});
        }
        if (!Sprint) return;
        // Две сужающиеся стойки. Ноги зажаты на рамке двери, верхние
        // площадки опираются на нижнюю поверхность в узлах сетки крыла.
        for (int S:{-1,1})
        {
            const auto Post=[&](double A0,double B0,double T)
            {
                const auto Foot=HatchRail(.5+S*(12.+2.*A0)/36.,B0);
                const auto Seat=Blade(.5+S*(10.+2.*A0)/Span,(4.+5.*B0)/16.,1.);
                return Foot*(1.-T)+Seat*T+Forward*(1.3*std::sin(Pi*T));
            };
            for (int I:{0,1})
            {
                Grid(Black,1,8,Right*((2.*I-1.)*S),[&](double U,double V){return Post(I,U,V);});
                Grid(Black,2,8,Forward*(1.-2.*I),[&](double U,double V){return Post(U,I,V);});
            }
        }
    }
