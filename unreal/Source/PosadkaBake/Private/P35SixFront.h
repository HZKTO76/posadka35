// Сменная арматура ВАЗ-2106 после EarlyClassic::Apply. Размеры в см.
// Подфарники принадлежат панелям 5/6, рамка номера закреплена на кузове.
#pragma once
#include "P35ClassicFrontKit.h"

namespace PosadkaBake::SixFront
{
using namespace Coachwork::FrontTrim;
using Coachwork::V3;
using Coachwork::Step;
using Vintage::Grid;
using Vintage::Nickel;
using Vintage::Glint;
using Vintage::Black;
using ClassicFrontKit::Tau;
using ClassicFrontKit::Outline;
using ClassicFrontKit::Skin;
using ClassicFrontKit::Gunmetal;
using ClassicFrontKit::Carmine;
using ClassicSedans::Graphite;
using ClassicSedans::Plastic;
using ClassicSedans::Screw;
using Troyka::Metal;
using Troyka::Case;

struct Bead { double R,D; Finish F; };

// На спортивном фартуке ставится крупная просечка с ребром 2.2 мм.
// Масштабируем профиль проволоки, а не наружные размеры её посадки.
template<class Surface>
inline void Screen(FRefinedSection& M,Surface At,double Y,double Z,double W,double H,double D)
{
    constexpr double Scale=1.66;
    constexpr Finish Edge{0x42494e,.32f,.49f};
    const auto Wire=[&](double A,double B,double Depth,Finish F)
    {
        return At(Y+A*Scale,Z+B*Scale,Depth,F.RGB==ClassicFrontKit::Wire.RGB ? Edge : ClassicFrontKit::Wire);
    };
    ClassicFrontKit::Lattice(M,Wire,0.,0.,W/Scale,H/Scale,D,2.15/Scale);
}

inline bool Grille(FRefinedSection& M,bool Sport)
{
    Builder B{1,M};
    const auto At=[&](double Y,double Z,double D,Finish F){return B.Point(Y,Z,D,F);};
    // Шестёрочная решётка встаёт между двумя независимыми очками фар.
    // Уплотнение сидит позади узкого наружного пояска.
    constexpr Outline Frame{0.,67.,37.14,8.98,1.41};
    const Bead Rows[]={{.28,-4.14,Black},{0.,-.71,Rubber},{.04,.31,Plastic},{.17,.87,Blade},
        {.31,1.01,Sport ? Graphite : Nickel},{.59,1.03,Sport ? Gunmetal : Glint},
        {.76,.98,Sport ? Graphite : Chrome},{1.,.77,Blade},{1.09,.46,Black},{1.16,-3.99,Black}};
    Grid(M,160,9,[&](double U,double V)
    {
        const auto T=Rows[std::lround(V*9.)];
        const auto P=Frame.At(U,T.R);
        return At(P.Y,P.Z,T.D,T.F);
    });
    Grid(M,36,8,[&](double U,double V){return At((2.*U-1.)*36.08,59.11+15.78*V,-3.91,Black);});
    for (int S:{-1,1}) for (double Z:{61.51,72.49}) Screw(M,At,S*36.62,Z,1.145,1);
    for (int I=-3;I<=3;++I)
        Grid(M,4,8,[&](double U,double V)
        {
            const double T=U-.5;
            return At(10.7*I+(Sport ? .37 : .61)*T,59.08+15.84*V,-1.63-9.3*T*T,Sport ? Black : Blade);
        });
    if (Sport)
    {
        Screen(M,At,0.,67.,36.03,7.87,-1.69);
        // Узкий двойной кант над нижней кромкой. Сама просечка утоплена.
        Case(M,At,0.,60.67,36.06,.63,.41,-2.4,.39,Black,Gunmetal,1);
        Case(M,At,0.,60.76,36.03,.34,.28,.34,.54,Blade,Carmine,1);
    }
    else
    {
        for (int J=0;J<6;++J)
            Grid(M,36,7,[&](double U,double V)
            {
                constexpr double X[]={-2.51,-.76,.14,.45,.53,.47,.28,-2.45};
                constexpr Finish F[]={Black,Blade,Smoked,Nickel,Glint,Chrome,Aluminium,Black};
                const auto K=std::lround(7.*V);
                return At((2.*U-1.)*36.03,60.49+2.604*J+(V-.5)*1.17,X[K],F[K]);
            });
        Case(M,At,0.,67.,2.54,3.37,.62,-2.8,1.23,Smoked,Glint,1);
        Case(M,At,0.,67.,2.22,3.02,.48,1.19,1.45,Nickel,ClassicFrontKit::EnamelBlue,1);
        Grid(M,4,13,[&](double U,double V)
        {
            const double T=V*2.-1.;
            return At(-.36+U*(.18+1.54*std::cos(1.54*T)),67.55+1.69*T,
                      1.56+.16*std::sin(U*.5*Tau),Glint);
        });
        B.Rail(-.52,65.56,-.52,69.22,.31,1.64,Glint);
        Grid(M,16,4,[&](double U,double V)
        {
            const double T=2.*U-1.;
            return At(T*1.72,65.11+.92*T*T+.53*V,1.64+.1*std::sin(V*.5*Tau),Glint);
        });
    }
    return B.Valid;
}

struct Pair
{
    Vintage::Optics O;
    bool Sport;

