    // Круглые кромки с общими вершинами. Плоский участок, цилиндр ребра
    // и сферическая восьмушка сходятся в одной точке с одной нормалью.
    // Радиус в сантиметрах. Отрицательный оставляет острый край тонкого листа.
    void Box(V P,V Size,Coat M,double Bevel=0.,double Angle=0.)
    {
        const V Axes[]={{std::cos(Angle),std::sin(Angle),0},{-std::sin(Angle),std::cos(Angle),0},AxisZ};
        const double Half[]={Size.X*.5,Size.Y*.5,Size.Z*.5};
        const double Small=std::min({Half[0],Half[1],Half[2]});
        const double R=std::min(.88*Small,Bevel ? Bevel : Small>.40 ? std::min(.28,.13*Small) : 0.);
        if(R<.035)
        {
            for(int I=0;I<3;++I)
            {
                const int J=(I+1)%3,K=(I+2)%3;
                for(double S:{-1.,1.})
                    Face(P+Axes[I]*(S*Half[I]),Axes[J]*Half[J],Axes[K]*Half[K],Axes[I]*S,M);
            }
            return;
        }
        // Мелкие детали не дробим с тем же шагом, что и литые рукоятки.
        const int Steps=R<.13 ? 1 : R<.42 ? 2 : R<1. ? 3 : 4;
        Index Patch[8][5][5]{};
        for(int Corner=0;Corner<8;++Corner)
        {
            V Center=P,N[3];
            for(int I=0;I<3;++I)
            {
                N[I]=Axes[I]*((Corner&(1<<I)) ? 1. : -1.);
                Center=Center+N[I]*(Half[I]-R);
            }
            auto& Grid=Patch[Corner];
            for(int X=0;X<=Steps;++X) for(int Y=0;Y<=Steps-X;++Y)
            {
                const V D=(N[0]*X+N[1]*Y+N[2]*(Steps-X-Y)).Unit();
                Grid[X][Y]=Put(Center+D*R,D,M);
            }
            for(int X=0;X<Steps;++X) for(int Y=0;Y<Steps-X;++Y)
            {
                Tri(Grid[X][Y],Grid[X+1][Y],Grid[X][Y+1]);
                if(X+Y+1<Steps) Tri(Grid[X+1][Y+1],Grid[X][Y+1],Grid[X+1][Y]);
            }
        }
        const auto Quad=[&](Index A,Index B,Index C,Index D){Tri(A,B,C);Tri(C,D,A);};
        for(int I=0;I<3;++I)
        {
            const int J=(I+1)%3,K=(I+2)%3;
            const auto At=[&](int Corner,int U,int Vary)
            {
                int T[3]{};
                T[U]=Steps-Vary; T[(U+1)%3]=Vary;
                return Patch[Corner][T[0]][T[1]];
            };
            for(int S:{0,1})
            {
                const int A=S<<I,B=A|(1<<J),C=B|(1<<K),D=A|(1<<K);
                Quad(At(A,I,0),At(B,I,0),At(C,I,0),At(D,I,0));
            }
            for(int A=0;A<8;++A) if(!(A&(1<<I)))
            {
                const int B=A|(1<<I);
                for(int L=0;L<Steps;++L)
                    Quad(At(A,J,L),At(A,J,L+1),At(B,J,L+1),At(B,J,L));
            }
        }
    }

    // Упаковка, шильдики и шкалы используют вторую область U в секции
    // плакатов. P задаёт середину лицевой стороны, W измерена по дуге.
    void Mark(V P,double W,double H,int Cell,double Radius=0.)
    {
        if(!Labels) return;
        const int Count=Radius>0. ? std::max(12,int(std::ceil(W/Radius*9.))) : 1;
        for(int I=0;I<=Count;++I)
        {
            const double U=double(I)/Count;
            const double A=Radius>0. ? (.5-U)*W/Radius : 0.;
            const V D{std::sin(A),std::cos(A),0.},N=World(D);
            const V Offset=Radius>0. ? (D-AxisY)*Radius : AxisX*((.5-U)*W);
            const auto Start=Index(Labels->Vertices.size());
            for(int Row:{0,1})
            {
                const V Q=Base+World(P+Offset+AxisZ*((.5-Row)*H));
                const float S=float(1.+(Cell%4+.024+.952*(1.-U))*.25);
                const float T=float((Cell/4+.024+.952*Row)*.25);
                Labels->Vertices.push_back({{float(Q.X),float(Q.Y),float(Q.Z)},
                   {float(N.X),float(N.Y),float(N.Z)},{S,T},{255,255,255,255}});
            }
            if(I)
                Labels->Indices.insert(Labels->Indices.end(),{Start-2,Start,Start+1,Start-2,Start+1,Start-1});
        }
    }

    // Разделяем нормали у торцов, но не на секторах окружности.
    void Ring(V A,V B,double Outer,double Inner,Coat M,int Sides=24)
    {
        const V N=(B-A).Unit(),U=N.Cross(std::abs(N.Z)>.8 ? AxisY:AxisZ).Unit(),W=N.Cross(U);
        if(Sides!=6) Sides=std::clamp(Sides*2,20,96);
        const Index BaseRing=Index(Mesh.Vertices.size());
        for(int I=0;I<Sides;++I)
        {
            const double T=Circle*I/Sides;
            const V D=U*std::cos(T)+W*std::sin(T);
            Put(A+D*Outer,D,M); Put(B+D*Outer,D,M);
            Put(B+D*Inner,D*(-1.),M); Put(A+D*Inner,D*(-1.),M);
            Put(A+D*Inner,N*(-1.),M); Put(A+D*Outer,N*(-1.),M);
            Put(B+D*Outer,N,M); Put(B+D*Inner,N,M);
        }
        for(int I=0;I<Sides;++I) for(Index K:{0,2,4,6})
        {
            const Index L=BaseRing+8*I+K,R=BaseRing+8*((I+1)%Sides)+K;
            Tri(L,R,R+1); Tri(L,R+1,L+1);
        }
    }
