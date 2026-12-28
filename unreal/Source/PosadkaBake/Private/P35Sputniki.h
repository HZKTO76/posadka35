// ВАЗ-2108, 2109 и 21099. Последняя операция после установки
// арматуры дверей и обогрева. Размеры заданы в сантиметрах.
#pragma once
#include "P35Samara.h"
#include "P35FactoryDetails.h"

namespace PosadkaBake::Sputniki
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Coachwork::FrontTrim::Match;
using Vintage::Point;
inline constexpr Finish Rubber{0x030405,.66f,.02f},ABSBlack{0x080a0d,.45f,.06f},
    Graphite{0x111419,.39f,.15f},Silver{0xadb5bb,.23f,.61f},
    Amber{0xfe5402,.18f,.09f},Orange{0xcc2b01,.22f,.11f},Dark{0x010101,.81f,0.f};

// Плавный переход между сечениями с общей касательной в узлах.
// У краёв производная нулевая, в том числе на оси симметрии.
template<std::size_t N,class Value>
inline double Spline(double X,const double (&Stops)[N],Value Sample)
{
    if (X<=Stops[0]) return Sample(0);
    if (X>=Stops[N-1]) return Sample(N-1);
    const auto J=std::size_t(std::upper_bound(Stops,Stops+N,X)-Stops);
    const auto I=J-1;
    const double D=Stops[J]-Stops[I],U=(X-Stops[I])/D,V=1.-U;
    const double A=Sample(I),B=Sample(J);
    const double L=I ? (B-Sample(I-1))/(Stops[J]-Stops[I-1]) : 0.;
    const double R=J+1<N ? (Sample(J+1)-A)/(Stops[J+1]-Stops[I]) : 0.;
    return std::lerp(A,B,U*U*(1.+2.*V))+D*U*V*(V*L-U*R);
}

// Поправка высот поперечных сечений 21099 после основной формовки.
// Убираем диагональные рёбра донора, продолжаем слабую выпуклость
// капота за разъём на крыло и сводим её на нет до колёсной арки.
inline double Hood(double X,double A,double Z)
{
    if (X<=103. || A>=80. || Z<=64.) return 0.;
    constexpr double Stations[]={103,110,116,126,140,155,170,180,188,196,203,208,213};
    constexpr double Offsets[]={0,20,30,38,44,50,56,62,68,72,76,80};
    constexpr double Correction[][12]={
        {},
        {0,-.02,-.04,-.04,-.05,-.04,-.06,-.08,-.02,.03,-.02,0},
        {0,-.05,-.08,-.08,-.10,-.07,-.21,-.30,-.05,.12,.03,0},
        {0,-.05,-.07,-.06,-.07,-.10,-.38,-.56,-.09,.21,.12,0},
        {0,-.02,-.01,.04,.04,-.23,-.74,-.80,.05,.43,.21,0},
        {0,.04,.18,.33,.25,-.51,-.90,-.41,.44,.78,.40,0},
        {0,.10,.28,.44,-.12,-.32,.14,1.08,1.50,1.24,.77,0},
        {0,.16,.20,.01,-.43,.19,1.30,2.33,2.40,1.71,1.10,0},
        {0,.23,.12,-.33,-.57,.16,1.38,2.47,2.51,1.76,1.05,0},
        {0,.19,-.01,-.32,-.53,-.06,.72,1.62,2.07,1.28,.72,0},
        {0,.15,-.05,-.25,-.38,-.25,.11,.58,.99,.72,.29,0},
        {0,.17,.02,-.14,-.12,-.14,.02,.02,.29,.07,-.07,0},
        {}
    };
    static_assert(std::size(Correction)==std::size(Stations));
    return Step(64.,71.,Z)*Spline(X,Stations,[&](std::size_t I)
    {
        return Spline(A,Offsets,[&](std::size_t J){return Correction[I][J];});
    });
}

// Подтягиваем углы маски и распрямляем торец заднего крыла. Общая карта
// для петель, стыков и стёкол. Вокруг ступиц сохраняем посадку арок.
inline V3 Form(int Id,V3 P)
{
    const auto [X,Y,Z]=P;
    const bool Sedan=Id==13;
    const double A=std::abs(Y),S=Y<0. ? -1. : 1.;
    const double Nose=Step(156.,Sedan ? 205. : 190.,X);
    const double Back=Step(143.,Sedan ? 199. : 182.,-X);
    const double FrontEdge=Step(37.,77.,A);
    const double Shoulder=Step(58.,77.,A);
    const double Apron=1.-Step(26.,52.,Z);
    P.X+=Nose*((Sedan ? 1.3+5.5*Apron : 6.55)*FrontEdge+
        3.6*Step(61.,71.,Z)*(1.-Step(72.,85.,Z))-1.1*Step(53.,63.,Z));
    P.Z-=Step(92.,166.,X)*Step(64.,81.,Z)*(1.-Step(84.,104.,Z))*(Sedan ? 3.7 : 2.9);
    P.Y+=S*Nose*((Sedan ? 1.7 : 3.3)*Step(43.,65.,A)*(1.-Step(65.,83.,A))+
        (Id==12 ? .65 : .36)*Step(64.,76.,A))*(1.-Step(69.,82.,Z));

    const double Face=Step(44.,65.,Z)*(1.-Step(Sedan ? 85. : 89.,104.,Z));
    const double Corner=Step(30.,77.,A);
    P.X-=Back*(Corner*(Sedan ? 10.+6.1*Face : 6.9+1.2*Face)+
        (Sedan ? 5.7 : 1.05)*Step(58.,91.,Z)*(1.-Step(98.,120.,Z)));
    P.Y+=S*Back*Face*((Sedan ? 5.55 : 4.32)*Step(35.,66.,A)*(1.-Step(68.,Sedan ? 84. : 92.,A))-1.08*Step(16.,33.,A));
    P.Z-=Back*Step(42.,64.,Z)*(1.-Step(75.,99.,Z))*(Sedan ? 5.7 : 6.35);
    P.Z+=Back*7.5*(1.-Step(14.,38.,Z));
    if (Sedan)
    {
        P.X-=Step(25.,90.,-X)*(1.-Step(126.,184.,-X))*Step(92.,131.,Z)*11.7;
        P.Z-=Step(13.,92.,-X)*Step(63.,95.,Z)*(1.-Step(106.,135.,Z))*(2.7+2.7*Shoulder);
    }
    else
    {
        // Нижний край стекла не проваливается в горизонтальную полку.
        P.X-=Step(144.,183.,-X)*Step(88.,99.,Z)*(1.-Step(99.,115.,Z))*2.8;
    }
    const double Belt=std::max(0.,1.-std::abs(Z-73.)/4.5);
    P.Y+=S*.46*Shoulder*Belt*(1.-Nose)*(1.-Back);
    if (Sedan) P.Z+=Hood(P.X,std::abs(P.Y),P.Z);
    return P;
}