    // На рассеивателе и светящемся элементе одна радиальная развёртка.
    // Последнее кольцо замыкаем веером, исключая вырожденные треугольники.
    void Dome(FRefinedSection& M,double Y,double R,bool Clear)
    {
        constexpr unsigned Count=64;
        const auto At=[&](double A,double T)
        {
            const double P=T*std::cos(A),Q=T*std::sin(A);
            const double D=Clear ? 1.79-1.04*T*T : -.07-.32*T*T;
            return O.Sample(M,Y+R*P,67.+R*Q,D,Clear ? Vintage::Clear : Vintage::Light,
                            .5+.5*P,.5+.5*Q);
        };
        Grid(M,Count,Clear ? 9 : 4,[&](double U,double V){return At(Tau*U,1.-.936*V);});
        const auto C=std::uint32_t(M.Vertices.size());
        auto Vertex=At(0.,0.);
        Vertex.Normal[0]=1.f;
        Vertex.Normal[1]=Vertex.Normal[2]=0.f;
        M.Vertices.push_back(Vertex);
        for (unsigned I=C-Count-1;I<C-1;++I) M.Indices.insert(M.Indices.end(),{C,I+1,I});
    }

    void Head(double Y)
    {
        auto& B=O.B;
        auto& M=B.Mesh;
        const Finish Bright=Sport ? Gunmetal : Glint,Edge=Sport ? Graphite : Chrome;
        const Bead Profile[]={{7.93,-2.32,Black},{7.93,-.21,Rubber},{7.88,.91,Plastic},
            {7.78,1.26,Edge},{7.64,1.33,Bright},{7.49,1.19,Edge},{7.44,.95,Black},
            {7.37,.81,Rubber},{7.25,1.01,Edge},{7.16,1.21,Bright},{6.98,1.27,Bright},
            {6.84,1.11,Edge},{6.74,.548,Smoked},{6.72,.41,Black},{6.48,.38,Nickel}};
        Grid(M,64,int(std::size(Profile))-1,[&](double U,double V)
        {
            const auto P=Profile[std::lround((std::size(Profile)-1)*V)];
            return B.Point(Y+P.R*std::cos(Tau*U),67.+P.R*std::sin(Tau*U),P.D,P.F);
        });
        // Грани по дуге и поперёк луча дают раздельные блики отражателя.
        Grid(M,64,10,[&](double U,double V)
        {
            const double R=6.55-3.1*V,Q=std::cos(32.*Tau*U)*std::cos(5.*Tau*V);
            const Finish F=Sport && V<.22 ? Gunmetal : Q>0. ? ClassicFrontKit::Mirror : Nickel;
            return B.Point(Y+R*std::cos(Tau*U),67.+R*std::sin(Tau*U),
                           -1.69+1.93*R*R/(6.55*6.55)+.091*Q,F);
        });
        // Обойма закрывает уступ между лампой и зеркалом при взгляде сбоку.
        Grid(M,64,3,[&](double U,double V)
        {
            constexpr Bead Seat[]={{4.97,-.77,Smoked},{4.93,-.36,Nickel},
                                   {4.83,-.31,Glint},{4.75,-.43,Aluminium}};
            const auto P=Seat[std::lround(3.*V)];
            return B.Point(Y+P.R*std::cos(Tau*U),67.+P.R*std::sin(Tau*U),P.D,P.F);
        });
        Dome(*O.Lamp,Y,4.77,false);
        Dome(*O.Lens,Y,6.77,true);
        if (Sport)
        {
            // «Кресты» находятся под стеклом и заходят в обод с двух сторон.
            for (int Sign:{-1,1}) Grid(M,32,4,[&](double U,double V)
            {
                const double A=(U-.5)*9.49,C=(V-.5)*.42;
                return B.Point(Y+A-Sign*C,67.+Sign*A+C,.34+.09*Sign+.103*std::sin(.5*Tau*V),Graphite);
            });
        }
        else
        {
            // Завальцовка центрального экрана и фланец лампы.
            const Bead Cap[]={{1.05,-.26,Smoked},{1.19,.22,Chrome},{1.16,.41,Glint},
                              {.89,.58,Nickel},{.54,.69,ClassicSedans::Foil},{.025,.71,Chrome}};
            Grid(M,24,5,[&](double U,double V)
            {
                const auto P=Cap[std::lround(5.*V)];
                return B.Point(Y+P.R*std::cos(Tau*U),67.+P.R*std::sin(Tau*U),P.D,P.F);
            });
            const auto Last=std::uint32_t(M.Vertices.size()-25);
            for (unsigned I=1;I<23;++I)
                M.Indices.insert(M.Indices.end(),{Last,Last+I+1,Last+I});
            B.Rail(Y-6.52,67.,Y+6.52,67.,.17,.15,Aluminium);
        }
    }

