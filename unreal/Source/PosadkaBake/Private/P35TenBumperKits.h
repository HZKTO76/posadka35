// Стайлинг 2110 меняет только оболочку и отделку. Точки крепления,
// передняя и задняя таблички сохраняются при переключении комплекта.
#pragma once
#include "P35TenBumpers.h"

namespace PosadkaBake::TenBumperKits
{
using namespace TenBumpers;

inline void Marker(FRefinedSection& Trim,int Side,bool Wagon=false)
{
    constexpr Finish Cherry{0x8b0507,.19f,.19f},Flash{0xcf160e,.136f,.17f},Cell{0x370202,.21f,.06f};
    constexpr int W=40,H=8;
    const auto At=[&](double U,double V,double Bead,double Out,Finish F)
    {
        const double A=2.*U-1.,B=2.*V-1.;
        const double Y=52.6+(6.82+Bead)*A*(1.-.086*std::pow(B,6.));
        const double Z=(Wagon ? 33.75 : 34.41)+.08*(Y-52.6)+(1.13+Bead)*B*(1.-.24*std::pow(A,8.));
        const double X=-Bumper{false,0,Wagon}.Plane(Y)+2.03-.103*(Z-34.)-Out;
        return Vertex(X,Y*Side,Z,F);
    };
    struct Bevel { double Width,Depth;Finish F; };
    constexpr Bevel Ring[]={{.76,-.55,Rubber},{.74,.16,Rubber},{.5,.32,Lip},
        {.33,.39,Cell},{.23,.52,Cell},{0.,.58,Cherry}};
    for (int S=0;S<4;++S)
        Grid(Trim,S%2 ? H : W,5,[&](double U,double V)
        {
            const double Y[]={U,1.,1.-U,0.},Z[]={0.,U,1.,1.-U};
            const auto R=Ring[std::lround(5.*V)];
            return At(Y[S],Z[S],R.Width,R.Depth,R.F);
        },Side>0);
    Grid(Trim,W,H,[&](double U,double V)
    {
        const auto I=std::lround(U*W),J=std::lround(V*H);
        const bool Hot=(I+J)%2 && I>0 && I<W && J>0 && J<H;
        return At(U,V,0.,.58+(Hot ? .058 : 0.),Hot ? Flash : Cherry);
    },Side>0);
}

inline void Fins(const Bumper& Form,FRefinedSection& Trim)
{
    struct Cut { double Y,Ratio; };
    constexpr Cut Profile[]={{-.54,0.},{-.46,.21},{-.29,.94},{-.21,.99},{-.15,1.},
                             {.15,1.},{.21,.99},{.29,.94},{.46,.21},{.54,0.}};
    for (int I:{-13,-9,0,9,13})
    {
        Grid(Trim,9,Bottom-36,[&](double U,double V)
        {
            const int K=36+int(std::lround(V*(Bottom-36)));
            const auto [X,Y,Z]=Vintage::Point(Form.Surface(I,K));
            const auto R=Profile[std::lround(U*9.)];
            const double Rise=Step(36.,43.,K)*(1.-Step(46.,Bottom,K));
            const double Arc=Step(41.,49.,K)*std::numbers::pi*.5;
            const double D=Rise*R.Ratio-.148;
            return Vertex(X+.00387*R.Y*Y-4.11*D*std::cos(Arc),Y+R.Y,Z-1.42*D*std::sin(Arc),
                          R.Ratio>.96 ? Lip : Anthracite);
        });
    }
}

// Перемычки между двумя продольными рёбрами решётки. Обе группы
// диагоналей лежат в разных плоскостях, кромки загнуты в канал.
inline void Lattice(const Bumper& Form,FRefinedSection& Trim)
{
    for (int I=-17;I<=17;++I) for (int S:{-1,1})
        Grid(Trim,3,5,[&](double U,double V)
        {
            const double Y=1.79*I+S*3.6*(2.*V-1.)+.18*(U-.5);
            const double X=Form.Plane(Y)-(S>0 ? 6.24 : 6.53)-
                ((U==0. || U==1.) ? .142 : 0.);
            return Vertex(X,Y,21.25+10.94*V,Anthracite);
        });
}

inline void Splitter(const Bumper& Form,FRefinedSection& Trim)
{
    constexpr double Edge[][2]={{-.8,.31},{.44,.71},{1.32,.73},{1.91,.51},
        {2.01,.28},{1.91,.05},{1.6,-.12},{.85,-.26},{-.47,-.36},{-3.1,.04}};
    constexpr int N=Corner-2;
    Grid(Trim,N*2,9,[&](double U,double V)
    {
        const int I=int(std::lround(U*N*2))-N;
        const auto [X,Y,Z]=Vintage::Point(Form.Surface(I,46));
        const double Angle=Step(Face,Corner,std::abs(I))*std::numbers::pi*.5;
        const auto& R=Edge[std::lround(V*9.)];
        const double T=1.-Step(Corner-10,N,std::abs(I));
        const double D=std::lerp(-.85,R[0],T);
        return Vertex(X+D*std::cos(Angle),Y+(I<0 ? -1. : 1.)*D*std::sin(Angle),
                      Z+std::lerp(.4,R[1],.2+.8*T),V<.5 ? Lip : Rubber);
    },true);
}

inline bool Apply(int Panel,int Style,FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection* Lamps=nullptr,bool Wagon=false)
{
    if ((Panel!=2 && Panel!=3) || Style<1 || Style>2) return false;
    const Bumper Form{Panel==2,Style,Wagon};
    Paint={};
    Trim={};
    if (Panel==2 && Lamps) *Lamps={};
    Form.Build(Paint,Trim,nullptr,Lamps);
    if (Panel==2 && Style==2) { Lattice(Form,Trim); Splitter(Form,Trim); }
    if (Panel==3 && Style==2) Fins(Form,Trim);
    if (Panel==3 && (Style==1 || Wagon)) for (int S:{-1,1}) Marker(Trim,S,Wagon);
    return true;
}
}
