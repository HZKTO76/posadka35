// Tico SX. Кожухи тюнинга сохраняют заводские полки, концы у арок и номера.
#pragma once
#include "P35Tico.h"

namespace PosadkaBake::TicoApron
{
using namespace Tico;
inline constexpr Surface Satin{1,0x383d40,.36f,.57f},Coal{1,0x010102,.75f,.02f},
    Garnet{1,0xae1809,.19f,.13f},Bronze{1,0xe26e0a,.23f,.22f};

struct Apron : Body
{
    static constexpr double StepY=62.1/36.;
    bool Back,Sport;
    double Top,Width,Base,Low,High;
    Vec N;
    Apron(int Part,int Style):Body(Part),Back(Part==3),Sport(Style==2),
        Top(Back ? 54.4 : 55.66),Width(Back ? 59. : 62.1),Base(Back ? (Sport ? 17.1 : 18.9) : (Sport ? 16.2 : 18.5)),
        Low(Sport ? 20.3 : 22.45),High(Back ? 42. : 36.8),N(Forward*(Back ? -1. : 1.)) {}

    Vec Face(double Y,double Z,double D=0.) const
    {
        const double Q=Y/Width;
        auto P=BumperPoint(Back,Q,Z);
        // Брус выступает над нижним щитком. Выравниваем поле под лампы,
        // оставляя уступ под номером и небольшую отштамповку по углам.
        const double X=Back ? 165.36+.48*Q*Q :
             164.54-2.85*Q*Q-2.31*std::pow(Q,10.);
        P.X=std::lerp(N.X*X,P.X,Smooth(High,Back ? 46. : 42.,Z));
        const double Bead=Smooth(.64,.06,std::abs(Z-43.05))+.76*Smooth(.63,.05,std::abs(Z-50.48));
        P.X+=N.X*(D-.30*Bead-.30*Smooth(45.,47.,Z)*Smooth(51.,49.,Z));
        return P;
    }

    Vec Turn(int S,double T,double Z,double D=0.) const
    {
        const double H=std::max(Z-AZ,0.),R=std::sqrt(Opening*Opening-H*H);
        const double X=Back ? RH-R : FH+R;
        const auto A=Face(S*Width,Z,D),B=FlankPoint(S,X,Z,Back ? .36 : .19);
        const auto Tangent=(A-Face(S*Width*.999,Z,D)).Unit();
        const auto C=A+Tangent*(Back ? 5.89 : 7.08);
        const double Rise=.82*Smooth(41.,44.,Z)*Smooth(52.,49.8,Z);
        const auto E=B+N*(Back ? .76*(B.X-A.X) : 9.83)+Right*(S*(Rise+.27*D));
        const double U=1.-T;
        return A*(U*U*U)+C*(3.*U*U*T)+E*(3.*U*T*T)+B*(T*T*T);
    }

    void Upper()
    {
        // Дробим последние сечения по углу арки. Так точка под крылом
        // не срезается длинной хордой в верхних сантиметрах проёма.
        const auto Band=[&](Surface Mat,double A,double B,int Rows)
        {
            const auto Z=[&](double V)
                {return AZ+Opening*std::sin(std::lerp(std::asin((A-AZ)/Opening),std::asin((B-AZ)/Opening),V));};
            Grid(Mat,Back ? 96 : 72,Rows,N,[&](double U,double V){return Face(Width*(2.*U-1.),Z(V));});
            for (int S:{-1,1})
                Grid(Mat,18,Rows,Right*S,[&](double U,double V){return Turn(S,U,Z(V));});
        };
        if (!Back) Band(Paint,High,42.,7);
        Band(Paint,42.,43.36,5);
        Band(Sport ? Paint : Seal,43.36,44.,3);
        Band(Sport ? Paint : Graphite,44.,49.66,8);
        Band(Sport ? Graphite : Seal,49.66,50.48,4);
        Band(Paint,50.48,Top,16);

        Grid(Graphite,72,4,Up,[&](double U,double V)
            {return Face(Width*(2.*U-1.),Top)-N*(V*(Back ? 6. : 9.));});
        for (int S:{-1,1})
            Grid(Graphite,18,4,Up,[&](double U,double V)
            {
                const auto Rim=Turn(S,U,Top);
                const auto Inner=Back ?
                    Vec{std::lerp(BumperPoint(true,S,Top).X+6.,Rim.X+1.,U),S*(59.+7.95*U),Top} :
                    Rim-Right*(S*3.4);
                return Rim*(1.-V)+Inner*V;
            });
    }