struct Nose
{
    int Id;
    FRefinedSection& Plastic;
    int Side;
    double Height() const {return Id==13 ? 51.6 : 49.65;}
    double Split(double Z) const {return 31.75+.25*(Z-Height());}

    FVertex At(double Y,double Z,double D,Finish F) const
    {
        const double X=(Id==13 ? 211.55-.00051*Y*Y : 200.55-.00151*Y*Y)-.104*(Z-Height());
        FVertex P{{float(X+D),float(Y),float(Z)},{},{},{}};
        Vintage::FinishVertex(P,F);
        return P;
    }

    // Полка, передняя грань и обратный загиб штампованного профиля.
    void Rib(double Y0,double Y1,double Z,double R,double D,double Seat,Finish F,bool Taper=false)
    {
        struct Cut { double H,X; };
        const Cut Q[]={{-R,Seat},{-R,D-.15},{-.68*R,D},{.57*R,D},{R,D-.24},{R,Seat}};
        for (int J=0;J<5;++J)
            Vintage::Grid(Plastic,24,1,[&](double U,double V)
            {
                const auto C=Q[J+int(V)];
                const double Y=std::lerp(Y0,Y1,U);
                return At(Taper ? Y*Split(Z+C.H)/Split(Z) : Y,Z+C.H,C.X,F);
            });
    }

    void Grille()
    {
        const double Low=Height(),High=Low+(Id==13 ? 14.66 : 14.2),Mid=(Low+High)*.5;
        Vintage::Grid(Plastic,32,6,[&](double U,double V)
        {
            const double Z=std::lerp(Low,High,V);
            return At((2.*U-1.)*Split(Z),Z,-1.6,Dark);
        });
        const auto Trim=Id==13 ? Silver : Graphite;
        for (int S:{-1,1})
        {
            for (double Y:{12.,23.,30.})
                Vintage::Grid(Plastic,5,6,[&](double U,double V)
                {
                    const double T=std::numbers::pi*U;
                    return At(Y*S-.36*std::cos(T),std::lerp(Low,High,V),-1.75+2.66*std::sin(T),ABSBlack);
                });
            Vintage::Grid(Plastic,6,6,[&](double U,double V)
            {
                const double Z=std::lerp(Low,High,V);
                return At(S*(Split(Z)-1.45*(1.-U)),Z,-1.65+3.26*std::sin(U*std::numbers::pi),Trim);
            },S<0);
        }
        for (double Z:{Low+.63,High-.64})
            Rib(-Split(Z),Split(Z),Z,.64,1.67,-1.81,Trim,true);
        for (int I=1;I<=2;++I)
        {
            const double Z=std::lerp(Low,High,I/3.);
            Rib(.76-Split(Z),Split(Z)-.76,Z,Id==12 ? .46 : .59,1.41,-1.67,Trim,true);
        }
        Rib(-2.57,2.57,Mid,3.42,1.86,-1.64,Silver);
        Rib(-2.25,2.25,Mid,3.06,2.01,1.36,{0x020611,.19f,.18f});
        // Ладья на вертикальном щитке.
        for (int S:{-1,1})
            Vintage::Grid(Plastic,3,16,[&](double U,double V)
            {
                const double T=V*2.-1.;
                return At(S*((1.-T*T)*1.17+.4*U)-T*.55,Mid+T*2.31,2.08,Silver);
            },S<0);
        Rib(-1.65,1.65,Mid-.83,.17,2.16,1.96,Silver);
    }

