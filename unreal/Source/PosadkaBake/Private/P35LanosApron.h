// Daewoo Lanos T100. Сменные облицовки на штатных отбортовках.
// Центральный и боковые воздуховоды имеют общие ряды с наружным листом.
#pragma once
#include "P35Lanos.h"

namespace PosadkaBake::LanosApron
{
using namespace Niva;
inline constexpr Surface RedEdge{1,0x9a0603,.31f,.24f},Graphite{1,0x22282c,.39f,.53f},
    Glint{1,0x42494e,.32f,.49f},Void{1,0x010102,.81f,.01f},Prism{1,0xce1910,.19f,.08f};

struct Kit : Lanos::Shell
{
    bool Back,Sport;
    double Width,Top,Split,Base;
    Vec Normal;
    Kit(int Part,int Style):Shell(Part),Back(Part==3),Sport(Style==2),Width(Back ? 70. : 68.),
        Top(UpperLip(Back)),Split(Back ? 39. : 36.5),Base(Back ? (Sport ? 19.6 : 22.6) : (Sport ? 16.2 : 18.2)),
        Normal(Forward*(Back ? -1. : 1.)) {}

    // Профиль верхнего пояса и уступ под защитную полосу.
    double Reach(double Z) const
    {
        const double H=Z-Split;
        double X=5.4-4.32*Smooth(Top-8.,Top,Z);
        if (!Sport) X+=.35*Smooth(1.5,2.3,H)*Smooth(6.2,5.35,H)-.18*Smooth(.68,.08,std::abs(H-1.1));
        else X-=.23*Smooth(.72,.05,std::abs(H-2.35));
        if (!Back) X-=.75*Smooth(24.,19.,Z);
        return X;
    }
    Vec Face(double Y,double Z,double D=0.) const
    {
        const double Q=Y/Width;
        return Normal*(Lanos::End+Reach(Z)-(Back ? 8. : 17.)*Q*Q+D)+Right*Y+Up*Z;
    }
    double Floor(double Y) const
    {
        // Стальная труба радиуса 22,7 мм выходит слева под нижней полкой.
        const double Cut=Back ? Smooth(7.6,3.65,std::abs(Y+36.)) : 0.;
        return std::lerp(Base,24.43,Cut);
    }
    Vec Cheek(int S,double U,double Z,double D=0.) const
    {
        const auto At=Corner(Back,S,U,Z);
        const auto Delta=Face(S*Width,Z)-Skirt(Back,S,Z);
        return At+Delta*Smooth(.85,0.,U)+(Normal*(1.-U)+Right*(U*S))*(D*Smooth(.96,.26,U));
    }
    template<class Sample>
    void Wrap(Surface Mat,int Rows,Sample Row)
    {
        Grid(Mat,int(Width),Rows,Normal,[&](double U,double T)
        {
            const double Y=Width*(2.*U-1.);
            const auto [Z,D]=Row(Y,T);
            return Face(Y,Z,D);
        });
        for (int S:{-1,1})
            Grid(Mat,22,Rows,Right*S,[&](double U,double T)
            {
                const auto [Z,D]=Row(S*Width,T);
                return Cheek(S,U,Z,D);
            });
    }
    struct Fold {double Z,D;};
    void UpperBand()
    {
        const auto Band=[&](Surface Mat,double A,double B,int N)
        {
            Wrap(Mat,N,[&](double,double T){return Fold{Split+std::lerp(A,B,T),0.};});
        };
        if (Sport) Band(Paint,0.,Top-Split,36);
        else
        {
            Band(Paint,0.,1.79,6);
            Band(Seal,1.79,2.36,3);
            Band(Black,2.36,5.22,5);
            Band(Seal,5.22,5.87,3);
            Band(Paint,5.87,Top-Split,17);
        }
        // Общая кромка с маской, наружным крылом и нижней частью двери багажника.
        for (bool Upper:{true,false})
        {
            const auto Mat=Upper ? Paint : Dark;
            const auto N=Upper ? Up : Up*-1.;
            const auto Height=[&](double V){return Up*((Upper ? .24 : -.34)*std::sin(Pi*V));};
            const double Length=Upper ? 1.66 : 5.6;
            Grid(Mat,int(Width),4,N,[&](double U,double V)
            {
                const double Y=Width*(2.*U-1.);
                const auto P=!Upper && Back ? Valance(Y,0.) : Face(Y,Upper ? Top : Base);
                return P-Normal*(Length*V)+Height(V);
            });
            for (int S:{-1,1})
                Grid(Mat,22,4,N,[&](double U,double V)
                {
                    const double Z=Upper ? Top : Base;
                    const double Lip=Length+(Upper && Back ? 1.52*std::sin(Pi*U) : 0.);
                    const auto P=!Upper && Back ? RearCheek(S,U,0.) : Cheek(S,U,Z);
                    return P-(Normal*(1.-U)+Right*(S*U))*(Lip*V)+Height(V);
                });
        }
        for (int S:{-1,1})
            Grid(Barrel,Back ? 3 : 1,34,Normal*-1.,[&](double U,double V)
            {
                const double Z=std::lerp(Base,Top,V);
                const double Depth=Back ? 11. : FrontReturn(Z,Base);
                return Cheek(S,1.,Z)-Right*(Depth*S*U);
            });
    }
    double Chin() const {return Sport ? 19.9 : 21.1;}
    void Spoiler()
    {
        const double H=Chin()-Base;
        const auto Segment=[&](Surface Mat,Fold A,Fold B)
        {
            Wrap(Mat,1,[&](double,double T)
                {return Fold{Base+H*std::lerp(A.Z,B.Z,T),std::lerp(A.D,B.D,T)};});
        };
        const double Edge=Sport ? 1.68 : .94;
        const Fold Line[]={{0.,0.},{.06,.65*Edge},{.15,.91*Edge},{.25,Edge},{.36,Edge},{.46,.84*Edge},
            {.51,.29*Edge},{.61,.34*Edge},{.73,.42*Edge},{.88,.31*Edge},{1.,0.}};
        for (int I=0;I<10;++I)
            Segment(I<3 ? Black : I==3 && Sport ? RedEdge : I<=5 ? Dark : Paint,Line[I],Line[I+1]);
    }