    // Низ вогнут вокруг трубы с центром Y=-28, Z=17,21.
    double Floor(double Y) const
        {return Back ? std::lerp(Base,22.63,Smooth(7.35,3.5,std::abs(Y+28.))) : Base;}
    double Depth(double Y,double V) const
    {
        if (!Back)
        {
            const double Bulge=Smooth(.06,.28,V)*Smooth(.67,.38,V);
            return (Sport ? 1.92 : .84)*Bulge-.48*Smooth(.17,0.,V)+.24*std::sin(Pi*V);
        }
        const double Centre=Smooth(44.,35.,std::abs(Y));
        const double Inset=Sport ? 2.19*Centre*Smooth(.463,.28,V) : 0.;
        const double Exit=Smooth(7.36,3.,std::abs(Y+28.));
        return -Inset-1.34*Exit*Smooth(.49,.20,V)-.54*Smooth(.8,.14,V)
            +.41*Smooth(.18,.03,std::abs(V-.21))-.32*Smooth(.14,0.,V);
    }
    Vec Lip(double Y,double V,double D=0.) const
    {
        const double Z=std::lerp(Floor(Y),Back ? High : Low,V);
        return Face(Y,Z,Depth(Y,V)+D);
    }

    void Lower()
    {
        const int Rows=Back ? 30 : 14;
        const auto Row=[&](int I,int J,Surface Mat)
        {
            const auto V=[&](double T){return std::lerp(double(I),double(J),T)/Rows;};
            const auto Sheet=[&](Surface F,int L,int R)
            {
                Grid(F,R-L,J-I,N,[&](double U,double T)
                    {return Lip(Width*std::lerp(double(L),double(R),U)/(Back ? 48. : 36.),V(T));});
            };
            if (Sport && Back && J<=13)
            {
                Sheet(Mat,-48,-32);
                Sheet(Graphite,-32,32);
                Sheet(Mat,32,48);
            }
            else Sheet(Mat,Back ? -48 : -36,Back ? 48 : 36);
            for (int S:{-1,1})
                Grid(Mat,18,J-I,Right*S,[&](double U,double T)
                    {return Turn(S,U,std::lerp(Base,Back ? High : Low,V(T)),Depth(Width,V(T)));});
        };
        Row(0,3,Dark);
        Row(3,5,Sport ? Graphite : Satin);
        Row(5,6,Sport ? Satin : Seal);
        Row(6,13,Paint);
        Row(13,Rows,Paint);
        const double Length=Back ? 2.96 : 5.8;
        Grid(Dark,Back ? 96 : 72,4,Up*-1.,[&](double U,double V)
            {return Lip(Width*(2.*U-1.),0.)-N*(Length*V)-Up*(.26*std::sin(Pi*V));});
        for (int S:{-1,1})
        {
            Grid(Seal,18,4,Up*-1.,[&](double U,double V)
            {
                const auto P=Turn(S,U,Base,Depth(Width,0.));
                const auto In=N*((1.-U)*Length)+Right*(S*U*4.52);
                return P-In*V-Up*(.26*std::sin(Pi*V));
            });
            // Подворот до линии ступицы. Над ней штатный локер уже
            // продолжает дугу, к нему подводим лишь узкий наружный кант.
            Grid(Seal,4,9,N*-1.,[&](double U,double V)
                {return Turn(S,1.,std::lerp(Base,AZ,V))-Right*(S*U*4.52);});
            Grid(Seal,2,42,N*-1.,[&](double U,double V)
            {
                const double Z=AZ+Opening*std::sin(V*std::asin((Top-AZ)/Opening));
                return Turn(S,1.,Z)+N*(.48*U)-Right*(S*U*(Back ? .49 : .27));
            });
        }
    }

