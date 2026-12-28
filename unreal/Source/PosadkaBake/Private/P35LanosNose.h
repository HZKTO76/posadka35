// Lanos T100, сменная облицовка и блок-фары после Lanos::Build.
// Крашеная основа панели 7 сохраняет кромки штатных капота и бампера.
#pragma once
#include "P35Lanos.h"

namespace PosadkaBake::LanosNose
{
using namespace Niva;
struct Nose : Lanos::Shell
{
    bool Sport;
    Nose(int Part,bool Sprint) : Shell(Part),Sport(Sprint) {}

    // Во всех трёх окнах внутренние линии повторяют сужение проёма.
    // Конец каждой перемычки уходит под закруглённую отбортовку.
    static Vec OpeningAt(int S,double U,double V,double D)
    {
        const double X=Round(U),H=Round(V);
        const double Y=S ? S*(22.1+2.36*H+X*(8.95-.53*H)) : (10.48+2.68*H)*X;
        return Mask(false,Y,62.04+7.13*H+(S ? .48*X : -.33*(1.-X*X)),D);
    }
    void Mesh(int S)
    {
        // Сквозные ромбы из двух рядов профилированных перемычек.
        const int Side=S<0 ? -1 : 1;
        const double Slope=S ? .86 : 1.;
        const double Length=std::hypot(1.,Slope),R=.841;
        for (int J:{-1,1}) for (int I=-5;I<=5;++I)
        {
            const double Offset=.214*I;
            if (std::abs(Offset)>Length*R) continue;
            const double T=-Slope*Offset/(Length*Length);
            const double Span=std::sqrt(R*R-Offset*Offset/(Length*Length))/Length;
            Patch(Wire,std::max(3,int(std::ceil(Span*20.))),3,Side*J,[&](double U,double V)
            {
                const double X=T+Span*(2.*U-1.),Y=Slope*X+Offset;
                const double D=(V==0. || V==1. ? .27 : .55)+(J>0 ? .112 : 0.);
                return OpeningAt(S,J*(X-(V-.5)*.017*Slope),Y+(V-.5)*.017,D);
            });
        }
    }
    void Slats(int S)
    {
        const int Side=S<0 ? -1 : 1;
        for (double Y:{-.481,0.,.481})
        {
            const double R=std::sqrt(.699-Y*Y);
            Patch(Graphite,4,10,Side,[&](double U,double V)
                {return OpeningAt(S,Y+(U-.5)*.04,R*(2.*V-1.),.52-1.61*(U-.5)*(U-.5));});
        }
        for (int I=-2;I<=2;++I)
        {
            const double H=I*.291;
            const auto Start=Out[1].Vertices.size();
            Patch(Black,20,6,Side,[&](double U,double V)
            {
                constexpr double Depth[]={.41,.79,1.02,1.13,1.09,.87,.41};
                const double T=H+.092*(V-.5);
                return OpeningAt(S,std::sqrt(.704-T*T)*(2.*U-1.),T,Depth[std::lround(V*6.)]);
            });
            constexpr Surface Stripe[]={Black,Graphite,Nickel,Silver,Chrome,Steel,Black};
            for (auto J=Start;J<Out[1].Vertices.size();++J)
                Tint(Out[1].Vertices[J],Stripe[(J-Start)/21]);
        }
    }
    void Insignia()
    {
        const double Centre=Sport ? 63.24 : 64.2;
        const auto At=[&](double U,double V,double D){return Mask(false,5.58*U,Centre+2.74*V,D);};
        const Moulding Frame[]={{1.,.41,Black},{1.,1.42,Barrel},{.986,1.67,Steel},{.958,1.854,Chrome},
            {.916,1.94,Silver},{.861,1.86,Nickel},{.822,1.72,Chrome},{.81,1.45,Black}};
        Profile(1,48,At,Frame);
        Disc(Sport ? Obsidian : Enamel,1,48,5,[&](double U,double V,double R)
            {return At(.858*U,.858*V,1.67+.14*(1.-R*R));});
        for (int S:{-1,1})
        {
            Patch(Silver,6,14,S,[&](double U,double V)
            {
                const double T=.025+.513*V*V;
                return At(S*(T+(.086+.081*V)*U),-.804+V*1.31,1.99+.124*std::sin(Pi*U));
            });
            Patch(Chrome,8,4,S,[&](double U,double V)
                {return At(S*(.054+.58*U),.65-.143*U*U+.132*V,2.06+.09*std::sin(Pi*V));});
        }
    }
    void Grille()
    {
        for (int S:{-1,0,1})
        {
            const int Side=S<0 ? -1 : 1;
            const auto At=[&](double U,double V,double D){return OpeningAt(S,U,V,D);};
            const Surface Rim=Sport ? Graphite : Chrome,Highlight=Sport ? Wire : Silver;
            const Moulding Frame[]={{1.052,-.10,Seat},{1.052,.041,Dark},{1.038,.36,Seal},{1.021,.812,Black},
                {1.008,1.18,Rim},{.981,1.39,Highlight},{.949,1.46,Highlight},
                {.902,1.44,Rim},{.881,1.27,Sport ? Cherry : Nickel},{.855,1.23,Sport ? Cherry : Chrome},
                {.843,1.11,Barrel},{.812,.65,Graphite},{.805,.115,Dark}};
            Disc(Dark,Side,64,6,[&](double U,double V,double R)
                {return At(.875*U,.875*V,.16+.09*R*R);});
            Profile(Side,80,At,Frame);
            if (Sport) Mesh(S);
            else Slats(S);
        }
        Insignia();
    }
};
inline bool Apply(int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel<5 || Panel>7 || Style<0 || Style>2 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    if (!Style) return true;
    const bool Grille=Panel==7;
    if (Grille)
    {
        if (Parts.size()!=2 || Parts[0].Material!=17 || Parts[1].Material!=1) return false;
    }
    else if (Parts.size()!=3 || Parts[0].Material!=1 || Parts[1].Material!=3 || Parts[2].Material!=5)
        return false;
    Nose Model(Panel,Style==2);
    if (Grille) Model.Grille();
    else Model.Light(Panel==5 ? -1 : 1,Style);
    if (!Model.Valid) return false;
    for (std::size_t I=Grille ? 1 : 0;I<Parts.size();++I)
    {
        const auto Material=Parts[I].Material;
        Storage[I]=std::move(Model.Out[Material]);
        Parts[I]=Storage[I].View(Material);
    }
    return true;
}
}