    struct Port
    {
        double Left,RightEdge,Centre,Height,W,H,Taper,Power;
        double Extent(double V) const
        {
            return W*(1.+V*Taper)*std::pow(std::max(0.,1.-std::pow(std::abs(V),Power)),1./Power);
        }
    };
    Port Opening(int S) const
    {
        const double Limit=Sport ? 44. : 40.;
        if (!S) return {-Limit,Limit,0.,Sport ? 28.04 : 28.41,Sport ? 39.2 : 34.65,
                        Sport ? 7.14 : 6.09,Sport ? -.069 : .069,7.};
        return {S<0 ? -Width : Limit,S<0 ? -Limit : Width,S*(Sport ? 56. : 52.8),
            Sport ? 28.4 : 28.8,Sport ? 10.51 : 11.32,Sport ? 6.67 : 6.01,-.037,3.43};
    }
    void Duct(int S)
    {
        const auto P=Opening(S);
        const int Across=int(std::lround((P.RightEdge-P.Left)*.5));
        // Периметр от прямоугольной разбивки листа переходит к скруглённому
        // проёму. Между глянцевой кромкой и задником лежит глубокий раструб.
        struct Step {double Scale,Depth;};
        constexpr Step Curve[]={{1.076,0.},{1.049,.22},{1.023,.31},{1.,.26},{.978,.03},
            {.964,-.42},{.95,-1.71},{.938,-3.65},{.926,-5.58},{.891,-5.9}};
        for (int Side=0;Side<4;++Side)
        {
            const int Count=Side%2 ? Across : 16;
            const auto Path=[&](double U)
            {
                const double Q=2.*U-1.;
                double Y=Side==0 ? 1. : Side==1 ? -Q : Side==2 ? -1. : Q;
                double Z=Side==0 ? Q : Side==1 ? 1. : Side==2 ? -Q : -1.;
                return std::pair{Y,Z};
            };
            const auto Rim=[&](double U,Step R)
            {
                const auto [Y,Z]=Path(U);
                const double K=std::pow(std::pow(std::abs(Y),P.Power)+std::pow(std::abs(Z),P.Power),-1./P.Power);
                return Face(P.Centre+K*Y*P.W*R.Scale*(1.+P.Taper*K*Z),P.Height+K*Z*P.H*R.Scale,R.Depth);
            };
            Grid(Paint,Count,4,Forward,[&](double U,double V)
            {
                const auto [Y,Z]=Path(U);
                const auto B=Face(std::lerp(P.Left,P.RightEdge,.5*(Y+1.)),std::lerp(Chin(),Split,.5*(Z+1.)));
                const auto A=Rim(U,Curve[0]);
                return B*(1.-V)+A*V;
            });
            const auto Run=[&](Surface Mat,int A,int B)
            {
                Grid(Mat,Count,B-A,Forward,[&](double U,double V)
                    {return Rim(U,Curve[std::lround(std::lerp(double(A),double(B),V))]);});
            };
            Run(Paint,0,3);
            Run(Sport ? Graphite : Chrome,3,5);
            Run(Seal,5,7);
            Run(Dark,7,9);
            Grid(Void,Count,5,Forward,[&](double U,double V)
                {return Rim(U,{std::lerp(.891,.001,V),-5.9});});
        }
    }
    void Slats()
    {
        const auto P=Opening(0);
        for (int I=-2;I<=2;++I)
        {
            const double V=.328*I,Z=P.Height+V*P.H;
            const double E=.967*P.Extent(V/.94);
            const auto Edge=[&](double U,double T)
            {
                constexpr Fold Blade[]={{-.48,-5.92},{-.38,-2.04},{-.25,-1.16},{-.04,-.95},
                    {.123,-1.02},{.29,-1.21},{.36,-2.21},{.31,-5.94}};
                const auto Row=Blade[std::lround(T*7.)];
                return Face((2.*U-1.)*E,Z+Row.Z,Row.D);
            };
            Grid(Black,40,7,Forward,Edge);
            Grid(Glint,40,2,Forward,[&](double U,double T)
                {return Face((2.*U-1.)*E,Z+.09+.16*T,-.999-.18*T+.04*std::sin(Pi*T));});
        }
        for (int I=-3;I<=3;++I)
        {
            const double Y=I*8.47;
            Grid(Seal,4,12,Forward,[&](double U,double T)
                {return Face(Y+.56*(U-.5),P.Height+(2.*T-1.)*5.97,-5.96+1.43*std::sin(Pi*U));});
        }
    }
    void Diamonds()
    {
        const auto P=Opening(0);
        // Наклонные рёбра обрезаются по самой кривой горловины. Два
        // направления смещены по глубине на толщину перемычки.
        for (int S:{-1,1}) for (int K=-8;K<=8;++K)
        {
            const auto Y=[&](double T){return K*6.1+S*(3.05/2.10)*P.H*T;};
            const auto Inside=[&](double T){return std::abs(Y(T))<.962*P.Extent(T/.962);};
            double A=1.,B=-1.;
            for (int J=-96;J<=96;++J)
            {
                const double V=J*.01;
                if (Inside(V)) {A=std::min(A,V); B=std::max(B,V);}
            }
            if (B-A<.02) continue;
            const int Steps=std::max(3,int(std::ceil((B-A)*8.)));
            for (int K0:{0,1})
                Grid(K0 ? Graphite : Glint,Steps,2,Forward,[&](double U,double V)
                {
                    const double T=std::lerp(A-.018,B+.018,U),D=K0+V-1.;
                    return Face(Y(T)+D*.422,T*P.H+P.Height,-2.01+.136*S-.62*std::abs(D));
                });
        }
    }
    void Fog(int S)
    {
        const auto P=Opening(S);
        const double W=Sport ? 3.85 : 6.30,H=Sport ? 3.85 : 3.75;
        const double Depth=(Sport ? 190.70 : 192.50)-Face(P.Centre,P.Height).X;
        const auto At=[&](double U,double V,double D)
            {return Face(P.Centre+W*U,P.Height+H*V,Depth+D);};
        // Корпус опирается на дно ниши. Стекло, ободок, рифлёный
        // отражатель и светящаяся область относятся к разным материалам.
        Ring(Seal,Forward,1.354,1.31,-6.55,-.27,At,.36);
        Ring(Black,Forward,1.25,1.31,.17,-.27,At,.11);
        Ring(Sport ? Glint : Chrome,Forward,1.063,1.25,.19,.17,At,.17);
        Ring(Dark,Forward,1.009,1.063,.084,.19,At);
        Ring(Chrome,Forward,.951,1.009,-.37,.084,At);
        Ring(Lamp,Forward,.002,.956,0.,-.35,At,-.033);
        Ring(Lens,Forward,.002,1.009,.54,.084,At,.054);
        if (!Sport)
        {
            Ring(White,Forward,.003,.28,.094,.052,At);
            Ring(Chrome,Forward,.28,.295,.052,-.17,At);
            for (int I=-10;I<=10;++I)
            {
                const double Q=.088*I,T=std::sqrt(.888-Q*Q);
                Grid(White,3,12,Forward,[&](double U,double V)
                {
                    const double Z=T*(2.*V-1.);
                    const double R=std::hypot(Q,Z)/.956;
                    return At(Q+.019*(U-.5),Z,.066*std::sin(Pi*U)-.025-.35*R-.132*R*(1.-R));
                });
            }
        }
        else
        {
            Ring(Black,Forward,.676,.694,.15,-.34,At);
            Ring(Chrome,Forward,.58,.676,.185,.15,At,.044);
            Ring(Lamp,Forward,.002,.58,.286,.185,At,.028);
        }
        for (int I:{-1,1})
        {
            const double R=Sport ? 5.97 : 8.66;
            for (int J=-1;J<=1;++J)
                Grid(Graphite,6,4,Forward,[&](double U,double V)
                {
                    const double Y=P.Centre+I*std::lerp(R,P.W*.955,U);
                    return Face(Y,P.Height+1.68*J+.58*(V-.5),-6.03+3.75*std::sin(Pi*V));
                });
        }
    }
    void FrontShell()
    {
        const double H=Chin();
        for (int S:{-1,1})
            Grid(Paint,22,16,Right*S,[&](double U,double T)
                {return Cheek(S,U,std::lerp(H,Split,T));});
        Spoiler();
        for (int S:{0,-1,1}) Duct(S);
        if (Sport) Diamonds();
        else Slats();
        for (int S:{-1,1}) Fog(S);
        Box({199.6,0.,42.6},{5.53,53.3,12.2},Black,.37);
        Number(false,203.7,42.6);
    }