    void Head(FRefinedSection& Light,FRefinedSection& Lens)
    {
        const double Low=Height(),High=Low+(Id==13 ? 16.1 : 15.68);
        const double Outer=Id==13 ? 72.12 : 68.36,Seam=Outer-7.26;
        auto Surface=[&](FRefinedSection& M,double A,double B,double Bottom,double Top,int W,int H,auto Shape)
        {
            Vintage::Grid(M,W,H,[&](double U,double V)
            {
                const double Z=std::lerp(Bottom,Top,V);
                const double Y=std::lerp(A<0. ? Split(Z)-A : A,B,U);
                return Shape(Side*Y,Z,U,V);
            },Side<0);
        };
        Surface(Plastic,-.05,Outer,Low,High,24,8,[&](double Y,double Z,double,double){return At(Y,Z,-2.72,Dark);});
        Surface(Plastic,-.57,Seam-.32,Low+.55,High-.55,32,14,[&](double Y,double Z,double U,double V)
        {
            const double Dist=std::hypot((U-.49)*2.,(V-.5)*1.6);
            const double Facet=std::cos(U*32.*std::numbers::pi)*std::cos(V*14.*std::numbers::pi);
            const double Depth=-2.15+2.86*std::min(1.,Dist*Dist)+.106*Facet;
            constexpr Finish Chrome{0xe3e6dc,.16f,.62f},Matte{0xa0a094,.24f,.29f};
            return At(Y,Z,Depth,Facet<0. ? Chrome : Matte);
        });
        // H4. Открытая чаша вокруг металлического посадочного пояса.
        // Грани штампованного алюминия чередуют направление отражения,
        // а лампа в MI_3 занимает только круглую центральную часть.
        const double Middle=.5*(Low+High),Center=.5*(Seam+Split(Middle));
        constexpr double Tau=2.*std::numbers::pi;
        constexpr Finish Mirror{0xd9dedc,.142f,.88f},Steel{0x4e5457,.23f,.74f};
        auto Polar=[&](double U,double A,double B,double D,Finish F)
        {
            return At(Side*(Center+A*std::cos(Tau*U)),Middle+B*std::sin(Tau*U),D,F);
        };
        for (int I=0;I<28;++I)
        {
            Vintage::Grid(Plastic,3,9,[&](double U,double V)
            {
                const double Facet=(I%2 ? U : 1.-U)-.5;
                const double X=.62-2.37*V+1.13*V*(V-1.)+.118*Facet;
                return Polar((I+U)/28.,11.84-9.14*V,6.61-3.91*V,X,
                    U==0. ? Steel : I%3 ? Mirror : Silver);
            },Side<0);
        }
        struct Bead { double Radius,Depth; Finish F; };
        constexpr Bead Socket[]={{2.77,-1.57,Graphite},{2.61,-1.31,Steel},
            {2.53,-.67,Mirror},{2.41,-.49,Silver},{2.19,-.56,Graphite},
            {2.09,-.34,Steel},{2.,-.19,Mirror},{1.87,-.24,Graphite}};
        Vintage::Grid(Plastic,56,7,[&](double U,double V)
        {
            const auto B=Socket[std::lround(7.*V)];
            return Polar(U,B.Radius,B.Radius,B.Depth,B.F);
        },Side<0);
        auto Bulb=[&](double U,double R)
        {
            auto P=Polar(U,1.88*R,1.88*R,.82-1.08*R*R,{0xadb5ae,0.f,0.f});
            P.UV[0]=float(.5+.5*R*std::cos(Tau*U));
            P.UV[1]=float(.5+.5*R*std::sin(Tau*U));
            return P;
        };
        Vintage::Grid(Light,56,9,[&](double U,double V){return Bulb(U,1.-.94*V);},Side<0);
        const auto Cap=std::uint32_t(Light.Vertices.size());
        auto Tip=Bulb(0.,0.);
        Tip.Normal[0]=1.f;
        Light.Vertices.push_back(Tip);
        for (auto I=Cap-57;I<Cap-1;++I)
            Light.Indices.insert(Light.Indices.end(),{Cap,I+(Side>0),I+(Side<0)});
        // Внутренняя полка маски закрывает окрашенную отбортовку
        // кузова. Её края лежат между чашей и вертикальными призмами.
        // У верхнего угла общий срез двух полок без наложения поверхностей.
        constexpr double Lip[]={.89,.99,1.045,1.012,.965,.903,.854};
        constexpr Finish Coating[]={Graphite,Steel,Silver,Mirror,Silver,Steel,Graphite};
        const auto Inboard=[&](double T){return .45+3.47*T;};
        const auto Brow=[&](double T){return High-.35-1.03*T;};
        Vintage::Grid(Plastic,6,24,[&](double U,double V)
        {
            const auto J=std::lround(U*6.);
            const double Z=std::lerp(Low+.48,Brow(U),V);
            return At(Side*(Split(Z)+Inboard(U)),Z,Lip[J],Coating[J]);
        },Side<0);
        Vintage::Grid(Plastic,36,6,[&](double U,double V)
        {
            const auto J=std::lround(V*6.);
            const double Z=Brow(V);
            return At(Side*std::lerp(Split(Z)+Inboard(V),Seam-.27,U),Z,Lip[J],Coating[J]);
        },Side>0);
        Surface(Plastic,Seam+.08,Outer-.41,Low+.44,High-.41,18,14,[&](double Y,double Z,double U,double V)
        {
            const double K=std::cos(18.*std::numbers::pi*U);
            return At(Y,Z,1.14+.069*K+.033*std::cos(14.*std::numbers::pi*V),K>0 ? Orange : Amber);
        });
        for (int J=1;J<29;++J)
        {
            Vintage::Grid(Plastic,2,8,[&](double U,double V)
            {
                const double Z=std::lerp(Low+.85,High-.86,V);
                const double Y=std::lerp(Split(Z)+.47,Seam-.17,J/29.);
                const double Gap=Step(1.7,5.,std::abs(Y-Center));
                return At(Side*(Y+(.045+.145*Gap)*(U-.5)),Z,1.22-.20*std::abs(U-.5),
                          J%3 ? Silver : Vintage::Glint);
            },Side<0);
        }
        for (int K=1;K<=3;++K)
        {
            const double Z=std::lerp(Low+.69,High-.69,K*.25);
            Surface(Plastic,-.51,Seam-.28,Z-.047,Z+.047,18,2,
                [&](double Y,double H,double,double V)
                {return At(Y,H,1.27-.078*std::abs(V-.5),Vintage::Reflector);});
        }
        Surface(Lens,-.33,Outer-.29,Low+.28,High-.27,36,16,[&](double Y,double Z,double U,double V)
        {
            auto P=At(Y,Z,1.45+.29*16.*U*V*(1.-U)*(1.-V),Vintage::Clear);
            P.UV[0]=float(U); P.UV[1]=float(1.-V);
            return P;
        });
        for (double Z:{Low+.21,High-.21})
        {
            const double A=Split(Z);
            Rib(Side>0 ? A : -Outer,Side>0 ? Outer : -A,Z,.28,1.71,-2.86,Rubber);
        }
        for (int J=0;J<3;++J)
        {
            constexpr double D[]={-2.86,1.35,1.76,1.76,1.35,-2.86};
            for (int K=0;K<5;++K)
                Vintage::Grid(Plastic,1,8,[&](double U,double V)
                {
                    const int I=K+int(U);
                    const double Z=std::lerp(Low,High,V);
                    const double Y=J==0 ? Split(Z)+.25 : J==1 ? Seam : Outer-.19;
                    constexpr double W[]={-.28,-.28,-.19,.19,.28,.28};
                    return At(Side*(Y+W[I]),Z,D[I],J==1 ? Graphite : Rubber);
                },Side<0);
        }
    }
};

