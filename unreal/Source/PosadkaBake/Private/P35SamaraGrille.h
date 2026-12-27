// Сменная решётка для панели 7. Общая посадка у рассеивателей, разные
// профили обрамления, жалюзи и просечной сетки. Размеры в сантиметрах.
#pragma once
#include "P35SamaraShell.h"

namespace PosadkaBake::SamaraGrille
{
using Coachwork::FrontTrim::Finish;
constexpr Finish Rubber{0x030404,.61f,.01f},Black{0x060708,.39f,.09f},
    Graphite{0x13161a,.33f,.30f},Edge{0x272c30,.29f,.52f},
    Bright{0xc5c8c7,.18f,.89f},Steel{0x585e60,.26f,.80f},
    Wire{0x070809,.36f,.46f},Red{0xd60704,.21f,.12f},DarkRed{0x730301,.30f,.22f};

struct Insert
{
    Sputniki::Nose Nose;
    bool Sprint;

    // Параметры на прямоугольнике 64 х 14. Верх шире низа, поэтому
    // каждая вершина ложится на свою горизонталь штатной маски.
    FVertex At(double Y,double Z,double Depth,Finish F) const
    {
        const double H=Nose.Height()+.05+Z*((Nose.Id==13 ? 14.66 : 14.2)-.10)/14.;
        auto V=Nose.At(Y*(Nose.Split(H)-.11)/32.,H,Depth,F);
        const auto P=SamaraShell::Station(Nose.Id,Sputniki::Form(Nose.Id,Vintage::Point(V)));
        V.Position[0]=float(P.X);
        V.Position[1]=float(P.Y);
        V.Position[2]=float(P.Z);
        return V;
    }

    // Замкнутый профиль в поперечном сечении. Разделение нормалей на
    // фасках сохраняет узкий блик и чёткую границу между материалами.
    struct Cut { double Offset,Depth; Finish Face; };
    template<std::size_t N,class Sample>
    void Sweep(int Count,const Cut (&Rows)[N],Sample Place) const
    {
        for (std::size_t I=0;I<N;++I)
            Vintage::Grid(Nose.Plastic,Count,1,[&](double U,double V)
            {
                const auto& C=Rows[(I+int(V))%N];
                return Place(U,C.Offset,C.Depth,Rows[I].Face);
            });
    }

    // Четыре скругления с общей касательной. Смещение отсчитывается
    // внутрь рамки, радиус каждой последующей кромки уменьшается.
    template<std::size_t N>
    void Surround(double Y,double Z,double W,double H,double R,const Cut (&Rows)[N]) const
    {
        const int Along=int(std::ceil((2.*W-2.*R)/2.)),Across=int(std::ceil((2.*H-2.*R)/2.));
        constexpr int Arc=7;
        const int Half=Along+Across+2*Arc;
        Sweep(2*Half,Rows,[&](double U,double In,double D,Finish F)
        {
            const int I=int(std::lround(U*2*Half))%(2*Half);
            const int K=I%Half;
            const double S=I<Half ? 1. : -1.;
            double A=W-R,B=H-R;
            const double Rad=R-In;
            if (K<Arc)
            {
                const double T=(K-Arc)*std::numbers::pi/(2.*Arc);
                A+=Rad*std::cos(T);
                B=-B+Rad*std::sin(T);
            }
            else if (K<Arc+Across)
            {
                A+=Rad;
                B*=2.*(K-Arc)/Across-1.;
            }
            else if (K<Half-Along)
            {
                const double T=(K-Arc-Across)*std::numbers::pi/(2.*Arc);
                A+=Rad*std::cos(T);
                B+=Rad*std::sin(T);
            }
            else
            {
                A*=1.-2.*(K-Half+Along)/Along;
                B+=Rad;
            }
            return At(Y+S*A,Z+S*B,D,F);
        });
    }

    void Frame() const
    {
        const Cut Rows[]={{0.,-1.81,Rubber},{0.,1.25,Black},{.065,1.46,Graphite},
            {.22,1.59,Black},{.39,1.62,Sprint ? Edge : Steel},{.46,1.71,Sprint ? Graphite : Bright},
            {.72,1.71,Sprint ? Black : Steel},{.8,1.60,Black},{1.07,1.55,Graphite},
            {1.21,1.39,Black},{1.26,1.14,Rubber},{1.26,-1.81,Rubber}};
        Surround(0.,7.,32.,7.,1.73,Rows);
        // Под поперечину седана нижняя полка глубже. У короткого
        // крыла сверху в проём заходит завальцовка окрашенной маски.
        if (Nose.Id!=2)
        {
            const bool Top=Nose.Id==12;
            const double H=Top ? 1.78 : 2.47;
            const Cut Shelf[]={{1.12,-.32,Rubber},{1.12,1.17,Black},{H-.12,.94,Graphite},
                {H-.035,.85,Black},{H,.64,Rubber},{H,-.32,Rubber}};
            Sweep(40,Shelf,[&](double U,double Height,double D,Finish F)
            {
                return At((Top ? -1. : 1.)*62.3*(U-.5),Top ? 14.-Height : Height,D,F);
            });
        }
    }