    bool Build(int S)
    {
        auto& B=O.B;
        auto& M=B.Mesh;
        const auto At=[&](double Y,double Z,double D,Finish F){return B.Point(Y,Z,D,F);};
        Case(M,At,53.63*S,67.,16.43,8.98,1.57,-4.16,-2.16,Black,Sport ? Graphite : Plastic,1);
        const Outline Cup{53.63*S,67.,16.43,8.98,1.57};
        const Bead Edge[]={{0.,-2.25,Black},{0.,-.32,Plastic},{.09,.33,Blade},
            {.21,.46,Sport ? Gunmetal : Nickel},{.37,.47,Sport ? Gunmetal : Chrome},
            {.44,.34,Plastic},{.49,-2.24,Graphite}};
        Grid(M,128,6,[&](double U,double V)
        {
            const auto T=Edge[std::lround(6.*V)];
            const auto P=Cup.At(U,T.R);
            return At(P.Y,P.Z,T.D,T.F);
        });
        for (double Y:{45.65,61.59}) Head(Y*S);
        for (double Y:{39.53,53.63,67.73}) for (int J:{-1,1})
        {
            Case(M,At,Y*S,67.+J*7.71,.52,.52,.5,-2.29,.15,Blade,Black,1);
            Screw(M,At,Y*S,67.+J*7.71,.23,1);
        }
        return B.Valid;
    }
};

struct Valance
{
    FRefinedSection& M;
    FRefinedSection& Paint;
    bool Sport;
    static constexpr double W=70.25,Column=29.75,Top=40.34;
    double Base() const { return Sport ? 23.64 : 27.92; }
    double Face(double Y,double Z) const
    {
        return 209.06-.00043*Y*Y+(Sport ? 1.51 : -.74)*(1.-Step(Base(),Top,Z));
    }
    FVertex At(double Y,double Z,double D,Finish F) const {return Metal({Face(Y,Z)+D,Y,Z},F);}