// Обратная сторона штатного рассеивателя. Координаты читаются по UV,
// поэтому локальный изгиб крышки и угол крыла у седана не теряются.
struct RearLamp
{
    V3 Points[17][21]{};
    bool Read(int S,const FRefinedSection& Glass)
    {
        int Count=0;
        for (const auto& V:Glass.Vertices)
        {
            if (V.Position[0]>-177.f || S*V.Position[1]<28.f) continue;
            const int I=int(std::lround(20.*V.UV[0])),J=int(std::lround(16.-16.*V.UV[1]));
            if (I<0 || I>20 || J<0 || J>16 || Points[J][I].X!=0.) return false;
            Points[J][I]=Point(V);
            ++Count;
        }
        return Count==357;
    }
    V3 Sample(double U,double V) const
    {
        const double X=U*20.,Y=V*16.;
        const int I=std::clamp(int(X),0,19),J=std::clamp(int(Y),0,15);
        auto Mix=[](V3 A,V3 B,double T)
        {return V3{std::lerp(A.X,B.X,T),std::lerp(A.Y,B.Y,T),std::lerp(A.Z,B.Z,T)};};
        return Mix(Mix(Points[J][I],Points[J][I+1],X-I),
                   Mix(Points[J+1][I],Points[J+1][I+1],X-I),Y-J);
    }
    // Глубина отсчитывается от наружной линзы внутрь, в сантиметрах.
    // Уплотнитель, перегородки и чаши занимают разные интервалы UV.
    FVertex Behind(double U,double V,double Depth,Finish F,double Gain=1.) const
    {
        const auto Q=Sample(U,V);
        FVertex P{{float(Q.X+Depth),float(Q.Y),float(Q.Z)},{},{},{}};
        Vintage::FinishVertex(P,F);
        for (int K=0;K<3;++K)
            P.Color[K]=std::uint8_t(std::clamp(Gain*P.Color[K]+.5,0.,255.));
        return P;
    }
    void Seal(FRefinedSection& M) const
    {
        // Внутренний валик уплотнения. Наружный фланец общей рамки
        // остаётся прижатым к листу, его ребро совпадает с краем MI_5.
        for (int K=0;K<4;++K)
            Vintage::Grid(M,K%2 ? 16 : 20,2,[&](double T,double R)
            {
                constexpr double Edge[]={.004,.007,.011},Depth[]={.235,.115,.222};
                const int J=int(R*2.);
                const double U=Edge[J],V=U*1.9;
                const double X=std::lerp(U,1.-U,T),Z=std::lerp(V,1.-V,T);
                const double A[]={X,1.-U,1.-X,U},B[]={V,Z,1.-V,1.-Z};
                return Behind(A[K],B[K],Depth[J],J==1 ? ABSBlack : Rubber);
            },Points[0][0].Y>0.);
        // Тёмные стенки световых колодцев, включая полочку под катафотом.
        for (double U:{.245,.576,.778})
            Vintage::Grid(M,2,16,[&](double R,double T)
            {
                return Behind(U+.0078*(R-.5),std::lerp(.022,.978,T),R==.5 ? .15 : .47,
                              R==.5 ? Finish{0x230406,.27f,.06f} : Dark);
            },Points[0][0].Y>0.);
        Vintage::Grid(M,8,2,[&](double T,double R)
        {
            return Behind(std::lerp(.249,.572,T),.45+.0156*(R-.5),R==.5 ? .15 : .47,
                          R==.5 ? Graphite : Dark);
        },Points[0][0].Y>0.);
    }

