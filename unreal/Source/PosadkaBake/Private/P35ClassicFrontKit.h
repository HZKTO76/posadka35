// Сменные детали передка 2105 и 2107. Посадки в см, как в ClassicSedans.
// Номер с кронштейном остаётся на силовой панели кузова, в том числе
// после отрыва бампера. Стёкла и излучатели снимаются вместе с блоком.
#pragma once
#include "P35ClassicSedans.h"

namespace PosadkaBake::ClassicFrontKit
{
using namespace Coachwork::FrontTrim;
using ClassicSedans::Mask;
using ClassicSedans::Screw;
using ClassicSedans::Polymer;
using ClassicSedans::Plastic;
using ClassicSedans::Graphite;
using ClassicSedans::Rim;
using ClassicSedans::Foil;
using ClassicSedans::Honey;
using ClassicSedans::HardwareNormals;
using Troyka::Case;
using Troyka::Metal;
using Vintage::Black;
using Vintage::Glint;
using Vintage::Nickel;
using Vintage::Grid;
using Coachwork::Step;
using Coachwork::V3;
constexpr double Tau=2.*std::numbers::pi;
constexpr Finish Wire{0x22282c,.39f,.53f},Carmine{0x9a0603,.31f,.24f},
    Gunmetal{0x11161b,.29f,.55f},Gold{0xff8c12,.17f,.32f},Mirror{0xe7ebf0,.14f,.78f},
    Projector{0x3d525f,0.f,0.f},EnamelBlue{0x031225,.19f,.25f};

inline FVertex Skin(V3 P)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(.5+P.Y/174.),float((P.Z-15.)/38.)},{255,255,255,255}};
}

// Ромбическая просечка. Надрезы оканчиваются на стенках окна, обе
// системы перемычек имеют разную глубину и сходятся по высоте ребра.
template<class Surface>
inline void Lattice(FRefinedSection& M,Surface At,double Y,double Z,double W,double H,double D,double Pitch)
{
    constexpr double Slope=.69;
    const int Count=int((H+W*Slope)/Pitch);
    for (int Sign:{-1,1}) for (int I=-Count;I<=Count;++I)
    {
        const double B=I*Pitch,L=std::max(-W,(-H-B)/Slope),R=std::min(W,(H-B)/Slope);
        if (R-L<.09) continue;
        Grid(M,std::max(2,int(std::ceil((R-L)/2.5))),2,[&](double U,double V)
        {
            const double A=std::lerp(L,R,U);
            return At(Y+Sign*A,Z+B+Slope*A+.132*(V-.5),D+(Sign>0 ? .108 : 0.)+
                (V==.5 ? .105 : 0.),V==.5 ? Wire : Graphite);
        },Sign<0);
    }
}

// Замкнутый контур со скруглёнными углами. Борта вдоль X профилируются
// тем же способом, что и наружная кромка отверстия.
struct Outline
{
    double Y,Z,W,H,R;
    V3 At(double U,double Inset) const
    {
        const double F=4.*U;
        const int K=std::min(3,int(F));
        const double T=F-K;
        const double Angle=(K-1+std::max(0.,(T-.75)*4.))*.25*Tau;
        const double A=W-R,B=H-R,Q=std::min(1.,T/.75);
        const double Xs[]={-A,A,A,-A,-A},Zs[]={-B,-B,B,B,-B};
        return {0.,Y+std::lerp(Xs[K],Xs[K+1],Q)+(R-Inset)*std::cos(Angle),
            Z+std::lerp(Zs[K],Zs[K+1],Q)+(R-Inset)*std::sin(Angle)};
    }
};

