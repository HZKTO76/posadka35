// Плёнка M150. Сначала рисуем плоский макет в сантиметрах, затем режем
// каждый его контур по реальным треугольникам наружного листа. После удара
// кусок рисунка уходит со своей дверью, не перекидываясь на соседний шов.
    struct PrintPatch
    {
        unsigned Color;
        int Layer;
        std::vector<Vec> Edge;
        double L=400.,R=-400.,Low=400.,High=-400.;
    };

    static std::vector<PrintPatch> Artwork(bool Hood,bool Wing,int Style)
    {
        std::vector<PrintPatch> Image;
        constexpr unsigned Line=0x100b13,Milk=0xfff9f5,Yellow=0xffbe27;
        const unsigned Fabric=Style==1 ? 0xf54f92 : 0xdf063d;
        // Центр, радиус головы, поворот. Уменьшенные мотивы на капоте
        // сохраняют толщину чёрной обводки и три усика с каждой стороны.
        const auto Draw=[&](double X,double Y,double Radius,double Roll,bool BowOnly)
        {
            const Vec Ex{Radius*std::cos(Roll),Radius*std::sin(Roll),0};
            const Vec Ey{-Ex.Y,Ex.X,0};
            const auto Add=[&](unsigned Color,int Layer,auto Shape,int N)
            {
                PrintPatch P{Color,Layer,{}};
                P.Edge.reserve(N);
                for (int I=0;I<N;++I)
                {
                    const auto Q=Shape(I);
                    const auto V=Vec{X,Y,0}+Ex*Q.X+Ey*Q.Y;
                    P.L=std::min(P.L,V.X); P.R=std::max(P.R,V.X);
                    P.Low=std::min(P.Low,V.Y); P.High=std::max(P.High,V.Y);
                    P.Edge.push_back(V);
                }
                Image.push_back(std::move(P));
            };
            const auto Disk=[&](double U,double V,double RX,double RY,double Theta,unsigned Tint,int Layer,int N=14)
            {
                const double C0=std::cos(Theta),S0=std::sin(Theta);
                Add(Tint,Layer,[&](int I)
                {
                    const double P=I*2.*Pi/N,A0=RX*std::cos(P),B0=RY*std::sin(P);
                    return Vec{U+C0*A0-S0*B0,V+S0*A0+C0*B0,0};
                },N);
            };
            if (!BowOnly)
            {
                for (int K:{0,1})
                {
                    const auto Color=K ? Milk : Line;
                    const double Border=K*(Style==1 ? .044 : .06);
                    const int Steps=Style==1 ? 58 : 30;
                    Add(Color,K,[&](int I)
                    {
                        const double T=I*2.*Pi/Steps,X0=std::cos(T),Y0=std::sin(T);
                        const auto Curve=[](double P){return std::copysign(std::pow(std::abs(P),.895),P);};
                        return Vec{(1.-Border)*Curve(X0),(.716-Border)*Curve(Y0),0};
                    },Steps);
                    for (int S:{-1,1})
                    {
                        constexpr Vec Ear[]={{.16,.589,0},{.55,.817,0},{.69,.865,0},{.765,.867,0},
                            {.812,.838,0},{.855,.744,0},{.884,.584,0},{.889,.271,0},{.653,.223,0}};
                        Add(Color,K,[&](int I)
                        {
                            const auto E=Ear[I];
                            return Vec{S*(.65+(E.X-.65)*(1.-Border*3.7)),.45+(E.Y-.45)*(1.-Border*2.54),0};
                        },int(std::size(Ear)));
                    }
                }
                for (int S:{-1,1})
                {
                    Disk(.449*S,-.122,.068,.099,0.,Line,2);
                    for (int K=0;K<3;++K)
                    {
                        const double Y0=.015-.179*K,A0=S*(.183-.32*K);
                        Disk((K==1 ? 1.004 : .991)*S,Y0,K==1 ? .133 : .215,.026,A0,Line,2);
                    }
                    if (Style==1)
                    {
                        Disk(S*.77,-.59,.293,.24,.58*S,Line,3,26);
                        Disk(S*.77,-.59,.25,.2,.58*S,Milk,4,26);
                    }
                }
                Disk(0,-.22,.102,.076,0.,Line,2);
                Disk(0,-.22,.066,.042,0.,Yellow,3);
            }
            // Два лепестка, внутренние складки, узел и блик на атласе.
            const double U=BowOnly ? 0. : .612,V=BowOnly ? 0. : .548;
            const double Tilt=BowOnly ? 0. : -.443;
            for (int S:{-1,1})
            {
                const double X0=U+.233*S*std::cos(Tilt),Y0=V+.233*S*std::sin(Tilt);
                const double Angle=Tilt+S*.12;
                Disk(X0,Y0,.196,.275,Angle,Line,3);
                Disk(X0,Y0,.152,.23,Angle,Fabric,4);
                Disk(X0-.051*S,Y0,.078,.091,Angle,Line,5,10);
                Disk(X0-.048*S,Y0,.044,.054,Angle,Fabric,6,10);
            }
            Disk(U,V,.168,.161,0.,Line,7);
            Disk(U,V,.124,.117,0.,Fabric,8);
            Disk(U-.043,V+.054,.038,.016,.54,0xff9abc,9,8);
        };
        if (Style==1)
        {
            Draw(9.,53.,47.,.043,false);
            for (int R=0;R<3;++R)
            for (int I=0;I<4;++I)
            {
                const double U=62.+I*16.+(R%2)*8.,V=74.-R*11.;
                const unsigned Tint=(R+I)%2 ? 0xf47db4 : 0xffdae9;
                Image.push_back({Tint,1,{{U-6.,V,0},{U,V+9.,0},{U+6.,V,0},{U,V-9.,0}},
                                 U-6.,U+6.,V-9.,V+9.});
            }
        }
        else
        {
            for (int J=0;J<3;++J)
            for (int I=0;I<(Hood ? 4 : Wing ? 3 : 6);++I)
            {
                const double U=(Hood ? -44. : Wing ? -164. : -44.)+40.*I+11.*(J%2);
                const double V=(Hood ? -26. : 36.)+28.*J;
                Draw(U,V,12.55,(I+J)%2 ? .155 : -.139,false);
                Draw(U+17.4,V-10.75,13.4,(I+J)%2 ? -.316 : .315,true);
            }
        }
        return Image;
    }

    void Vinyl(int Style)
    {
        const bool Hood=Panel==1,Wing=Panel==8 || Panel==9;
        const int Side=Panel%2 ? 1 : -1;
        const auto Image=Artwork(Hood,Wing,Style);
        const auto& Sheet=Out[Paint.Id];
        auto& Layer=Out[Black.Id];
        const auto Project=[&](Vec P)
        {
            if (Hood) return Vec{P.Y,(131.-P.X)*1.19,0};
            return Vec{-P.X,P.Z+(Wing ? .78*std::max(0.,70.-std::abs(P.Y)) : 0.),0};
        };
        const auto Cross=[](Vec U,Vec V){return U.X*V.Y-V.X*U.Y;};
        for (std::size_t I=0;I<Sheet.Indices.size();I+=3)
        {
            Vec P[3],N[3],Q[3];
            for (int J=0;J<3;++J)
            {
                const auto& V=Sheet.Vertices[Sheet.Indices[I+J]];
                P[J]=Point(V);
                N[J]={V.Normal[0],V.Normal[1],V.Normal[2]};
                Q[J]=Project(P[J]);
            }
            const auto Normal=(P[2]-P[0]).Cross(P[1]-P[0]).Unit();
            const double Area=Cross(Q[1]-Q[0],Q[2]-Q[0]);
            if (std::abs(Area)<1.e-6) continue;
            if (Hood ? Normal.Z<.25 : (Normal.Y*Side+(Wing ? .65*Normal.Z : 0.)<.3 ||
                (!Wing && std::max({P[0].Z,P[1].Z,P[2].Z})>96.001) || Side*P[0].Y<52.)) continue;
            const double L=std::min({Q[0].X,Q[1].X,Q[2].X}),R=std::max({Q[0].X,Q[1].X,Q[2].X});
            const double Low=std::min({Q[0].Y,Q[1].Y,Q[2].Y}),High=std::max({Q[0].Y,Q[1].Y,Q[2].Y});
            for (const auto& Patch:Image)
            {
                if (Patch.L>R || Patch.R<L || Patch.Low>High || Patch.High<Low) continue;
                // Отсечение по трём полуплоскостям в проекции. Не объединяем
                // грани на соседних штамповках, у них должны быть свои блики.
                std::array<Vec,64> Input,Output;
                int Count=int(Patch.Edge.size());
                std::copy(Patch.Edge.begin(),Patch.Edge.end(),Input.begin());
                for (int J=0;J<3 && Count>=3;++J)
                {
                    const auto Axis=Q[(J+1)%3]-Q[J];
                    const auto Dist=[&](Vec U){return Cross(Axis,U-Q[J])/Area;};
                    int OutCount=0;
                    auto Prev=Input[Count-1];
                    double Before=Dist(Prev);
                    for (int K=0;K<Count;++K)
                    {
                        const auto Next=Input[K];
                        const double After=Dist(Next);
                        if ((Before>=0.)!=(After>=0.))
                            Output[OutCount++]=Prev+(Next-Prev)*(Before/(Before-After));
                        if (After>=0.) Output[OutCount++]=Next;
                        Prev=Next;Before=After;
                    }
                    Count=OutCount;
                    std::copy_n(Output.begin(),Count,Input.begin());
                }
                if (Count<3) continue;
                const Id Start=Id(Layer.Vertices.size());
                const auto Color=Patch.Color;
                for (int K=0;K<Count;++K)
                {
                    const double B1=Cross(Input[K]-Q[0],Q[2]-Q[0])/Area;
                    const double B2=Cross(Q[1]-Q[0],Input[K]-Q[0])/Area;
                    const double B0=1.-B1-B2;
                    const auto D=(N[0]*B0+N[1]*B1+N[2]*B2).Unit();
                    // Смещаем весь отпечаток вдоль направления переноса. На
                    // узких треугольниках арки разные нормали иначе меняют обход.
                    const auto Axis=Hood ? Up : Right*Side+Up*(Wing ? .78 : 0.);
                    const auto Pos=P[0]*B0+P[1]*B1+P[2]*B2+Axis*(.046+.012*Patch.Layer);
                    Layer.Vertices.push_back({{float(Pos.X),float(Pos.Y),float(Pos.Z)},
                        {float(D.X),float(D.Y),float(D.Z)},{-12.26f,-12.035f},
                        {std::uint8_t(Color>>16),std::uint8_t(Color>>8),std::uint8_t(Color),255}});
                }
                const auto VertexAt=[&](int K){return Point(Layer.Vertices[Start+K]);};
                for (int K=2;K<Count;++K)
                {
                    const auto Face=(VertexAt(K)-VertexAt(0)).Cross(VertexAt(K-1)-VertexAt(0));
                    const double Dot=Face.Dot(Normal);
                    if (std::abs(Dot)<1.e-6) continue;
                    if (Dot>0.) Layer.Indices.insert(Layer.Indices.end(),{Start,Start+K-1,Start+K});
                    else Layer.Indices.insert(Layer.Indices.end(),{Start,Start+K,Start+K-1});
                }
            }
        }
    }