    // Окна вытяжки переходят в плоскость фартука без накладных рамок.
    // У боковых окон нижняя грань короче верхней.
    void Port(int Side,Outline Cut,double Slope) const
    {
        const double Lo=Side<0 ? -W : Side>0 ? Column : -Column;
        const double Hi=Side>0 ? W : Side<0 ? -Column : Column;
        const double Y0=Cut.Y,Z0=Cut.Z,A=Cut.W,H=Cut.H;
        const auto Taper=[&](double Y,double Z)
        {
            return Y0+(Y-Y0)*(1.+Slope*(Z-Z0));
        };
        const auto Point=[&](double U,double Inset,double D)
        {
            const auto P=Cut.At(U,Inset);
            const double Y=Taper(P.Y,P.Z);
            return V3{Face(Y,P.Z)+D,Y,P.Z};
        };
        Grid(Paint,128,6,[&](double U,double V)
        {
            const double T=4.*U+.125;
            const auto P=Point(U,0.,0.);
            const int J=int(T)%4;
            const double Ys[]={Lo,Hi,Hi,Lo,Lo},Zs[]={Base(),Base(),Top,Top,Base()};
            const double Y=std::lerp(std::lerp(Ys[J],Ys[J+1],T-int(T)),P.Y,V);
            const double Z=std::lerp(std::lerp(Zs[J],Zs[J+1],T-int(T)),P.Z,V);
            return Skin({Face(Y,Z),Y,Z});
        });
        Grid(Paint,128,4,[&](double U,double V)
        {
            constexpr double W0[]={0.,.22,.39,.46,.49},X[]={0.,-.056,-.24,-.51,-1.15};
            const auto K=std::lround(V*4.);
            return Skin(Point(U,W0[K],X[K]));
        });
        Grid(M,128,3,[&](double U,double V)
            {return Metal(Point(U,.49+.14*V,-1.15-2.58*V),V<.4 ? Plastic : Black);});
        const auto Surface=[&](double Y,double Z,double D,Finish F){return At(Taper(Y,Z),Z,D,F);};
        Grid(M,24,8,[&](double U,double V)
            {return Surface(Y0+(A-.52)*(2.*U-1.),Z0+(H-.52)*(2.*V-1.),-3.64,Black);});
        if (Sport) Screen(M,Surface,Y0,Z0,A-.49,H-.49,-1.95);
        else for (int J:{-1,1})
            Grid(M,28,4,[&](double U,double V)
            {
                const double T=V-.5;
                return Surface(Y0+(A-.48)*(2.*U-1.),Z0+J*.57+.41*T,-1.62-8.36*T*T,
                               V==.5 ? Smoked : Graphite);
            });
        for (int J:{-1,1})
            Grid(M,4,6,[&](double U,double V)
            {
                const double T=U-.5;
                return Surface(Y0+J*.49*A+.48*T,Z0+(H-.5)*(2.*V-1.),-2.-7.1*T*T,Graphite);
            });
    }