inline void Grille(FRefinedSection& M,bool Seven,bool Sport)
{
    const Mask At{Seven};
    const double Z=Seven ? 68.3 : 67.1,H=Seven ? 13.31 : 9.05,W=37.5;
    const double D=Seven ? 3.13 : 1.13;
    const Finish Edge=Sport ? Gunmetal : Glint;
    const Outline Surround{0.,Z,W,H,Seven ? 2.26 : 1.93};
    struct Lip {double W,X; Finish F;};
    const Lip Profile[]={{.26,-5.32,Rubber},{0.,-.71,Polymer},{.06,-.19,Graphite},
        {.24,.02,Edge},{.43,.16,Edge},{.69,.18,Edge},{.84,.11,Sport ? Plastic : Nickel},
        {.97,.05,Sport ? Carmine : Glint},{1.17,.034,Sport ? Carmine : Rim},
        {1.32,-.085,Sport ? Carmine : Aluminium},{1.49,-.48,Graphite},{1.71,-3.8,Black}};
    Grid(M,160,int(std::size(Profile))-1,[&](double U,double V)
    {
        const auto L=Profile[std::lround(V*(std::size(Profile)-1))];
        const auto P=Surround.At(U,L.W);
        return At(P.Y,P.Z,D+L.X,L.F);
    });
    Grid(M,48,10,[&](double U,double V)
        {return At((2.*U-1.)*(W-1.42),Z+(2.*V-1.)*(H-1.42),D-3.65,Black);});
    for (int S:{-1,1}) for (int K:{-1,1})
        Screw(M,At,S*(W-.79),Z+K*(H-2.92),D+.227,1);
    if (Sport)
    {
        Lattice(M,At,0.,Z,W-1.53,H-1.53,D-1.66,2.14);
        for (int J=-2;J<=2;++J)
            Grid(M,4,10,[&](double U,double V)
            {
                return At(13.65*J+.58*(U-.5),Z+(2.*V-1.)*(H-1.52),
                          D-2.24-4.*(U-.5)*(U-.5),Graphite);
            });
        return;
    }

    for (int I=-3;I<=3;++I)
        Grid(M,4,12,[&](double U,double V)
            {return At(10.91*I+.54*(U-.5),Z+(2.*V-1.)*(H-1.48),D-1.25-7.*(U-.5)*(U-.5),Polymer);});
    const int Count=Seven ? 7 : 5;
    for (int J=0;J<Count;++J)
        Grid(M,48,7,[&](double U,double V)
        {
            constexpr double X[]={-2.89,-1.4,-.53,-.33,-.26,-.34,-.59,-2.91};
            const auto K=std::lround(7.*V);
            return At((2.*U-1.)*(W-1.49),Z+(2.*(J+.5)/Count-1.)*(H-1.42)+(V-.5)*.85,
                D+X[K],K==4 ? Glint : K==3 || K==5 ? Rim : K==2 || K==6 ? Nickel : Black);
        });
    const double E=Seven ? 1.15 : .89;
    Case(M,At,0.,Z,E*2.58,E*3.44,.6,D-.89,D+.45,Nickel,Glint,1);
    Case(M,At,0.,Z,E*2.26,E*3.17,.45,D+.39,D+.62,Aluminium,Seven ? EnamelBlue : Vintage::Ruby,1);
    Grid(M,5,20,[&](double U,double V)
    {
        const double T=V*2.-1.;
        return At(E*(1.03*std::sin(3.1*T)+.44*(U-.5)),Z+2.14*T*E,D+.77+.08*std::sin(U*Tau*.5),Glint);
    });
    Grid(M,18,4,[&](double U,double V)
    {
        const double T=U*2.-1.;
        return At(E*1.76*T,Z+E*(-2.11+.81*T*T+.38*V),D+.88,Chrome);
    });
}