    // Полярная сетка округлого прямоугольника, от лампы до рамки.
    template<class Sample>
    void Bezel(Surface Mat,double Power,double A,double B,double D,double E,double Arc,Sample At)
    {
        Grid(Mat,48,4,N,[&](double U,double V)
        {
            const double T=2.*Pi*U,Y=std::cos(T),Z=std::sin(T);
            const double R=std::lerp(A,B,V)/std::pow(std::pow(std::abs(Y),Power)+std::pow(std::abs(Z),Power),1./Power);
            return At(Y*R,Z*R,std::lerp(D,E,V)+4.*Arc*V*(1.-V));
        });
    }
    void Optic(int S)
    {
        const double W=Sport ? 3.7 : 6.2,H=Sport ? 3.7 : 3.3;
        const double Y=S*(Sport ? 50.8 : 47.9),Z=Sport ? 28.7 : 30.2;
        const double Depth0=(Sport ? 162.1 : 163.)-Face(Y,Z).X;
        const auto At=[&](double U,double V,double D){return Face(Y+W*U,Z+H*V,Depth0+D);};
        const double Radius=Sport ? 2. : 5.7;
        Bezel(Black,Radius,1.38,1.29,-5.12,-.24,.21,At);
        Bezel(Graphite,Radius,1.23,1.29,.14,-.24,.092,At);
        Bezel(Sport ? Satin : Chrome,Radius,1.076,1.23,.13,.14,.11,At);
        Bezel(Seal,Radius,1.,1.076,.09,.13,-.013,At);
        Bezel(Chrome,Radius,.91,1.,-.28,.09,-.024,At);
        Bezel(Lamp,Radius,.002,.91,0.,-.28,-.025,At);
        Bezel(Lens,Radius,.002,1.,.53,.09,.073,At);
        if (Sport)
        {
            Bezel(Barrel,2.,.68,.71,.187,-.36,.052,At);
            Bezel(Chrome,2.,.60,.68,.208,.187,.035,At);
            Bezel(Lamp,2.,.002,.60,.319,.208,.018,At);
            for (int J:{-1,0,1})
                Grid(Satin,7,4,N,[&](double U,double V)
                    {return Face(Y-S*(4.96+4.24*U),Z+J*2.+.64*(V-.5),-4.74+3.01*std::sin(Pi*V));});
        }
        else
        {
            for (int I=-9;I<=9;++I)
                Grid(White,3,10,N,[&](double U,double V)
                {
                    const double Y0=.09*I+.02*(U-.5),Z0=1.56*V-.78;
                    const double R=std::pow(std::pow(std::abs(Y0),Radius)+std::pow(std::abs(Z0),Radius),1./Radius)/.91;
                    return At(Y0,Z0,-.28*R-.1*R*(1.-R)+.089*std::sin(Pi*U)-.036);
                });
        }
        // Оранжевые призмы по наружному краю бампера SX.
        const auto TurnLight=[&](double U,double V,double D)
            {return Face(S*(59.+1.61*U),30.6+3.07*V,D);};
        Bezel(Black,5.,1.,1.25,.35,-.18,.16,TurnLight);
        Bezel(Apricot,5.,.003,1.,.43,.35,.045,TurnLight);
        for (int I=-3;I<=3;++I)
            Grid(Bronze,6,3,N,[&](double U,double V)
                {return TurnLight(1.49*(U-.5),I*.225+.14*(V-.5),.32+.13*std::sin(Pi*V));});
        Bezel(Lens,5.,.003,1.,.79,.35,.10,TurnLight);
    }

