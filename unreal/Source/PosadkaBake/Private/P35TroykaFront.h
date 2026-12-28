// Передок 2103. Посадки до укорочения свеса, как в Troyka::Build.
// Центральная часть облицовки, левая и правая пары оптики снимаются
// отдельно. Штатные подфарники и кронштейн номера не переносятся.
#pragma once
#include "P35SixFront.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::TroykaFront
{
using namespace Coachwork::FrontTrim;
using Vintage::Grid;
using Vintage::Nickel;
using Vintage::Glint;
using Vintage::Black;
using Troyka::Metal;
using Troyka::Case;
using ClassicSedans::Screw;
using ClassicSedans::Graphite;
using ClassicSedans::Plastic;
using ClassicFrontKit::Tau;
using ClassicFrontKit::Gunmetal;
using ClassicFrontKit::Outline;
using ClassicFrontKit::Skin;
using SixFront::Bead;

inline constexpr double Axes[]={45.06,61.84};
inline constexpr Finish Brass{0xab7314,.21f,.54f},Yellow{0xffc130,.18f,.26f},
    Smoke{0x24282b,.35f,.43f},Wire{0x41484b,.32f,.56f};

// Сплошная хромированная рамка проходит через все три панели.
// Внутренний край крыла облицовки сдвинут наружу на несколько мм:
// он одинаково садится к родной и к сменной решётке.
struct Fascia
{
    Vintage::Optics O;
    int S;
    bool Sport;
    double Mid() const {return S*53.66;}
    double Half() const {return S ? 16.54 : 36.55;}
    FVertex At(double Y,double Z,double D,Finish F) {return O.B.Point(Y,Z,D,F);}

    void Frame()
    {
        auto& M=O.B.Mesh;
        const auto Sample=[&](double Y,double Z,double D,Finish F){return At(Y,Z,D,F);};
        const double Y=Mid(),W=Half();
        Case(M,Sample,Y,67.,W,9.01,.91,-3.08,-1.81,Blade,Black,1);
        const Outline Face{Y,67.,W,9.01,.91};
        const Bead Profile[]={{.12,-2.04,Rubber},{0.,-.36,Blade},{.02,.67,Smoked},
            {.13,1.04,Nickel},{.31,1.21,Glint},{.49,1.22,Sport && S ? Gunmetal : Chrome},
            {.68,1.03,Sport ? Graphite : Nickel},{.75,.64,Smoked},{.81,-1.87,Black}};
        Grid(M,S ? 96 : 160,8,[&](double U,double V)
        {
            const auto L=Profile[std::lround(8.*V)];
            const auto P=Face.At(U,L.R);
            return At(P.Y,P.Z,L.D,L.F);
        });
        for (int T:{-1,1})
        {
            Case(M,Sample,Y+T*.68*W,67.,.49,6.73,.33,-11.43,-2.53,Blade,Black,1);
            for (int J:{-1,1}) Screw(M,Sample,Y+T*(W-1.88),67.+J*8.52,1.316,1);
        }
    }

    // Верхние три грани каждого шестиугольника. Каждое ребро общее
    // двум сотам. Грани обрезаются у рамки и под завальцовкой стаканов.
    void Cells()
    {
        constexpr double R=1.57,H=.8660254037844386*R;
        const double L=Mid()-Half()+.71,W=Mid()+Half()-.71;
        const auto Fold=[&](double Y,double Z,double DY,double DZ)
        {
            double A=std::max(0.,(L-Y)/DY),B=std::min(1.,(W-Y)/DY);
            if (DZ==0.)
            {
                if (Z<58.69 || Z>75.31) return;
            }
            else
            {
                const auto P=(58.69-Z)/DZ,Q=(75.31-Z)/DZ;
                A=std::max(A,std::min(P,Q));
                B=std::min(B,std::max(P,Q));
            }
            if (S) for (double Centre:Axes)
            {
                const double X0=Y-S*Centre,Z0=Z-67.;
                const double D=X0*DY+Z0*DZ;
                const double E=D*D-R*R*(X0*X0+Z0*Z0-7.71*7.71);
                if (E<=0.) continue;
                const double P=(-D-std::sqrt(E))/(R*R),Q=(-D+std::sqrt(E))/(R*R);
                if (Q<=A || P>=B) continue;
                if (A<P) B=P;
                else A=Q;
            }
            if (B-A<.012) return;
            Grid(O.B.Mesh,1,3,[&](double U,double V)
            {
                const double T=std::lerp(A-.024,B+.024,U),Q=(V-.5)*.24/R;
                return At(Y+T*DY-Q*DZ,Z+T*DZ+Q*DY,V>.1 && V<.9 ? .22 : -.67,
                          V>.1 && V<.9 ? Wire : Graphite);
            });
        };
        for (int I=int(std::floor(L/(1.5*R)))-1;I<=int(std::ceil(W/(1.5*R)))+1;++I)
            for (int J=-4;J<=4;++J)
            {
                const double Y=1.5*R*I,Z=67.+(2*J+(I%2))*H;
                Fold(Y-R,Z,R*.5,H);
                Fold(Y-R*.5,Z+H,R,0.);
                Fold(Y+R*.5,Z+H,R*.5,-H);
            }
    }

    void Blades()
    {
        auto& M=O.B.Mesh;
        for (int J=-2;J<=2;++J) for (int K:{-1,1})
        {
            const double Z=67.+3.48*J+.68*K;
            const auto Rib=[&](double L,double R)
            {
                if (R-L<.085) return;
                Grid(M,int(std::ceil((R-L)/2.7)),5,[&](double U,double V)
                {
                    constexpr double D[]={-1.92,.23,.71,.81,.62,-1.94};
                    constexpr Finish F[]={Blade,Smoked,Nickel,Glint,Chrome,Blade};
                    const auto I=std::lround(5.*V);
                    return At(std::lerp(L,R,U)*(S ? S : 1),Z+(V-.5)*.56,D[I],F[I]);
                },S<0);
            };
            if (!S) Rib(-35.86,35.86);
            else
            {
                const double T=std::abs(Z-67.)-.26,Q=std::sqrt(7.71*7.71-T*T);
                Rib(37.81,Axes[0]-Q);
                Rib(Axes[0]+Q,Axes[1]-Q);
                Rib(Axes[1]+Q,69.52);
            }
        }
        if (S) return;
        for (int I=-5;I<=5;++I)
            Grid(M,4,10,[&](double U,double V)
            {
                const double T=U-.5;
                return At(6.58*I+.35*T,58.6+16.8*V,-.24-6.39*T*T,Smoked);
            });
        // Узкий щит с выпуклой эмалью и хромированной ладьёй.
        const auto Sample=[&](double Y,double Z,double D,Finish F){return At(Y,Z,D,F);};
        Case(M,Sample,0.,67.,2.86,4.34,.67,-1.92,1.44,Nickel,Glint,1);
        Case(M,Sample,0.,67.,2.46,3.91,.49,1.33,1.64,Smoked,Vintage::Ruby,1);
        Grid(M,16,5,[&](double U,double V)
        {
            const double T=2.*U-1.;
            return At(T*1.92,64.57+1.36*T*T+.66*V,1.73+.16*std::sin(.5*Tau*V),Glint);
        });
        O.B.Rail(-.61,65.05,-.61,69.96,.31,1.85,Chrome);
        O.B.Rail(-1.86,66.05,1.86,66.05,.34,1.86,Glint);
        Grid(M,8,10,[&](double U,double V)
            {return At(-.53+(.13+1.89*V)*U,69.89-3.47*V,1.75+.21*std::sin(.5*Tau*U),Glint);},true);
    }

    void Head(double C)
    {
        auto& M=O.B.Mesh;
        const Finish Edge=Sport ? Gunmetal : Glint,Barrel=Sport ? Graphite : Nickel;
        const Bead Profile[]={{7.92,-1.91,Blade},{7.9,.52,Barrel},{7.88,2.51,Barrel},
            {7.79,2.92,Edge},{7.66,3.14,Edge},{7.28,3.19,Edge},{7.13,3.04,Barrel},
            {7.04,2.84,Blade},{6.93,2.57,Black},{6.78,2.62,Chrome},{6.61,2.68,Nickel},
            {6.51,2.58,Smoked},{6.32,2.37,Smoked},{6.23,2.13,Nickel}};
        Grid(M,64,int(std::size(Profile))-1,[&](double U,double V)
        {
            const auto P=Profile[std::lround(V*(std::size(Profile)-1))];
            return At(C+P.R*std::cos(Tau*U),67.+P.R*std::sin(Tau*U),P.D,P.F);
        });
        Grid(M,64,10,[&](double U,double V)
        {
            const double R=6.42-2.18*V;
            const double Flute=std::cos(32.*Tau*U)*std::cos(5.*Tau*V);
            const auto Coat=Sport && V<.13 ? Smoke : Flute>0. ? ClassicFrontKit::Mirror : Chrome;
            return At(C+R*std::cos(Tau*U),67.+R*std::sin(Tau*U),.21+.047*R*R+.081*Flute,Coat);
        });
        // Радиальная развёртка общая с шестёркой. Вынос оптического
        // центра привязан к глубине штатного двухступенчатого стакана.
        SixFront::Pair Round{O,Sport};
        const auto Dome=[&](FRefinedSection& Out,double R,double Shift,bool Lens)
        {
            const auto Start=Out.Vertices.size();
            Round.Dome(Out,C,R,Lens);
            for (auto I=Start;I<Out.Vertices.size();++I) Out.Vertices[I].Position[0]+=float(Shift);
        };
        Dome(*O.Lamp,4.59,2.01,false);
        Dome(*O.Lens,6.45,1.89,true);
        const auto Sample=[&](double Y,double Z,double D,Finish F){return At(Y,Z,D,F);};
        if (Sport)
        {
            // Пружинные дуги вынесены наружу. Середина не касается стекла,
            // оба конца загнуты в обод, световой центр остаётся открытым.
            for (int Sign:{-1,1})
            {
                const double Z=67.+Sign*2.46;
                Grid(M,36,8,[&](double U,double V)
                {
                    const double T=2.*U-1.,D=3.97-1.01*T*T;
                    return At(C+T*6.92,Z+.183*std::sin(Tau*V),D+.183*std::cos(Tau*V),Graphite);
                });
                for (int Side:{-1,1})
                    Case(M,Sample,C+6.91*Side,Z,.43,.42,.39,2.42,3.37,Graphite,Smoke,1);
            }
        }
        else
        {
            O.B.Rail(C-6.32,67.,C+6.32,67.,.14,2.23,Nickel);
            Case(M,Sample,C,67.,1.37,1.37,1.35,1.16,2.51,Smoked,Glint,1);
            Case(M,Sample,C,67.,1.16,1.16,1.14,2.46,2.69,Nickel,ClassicSedans::Foil,1);
        }
    }

    bool Build()
    {
        Frame();
        if (Sport) Cells(); else Blades();
        if (S) for (double Axis:Axes) Head(S*Axis);
        return O.B.Valid;
    }
};

// Излучает только рифлёное стекло. В MI3 сохраняем дневной цвет
// каждой призмы, но вместо параметров металла задаём развёртку линзы.
inline void Auxiliary(FRefinedSection& M,FRefinedSection& Lens,int S,bool Sport)
{
    const auto At=[](double Y,double Z,double D,Finish F){return Metal({D,Y,Z},F);};
    const auto PrismAt=[&](double Y,double Z,double D,Finish F,double U,double V)
    {
        auto P=At(Y,Z,D,F);
        P.UV[0]=float(U);
        P.UV[1]=float(1.-V);
        return P;
    };
    const double Y=25.*S,Z=Sport ? 58.91 : 56.81;
    Case(M,At,Y,50.97,1.47,3.58,.57,207.31,210.96,Blade,Nickel,1);
    Case(M,At,Y,51.07,1.07,1.41,.52,210.92,211.18,Smoked,Graphite,1);
    Screw(M,At,Y,51.09,211.26,1);
    if (!Sport)
    {
        Case(M,At,Y,Z,6.15,3.82,.87,208.13,214.42,Blade,Glint,1);
        Case(M,At,Y,Z,5.71,3.39,.77,214.11,214.65,Graphite,Rubber,1);
        Case(M,At,Y,Z,5.42,3.04,.58,214.54,214.76,Aluminium,Glass,1);
        Grid(Lens,42,8,[&](double U,double V)
        {
            const double X=2.*U-1.,T=2.*V-1.,D=(1.-X*X)*(1.-T*T);
            const bool Line=std::lround(U*42.)%2;
            return PrismAt(Y+5.19*X,Z+2.81*T,214.82+.21*D+(Line ? .064 : 0.),
                      std::abs(X)>.84 ? Brass : Line ? Glint : Glass,U,V);
        });
        for (int J:{-1,1}) Screw(M,At,Y+J*5.76,Z,214.74,1);
        return;
    }
    // Круглая раллийная фара на штампованной лапке. Завальцовка,
    // уплотнитель и рёбра колпака лежат перед чашкой отражателя.
    constexpr Bead Rim[]={{.51,208.09,Blade},{3.34,208.18,Graphite},{5.23,208.96,Plastic},
        {6.77,210.13,Blade},{7.08,211.05,Graphite},{7.12,213.86,Plastic},
        {7.05,214.22,Nickel},{6.81,214.54,Glint},{6.46,214.57,Chrome},
        {6.24,214.43,Blade},{6.07,214.14,Rubber},{5.98,214.19,Brass}};
    Grid(M,56,int(std::size(Rim))-1,[&](double U,double V)
    {
        const auto P=Rim[std::lround((std::size(Rim)-1)*V)];
        return At(Y+P.R*std::cos(Tau*U),Z+P.R*std::sin(Tau*U),P.D,P.F);
    });
    Grid(Lens,44,20,[&](double U,double V)
    {
        const double A=U*2.-1.,B=V*2.-1.;
        const double H=A*std::sqrt(1.-.5*B*B),T=B*std::sqrt(1.-.5*A*A);
        const double Prism=std::cos(22.*Tau*U);
        return PrismAt(Y+6.11*H,Z+6.11*T,214.26+.76*(1.-H*H-T*T)+.065*Prism,
                  Prism>.5 ? Yellow : Brass,U,V);
    });
    for (int J:{-1,1})
    {
        Case(M,At,Y+J*6.89,Z,.56,.87,.42,211.71,213.58,Graphite,Nickel,1);
        Screw(M,At,Y+J*6.89,Z,213.68,1);
    }
}

inline void Beam(FRefinedSection& M,FRefinedSection& Lens,bool Sport)
{
    // Короткое ухо 2103 возвращается внутрь раньше арки. Резина
    // «Линии» только на парных буферах, у «Спринта» полированная полка.
    constexpr double W=72.76,R=11.68;
    const Finish Bar=Sport ? Graphite : Chrome,Lip=Sport ? Gunmetal : Glint;
    struct Row {double Z,X; Finish F;};
    const Row Profile[]={{40.09,-6.97,Black},{39.83,-3.41,Smoked},{39.91,-1.81,Bar},
        {40.14,-.93,Lip},{40.81,-.41,Lip},{41.62,-.15,Bar},{43.42,-.01,Bar},
        {45.34,.03,Bar},{47.51,-.04,Bar},{48.79,-.21,Bar},{49.35,-.49,Nickel},
        {49.74,-.87,Glint},{50.04,-1.71,Chrome},{50.17,-3.01,Chrome},
        {50.05,-6.74,Smoked},{49.28,-6.67,Blade},{48.32,-2.23,Black},
        {46.97,-1.18,Black},{41.82,-1.19,Black},{40.79,-2.37,Black},
        {40.76,-6.94,Smoked},{40.09,-6.97,Black}};
    Grid(M,128,int(std::size(Profile))-1,[&](double U,double V)
    {
        const auto P=Profile[std::lround(V*(std::size(Profile)-1))];
        const double I=64.*std::abs(2.*U-1.),Q=std::min(1.,I/36.);
        const double A=.25*Tau*std::clamp((I-36.)/18.,0.,1.),End=std::max(0.,(I-54.)/10.);
        const double X=212.48-2.81*Q*Q-R+(R+P.X)*std::cos(A)-12.04*End;
        const double Y=W*Q+(R+P.X)*std::sin(A);
        return Metal({X,std::copysign(Y,U-.5),45.+(P.Z-45.)*(1.-.11*End*End)},P.F);
    });
    const auto At=[](double Y,double Z,double D,Finish F)
        {return Metal({212.48-2.81*Y*Y/(W*W)+D,Y,Z},F);};
    const auto End=[](double Y,double Z,double D,Finish F){return Metal({D,Y,Z},F);};
    for (int S:{-1,1})
    {
        Case(M,End,S*81.01,45.,3.36,4.52,.97,185.13,186.18,Bar,Smoked,1);
        Case(M,At,S*40.6,45.3,3.43,3.26,.91,-9.46,-.84,Smoked,Black,1);
        if (!Sport)
        {
            Case(M,At,S*40.6,45.,2.27,4.87,1.43,-1.53,1.31,Aluminium,Glint,1);
            Case(M,At,S*40.6,45.,1.83,4.43,1.23,1.21,2.01,Rubber,Black,1);
        }
        for (double Y:{31.62,65.2})
        {
            Case(M,At,S*Y,45.26,.67,.67,.64,-.25,.28,Chrome,Lip,1);
            Screw(M,At,S*Y,45.26,.408,1);
        }
        Auxiliary(M,Lens,S,Sport);
    }
}

inline void Bumper(FRefinedSection& M,FRefinedSection& Paint,FRefinedSection& Lens,bool Sport)
{
    Beam(M,Lens,Sport);
    // Границы общего кузовного фартука 2103/2106 до формовки свеса.
    // Окна и верхний брус разные, линия сопряжения с крылом общая.
    const SixFront::Valance Skirt{M,Paint,Sport};
    if (Sport)
        Skirt.Port(0,{0.,31.28,27.61,6.21,2.79},.006);
    else
    {
        for (int S:{-1,1}) Skirt.Port(S,{S*49.67,33.67,16.35,2.43,1.77},-.012);
        Grid(Paint,32,32,[&](double U,double V)
        {
            const double Y=(2.*U-1.)*Skirt.Column,Z=std::lerp(Skirt.Base(),Skirt.Top,V);
            return Skin({Skirt.Face(Y,Z),Y,Z});
        });
    }
    Skirt.Edges(Sport);
}

inline bool Apply(int Id,int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id!=PosadkaLineup::Troyka || Style<0 || Style>2 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    if (!Style) return true;
    const bool Lamp=Panel==5 || Panel==6,Sport=Style==2;
    if (!Lamp && Panel!=2 && Panel!=7) return false;
    const auto Count=Parts.size();
    const auto Index=[&](unsigned Mat)
    {
        return std::size_t(std::find_if(Parts.begin(),Parts.end(),
            [&](const FSection& P){return P.Material==Mat;})-Parts.begin());
    };
    const auto Trim=Index(1),Light=Index(3),Lens=Index(5);
    if (Trim>=Count || (Lamp && (Count!=3 || Light>=Count || Lens>=Count)) ||
        (Panel==7 && Count!=1)) return false;
    if (Panel==2)
    {
        // На входе арматура отдельно или с прежними секциями эмали
        // и света. Все три узла перестраиваются в одном порядке.
        if (Trim!=0 || Count!=1u+(Index(17)<Count)+(Light<Count)) return false;
        Storage.resize(3);
        Parts.resize(3);
        Parts[1].Material=17;
        Parts[2].Material=3;
    }
    auto& M=Storage[Trim];
    if (Lamp)
    {
        Vintage::Remove(M,[](const FVertex& V){return V.Position[2]>57.61f;});
        Storage[Light]={};
        Storage[Lens]={};
    }
    else M={};
    const auto Kept=M.Vertices.size();
    if (Panel==2)
    {
        Storage[1]={};
        Storage[2]={};
        Bumper(M,Storage[1],Storage[2],Sport);
    }
    else
    {
        Fascia Front{{1,{1,M},Lamp ? &Storage[Light] : nullptr,Lamp ? &Storage[Lens] : nullptr},
                     Panel==5 ? -1 : Panel==6 ? 1 : 0,Sport};
        if (!Front.Build()) return false;
    }
    for (std::size_t I=0;I<Storage.size();++I)
    {
        auto& Part=Storage[I];
        for (std::size_t J=I==Trim ? Kept : 0;J<Part.Vertices.size();++J)
            if (!Vintage::Transform(Part.Vertices[J],Troyka::Shape)) return false;
        ClassicSedans::HardwareNormals(Part);
        if (Part.Indices.empty()) return false;
        Parts[I]=Part.View(Parts[I].Material);
    }
    return true;
}
}