struct LightUnit
{
    Mask At;
    FRefinedSection& M;
    FRefinedSection& Lamp;
    FRefinedSection& Glass;
    int S;
    bool Sport;
    static constexpr double Height=66.9;
    FVertex Window(double Y,double Z,double D,double U,double V,Finish F) const
    {
        auto P=At(S*Y,Z,D,F);
        P.UV[0]=float(S>0 ? U : 1.-U);
        P.UV[1]=float(1.-V);
        return P;
    }
    void Turn() const
    {
        // Прозрачная внешняя призма и отражатель, отдельная оранжевая
        // колба с патроном. На рассеиватель не переносим цвет лампы.
        constexpr double Y=66.49;
        Grid(M,20,26,[&](double U,double V)
        {
            const double A=2.*U-1.,B=2.*V-1.,R=std::max(0.,1.-A*A-B*B);
            const double Facet=std::cos(10.*Tau*U)*std::cos(13.*Tau*V);
            return At(S*(Y+3.1*A),Height+7.79*B,1.51-2.5*R+.124*Facet,
                Sport && R<.27 ? Gunmetal : Facet>0. ? Foil : Aluminium);
        },S<0);
        struct StepRow {double R,X;Finish F;};
        constexpr StepRow Rows[]={{2.12,-1.29,Polymer},{2.08,.49,Nickel},{1.82,.67,Glint},
            {1.55,.56,Graphite},{1.52,.65,Honey},{1.63,1.,Amber},{1.55,1.36,Gold},
            {1.33,1.68,Amber},{.91,1.89,Gold},{.48,1.99,Gold},{.03,2.04,Amber}};
        Grid(M,32,10,[&](double U,double V)
        {
            const auto Q=Rows[std::lround(10.*V)];
            return At(S*Y+Q.R*std::cos(Tau*U),Height+Q.R*std::sin(Tau*U),Q.X,Q.F);
        });
        for (int I=-4;I<=4;++I)
            Grid(M,2,12,[&](double U,double V)
            {
                const double H=2.*V-1.;
                return At(S*(Y+I*.67+.105*(U-.5)),Height+8.17*H,2.116+.059*std::sin(U*Tau*.5),
                          U==.5 ? Foil : Nickel);
            },S<0);
    }
    void Beam() const
    {
        constexpr double Y=50.83;
        // Фацетированный светлый отражатель или глубокая маска под линзу.
        Grid(M,48,22,[&](double U,double V)
        {
            const double A=2.*U-1.,B=2.*V-1.;
            const double R=.55*A*A+.45*B*B,F=std::cos(Tau*24.*U)*std::cos(Tau*11.*V);
            return At(S*(Y+11.98*A),Height+7.89*B,-1.77+3.49*R+.083*F,
                Sport ? (F>.5 ? Gunmetal : Graphite) : F>0. ? Mirror : Rim);
        },S<0);
        if (Sport)
        {
            struct Bead {double R,X;Finish F;};
            constexpr Bead Ring[]={{6.74,-1.98,Black},{6.7,.81,Graphite},{6.51,1.03,Gunmetal},
                {6.33,1.19,Aluminium},{6.22,1.27,Chrome},{5.92,1.29,Foil},{5.72,1.16,Nickel},
                {5.55,.85,Black},{5.21,.86,Graphite},{4.98,1.23,Nickel},{4.83,1.37,Glint},
                {4.44,1.36,Rim},{4.17,1.15,Smoked},{4.02,.83,Black}};
            Grid(M,52,int(std::size(Ring))-1,[&](double U,double V)
            {
                const auto R=Ring[std::lround(V*(std::size(Ring)-1))];
                return At(S*Y+R.R*std::cos(Tau*U),Height+R.R*std::sin(Tau*U),R.X,R.F);
            });
            for (int I:{-1,1}) for (int K:{-1,1})
            {
                Case(M,At,S*(Y+I*8.38),Height+K*5.03,.61,.61,.55,-1.04,.53,Polymer,Smoked,1);
                Screw(M,At,S*(Y+I*8.38),Height+K*5.03,.63,1);
            }
        }
        else
        {
            for (int J:{-1,1})
                Grid(M,48,4,[&](double U,double V)
                {
                    const double A=2.*U-1.,Q=std::cos(24.*Tau*U);
                    return At(S*(Y+11.72*A),Height+J*(6.47+1.78*V),1.08+.51*V+.123*Q,
                        Q>0 ? Mirror : Chrome);
                },J*S<0);
        }
        Grid(Lamp,36,20,[&](double U,double V)
        {
            const double X=2.*U-1.,Z=2.*V-1.,Round=Sport ? .5 : .23;
            const double A=X*std::sqrt(1.-Round*Z*Z),B=Z*std::sqrt(1.-Round*X*X);
            const double D=Sport ? .82+1.36*(1.-A*A-B*B) : -.66+1.41*(.55*A*A+.45*B*B);
            return Window(Y+(Sport ? 4.09 : 8.56)*A,Height+(Sport ? 4.09 : 5.34)*B,D,U,V,
                Sport ? Projector : Vintage::Light);
        },S<0);
        if (!Sport)
        {
            Case(M,At,S*Y,Height,1.58,1.52,1.46,-1.91,1.06,Aluminium,Chrome,1);
            Case(M,At,S*Y,Height,1.07,1.03,1.,.94,1.25,Nickel,Foil,1);
        }
    }
    void Build() const
    {
        const double C=54.37*S;
        Case(M,At,C,Height,16.78,9.33,1.23,-4.7,-2.33,Rubber,Black,1);
        const Outline Lip{C,Height,16.78,9.33,1.25};
        struct Bead {double W,D; Finish F;};
        const Bead Edge[]={{0.,-2.51,Rubber},{0.,.41,Polymer},{.12,1.12,Plastic},
            {.36,1.87,Graphite},{.62,2.21,Sport ? Graphite : Chrome},{.89,2.32,Sport ? Gunmetal : Glint},
            {1.13,2.24,Polymer},{1.21,-2.43,Black}};
        Grid(M,128,7,[&](double U,double V)
        {
            const auto R=Edge[std::lround(V*7.)];
            const auto P=Lip.At(U,R.W);
            return At(P.Y,P.Z,R.D,R.F);
        });
        Case(M,At,S*63.08,Height,.19,8.11,.16,-2.36,2.21,Graphite,Sport ? Black : Nickel,1);
        Beam();
        Turn();
        for (int J:{-1,1})
        {
            Case(M,At,S*39.65,Height+J*6.78,.49,.49,.45,-2.4,1.54,Graphite,Nickel,1);
            Screw(M,At,S*39.65,Height+J*6.78,1.63,1);
        }
        Grid(Glass,84,28,[&](double U,double V)
        {
            const double A=U*2.-1.,B=V*2.-1.;
            const double Curve=(1.-A*A)*(1.-B*B);
            const double Prism=Step(63.,64.,54.37+15.85*A)*.039*std::cos(42.*Tau*U);
            return Window(54.37+15.85*A,Height+8.39*B,2.383+.368*Curve+Prism,U,V,Vintage::Clear);
        },S<0);
    }
};

