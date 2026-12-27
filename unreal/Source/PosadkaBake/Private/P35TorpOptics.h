// 2114, блок-фара с одним отражателем H4 и отдельным указателем поворота.
// Сетка строится в координатах кузова до общей корректировки свесов.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::TorpOptics
{
using Coachwork::FrontTrim::Finish;
using Coachwork::FrontTrim::Match;
using Coachwork::Step;
using Vintage::Point;
constexpr double Tau=2.*std::numbers::pi;
constexpr Finish Seal{0x020203,.64f,.02f},Case{0x0b0c0e,.48f,.02f},
    Clip{0x545758,.34f,.75f},Polish{0xbbc1c0,.17f,.83f},Dull{0x515758,.28f,.58f},
    Flute{0xcbd1cb,.14f,.35f},Amber{0xff5b04,.19f,.18f},Orange{0x962000,.24f,.06f},
    Clear{0xbccad2,0.f,0.f},Bulb{0x424c50,0.f,0.f};

struct Profile {double Y,Z;};

// Округление внутреннего угла и пологий верх отражателя. Обе половины
// используют одну и ту же наклонную плоскость стыка у поворотника.
inline Profile Outline(bool Turn,double U,double V)
{
    const double Seam=59.7+3.*V;
    if (!Turn)
    {
        const double Inner=28.4+std::pow(std::max(0.,1.-V/.23),2.)+
            5.4*std::pow(std::max(0.,(V-.23)/.77),1.58);
        const double Lower=55.21+.24*U*U*U+.3*std::pow(1.-U,3.)+.99*std::exp(-16.*U);
        const double Upper=69.43-.05*U-2.93*std::exp(-7.2*U);
        return {std::lerp(Inner,Seam,U),std::lerp(Lower,Upper,V)};
    }
    const double Outer=69.89-.61*std::pow(1.-V,4.)-.38*std::pow(V,4.);
    const double Lower=55.45+.37*U+2.39*std::pow(U,9.);
    const double Upper=69.38-.16*U-2.99*std::pow(U,7.);
    return {std::lerp(Seam,Outer,U),std::lerp(Lower,Upper,V)};
}

inline double X(double Y,double Z)
{
    const double A=Y-28.;
    return 206.22-A*(.071+A*(.00104+.000043*A))-(.128+.0029*A)*(Z-55.5);
}

struct Unit
{
    int Side;
    FRefinedSection& Metal;
    FRefinedSection& Light;
    FRefinedSection& Lens;

    FVertex At(bool Turn,double U,double V,double D,Finish F) const
    {
        const auto [Y,Z]=Outline(Turn,U,V);
        FVertex P{{float(X(Y,Z)-D),float(Y*Side),float(Z)},{},{},{}};
        Vintage::FinishVertex(P,F);
        return P;
    }
    static FVertex UV(FVertex P,double U,double V)
    {
        P.UV[0]=float(U); P.UV[1]=float(1.-V);
        return P;
    }
    // Основание, уплотнение, рамка и узкий посадочный бортик стекла.
    void Housing(bool Turn)
    {
        struct Bead {double W,D;Finish F;};
        constexpr Bead Section[]={{.16,5.91,Case},{.03,1.43,Case},{0.,.41,Seal},
            {.071,.09,Seal},{.22,.028,Seal},{.28,-.036,Case},
            {.41,-.052,Dull},{.49,.09,Polish},{.56,.86,Polish},{.61,1.17,Dull}};
        for (int K=0;K<4;++K)
        {
            const auto Cut=[&](int First,int Last)
            {
                Vintage::Grid(Metal,K%2 || Turn ? 14 : 32,Last-First,[&](double U,double V)
                {
                    auto R=Section[First+int(std::lround(V*(Last-First)))];
                    const double H=R.W/(Turn ? 9. : 29.),B=R.W/13.;
                    const double I=std::lerp(H,1.-H,U),J=std::lerp(B,1.-B,U);
                    const double A=K==0 ? I : K==1 ? 1.-H : K==2 ? 1.-I : H;
                    const double T=K==0 ? B : K==1 ? J : K==2 ? 1.-B : 1.-J;
                    if (Turn && R.W>.39) R.F=Orange;
                    return At(Turn,A,T,R.D,R.F);
                },Side<0);
            };
            Cut(0,4); Cut(4,6); Cut(6,9);
        }
        Vintage::Grid(Metal,12,5,[&](double U,double V)
            {return At(Turn,U,V,5.89,Case);},Side>0);
    }

    void Reflector()
    {
        // Гранёная чаша. В центральном углублении установлен цоколь,
        // у внешней кромки пологая ступенька под хромированную рамку.
        Vintage::Grid(Metal,44,20,[&](double U,double V)
        {
            const double A=1.98*(U-.51),B=2.01*(V-.49);
            const double R=A*A+B*B;
            const double Facet=std::cos(22.*Tau*U)*std::cos(10.*Tau*V);
            const double D=1.06+4.45*std::pow(std::max(0.,1.-R),1.46)+.079*Facet;
            const auto F=R>1.1 ? Dull : Facet>.2 ? Finish{0xd6d8cf,.17f,.81f} :
                Finish{0x989993,.21f,.73f};
            return At(false,std::lerp(.017,.983,U),std::lerp(.043,.957,V),D,F);
        },Side<0);
    }

    void Socket(double A,double B,double Radius,double Depth)
    {
        struct Ring {double D,R;Finish F;};
        constexpr Ring Shape[]={{.31,1.,Dull},{-.45,1.,Clip},{-.56,.89,Polish},
            {-.62,.68,Case},{-1.24,.60,Clip},{-1.42,.49,Polish}};
        const auto Polar=[&](double U,double R,double D,Finish F)
        {
            return At(false,A+R*Radius*std::cos(Tau*U)/30.,
                B+R*Radius*std::sin(Tau*U)/13.6,Depth+D*Radius,F);
        };
        Vintage::Grid(Metal,24,5,[&](double U,double V)
        {
            const auto R=Shape[int(std::lround(V*5))];
            return Polar(U,R.R,R.D,R.F);
        },Side<0);
        Vintage::Grid(Light,24,6,[&](double U,double V)
        {
            const double T=V*1.56;
            const auto P=Polar(U,.51*std::cos(T),-1.32-.54*std::sin(T),Bulb);
            return UV(P,.5+.5*std::cos(Tau*U)*std::cos(T),.5+.5*std::sin(Tau*U)*std::cos(T));
        },Side<0);
    }

    void Signal()
    {
        // Чёрный уплотнитель закрывает угол под скруглением крыла.
        Vintage::Grid(Metal,22,8,[&](double U,double V)
        {
            const double Y=57.3+13.82*U;
            const double Z=std::lerp(67.9-4.36*std::pow(U,6.),69.8+1.47*U,V);
            const double D=1.9+.64*U+.32*std::pow(2.*V-1.,2.);
            FVertex P{{float(X(Y,Z)-D),float(Side*Y),float(Z)},{},{},{}};
            Vintage::FinishVertex(P,V>.78 ? Case : Seal);
            return P;
        },Side<0);

        // Два шага призм на янтарной секции и выпуклый центр над лампой.
        Vintage::Grid(Metal,32,38,[&](double U,double V)
        {
            const double A=std::cos(16.*Tau*U),B=std::cos(19.*Tau*V);
            const double R=std::hypot(U-.54,V-.47);
            auto F=A*B>0. ? Amber : Orange;
            if (R<.226) F=A>0. ? Finish{0xff8b0e,.18f,.16f} : Amber;
            return At(true,.047+.906*U,.036+.928*V,.59+.082*A+.056*B+.29*R,F);
        },Side<0);
        Vintage::Grid(Lens,34,15,[&](double U,double V)
        {
            const double D=-.09-.41*16.*U*V*(1.-U)*(1.-V)+.032*std::cos(17.*Tau*U);
            return UV(At(true,.038+.924*U,.031+.938*V,D,{0xfb670a,0.f,0.f}),U,V);
        },Side<0);
    }

    void Diffuser()
    {
        // На краях стекла узкие вертикальные призмы, в центре три
        // группы с широкими криволинейными канавками. Наружная поверхность
        // гладкая, профиль внутренней стороны остаётся видимым через MI_5.
        constexpr double Bands[]={.058,.176,.342,.70,.848,.942};
        for (int Row=0;Row<5;++Row)
        {
            const int Count=Row==2 ? 31 : Row==1 || Row==3 ? 42 : 56;
            for (int I=0;I<Count;++I)
            {
                const double Center=(I+.5)/Count;
                const double Width=Row==2 ? .154 : .231;
                Vintage::Grid(Metal,2,3,[&](double U,double V)
                {
                    const double H=std::lerp(Bands[Row],Bands[Row+1],V);
                    const double T=Center+(U-.5)*Width/Count;
                    const double A=.022+.956*T+(.5-Center)*.011*std::sin(H*Tau);
                    const double D=.18+.127*std::abs(2.*U-1.);
                    return At(false,A,H,D,U==.5 ? Flute : Dull);
                },Side<0);
            }
            if (!Row) continue;
            Vintage::Grid(Metal,32,2,[&](double U,double V)
            {
                const double H=Bands[Row]+(V-.5)*.007;
                return At(false,.021+.958*U,H,.092+.05*std::abs(2.*V-1.),V==.5 ? Polish : Dull);
            },Side<0);
        }
        Vintage::Grid(Lens,96,12,[&](double U,double V)
        {
            const double Dome=16.*U*V*(1.-U)*(1.-V);
            const double D=-.076-.38*Dome+.023*std::cos(U*48.*Tau);
            return UV(At(false,.013+.974*U,.031+.938*V,D,Clear),U,V);
        },Side<0);
    }

    void Clips()
    {
        for (int S:{-1,1}) for (double T:{.19,.51,.84})
        {
            if (S<0 && T==.51) continue;
            constexpr double H[]={-.004,-.008,.006,.034,.054,.056};
            constexpr double D[]={1.35,.24,-.12,-.171,-.12,-.02};
            Vintage::Grid(Metal,4,5,[&](double U,double V)
            {
                const int J=int(std::lround(V*5.));
                return At(false,T+.039*(U-.5),S<0 ? H[J] : 1.-H[J],
                    D[J]+.079*std::pow(2.*U-1.,4.),U==0. || U==1. ? Clip : Polish);
            },S==Side);
        }
    }

    void Build()
    {
        Housing(false); Housing(true);
        Reflector();
        Socket(.511,.493,1.97,5.32);
        Socket(.734,.239,.75,3.08);
        Signal();
        Diffuser();
        Clips();
    }
};

inline bool Original(const FVertex& V)
{
    const auto [A,B,C]=Point(V);
    if (A<190. || std::abs(B)<28. || std::abs(B)>71. || C<54. || C>72.) return false;
    return Match(V,.17,.85) || Match(V,.21,.55) || Match(V,.21,.15) ||
        Match(V,.17,.17) || Match(V,.26,.65) || Match(V,.4,0.) ||
        Match(V,.53,0.) || Match(V,.23,0.) || Match(V,.27,.64);
}

// Новая блок-фара выше исходного выреза у внутренней кромки. Узкая
// перемычка, её подкладка и прилегающая штамповка капота сохраняют
// общую линию, в том числе при раздельной сборке панелей 0 и 1.
inline Coachwork::V3 Aperture(Coachwork::V3 P)
{
    const auto [X0,Y,Z]=P;
    const double A=std::abs(Y);
    const double Nose=Step(166.,195.,X0)*(1.-Step(77.,90.,Z));
    const double Rise=1.-Step(33.,65.,A);
    const double Return=Step(23.,33.,A)*(1.-Step(33.,42.,A));
    const double Top=Nose*std::lerp(Step(61.4,63.4,Z),Step(55.5,62.5,Z),Step(27.,34.,A));
    // Средняя часть кромки опускается к решётке. Над рассеивателем
    // оставляем вырез выше. Переход начинается у внутреннего угла фары.
    const double Lip=(1.-Step(21.,36.,A))*Step(181.,204.,X0);
    P.Z+=Top*Rise*(3.92-4.23*Lip);
    P.X+=.88*Top*Lip;
    P.X-=.52*Top*Step(29.,46.,A)*(1.-Step(54.,63.,A));
    P.Y-=std::copysign(2.54*Step(196.,201.,X0)*Return*Step(55.,58.,Z)*(1.-Step(62.,68.,Z)),Y);
    return P;
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Parts.size()!=Storage.size()) return false;
    if (Panel>=-1 && Panel<=1)
        for (std::size_t K=0;K<Parts.size();++K)
        {
            if (Parts[K].Material!=20 && Parts[K].Material!=1) continue;
            for (auto& V:Storage[K].Vertices)
            {
                const auto [A,B,C]=Point(V);
                if (A<=165. || std::abs(B)>=66. || C<=54. || C>=91.) continue;
                const bool Liner=Parts[K].Material==1 && Match(V,.35,0.);
                if (Parts[K].Material==1 && !Liner && !Match(V,.53,.41)) continue;
                if (!Vintage::Transform(V,[Liner](Coachwork::V3 P)
                {
                    const auto Q=Aperture(P);
                    if (!Liner) return Q;
                    const double T=Step(196.,201.,P.X);
                    return Coachwork::V3{std::lerp(P.X,Q.X,T),std::lerp(P.Y,Q.Y,T),std::lerp(P.Z,Q.Z,T)};
                })) return false;
            }
        }
    if (Panel!=-1 && Panel!=5 && Panel!=6) return true;
    const auto Find=[&](unsigned Id)->FRefinedSection*
    {
        for (std::size_t K=0;K<Parts.size();++K)
            if (Parts[K].Material==Id) return &Storage[K];
        return nullptr;
    };
    auto* Metal=Find(1);
    auto* Light=Find(3);
    auto* Lens=Find(5);
    if (!Metal || !Light || !Lens) return false;
    if (Panel<0)
    {
        if (!Vintage::Remove(*Metal,Original)) return false;
        if (!Vintage::Remove(*Lens,[](const FVertex& V){return V.Position[0]>190.f;})) return false;
    }
    else
    {
        *Metal={};
        *Lens={};
    }
    *Light={};
    for (int S:{-1,1}) if (Panel<0 || Panel==(S<0 ? 5 : 6))
        Unit{S,*Metal,*Light,*Lens}.Build();
    for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
    return true;
}
}