    Vec Valance(double Y,double U,double Depth=0.) const
    {
        const double Z=std::lerp(Floor(Y),Split,U);
        const double T=Smooth(34.8,21.,Z);
        const double Inner=Smooth(52.,42.5,std::abs(Y));
        double Offset=-3.7*T+.21*std::sin(Pi*U);
        if (Sport)
            Offset+=1.04*T-2.68*Inner*Smooth(.66,.41,U)+.98*Smooth(.19,.03,U);
        else Offset+=.58*Smooth(.24,.04,U);
        Offset+=.41*Smooth(.21,.04,std::abs(U-.148))-.54*Smooth(.074,0.,U);
        return Face(Y,Z,Offset+Depth);
    }
    Vec RearCheek(int S,double U,double V) const
    {
        const auto Edge=Valance(S*Width,V);
        const auto Delta=Edge-Face(S*Width,Edge.Z);
        return Cheek(S,U,Edge.Z)+Delta*Smooth(.86,0.,U);
    }
    void Reflector(int S)
    {
        const double Q=Sport ? 57. : 54.8;
        const auto At=[&](double U,double V,double D)
        {
            const auto Curve=[](double X){return X*(1.24-.24*X*X);};
            const double Y=S*(Q+8.21*Curve(U));
            const double Z=34.5+1.48*Curve(V)+.62*U;
            return Valance(Y,(Z-Base)/(Split-Base),D);
        };
        Ring(Seal,Normal,1.,1.16,.46,-.036,At,.09);
        Ring(Black,Normal,.929,1.,.51,.46,At,.078);
        Ring(Red,Normal,.003,.93,.77,.51,At,.056);
        for (int I=-11;I<=11;++I)
        {
            const double U=.0739*I,T=std::sqrt(.79-U*U);
            Grid(Prism,2,8,Normal,[&](double V,double X)
            {
                const double J=U+.043*(V-.5),K=T*(2.*X-1.),R=std::hypot(J,K)/.93;
                const double D=std::lerp(.77,.51,R)+.224*R*(1.-R)+.046*std::sin(Pi*V)-.015;
                return At(J,K,D);
            });
        }
    }
    void Strake(int I)
    {
        // Плавный выход пера из вертикальной стенки диффузора.
        const auto Rib=[&](double T,double V)
        {
            constexpr double W[]={-.68,-.67,-.58,-.39,0.,.39,.58,.67,.68};
            constexpr double D[]={-.76,.35,1.86,2.63,2.73,2.63,1.86,.35,-.76};
            const auto J=std::lround(T*8.);
            const double Y=I*(11.34+.95*V)+W[J];
            auto P=Valance(Y,.545-.50*V,std::lerp(-.87+.04*D[J],D[J],Smooth(.05,.68,V)));
            P.Z-=1.67*V*V;
            return P;
        };
        Grid(Graphite,8,15,Normal,Rib);
        Grid(Dark,8,3,Up*-1.,[&](double T,double V)
            {return Rib(T,1.)+Forward*(4.9*V)+Up*(2.1*V);});
    }
    void TailShell()
    {
        const int Lower=Sport ? 4 : 3;
        const auto Pad=Sport ? Dark : Black;
        const auto Edge=Sport ? RedEdge : Chrome;
        const auto Row=[&](double U,double T)
        {
            const double Y=Width*(2.*U-1.);
            return Valance(Y,T);
        };
        for (int S:{-1,1})
        {
            const auto Band=[&](Surface Mat,int A,int B)
            {
                Grid(Mat,22,B-A,Right*S,[&](double U,double V)
                    {return RearCheek(S,U,std::lerp(double(A),double(B),V)/26.);});
            };
            Band(Pad,0,Lower);
            Band(Edge,Lower,Lower+1);
            Band(Paint,Lower+1,26);
            Reflector(S);
        }
        const auto Patch=[&](Surface Mat,int L,int R,int A,int B)
        {
            Grid(Mat,R-L,B-A,Normal,[&](double U,double T)
                {return Row(.5+std::lerp(double(L),double(R),U)/140.,std::lerp(double(A),double(B),T)/26.);});
        };
        if (Sport)
        {
            Patch(Graphite,-46,46,0,14);
            for (int S:{-1,1})
            {
                const int Left=S>0 ? 46 : -70;
                Patch(Pad,Left,Left+24,0,Lower);
                Patch(Edge,Left,Left+24,Lower,Lower+1);
                Patch(Paint,Left,Left+24,Lower+1,14);
            }
            Patch(Paint,-70,70,14,26);
            for (int I=-2;I<=2;++I) Strake(I);
        }
        else
        {
            Patch(Pad,-70,70,0,Lower);
            Patch(Edge,-70,70,Lower,Lower+1);
            Patch(Paint,-70,70,Lower+1,26);
        }
    }
};
inline bool Apply(int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if ((Panel!=2 && Panel!=3) || Style<1 || Style>2 || Parts.size()!=Storage.size() || Parts.empty()) return false;
    Kit Build(Panel,Style);
    Build.UpperBand();
    if (Panel==2) Build.FrontShell();
    else Build.TailShell();
    if (!Build.Valid) return false;
    Parts.clear();
    Storage.clear();
    for (unsigned M:{17,1,3,5,18})
    {
        if (Build.Out[M].Indices.empty()) continue;
        Storage.push_back(std::move(Build.Out[M]));
        Parts.push_back(Storage.back().View(M));
    }
    return true;
}
}