    // Канал вырезан в основном листе. Восемь граней формируют два
    // прямых пояса, два скоса и четыре короткие угловые фаски.
    void Channel(int S)
    {
        const double Limit=(Sport ? 24 : 21)*StepY;
        const double Start=S ? (S<0 ? -33.*StepY : Limit) : -Limit;
        const double End=S ? (S>0 ? 33.*StepY : -Limit) : Limit;
        const double Centre=(Start+End)*.5;
        const double Z= S ? (Sport ? 28.62 : 29.61) : .5*(High+Low);
        const double W=(End-Start)*.5-(S ? .66 : .97),H=S ? (Sport ? 7.07 : 6.15) : (High-Low)*.5-.78;
        const double Flare=S ? 0. : Sport ? -3.33 : 2.38;
        struct Section {double Edge,D;};
        constexpr Section Steps[]={{0.,.0},{.16,.22},{.32,.29},{.49,.21},{.66,.03},
                                   {.74,-.26},{.91,-.69},{1.02,-2.78},{1.08,-3.95},{1.34,-4.18}};
        for (int J=0;J<4;++J)
        {
            const int Count=J%2 ? int(std::lround((End-Start)/StepY)) : 14;
            const auto Path=[&](double U)
            {
                const double T=2.*U-1.;
                return std::pair{J==0 ? 1. : J==1 ? -T : J==2 ? -1. : T,
                                 J==0 ? T : J==1 ? 1. : J==2 ? -T : -1.};
            };
            const auto Rim=[&](double U,Section Row,double K=1.)
            {
                const auto [Y,V]=Path(U);
                const double Corner=Smooth(.86,1.,std::min(std::abs(Y),std::abs(V)));
                const double L=W-Row.Edge-1.13*Corner+Flare*V-std::abs(Flare);
                return Face(Centre+Y*K*L,Z+V*K*(H-Row.Edge-.64*Corner),Row.D);
            };
            Grid(Paint,Count,4,N,[&](double U,double V)
            {
                const auto [Y,T]=Path(U);
                const auto A=Face(std::lerp(Start,End,.5+.5*Y),std::lerp(Low,High,.5+.5*T));
                return A*(1.-V)+Rim(U,Steps[0])*V;
            });
            const auto Band=[&](Surface Mat,int A,int B)
            {
                Grid(Mat,Count,B-A,N,[&](double U,double V)
                    {return Rim(U,Steps[std::lround(std::lerp(double(A),double(B),V))]);});
            };
            Band(Paint,0,3);
            Band(Sport ? Satin : ZincTrim,3,5);
            Band(Graphite,5,7);
            Band(Black,7,9);
            Grid(Coal,Count,6,N,[&](double U,double V){return Rim(U,Steps[9],1.-.998*V);});
        }
    }
    void Grate()
    {
        if (!Sport)
        {
            for (int I=-1;I<=1;++I)
            {
                const double Z=29.62+I*2.81;
                Grid(Graphite,40,7,N,[&](double U,double V)
                {
                    constexpr double Fold[]={-.61,-.37,-.26,-.12,.09,.24,.33,.49};
                    constexpr double D[]={-4.31,-1.04,-.64,-.49,-.49,-.61,-1.21,-4.37};
                    const auto K=std::lround(7.*V);
                    return Face((2.*U-1.)*(32.47+I*1.02),Z+Fold[K],D[K]);
                });
            }
            for (int I=-3;I<=3;++I)
                Grid(Seal,4,9,N,[&](double U,double V)
                    {return Face(I*8.44+.98*(U-.5),24.49+10.15*V,-4.29+1.85*std::sin(Pi*U));});
        }
        else
        {
            // Крупная решётка с шестиугольной ячейкой, поперечные грани
            // лежат в одних узлах с наклонными, без второй сетки позади.
            for (int I=-9;I<=9;++I) for (int J=-3;J<=3;++J)
            {
                const double Y=4.23*I,Z=28.48+3.16*(J+.5*(std::abs(I)%2));
                const auto Edge=[&](int K)
                {
                    const double T=K*Pi/3.;
                    return Vec{0.,Y+2.82*std::cos(T),Z+1.824*std::sin(T)};
                };
                for (int K=0;K<3;++K)
                {
                    auto A=Edge(K),B=Edge(K+1);
                    // Зажимаем торцы в стенки воздуховода.
                    const auto Clip=[&](double L,double H)
                    {
                        if (L>0. && H>0.) return false;
                        if (L>0.) A=A+(B-A)*(L/(L-H));
                        else if (H>0.) B=B+(A-B)*(H/(H-L));
                        return true;
                    };
                    if (!Clip(A.Z-35.1,B.Z-35.1) || !Clip(21.86-A.Z,21.86-B.Z)) continue;
                    for (int S:{-1,1})
                    {
                        const auto Over=[&](Vec P){return S*P.Y-35.84+.446*(P.Z-28.55);};
                        if (!Clip(Over(A),Over(B))) {A=B; break;}
                    }
                    if ((B-A).Dot(B-A)<.028) continue;
                    const auto Axis=(B-A).Cross(N).Unit();
                    Grid(K==1 ? Satin : Graphite,2,4,N,[&](double U,double V)
                    {
                        const auto P=A+(B-A)*(U*1.1-.05)+Axis*(.37*(V-.5));
                        return Face(P.Y,P.Z,-2.91+.96*std::sin(Pi*V));
                    });
                }
            }
        }
    }
    void Nose()
    {
        for (int S:{-1,1})
        {
            Grid(Paint,3,14,N,[&](double U,double V)
                {return Face(S*std::lerp(33.*StepY,Width,U),std::lerp(Low,High,V));});
            Grid(Paint,18,14,Right*S,[&](double U,double V)
                {return Turn(S,U,std::lerp(Low,High,V));});
            Channel(S);
            Optic(S);
        }
        Channel(0);
        Grate();
        Box({165.26,0.,43.2},{2.16,53.76,12.66},Graphite,.78);
        Number(false,167.,43.2);
    }
    void RearLamp(int S)
    {
        const auto At=[&](double U,double V,double D)
        {
            const double Y=S*(37.17+7.18*U-1.09*V);
            const double Z=35.37+3.26*V;
            return Lip(Y,(Z-Floor(Y))/(High-Floor(Y)),D);
        };
        Bezel(Seal,6.,1.,1.18,.46,-.21,.14,At);
        Bezel(Barrel,6.,.923,1.,.36,.46,.017,At);
        Bezel(S>0 ? White : Ruby,6.,.002,.923,.35,.36,.02,At);
        for (int K=-9;K<=9;++K)
            Grid(S>0 ? Ink : Garnet,3,6,N,[&](double U,double V)
                {return At(.089*K+.064*(U-.5),1.41*V-.705,.315+.125*std::sin(Pi*U));});
        Bezel(Lens,6.,.002,1.,.82,.46,.085,At);
        for (int I:{-1,1})
        {
            const auto Screw=[&](double U,double V,double D)
                {return At(I*1.078+.037*U,.081*V,D);};
            Bezel(ZincTrim,2.,.013,1.,.475,-.15,.07,Screw);
        }
    }
    void Tail()
    {
        Box({-165.16,0.,35.56},{1.48,54.24,12.94},Black,.41);
        Number(true,-166.96,35.56);
        for (int S:{-1,1})
        {
            RearLamp(S);
            // Штатные брызговики за кромкой арки.
            Box({RH-Opening-1.4,60.*S,20.8},{1.37,12.82,13.66},Graphite,.61);
            for (double Offset:{-4.65,4.65})
                Rod({RH-Opening-2.1,60.*S+Offset,19.2},{RH-Opening-2.28,60.*S+Offset,19.2},.33,ZincTrim,8);
            if (!Sport) continue;
            for (double R:{6.24,17.62})
                Grid(Graphite,8,15,N,[&](double U,double V)
                {
                    constexpr double Axis[]={-.58,-.56,-.52,-.36,0.,.36,.52,.56,.58};
                    constexpr double D[]={-.72,.37,1.52,2.28,2.57,2.28,1.52,.37,-.72};
                    const auto K=std::lround(8.*U);
                    const double Y=S*(R+.87*V+Axis[K]);
                    auto P=Lip(Y,.40-.371*V,std::lerp(-.72+.07*D[K],D[K],Smooth(.035,.81,V)));
                    P.Z-=1.17*V*V;
                    return P;
                });
        }
    }
};
inline bool Apply(int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if ((Panel!=2 && Panel!=3) || Style<0 || Style>2 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    if (!Style) return true;
    Apron Kit(Panel,Style);
    Kit.Upper();
    Kit.Lower();
    if (Panel==2) Kit.Nose();
    else Kit.Tail();
    if (!Kit.Valid) return false;
    for (auto& G:Kit.Out)
        for (auto& V:G.Vertices)
            if (V.Position[0]>110.f && V.Position[2]>54.f && !Vintage::Transform(V,Tico::Slope)) return false;
    Parts.clear();
    Storage.clear();
    for (unsigned M:{17,1,3,5,18})
    {
        if (Kit.Out[M].Indices.empty()) continue;
        Storage.push_back(std::move(Kit.Out[M]));
        Parts.push_back(Storage.back().View(M));
    }
    return true;
}
}