    enum class Cell { Fog,Reverse,Reflex,Brake,Return,Turn };
    void Block(FRefinedSection& M,Cell Kind,double A,double B,double C,double D,Finish F) const
    {
        const bool Clear=Kind==Cell::Reverse,Reflex=Kind==Cell::Reflex;
        const bool Lit=Kind==Cell::Fog || Kind==Cell::Brake;
        const int W=Clear || Reflex ? 20 : Kind==Cell::Turn ? 8 : Kind==Cell::Return ? 6 : 14;
        const int H=Clear ? 12 : Reflex ? 14 : 24;
        Vintage::Grid(M,W,H,[&](double U,double V)
        {
            const int I=int(std::lround(W*U)),J=int(std::lround(H*V));
            const double X=U*2.-1.,Z=V*2.-1.;
            const double Border=Step(0.,.16,1.-std::max(std::abs(X),std::abs(Z)));
            double Depth,Gain;
            if (Reflex)
            {
                // Световозвращатель без лампы. Соседние тройки граней
                // смещены на полшага, чтобы не получился круглый узор.
                constexpr double Facet[]={.09,-.045,.025,-.062};
                const double Tilt=Facet[(I+2*J)%4];
                Depth=.26+Tilt+.08*(1.-Border);
                Gain=.83-2.8*Tilt+.09*(I%2);
            }
            else
            {
                // У габарита и стопа две отдельные чаши. Указатель и
                // противотуманная секция имеют по одному отражателю.
                const bool Pair=Kind==Cell::Brake;
                const double Y=Pair ? 2.*std::abs(Z)-1. : Z;
                const double Radius=X*X+Y*Y;
                const double Bowl=(1.-X*X)*(1.-Y*Y);
                const double Ring=std::exp(-34.*(Radius-.46)*(Radius-.46));
                const double Socket=std::exp(-26.*Radius);
                constexpr double Flute[]={-.044,.022,.057,-.012};
                const double Rib=Flute[(Clear ? J : I)%4];
                const double StepCut=Clear ? .068*(J%2) : .041*(J%2);
                const double Ridge=Clear && (J==4 || J==8) ? 1. : 0.;
                Depth=.235+.47*Bowl-.105*Ring-.23*Socket+Rib+StepCut-.075*Ridge;
                // В центре каждой светящейся секции оставляем прежнюю посадку MI_4.
                if (Lit) Depth=std::lerp(Depth,.301,std::exp(-34.*(X*X+Z*Z)));
                Gain=.48+.45*Bowl+.38*Ring-.67*Socket-2.65*Rib-2.9*StepCut+.42*Ridge;
                if (Pair && J==H/2) Gain*=.48;
                if (Kind==Cell::Turn && std::abs(X)<.46 && std::abs(Z)<.30) Gain*=.64;
                if (Kind==Cell::Return)
                {
                    // Неизлучающий внешний пояс красной линзы.
                    Depth=.33+Rib+StepCut;
                    Gain=.64-1.95*Rib-2.4*StepCut+.14*Bowl;
                }
            }
            auto P=Behind(std::lerp(A+.004,B-.004,U),std::lerp(C+.008,D-.008,V),
                          Depth,F,Gain*(.42+.58*Border));
            if (Lit) { P.UV[0]=float(U); P.UV[1]=float(1.-V); }
            return P;
        },Points[0][0].Y>0.);
    }
    void Fit(FRefinedSection& Trim,FRefinedSection& Lit) const
    {
        Seal(Trim);
        Block(Lit, Cell::Fog,    .008,.245,.014,.986,{0xa50304,.17f,0.f});
        Block(Trim,Cell::Reverse,.245,.576,.014,.45, {0xc1c9ce,.18f,.59f});
        Block(Trim,Cell::Reflex, .245,.576,.45,.986, {0xc60304,.18f,.14f});
        Block(Lit, Cell::Brake,  .576,.778,.014,.986,{0xe10603,.17f,0.f});
        Block(Trim,Cell::Return, .778,.867,.014,.986,{0xd30704,.18f,.14f});
        Block(Trim,Cell::Turn,   .867,.992,.014,.986,{0xf73f02,.17f,.12f});
    }

    // Боковая грань оранжевого указателя. Начинается на наружном
    // ребре прозрачной линзы уже после формовки задней панели.
    void Corner(FRefinedSection& Trim,bool Sedan) const
    {
        constexpr double HatchX[]={0.,-.08,-.12,-.11,-.08,-.02,.08,.25,.59,1.11,1.77,2.51,3.35};
        constexpr double HatchY[]={0.,1.,2.,3.,4.,5.12,6.2,7.26,8.2,9.06,9.85,10.55,11.05};
        constexpr double SaloonX[]={0.,.07,.17,.30,.47,.68,.96,1.33,1.78,2.28,2.84,3.46,4.13};
        constexpr double SaloonY[]={0.,.49,.98,1.53,2.08,2.63,3.16,3.68,4.17,4.61,5.,5.36,5.68};
        const auto* DX=Sedan ? SaloonX : HatchX;
        const auto* DY=Sedan ? SaloonY : HatchY;
        const int S=Points[0][0].Y>0. ? 1 : -1;
        auto Skin=[&](int I,double V,int Lip)
        {
            const auto Q=Sample(1.,V);
            const int J=int(std::lround(16.*V));
            const double A=Step(4.,13.,I)*1.31;
            constexpr double In[]={0.,.18,2.35},Edge[]={0.,.78,1.02};
            const double Facet=I==0 || I==12 ? 0. : .057*std::sin(2.2*I)+.023*(J%2);
            const double Depth=In[Lip]+Facet+(Lip==1 ? .32*Step(10.,12.,I) : 0.);
            const double X=Q.X+DX[I]+Depth*std::cos(A);
            const double Y=Q.Y+S*(DY[I]-Depth*std::sin(A));
            const double Z=Q.Z+(Edge[Lip]-.35*Step(10.,12.,I))*(V*2.-1.);
            FVertex P{{float(X),float(Y),float(Z)},{},{},{}};
            Vintage::FinishVertex(P,Lip ? Rubber : Finish{0xb33710,.215f,.16f});
            if (!Lip)
            {
                const double Gain=(.74-2.65*Facet+.10*(J%2))*(I==0 || I==12 || J==0 || J==16 ? .46 : 1.);
                for (int K=0;K<3;++K) P.Color[K]=std::uint8_t(std::min(255.,Gain*P.Color[K]));
            }
            return P;
        };
        Vintage::Grid(Trim,12,16,[&](double U,double V)
        {
            return Skin(int(std::lround(12.*U)),V,0);
        },S>0);
        for (int End:{0,1})
            Vintage::Grid(Trim,12,2,[&](double U,double R)
            {
                return Skin(int(std::lround(12.*U)),End,int(2.*R));
            },(S>0)==bool(End));
        Vintage::Grid(Trim,2,16,[&](double R,double V)
        {
            return Skin(12,V,int(2.*R));
        },S>0);
    }
};