struct Apron
{
    FRefinedSection& Paint;
    FRefinedSection& M;
    bool Seven,Sport;
    static constexpr double W=71.4,Column=28.42,Top=40.30,CentreX=197.72;
    double Base() const {return Sport ? 18.35 : 21.25;}
    double Delta() const {return Sport ? 2.59 : 1.94;}
    double Forward(double Y,double Z) const
    {
        const double Shape=Step(Base()+2.,38.1,Z);
        return 210.19+.97*Shape-.000404*Y*Y;
    }
    FVertex At(double Y,double Z,double D,Finish F) const
    {
        return Metal({Forward(Y,Z)+D,Y,Z},F);
    }
    // Три окна в одном листе. Боковые подают воздух к тормозам,
    // центральное на 2105 опущено ниже штатной рамки номера кузова.
    void Intake(int S) const
    {
        const double B=Base()+Delta(),Center=S ? S*(Sport ? 48.24 : 46.91) : 0.;
        const double Lo=S<0 ? -W : S>0 ? Column : -Column;
        const double Hi=S>0 ? W : S<0 ? -Column : Column;
        const double H=S ? (Sport ? 6.59 : 4.14) : Seven ? (Sport ? 6.9 : 4.37) : (Sport ? 3.05 : 1.71);
        const double Z=S ? (Sport ? 30.15 : 31.42) : Seven ? (Sport ? 30.02 : 31.67) : 28.11-H;
        const double Width=S ? (Sport ? 17.41 : 15.6) : (Sport ? 25.44 : 23.27);
        const Outline Opening{Center,Z,Width,H,std::min(H-.08,Sport ? 2.42 : 1.83)};
        const auto RimAt=[&](double U,double Inset,double D)
        {
            const auto P=Opening.At(U,Inset);
            return V3{Forward(P.Y,P.Z)+D,P.Y,P.Z};
        };
        Grid(Paint,128,6,[&](double U,double V)
        {
            // 32 сегмента на каждом внешнем участке, в том числе на
            // общих границах. Радиус внутренней отбортовки независимый.
            const double A=4.*U+.125,T=A-std::floor(A);
            const int K=int(A)%4;
            const double Ys[]={Lo,Hi,Hi,Lo,Lo},Zs[]={B,B,Top,Top,B};
            const V3 P=RimAt(U,0.,0.);
            const double Y=std::lerp(std::lerp(Ys[K],Ys[K+1],T),P.Y,V);
            const double Height=std::lerp(std::lerp(Zs[K],Zs[K+1],T),P.Z,V);
            return Skin({Forward(Y,Height),Y,Height});
        });
        Grid(Paint,128,4,[&](double U,double V)
        {
            constexpr double Inset[]={0.,.21,.39,.51,.56},Depth[]={0.,-.063,-.24,-.52,-1.32};
            const auto J=std::lround(V*4.);
            return Skin(RimAt(U,Inset[J],Depth[J]));
        });
        Grid(M,128,3,[&](double U,double V)
        {
            return Metal(RimAt(U,.56+.14*V,-1.32-3.91*V),V<.5 ? Graphite : Black);
        });
        const auto Field=[&](double Y,double Z0,double D,Finish F){return At(Y,Z0,D,F);};
        Grid(M,24,6,[&](double U,double V)
            {return At(Center+(2.*U-1.)*(Width-.51),Z+(2.*V-1.)*(H-.51),-5.12,Black);});
        if (Sport)
            Lattice(M,Field,Center,Z,Width-.56,H-.56,-2.77,1.87);
        else
        {
            const int Count=!S && !Seven ? 1 : 2;
            for (int J=1;J<=Count;++J)
                Grid(M,22,6,[&](double U,double V)
                {
                    constexpr double Depth[]={-4.8,-2.12,-1.74,-1.66,-1.78,-2.17,-4.81};
                    const double Alt=Z+(2.*J/(Count+1.)-1.)*(H-.53);
                    return At(Center+(2.*U-1.)*(Width-.49),Alt+.58*(V-.5),Depth[std::lround(V*6.)],
                              V==.5 ? Smoked : V>.31 && V<.69 ? Gunmetal : Polymer);
                });
        }
        for (int K:{-1,1})
            Grid(M,4,6,[&](double U,double V)
                {return At(Center+K*.51*Width+.48*(U-.5),Z+(2.*V-1.)*(H-.52),
                    -3.11-8.4*(U-.5)*(U-.5),Plastic);});
    }