    struct Row {double Z,D; Finish F;};
    V3 Corner(int S,double U,Row T,bool Beam) const
    {
        const double A=std::min(2.*U,1.)*.25*Tau,Q=std::max(0.,2.*U-1.);
        // Брус оборачивается к передней арке. У крашеной юбки отдельная
        // законцовка под ним, с возвратом к внутреннему листу крыла.
        const double End=Beam ? 165.41 : 166.43+4.8*Step(Base(),Top,T.Z);
        const double X=Beam ? 210.88 : Face(W,T.Z),R=(Beam ? 13.87 : 12.28)+T.D;
        const double Reach=(Beam ? 84.02 : 81.24+.96*Step(26.,Top,T.Z))+(T.D>=0. ? .61 : .86)*T.D;
        const double Along=std::lerp(X+T.D-R*(1.-std::cos(A)),End,Q);
        // Низ штатного крыла идёт от Z=26 при X=181 до Z=18 у арки.
        // Опускается только боковая часть под брусом, фасад не меняется.
        const double Drop=Beam ? 0. : (Sport ? 1.76 : 7.19)*Step(190.,166.43,Along)*Step(37.,28.,T.Z);
        return {Along,S*std::lerp(W+R*std::sin(A),Reach,Step(0.,1.,Q)),T.Z-Drop};
    }
    V3 Return(int S,double U,Row T,bool Beam) const
    {
        auto P=Corner(S,1.,T,Beam);
        P.X-=1.39*std::sin(U*.25*Tau);
        P.Y-=S*4.71*(1.-std::cos(U*.25*Tau));
        return P;
    }
    template<class Profile>
    void Sweep(int N,Profile Sample,bool Color,bool Beam) const
    {
        auto& Out=Color ? Paint : M;
        const double Stops[]={-W,-Column,Column,W};
        for (int I=0;I<3;++I)
            Grid(Out,32,N,[&](double U,double V)
            {
                const double Y=std::lerp(Stops[I],Stops[I+1],U);
                const auto R=Sample(V);
                const V3 P{(Beam ? 210.88+.00043*(W*W-Y*Y) : Face(Y,R.Z))+R.D,Y,R.Z};
                return Color ? Skin(P) : Metal(P,R.F);
            });
        for (int S:{-1,1})
            Grid(Out,40,N,[&](double U,double V)
            {
                const auto R=Sample(V);
                const auto P=Corner(S,U,R,Beam);
                const auto F=Beam && U>=.425 ? Plastic : R.F;
                return Color ? Skin(P) : Metal(P,F);
            },S<0);
    }
    template<std::size_t N>
    void Strip(const Row (&Profile)[N],bool Color,bool Beam=false) const
    {
        const auto Sample=[&](double V){return Profile[std::lround(V*(N-1))];};
        Sweep(int(N)-1,Sample,Color,Beam);
        for (int S:{-1,1})
            Grid(Color ? Paint : M,6,int(N)-1,[&](double U,double V)
            {
                const auto P=Return(S,U,Sample(V),Beam);
                return Color ? Skin(P) : Metal(P,Plastic);
            },S<0);
    }
    void Bar() const
    {
        const Finish Lip=Sport ? Graphite : Chrome,Light=Sport ? Plastic : Glint,FaceMetal=Sport ? Blade : Nickel;
        const double R=Sport ? 2.17 : 1.12;
        const Row Beam[]={{39.86,-6.96,Black},{39.54,-2.83,FaceMetal},{39.68,-1.27,Lip},
            {40.08,-.57,Light},{40.62,-.19,FaceMetal},{41.11,-.08,Lip},{44.97-R,.07,Lip},
            {45.19-R,.06,FaceMetal},{45.34-R,-.29,Blade},{45.34+R,-.29,Blade},{45.46+R,.06,FaceMetal},
            {45.69+R,.08,Lip},{48.61,-.07,Light},{49.21,-.23,Lip},{49.72,-.63,Lip},
            {50.04,-1.32,Light},{50.14,-2.41,FaceMetal},{50.04,-6.96,Smoked}};
        Strip(Beam,false,true);
        const Row RubberBand[]={{45.27-R,-.41,Black},{45.31-R,.23,Rubber},{45.56-R,.51,Graphite},
            {45.91-R,.62,Plastic},{44.72+R,.62,Plastic},{45.11+R,.51,Graphite},
            {45.31+R,.23,Rubber},{45.36+R,-.41,Black}};
        Strip(RubberBand,false,true);
        const auto AtBar=[](double Y,double Z,double D,Finish F)
            {return Metal({210.88+.00043*(W*W-Y*Y)+D,Y,Z},F);};
        for (int S:{-1,1})
        {
            Case(M,AtBar,43.*S,44.91,3.74,3.48,.68,-9.15,-.71,Graphite,Aluminium,1);
            for (double Y:{43.,68.61})
            {
                Case(M,AtBar,Y*S,45.34,.62,.62,.59,.44,.74,Graphite,Sport ? Gunmetal : Nickel,1);
                Screw(M,AtBar,Y*S,45.34,.843,1);
            }
        }
    }
    void Edges(bool SolidSides) const
    {
        for (int S:{-1,1})
        {
            if (SolidSides)
                Grid(Paint,32,32,[&](double U,double V)
                {
                    const double Y=S*std::lerp(Column,W,U),Z=std::lerp(Base(),Top,V);
                    return Skin({Face(Y,Z),Y,Z});
                },S<0);
            Grid(Paint,40,32,[&](double U,double V)
                {return Skin(Corner(S,U,{std::lerp(Base(),Top,V),0.,Black},false));},S<0);
            Grid(Paint,6,32,[&](double U,double V)
                {return Skin(Return(S,U,{std::lerp(Base(),Top,V),0.,Black},false));},S<0);
        }
        const Row Upper[]={{Top,0.,Black},{40.7,-.31,Black},{40.82,-3.83,Black},{40.88,-7.17,Black}};
        Strip(Upper,true);
        const double Z=Base();
        const Row Lower[]={{Z-1.78,-6.13,Black},{Z-1.93,-1.28,Black},{Z-1.87,.47,Black},
            {Z-1.66,.86,Black},{Z-1.39,.93,Black},{Z-1.06,.77,Black},{Z-.37,.17,Black},{Z,0.,Black}};
        Strip(Lower,true);
        if (Sport)
        {
            const Row Splitter[]={{20.73,-6.42,Black},{20.56,-.39,Black},{20.63,2.33,Graphite},
                {20.82,2.76,Plastic},{21.11,2.82,Gunmetal},{21.36,2.63,Plastic},
                {21.65,.76,Graphite},{21.99,.59,Blade},{22.09,-1.34,Black}};
            Strip(Splitter,false);
        }
    }
    void Build() const
    {
        Bar();
        Port(0,{0.,Sport ? 31.49 : 32.98,Sport ? 26.77 : 24.71,
                Sport ? 5.92 : 2.33,Sport ? 1.94 : 1.29},Sport ? -.009 : 0.);
        if (Sport) for (int S:{-1,1}) Port(S,{S*49.8,31.49,15.68,4.86,1.94},.017);
        Edges(!Sport);
    }
};

inline bool Apply(int Id,int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id!=1 || Style<0 || Style>2 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    if (!Style) return true;
    const bool Lamp=Panel==5 || Panel==6,Sport=Style==2;
    if (!Lamp && Panel!=2 && Panel!=7) return false;
    const auto Index=[&](unsigned Mat)
    {
        return std::size_t(std::find_if(Parts.begin(),Parts.end(),
            [&](const FSection& P){return P.Material==Mat;})-Parts.begin());
    };
    const auto Count=Parts.size(),Trim=Index(1),Light=Index(3),Glass=Index(5);
    if (Trim>=Count || (Lamp && (Count!=3 || Light>=Count || Glass>=Count)) ||
        (Panel==7 && Count!=1) || (Panel==2 && (Trim!=0 || (Count!=1 && (Count!=2 || Index(17)!=1))))) return false;
    if (Panel==2 && Count==1)
    {
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(17));
    }
    auto& M=Storage[Trim];
    if (Lamp)
    {
        // Родные двухсекционные подфарники оставляем на их креплениях.
        Vintage::Remove(M,[](const FVertex& V){return V.Position[2]>57.8f;});
        Storage[Light]={};
        Storage[Glass]={};
        if (!Pair{{1,{1,M},&Storage[Light],&Storage[Glass]},Sport}.Build(Panel==5 ? -1 : 1)) return false;
    }
    else
    {
        M={};
        if (Panel==2)
        {
            Storage[1]={};
            Valance{M,Storage[1],Sport}.Build();
        }
        else if (!Grille(M,Sport)) return false;
    }
    for (std::size_t I=0;I<Storage.size();++I)
    {
        ClassicSedans::HardwareNormals(Storage[I]);
        if (Storage[I].Indices.empty()) return false;
        Parts[I]=Storage[I].View(Parts[I].Material);
    }
    return true;
}
}