    // Концы прутков заходят под внутреннюю губу рамки. Глубина
    // задаётся отдельно от ширины, поэтому в косом ракурсе виден торец.
    void Rod(double Y0,double Z0,double Y1,double Z1,double D,double Width,double Depth,Finish F) const
    {
        const double A=Y1-Y0,B=Z1-Z0,L=std::hypot(A,B);
        Vintage::Grid(Nose.Plastic,int(std::ceil(L/1.65)),10,[&](double U,double V)
        {
            const double T=2.*std::numbers::pi*V;
            const double H=Width*std::sin(T)/L;
            return At(std::lerp(Y0,Y1,U)-H*B,std::lerp(Z0,Z1,U)+H*A,D+Depth*std::cos(T),F);
        });
    }

    void Slats() const
    {
        for (int I=-2;I<=2;++I) Rod(12.4*I,.91,12.4*I,13.09,-1.13,.21,.37,Rubber);
        constexpr Cut Blade[]={{-.24,-1.05,Rubber},{-.35,1.09,Black},{-.29,1.32,Graphite},
            {-.17,1.42,Edge},{.15,1.42,Steel},{.24,1.37,Graphite},
            {.32,1.21,Black},{.44,-1.05,Rubber}};
        for (int J=0;J<6;++J)
            Sweep(40,Blade,[&](double U,double H,double D,Finish F)
            {
                const double First=Nose.Id==13 ? 3.38 : 2.25;
                const double Last=Nose.Id==12 ? 11.18 : 11.75;
                return At(62.25*(U-.5),std::lerp(First,Last,J/5.)+H,D,F);
            });
    }

    // Трёхполосный знак крепится на сетку через углублённую подложку.
    // Короткие полосы кончаются в пазах верхней и нижней кромки.
    void Emblem() const
    {
        constexpr double Y=19.6,Z=7.75;
        constexpr Cut Rim[]={{0.,-.98,Black},{0.,.39,Edge},{.085,.51,Steel},
            {.18,.51,Graphite},{.25,.42,Black},{.25,-.98,Black}};
        Surround(Y,Z,4.5,1.6,.39,Rim);
        constexpr Cut Base[]={{-1.41,-.90,Black},{-1.41,.36,Black},{1.41,.36,Black},{1.41,-.90,Black}};
        Sweep(8,Base,[&](double U,double H,double D,Finish F)
        {
            return At(Y+(U-.5)*8.59,Z+H,D,F);
        });
        for (int I=-1;I<=1;++I)
        {
            const auto Paint=I==1 ? Bright : I==0 ? Red : DarkRed;
            const Cut Stripe[]={{-1.38,.28,Graphite},{-1.38,.53,Paint},
                {1.38,.53,Graphite},{1.38,.28,Black}};
            Sweep(3,Stripe,[&](double U,double H,double D,Finish F)
            {
                return At(Y+I*1.98+(U-.5)*1.64+.52*H,Z+H,D,F);
            });
            for (int S:{-1,1})
                Vintage::Grid(Nose.Plastic,1,1,[&](double U,double V)
                {
                    const double H=2.76*(U-.5);
                    return At(Y+I*1.98+S*.82+.52*H,Z+H,.28+.25*V,Graphite);
                },S<0);
        }
    }

    void Mesh() const
    {
        // Две пересекающиеся группы под разными углами. Вторая
        // утоплена относительно первой, между ромбами нет подложки.
        constexpr double Slope=.62,Pitch=1.64;
        for (int Side:{-1,1})
            for (int I=-15;I<=15;++I)
            {
                const double K=Pitch*I;
                const double A=std::max(-31.13,(-6.09-K)/Slope);
                const double B=std::min(31.13,(6.09-K)/Slope);
                Rod(Side*A,7.+K+Slope*A,Side*B,7.+K+Slope*B,
                    -.96+.18*Side,.091,.205,Wire);
            }
        Emblem();
    }
};

inline bool Apply(int Id,int Style,FRefinedSection& Trim)
{
    if ((Id!=2 && Id!=12 && Id!=13) || Style<0 || Style>2) return false;
    if (!Style) return true;
    // Панель 7 целиком принадлежит решётке. Защёлки и оптика соседних
    // панелей остаются на своих местах, исходная сплошная стенка удалена.
    Trim={};
    const Insert Part{{Id,Trim,1},Style==2};
    Part.Frame();
    if (Style==1) Part.Slats();
    else Part.Mesh();
    return true;
}
}