    // Закруглённые торцы и возврат к крылу. Нижний край боковой стенки
    // заканчивается за пределами колёсного проёма, верхний — под брусом.
    V3 Side(double U,double Z,double D,int S) const
    {
        const double T=std::clamp(2.*U-1.,0.,1.);
        const double R=Forward(W,Z)-CentreX;
        const double Angle=std::min(1.,2.*U)*Tau*.25;
        const double X=CentreX+(R+D)*std::cos(Angle);
        const double Y=W+(R+D)*std::sin(Angle);
        const double End=166.97+16.41*Step(24.,Top,Z);
        const double Reach=80.59+.45*Step(26.,Top,Z)+.19*D;
        return {std::lerp(X,End,T),S*std::lerp(Y,Reach,Step(.05,1.,T)),Z};
    }
    struct Row {double Z,D;Finish F;};
    template<class Sample>
    void Sides(int N,Sample RowAt,bool Painted) const
    {
        auto& Mould=Painted ? Paint : M;
        for (int S:{-1,1})
        {
            Grid(Mould,36,N,[&](double U,double V)
            {
                const auto R=RowAt(V);
                const auto P=Side(U,R.Z,R.D,S);
                return Painted ? Skin(P) : Metal(P,R.F);
            },S<0);
            Grid(Mould,6,N,[&](double U,double V)
            {
                const auto R=RowAt(V);
                auto P=Side(1.,R.Z,R.D,S);
                P.X-=.56*std::sin(.25*Tau*U);
                P.Y-=S*5.34*(1.-std::cos(.25*Tau*U));
                return Painted ? Skin(P) : Metal(P,R.F);
            },S<0);
        }
    }
    template<std::size_t N>
    void Strip(const Row (&Rows)[N],bool Painted) const
    {
        const auto RowAt=[&](double V){return Rows[std::lround((N-1)*V)];};
        constexpr double Break[]={-W,-Column,Column,W};
        for (int I=0;I<3;++I)
            Grid(Painted ? Paint : M,32,int(N)-1,[&](double U,double V)
            {
                const double Y=std::lerp(Break[I],Break[I+1],U);
                const auto R=RowAt(V);
                const V3 P{Forward(Y,R.Z)+R.D,Y,R.Z};
                return Painted ? Skin(P) : Metal(P,R.F);
            });
        Sides(int(N)-1,RowAt,Painted);
    }
    void Build() const
    {
        for (int S:{-1,0,1}) Intake(S);
        Sides(32,[&](double V){return Row{std::lerp(Base()+Delta(),Top,V),0.,Polymer};},true);
        const double Low=Base();
        const Row Lower[]={{Low+.25,-8.05,Black},{Low+.03,-2.12,Black},{Low,.41,Black},
            {Low+.14,.88,Black},{Low+.39,1.03,Black},{Low+.72,.917,Black},
            {Low+1.32,.35,Black},{Low+1.56,.08,Black},{Low+Delta(),0.,Black}};
        Strip(Lower,true);
        if (Sport)
        {
            const Row Chin[]={{16.97,-8.31,Rubber},{16.8,-1.23,Rubber},{16.94,3.71,Graphite},
                {17.11,4.12,Gunmetal},{17.48,4.25,Plastic},{18.01,4.13,Graphite},
                {18.18,3.56,Gunmetal},{18.29,1.14,Graphite},{18.61,.43,Black},{18.68,-1.6,Rubber}};
            Strip(Chin,false);
            const Row Upper[]={{Top,0.,Black},{41.1,.09,Black},{41.78,.32,Black},{42.2,.51,Black},
                {42.9,.53,Black},{43.32,.38,Black},{43.47,.14,Black},{47.54,.19,Black},
                {47.91,.51,Black},{48.24,.52,Black},{50.08,.4,Black},{50.53,.17,Black},
                {50.89,-.29,Black},{51.13,-1.14,Black},{51.19,-3.34,Black},{51.15,-7.61,Black}};
            Strip(Upper,true);
            const Row Guard[]={{43.47,.03,Black},{43.56,.64,Rubber},{43.98,1.06,Plastic},
                {44.13,1.19,Gunmetal},{46.94,1.18,Graphite},{47.23,1.04,Plastic},
                {47.44,.61,Rubber},{47.51,.03,Black}};
            Strip(Guard,false);
            const auto Field=[&](double Y,double Z,double D,Finish F){return At(Y,Z,D,F);};
            for (int S:{-1,1})
            {
                Case(M,Field,S*43.,45.6,4.03,3.1,.58,-7.72,.29,Graphite,Aluminium,1);
                for (double Y:{35.4,68.42})
                {
                    Case(M,Field,S*Y,45.55,.75,.75,.71,1.04,1.33,Black,Nickel,1);
                    Screw(M,Field,S*Y,45.55,1.405,1);
                }
            }
        }
        else
        {
            // «Линия» оставляет на автомобиле родной алюминиевый
            // брус 2105 или хромированную верхнюю полосу 2107.
            ClassicSedans::Buffer(M,1,Seven);
            const Row Shelf[]={{Top,0.,Black},{40.41,-.29,Black},{40.53,-3.6,Black},{40.51,-6.44,Black}};
            Strip(Shelf,true);
        }
    }
};