inline bool Lamps(FRefinedSection& M,FRefinedSection& Lit,const FRefinedSection& Glass)
{
    Lit={};
    Vintage::Remove(M,[](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        return X< -178. && std::abs(Y)>29. && Z>62. && Z<86. &&
            (Match(V,.21,.23) || Match(V,.23,.44) || Match(V,.27,.22) || Match(V,.20,.34));
    });
    for (int S:{-1,1})
    {
        RearLamp Unit;
        if (!Unit.Read(S,Glass)) return false;
        Unit.Fit(M,Lit);
    }
    return true;
}

// Номер у базовых машин ставится между фонарями. Рамка, подсветка,
// личинка и шильдики принадлежат крышке, сами фонари — каркасу.
inline void Boot(int Id,FRefinedSection& M,FRefinedSection& Plate)
{
    const bool Hatch=Id!=13;
    // У донора верхняя кромка проёма фонаря проступала через крышку.
    for (auto& V:M.Vertices)
        if (V.Position[0]<-180.f && std::abs(V.Position[1])>28.f && Match(V,.63,0.) && V.Color[0]==2)
            V.Position[0]+=float(.83*Step(80.,84.,V.Position[2])*(1.-Step(87.,90.,V.Position[2])));
    Vintage::Remove(M,[](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        return X< -188. && std::abs(Y)<30. && Z>52. && Z<85. &&
            (Match(V,.46,0.) || Match(V,.34,0.) || Match(V,.23,.73) || Match(V,.24,.87) ||
             Match(V,.31,.37) || Match(V,.4,0.) || Match(V,.5,0.));
    });
    const double Base=Hatch ? 194.52 : 208.1;
    const auto At=[&](double Y,double Z,double D,Finish F)
    {
        const double X=Base-.00152*Y*Y-(Hatch ? .065 : .194)*(Z-74.)-
            (Hatch ? .00036 : .0025)*std::pow(std::max(0.,std::abs(Y)-30.),2.);
        FVertex P{{float(-X-D),float(Y),float(Z)},{},{},{}};
        Vintage::FinishVertex(P,F);
        return P;
    };
    for (auto& V:Plate.Vertices)
    {
        if (V.Position[0]>0.f) continue;
        const double Y=-26.+52.*V.UV[0],Z=79.91-11.2*V.UV[1];
        V.Position[0]=float(-Base-1.11); V.Position[1]=float(Y); V.Position[2]=float(Z);
        V.Normal[0]=-1.f; V.Normal[1]=V.Normal[2]=0.f;
    }
    auto Pad=[&](double Y,double Z,double W,double H,double Low,double High,Finish F,bool Flat=false)
    {
        auto P=[&](double U,double V,double D)
        {
            auto Q=At(Y+U*W,Z+V*H,D,F);
            if (Flat) Q.Position[0]=float(-Base-D);
            return Q;
        };
        Vintage::Grid(M,2+int(W/2.),2+int(H/2.),[&](double U,double V){return P(2.*U-1.,2.*V-1.,High);},true);
        for (int J=0;J<4;++J)
            Vintage::Grid(M,2+int(J%2 ? H/2. : W/2.),1,[&](double U,double V)
            {
                const double T=2.*U-1.;
                return P(J==0 ? T : J==1 ? 1. : J==2 ? -T : -1.,
                         J==0 ? -1. : J==1 ? T : J==2 ? 1. : -T,std::lerp(Low,High,V));
            },true);
    };
    Pad(0.,74.31,27.63,6.42,-2.8,1.03,Rubber,true);
    for (int S:{-1,1})
    {
        Pad(15.7*S,81.21,5.16,.77,-2.7,1.17,ABSBlack,true);
        Pad(15.7*S,80.63,4.24,.17,1.12,1.21,Silver,true);
        for (double Y:{-23.9,23.9}) Pad(Y,74.31+S*4.43,.27,.27,1.03,1.21,Graphite,true);
    }
    const double H=Hatch ? 88.7 : 88.3;
    for (int I=0;I<4;++I)
    {
        constexpr double Radius[]={1.84,1.84,1.54,1.38,.045};
        constexpr double Depth[]={-2.1,1.,1.35,1.59,1.61};
        Vintage::Grid(M,24,1,[&](double U,double V)
        {
            const int K=I+int(V);
            const double A=U*2.*std::numbers::pi;
            return At(Radius[K]*std::cos(A),H+Radius[K]*std::sin(A),Depth[K],I<2 ? Rubber : Silver);
        },true);
    }
    Pad(0.,H,.14,.78,1.57,1.65,Dark);

    // Приподнятые хромированные штрихи на матовой табличке.
    struct Letter { double Y,Z; };
    for (int S:{-1,1})
    {
        const double Y=45.*S;
        Pad(Y,H,7.62,1.44,-3.5,1.03,Rubber);
        const std::string_view Text=S<0 ? "LADA" : Id==12 ? "2108" : Hatch ? "2109" : "21099";
        for (int J=0;J<int(Text.size());++J)
        {
            const double Start=Y+(J-(double(Text.size())-1.)*.5)*2.81;
            const auto Stroke=[&](std::initializer_list<Letter> Line)
            {
                auto A=*Line.begin();
                for (auto B=Line.begin()+1;B!=Line.end();++B)
                {
                    const double DY=B->Y-A.Y,DZ=B->Z-A.Z,L=std::hypot(DY,DZ);
                    Vintage::Grid(M,1,5,[&](double U,double V)
                    {
                        const double T=std::numbers::pi*V,R=.139*std::cos(T)/L;
                        const double F=U+(U-.5)*.068/L;
                        const double Z=std::lerp(A.Z,B->Z,F)+DY*R;
                        return At(Start+std::lerp(A.Y,B->Y,F)-DZ*R+.14*Z,H+Z,.99+.15*std::sin(T),Silver);
                    });
                    A=*B;
                }
            };
            switch (Text[J])
            {
                case 'L': Stroke({{-.92,.99},{-.92,-.99},{.93,-.99}}); break;
                case 'A': Stroke({{-1.,-1.},{-.17,.99},{.17,.99},{1.,-1.}});
                          Stroke({{-.7,-.29},{.7,-.29}}); break;
                case 'D': Stroke({{-.9,.99},{.41,.99},{.87,.63},{.87,-.63},{.41,-.99},{-.9,-.99},{-.9,.99}}); break;
                case '2': Stroke({{-.84,.7},{-.54,.99},{.58,.99},{.86,.7},{.86,.43},
                                  {-.87,-.64},{-.87,-.99},{.87,-.99}}); break;
                case '1': Stroke({{-.6,.55},{.22,.99},{.22,-.99}}); break;
                default:
                    Stroke({{-.55,.99},{.55,.99},{.86,.67},{.86,-.67},{.55,-.99},{-.55,-.99},{-.86,-.67}});
                    if (Text[J]!='9') Stroke({{-.86,-.67},{-.86,.12}});
                    Stroke({{-.86,.12},{-.86,.67},{-.55,.99}});
                    if (Text[J]!='0') Stroke({{-.86,.12},{.86,.12}});
            }
        }
    }
}

