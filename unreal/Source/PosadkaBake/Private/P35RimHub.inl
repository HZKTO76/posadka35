// Вставка сменных дисков в локальных сантиметрах WheelTrim::Builder.
// Глубину ступицы определяет исходная тарелка, а не размер покрышки.
namespace RimHub
{
inline constexpr Finish Seat{0x090a0c,.47f,.3f},Groove{0x020304,.58f,.06f},
    Galvanized{0x5d625f,.32f,.76f},Turned{0x939996,.26f,.91f},
    Shadow{0x222629,.39f,.72f},Graphite{0x0c0e10,.33f,.58f},
    Lacquer{0x050608,.19f,.23f},Letter{0xc6cacc,.25f,.73f},
    Stripe{0x891309,.24f,.31f};

// Круглые проточки имеют общие вершины между секторами, у граней
// шестигранника оставляем жёсткие рёбра. Оси и UV задаёт Builder.
inline void Ring(Builder& B,double R0,double H0,double R1,double H1,int N,Finish Coat)
{
    if (N==6)
    {
        B.Band(R0,H0,R1,H1,N,Coat);
        return;
    }
    const double L=std::hypot(R0-R1,H1-H0),R=(H1-H0)/L,Y=(R0-R1)/L;
    const auto Start=Builder::Index(B.Mesh.Vertices.size());
    for (int I=0;I<N;++I)
    {
        const double A=Builder::Circle*I/N,C=std::cos(A),S=std::sin(A);
        B.Point(R0*C,H0,R0*S,R*C,Y,R*S,Coat);
        if (R1>0.) B.Point(R1*C,H1,R1*S,R*C,Y,R*S,Coat);
    }
    auto& Idx=B.Mesh.Indices;
    if (!R1)
    {
        const auto Tip=B.Point(0.,H1,0.,0.,1.,0.,Coat);
        for (int I=0;I<N;++I) Idx.insert(Idx.end(),{Start+I,Start+(I+1)%N,Tip});
        return;
    }
    for (int I=0;I<N;++I)
    {
        const auto A=Start+2*I,C=Start+2*((I+1)%N);
        Idx.insert(Idx.end(),{A,C,A+1,A+1,C,C+1});
    }
}

// Видимая часть головки под ключ 17 или 19 мм. Каждый шестигранник
// заканчивается фаской и плоским торцом с кольцевым углублением.
inline void Fastener(Builder B,int I,double H,bool Sport,double Pitch,int Lugs,bool Nut)
{
    const double A=Builder::Circle*I/Lugs-.4;
    B.X=Pitch*std::cos(A);
    B.Z=Pitch*std::sin(A);
    // У вариантов без площадки корень спицы поднимается до 2,9 мм
    // над центром. Поднимаем буртик, сохраняя заглубление втулки.
    const double Base=H-.48;
    if (!Nut) H+=.13;
    Ring(B,1.31,Base,1.31,H+.19,16,Seat);
    Ring(B,1.31,H+.19,1.24,H+.28,16,Shadow);
    Ring(B,1.24,H+.28,1.16,H+.28,16,Steel);
    Ring(B,1.16,H+.28,1.09,H+.10,16,Seat);
    Ring(B,1.09,H+.10,.83,H+.10,16,Groove);
    Ring(B,.86,H+.08,1.03,H+.29,16,Shadow);
    Ring(B,1.03,H+.29,1.03,H+.36,16,Galvanized);
    Ring(B,1.03,H+.36,.81,H+.36,16,Turned);

    const auto First=B.Mesh.Vertices.size();
    const double Hex=Nut ? 1.097 : .98; // Под ключ 19 и 17 мм.
    Ring(B,.87,H+.35,Hex,H+.45,6,Shadow);
    Ring(B,Hex,H+.45,Hex,H+1.15,6,Sport ? Steel : Galvanized);
    Ring(B,Hex,H+1.15,.83,H+1.28,6,Turned);
    Ring(B,.83,H+1.28,.56,H+1.28,6,Sport ? Galvanized : Alloy);
    Ring(B,.56,H+1.28,.48,H+1.225,6,Shadow);
    if (Nut)
    {
        Ring(B,.48,H+1.225,.48,H+1.06,12,Groove);
        Ring(B,.48,H+1.06,.43,H+1.12,12,Shadow);
        Ring(B,.43,H+1.12,0.,H+1.12,12,Steel);
    }
    else Ring(B,.48,H+1.225,0.,H+1.225,6,Galvanized);
    // Поворот ключа различен у затянутых болтов и гаек.
    constexpr double Phase[]={.17,.56,.82,.32,.68};
    const double C=std::cos(Phase[I]),S=std::sin(Phase[I]);
    for (auto K=First;K<B.Mesh.Vertices.size();++K)
    {
        auto& V=B.Mesh.Vertices[K];
        const double X=B.Side*V.Position[0]-B.X,Z=V.Position[2]-B.Z;
        const double NX=B.Side*V.Normal[0],NZ=V.Normal[2];
        V.Position[0]=float(B.Side*(B.X+C*X-S*Z));
        V.Position[2]=float(B.Z+S*X+C*Z);
        V.Normal[0]=float(B.Side*(C*NX-S*NZ));
        V.Normal[2]=float(S*NX+C*NZ);
    }
}

// Накладной знак с четырьмя полированными гранями. На другом борту
// весь диск повёрнут на 180° вокруг Z, надпись остаётся читаемой.
inline void Badge(Builder& B,double H,bool Sport)
{
    auto Stroke=[&](double X,double Z,double W,double D)
    {
        const double Shear=Sport ? .17 : .08;
        const auto Corners=[&](int I,double Inset,double Y,double NX,double NY,double NZ,Finish F)
        {
            const double V=Z+(I<2 ? -1. : 1.)*(D-Inset);
            const double U=X+(I==0 || I==3 ? -1. : 1.)*(W-Inset);
            NZ-=Shear*NX;
            const double L=std::hypot(NX,NY,NZ);
            return B.Point(U+Shear*V,H+Y,V,NX/L,NY/L,NZ/L,F);
        };
        const auto First=Builder::Index(B.Mesh.Vertices.size());
        for (int I=0;I<4;++I) Corners(I,.036,.081,0.,1.,0.,Letter);
        auto& Idx=B.Mesh.Indices;
        Idx.insert(Idx.end(),{First,First+1,First+2,First,First+2,First+3});
        for (int I=0;I<4;++I)
        {
            const int J=(I+1)%4;
            const double NX=I==1 ? 1. : I==3 ? -1. : 0.;
            const double NZ=I==2 ? 1. : I==0 ? -1. : 0.;
            auto At=[&](int K,bool Top)
            {
                return Corners(K,Top ? .036 : 0.,Top ? .081 : -.018,NX,.036/.099,NZ,Top ? Edge : Shadow);
            };
            const auto A=At(I,false),C=At(J,false),E=At(J,true),F=At(I,true);
            Idx.insert(Idx.end(),{A,C,E,A,E,F});
        }
    };
    if (!Sport)
    {
        Stroke(0.,.89,1.24,.21);
        Stroke(0.,-.225,.22,.90);
        return;
    }
    for (double X:{-.73,.73})
    {
        for (double Z:{-.90,0.,.90}) Stroke(X,Z,.622,.147);
        Stroke(X+(X>0. ? -.475 : .475),.45,.147,.297);
        Stroke(X+.475,-.45,.147,.297);
    }
}

inline void Centre(Builder& B,double H,int Style,bool Sport)
{
    // Привалочная втулка, посадочный паз и наружная кромка.
    constexpr int N=36;
    Ring(B,3.24,H-.58,3.24,H+.06,N,Seat);
    Ring(B,3.24,H+.06,3.16,H+.17,N,Graphite);
    Ring(B,3.16,H+.17,3.05,H+.17,N,Groove);
    if (Style<2)
    {
        // Завальцовка стального пыльника и неглубокий оттиск пресса.
        const auto Cover=Style ? Shadow : Galvanized;
        Ring(B,3.05,H+.17,2.98,H+.29,N,Steel);
        Ring(B,2.98,H+.29,2.83,H+.31,N,Turned);
        Ring(B,2.83,H+.31,2.72,H+.25,N,Shadow);
        Ring(B,2.72,H+.25,2.64,H+.94,N,Cover);
        Ring(B,2.64,H+.94,2.53,H+1.10,N,Steel);
        Ring(B,2.53,H+1.10,2.28,H+1.23,N,Cover);
        Ring(B,2.28,H+1.23,1.70,H+1.34,N,Cover);
        Ring(B,1.70,H+1.34,1.49,H+1.34,N,Steel);
        Ring(B,1.49,H+1.34,1.39,H+1.24,N,Shadow);
        Ring(B,1.39,H+1.24,0.,H+1.29,N,Cover);
        return;
    }
    Ring(B,3.05,H+.17,2.99,H+.56,N,Sport ? Shadow : Steel);
    Ring(B,2.99,H+.56,2.87,H+.73,N,Turned);
    Ring(B,2.87,H+.73,2.69,H+.79,N,Edge);
    Ring(B,2.69,H+.79,2.61,H+.71,N,Shadow);
    Ring(B,2.61,H+.71,2.53,H+.71,N,Groove);
    Ring(B,2.53,H+.71,2.47,H+.91,N,Graphite);
    Ring(B,2.47,H+.91,2.34,H+1.03,N,Sport ? Stripe : Turned);
    Ring(B,2.34,H+1.03,2.24,H+1.04,N,Sport ? Stripe : Steel);
    Ring(B,2.24,H+1.04,2.10,H+1.15,N,Graphite);
    Ring(B,2.10,H+1.15,1.91,H+1.23,N,Lacquer);
    Ring(B,1.91,H+1.23,1.76,H+1.27,N,Lacquer);
    Ring(B,1.76,H+1.27,0.,H+1.27,N,Lacquer);
    Badge(B,H+1.27,Sport);
}

// Площадка между спицами и крепежом. На широкой разболтовке
// часть гнёзд выходит за край исходной тарелки, поэтому площадка
// замкнута с обратной стороны и имеет проточенную опорную полку.
inline void Plate(Builder& B,double P,double Bore,double H,bool Sport)
{
    constexpr int N=80;
    const auto Skin=Sport ? Graphite : Shadow;
    Ring(B,P+1.27,H-.71,P+1.45,H-.54,N,Groove);
    Ring(B,P+1.45,H-.54,P+1.45,H-.23,N,Skin);
    Ring(B,P+1.45,H-.23,P+1.37,H-.12,N,Turned);
    Ring(B,P+1.37,H-.12,P+1.27,H-.06,N,Skin);
    Ring(B,P+1.27,H-.06,P+1.15,H,N,Skin);
    Ring(B,P+1.15,H,Bore+.24,H,N,Skin);
    Ring(B,Bore+.24,H,Bore+.12,H+.09,N,Turned);
    Ring(B,Bore+.12,H+.09,Bore,H+.09,N,Steel);
    Ring(B,Bore,H+.09,Bore,H-.03,N,Groove);
    Ring(B,Bore,H-.03,Bore-.07,H-.03,N,Groove);
    Ring(B,Bore-.07,H-.03,Bore-.15,H+.12,N,Galvanized);
    Ring(B,Bore-.15,H+.12,3.14,H+.12,N,Skin);
    Ring(B,3.14,H+.12,3.14,H-.98,N,Groove);
    Ring(B,Bore+.22,H-.98,P+1.27,H-.71,N,Groove);
    // Для нижней поверхности разворачиваем обход от центра к краю.
    Ring(B,3.14,H-.98,Bore+.22,H-.98,N,Shadow);
}

// Один экземпляр на схему крепления и тип колпачка. Никакого растяжения
// головок вместе с покрышкой. В игре центр ставится в сокет на плоскости H.
inline void Build(Builder B,double H,PosadkaWheelMount::Kind FamilyId,PosadkaWheelMount::Cover Cap)
{
    using namespace PosadkaWheelMount;
    const auto& Spec=For(FamilyId);
    const bool Sport=Cap==Cover::Sport;
    const double Pitch=Spec.Pitch/20.;
    if (FamilyId==Kind::Daewoo || FamilyId==Kind::Niva)
    {
        H+=.63;
        Plate(B,Pitch,Spec.Bore/20.,H,Sport);
    }
    Centre(B,H,int(Cap),Sport);
    for (int I=0;I<Spec.Lugs;++I) Fastener(B,I,H,Sport,Pitch,Spec.Lugs,FamilyId==Kind::Niva || FamilyId==Kind::Daewoo);
}

struct Mount
{
    bool Split=false;
    double Offset=0;
};

inline bool Prepare(std::string_view Name,std::vector<FSection>& Parts,FRefinedSection& Out,Mount* Socket=nullptr)
{
    if (Socket) *Socket={};
    if (!Name.starts_with("mod_rims_") || Parts.size()!=3 || Parts[2].Material!=1 ||
        !((Parts[0].Material==14 && Parts[1].Material==15) ||
          (Parts[0].Material==45 && Parts[1].Material==46))) return true;
    Name.remove_prefix(std::string_view("mod_rims_").size());
    int Style=0;
    if (Name.empty() || Name.front()<'0' || Name.front()>'9') return true;
    while (!Name.empty() && Name.front()>='0' && Name.front()<='9')
    {
        Style=Style*10+(Name.front()-'0');
        if (Style>22) return true;
        Name.remove_prefix(1);
    }
    int Size=0;
    if (Name.starts_with("_s1") || Name.starts_with("_s2") || Name.starts_with("_s3"))
    {
        Size=Name[2]-'0';
        Name.remove_prefix(3);
    }
    const int Side=Name=="_l" ? -1 : Name=="_r" ? 1 : 0;
    if (!Side) return true;

    // Идентифицируем штатную для каталога вставку по радиусу, количеству
    // граней и сердцевине эмали. У нулевого диска вентиль идёт последним,
    // у остальных первым. Узел чужой версии оставляем без изменений.
    const auto S=Parts[2];
    if (!S.Vertices || !S.Indices || S.NumIndices%3) return false;
    FRefinedSection Next;
    unsigned Removed=0,Marks=0;
    double Front=-100.,H=0.;
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        FVertex Tri[3];
        bool Inner=true;
        for (unsigned J=0;J<3;++J)
        {
            const auto K=S.IndexAt(I+J);
            if (K>=S.NumVertices) return false;
            Tri[J]=S.Vertex(K);
            Inner&=FactoryRim::Radius(Tri[J])<6.31;
        }
        if (Inner)
        {
            ++Removed;
            for (const auto& V:Tri)
            {
                const double Y=Side*double(V.Position[1]);
                Front=std::max(Front,Y);
                if (FactoryRim::Radius(V)<.001 && V.Color[0]==97 && V.Color[1]==2 && V.Color[2]==3)
                {
                    H=Y-1.23;
                    ++Marks;
                }
            }
        }
        else for (const auto& V:Tri)
        {
            Next.Indices.push_back(std::uint32_t(Next.Vertices.size()));
            Next.Vertices.push_back(V);
        }
    }
    if (Removed!=1280 || Marks!=32 || std::abs(Front-H-1.4)>.001) return true;
    // У турбодиска сдвигаем пять винтов кожуха наружу. При прежнем
    // радиусе 75 мм под ними проходил край широкой ступичной площадки.
    if (Style==12)
    {
        constexpr double Rad[]={20.5,22.3,17.5,19.9};
        const double D=Rad[Size];
        const double Drop=2.*(8.48*8.48*8.48-7.5*7.5*7.5)/(D*D*D);
        for (auto& V:Next.Vertices)
        {
            const double R=FactoryRim::Radius(V);
            if (R<6.6 || R>8.4) continue;
            const double A=std::atan2(V.Position[2],-V.Position[0]*Side);
            const double Step=Builder::Circle/5.;
            const double Angle=std::round(A/Step)*Step;
            V.Position[0]=float(.7*V.Position[0]-(8.48-.7*7.5)*Side*std::cos(Angle));
            V.Position[2]=float(.7*V.Position[2]+(8.48-.7*7.5)*std::sin(Angle));
            V.Position[1]-=float(Drop*Side);
        }
    }
    if (Socket) *Socket={true,Side*H};
    else Build({Next,Side},H,PosadkaWheelMount::Kind::VAZ,PosadkaWheelMount::Design(Style));
    Out=std::move(Next);
    Parts[2]=Out.View(1);
    return true;
}
}