inline bool Apply(int Id,int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if ((Id!=10 && Id!=11) || Style<0 || Style>2 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    if (!Style) return true;
    const bool Seven=Id==11,Sport=Style==2,Lamp=Panel==5 || Panel==6;
    if (!Lamp && Panel!=2 && Panel!=7) return false;
    const auto Index=[&](unsigned Mat)
    {
        return std::size_t(std::find_if(Parts.begin(),Parts.end(),[&](const FSection& P)
            {return P.Material==Mat;})-Parts.begin());
    };
    const auto Trim=Index(1),Light=Index(3),Glass=Index(5),Paint=Index(17);
    const auto Count=Parts.size();
    if (Trim>=Count || (Lamp && (Light>=Count || Glass>=Count || Count!=3)) ||
        (Panel==7 && Count!=1) || (Panel==2 && (Trim!=0 || (Count!=1 && (Count!=2 || Paint!=1))))) return false;
    if (Panel==2 && Paint>=Count)
    {
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(17));
    }
    for (auto& M:Storage) M={};
    auto& Insert=Storage[Trim];
    if (Lamp)
        LightUnit{Mask{Seven},Insert,Storage[Light],Storage[Glass],Panel==5 ? -1 : 1,Sport}.Build();
    else if (Panel==7) Grille(Insert,Seven,Sport);
    else Apron{Storage[Paint],Insert,Seven,Sport}.Build();
    for (std::size_t I=0;I<Parts.size();++I)
    {
        HardwareNormals(Storage[I]);
        if (Storage[I].Indices.empty()) return false;
        Parts[I]=Storage[I].View(Parts[I].Material);
    }
    return true;
}
}