inline void Holder(bool Sedan,FRefinedSection& M,FRefinedSection& Plate)
{
    const double X=Sedan ? 216.20 : 204.77;
    for (auto& V:Plate.Vertices)
    {
        if (V.Position[0]<0.f) continue;
        V.Position[0]=float(X+.23);
        V.Position[1]=float(26.-52.*V.UV[0]);
        V.Position[2]=float(48.16-11.2*V.UV[1]);
        V.Normal[0]=1; V.Normal[1]=V.Normal[2]=0;
    }
    const auto Slab=[&](double Y,double Z,double W,double H,double Depth,double Face,Finish F)
    {
        const auto Q=[&](double U,double V,double D)
        {
            FVertex P{{float(X+D),float(Y+W*U),float(Z+H*V)},{},{},{}};
            Vintage::FinishVertex(P,F);
            return P;
        };
        Vintage::Grid(M,16,4,[&](double U,double V){return Q(U*2.-1.,V*2.-1.,Face);});
        for (int J=0;J<4;++J)
            Vintage::Grid(M,J%2 ? 4 : 16,1,[&](double U,double V)
            {
                const double T=2.*U-1.;
                return Q(J==0 ? T : J==1 ? 1. : J==2 ? -T : -1.,
                         J==0 ? -1. : J==1 ? T : J==2 ? 1. : -T,std::lerp(Depth,Face,V));
            });
    };
    Slab(0.,42.56,27.,6.28,-3.8,.11,Rubber);
    Slab(0.,36.72,26.83,.34,-.31,.24,Graphite);
    for (int S:{-1,1})
        Slab(S*24.1,42.56,.31,.31,.1,.36,Silver);
}

inline bool Marker(const FRefinedSection& Body,FRefinedSection& Trim,int S,bool Sedan)
{
    const double X=Sedan ? 101.6 : 100.3,Z=Sedan ? 64.3 : 64.6;
    const FactoryDetails::Patch Skin(Body,S,X,Z);
    FactoryDetails::Detail D{Trim,Skin,S,X,Z};
    D.Stamp(0.,0.,5.3,32,{{3.12,1.83,-.34,Rubber},{3.06,1.79,.24,Rubber},
        {2.83,1.54,.43,Orange},{2.61,1.32,.93,Amber}});
    Vintage::Grid(Trim,26,8,[&](double U,double V)
    {
        const double K=std::cos(26.*std::numbers::pi*U);
        return D.Vertex(4.96*(U-.5),2.36*(V-.5),.945+.057*K,K>0 ? Amber : Orange);
    },S>0);
    return D.Valid;
}

inline void Apron(int Id,FRefinedSection& M)
{
    const double X=Id==13 ? -154.1 : -152.6;
    for (int S:{-1,1})
    {
        auto PointAt=[&](double U,double V,double Depth,Finish F)
        {
            const double H=V*22.+7.85;
            const double Bend=1.55*(1.-V)*(1.-V)+.31*U*U;
            FVertex P{{float(X-Bend+Depth),float(S*(70.+10.9*U)),float(H)},{},{},{}};
            Vintage::FinishVertex(P,F);
            return P;
        };
        for (int Side:{-1,1})
        {
            Vintage::Grid(M,12,10,[&](double U,double V)
            {
                return PointAt(U*2.-1.,V,.29*Side,Rubber);
            },S!=Side);
            Vintage::Grid(M,1,10,[&](double U,double V)
            {
                return PointAt(Side,V,(U-.5)*.58,Rubber);
            },S==Side);
            Vintage::Grid(M,12,1,[&](double U,double V)
            {
                return PointAt(U*2.-1.,(Side+1)*.5,(V-.5)*.58,Rubber);
            },S==Side);
        }
        for (int Row=0;Row<3;++Row)
            Vintage::Grid(M,10,4,[&](double U,double V)
            {
                const double D=.31+.082*std::sin(V*std::numbers::pi);
                return PointAt(1.72*U-.86,.08+.052*Row+.024*V,-D,ABSBlack);
            },S>0);
    }
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id!=2 && Id!=12 && Id!=13) return true;
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    auto Find=[&](unsigned Material)->FRefinedSection*
    {
        for (std::size_t K=0;K<Parts.size();++K)
            if (Parts[K].Material==Material) return &Storage[K];
        return nullptr;
    };
    const bool All=Panel==-1,Sedan=Id==13;
    auto* M=Find(1);
    auto* Body=Find(Sedan ? 21 : 19);
    auto* Lens=Find(5);
    auto* Light=Find(3);
    auto* Red=Find(4);
    auto* Plate=Find(18);
    if (!M && Panel!=4) return false;
    if (All || Panel==0)
    {
        if (!Red || !Lens || !Lamps(*M,*Red,*Lens)) return false;
        Apron(Id,*M);
    }
    if (All || Panel==2)
    {
        if (!Plate) return false;
        Holder(Sedan,*M,*Plate);
    }
    if (All || Panel==14)
    {
        if (!Plate) return false;
        Boot(Id,*M,*Plate);
    }
    if (All || (Panel>=5 && Panel<=7))
    {
        if (Panel!=7 && (!Light || !Lens)) return false;
        if (All)
        {
            Vintage::Remove(*M,[&](const FVertex& V)
            {
                const auto [X,Y,Z]=Point(V);
                return X>(Sedan ? 203. : 188.) && std::abs(Y)<73. &&
                    Z>(Sedan ? 52. : 49.3) && Z<(Sedan ? 68. : 65.5) &&
                    !Match(V,.35,0.) && !Match(V,.53,.41) && !Match(V,.59,.36);
            });
            Vintage::Remove(*Lens,[](const auto& V){return V.Position[0]>160.f;});
        }
        else
        {
            *M={};
            if (Lens) *Lens={};
        }
        if (Light) *Light={};
        if (All || Panel==7) Nose{Id,*M,1}.Grille();
        if (All || Panel==5) Nose{Id,*M,-1}.Head(*Light,*Lens);
        if (All || Panel==6) Nose{Id,*M, 1}.Head(*Light,*Lens);
    }
    if (All || Panel==8 || Panel==9)
    {
        if (!Body) return false;
        Vintage::Remove(*M,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return X>164. && X<185. && std::abs(Y)>74. && Z>63. && Z<76. &&
                (Match(V,.68,.01) || Match(V,.59,.02) || Match(V,.31,.16) ||
                 Match(V,.3,.17) || Match(V,.2,.11) || Match(V,.19,.12));
        });
        for (int S:{-1,1}) if ((All || Panel==(S<0 ? 8 : 9)) && !Marker(*Body,*M,S,Sedan)) return false;
    }
    if (All || (Panel>=10 && Panel<=13))
        Vintage::Remove(*M,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return X> -83. && X<92. && std::abs(Y)>78. && Z>46. && Z<53. &&
                Match(V,.5,0.) && V.Color[0]==4;
        });
    for (std::size_t K=0;K<Parts.size();++K)
    {
        auto& G=Storage[K];
        if (G.Indices.empty()) return false;
        for (auto& V:G.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (&G==Body && (Panel==2 || Panel==3 ||
                (All && (X>(Sedan ? 210. : 200.) || X<(Sedan ? -210. : -195.)) && Z<50.)))
            {
                V.Color[0]=7; V.Color[1]=9; V.Color[2]=12; V.Color[3]=0;
            }
            if (&G==M && (Panel==3 || (All && X< -153. && Z<56.)) && Match(V,.24,.82))
                Vintage::FinishVertex(V,ABSBlack);
            if (!Vintage::Transform(V,[Id](V3 P){return Form(Id,P);})) return false;
        }
        Parts[K]=G.View(Parts[K].Material);
    }
    if (All || Panel==0)
    {
        for (int S:{-1,1})
        {
            RearLamp Unit;
            if (!Unit.Read(S,*Lens)) return false;
            Unit.Corner(*M,Sedan);
        }
        for (auto& Part:Parts) if (Part.Material==1) Part=M->View(1);
    }
    return true;
}
}
