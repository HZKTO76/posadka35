// ВАЗ-2115. Наружные секции закреплены на крыльях, трапециевидные
// окна заднего хода и центральный отражатель уходят с крышкой багажника.
#pragma once
#include "P35FifteenWing.h"

namespace PosadkaBake::FifteenTail
{
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;
using FifteenWing::SkinX;
constexpr Finish Rubber{0x030304,.57f,.03f},Ebony{0x080709,.32f,.1f},
    Burgundy{0x230306,.22f,.1f},Cherry{0xb90608,.18f,.07f},Scarlet{0xf20703,.17f,.02f},
    Orange{0xff4a02,.17f,.09f},Clear{0xdbe5de,.155f,.32f},Silver{0xdadbd7,.23f,.66f};

inline FVertex At(double Y,double Z,double Depth,Finish F,double Gain=1.)
{
    FVertex P{{float(SkinX(Y,Z)+Depth),float(Y),float(Z)},{},{},{}};
    Vintage::FinishVertex(P,F);
    for (int I=0;I<3;++I) P.Color[I]=std::uint8_t(std::clamp(P.Color[I]*Gain+.5,0.,255.));
    return P;
}

struct Unit
{
    int Side; // ноль у полосы на крышке
    FRefinedSection& M;
    FVertex Lens(double U,double V,double Inset,double D,Finish F,double Gain=1.) const
    {
        const double Z=std::lerp(61.+Inset,77.5-Inset,V);
        const double T=(Z-61.)/16.5,Seam=FifteenWing::Cut(Z);
        const double Outer=76.8-1.2*T-.16*std::pow(2.*T-1.,8);
        const double Y=Side ? Side*std::lerp(Seam+.18+Inset,Outer-Inset,U) :
                              (2.*U-1.)*(Seam-.18-Inset);
        return At(Y,Z,D-2.2+FifteenWing::RearX(Y,Z)-SkinX(Y,Z),F,Gain);
    }

    void Shell() const
    {
        const int W=Side ? 40 : 72;
        Grid(M,W,12,[&](double U,double V){return Lens(U,V,.3,.91,Rubber);},Side>=0);
        // Наружный фланец, закруглённая кромка и уступ под линзу.
        struct Rib {double Width,Depth;Finish Surface;};
        constexpr Rib Border[]={{0.,4.9,Rubber},{0.,.16,Rubber},{.085,-.012,Ebony},
            {.21,-.055,Ebony},{.42,0.,Burgundy},{.52,.18,Burgundy},{.56,.96,Rubber}};
        for (int K=0;K<4;++K)
            for (int I:{0,1,4,5})
            {
                const int H=I==1 ? 3 : 1;
                Grid(M,K%2 ? 22 : W,H,[&](double U,double V)
                {
                    const auto R=Border[I+std::lround(H*V)];
                    const double A[]={U,1.,1.-U,0.},B[]={0.,U,1.,1.-U};
                    return Lens(A[K],B[K],R.Width,R.Depth,R.Surface);
                },Side>=0);
            }
    }

    void Wing(FRefinedSection& Light,FRefinedSection& Glass) const
    {
        Shell();
        Grid(Glass,40,22,[&](double U,double V)
        {
            auto P=Lens(U,V,.42,0.,{0xbccad2,.04f,0.f});
            P.UV[0]=float(U); P.UV[1]=float(1.-V);
            return P;
        },Side>0);
        // Два отражателя в нижней красной секции. Узкая полка
        // катафота повторяет горизонтальную полосу указателя поворота.
        for (int I=0;I<2;++I) for (int J=0;J<2;++J)
        {
            const int W=I ? 18 : 32,H=J ? 8 : 20;
            const bool Lit=!I && !J;
            Grid(Lit ? Light : M,W,H,[&](double U,double V)
            {
                const int K=int(std::lround(W*U)),L=int(std::lround(H*V));
                const double X=2.*U-1.,Z=2.*V-1.;
                const double A=I ? X : 2.*std::abs(X)-1.;
                const double R=A*A+Z*Z;
                const double Bowl=(1.-A*A)*(1.-Z*Z);
                const double Ring=std::exp(-38.*(R-.58)*(R-.58));
                const double Socket=std::exp(-17.*R);
                const double Edge=Coachwork::Step(0.,.15,1.-std::max(std::abs(X),std::abs(Z)));
                const double Rib=J ? .045*((K+2*L)%3) : .062*(K%2)+.028*(L%2);
                const double D=.21+Rib+(J ? .02*(L%2) : .46*Bowl-.15*Ring-.21*Socket);
                const double G=(.72+(J ? .17 : .22*Bowl+.36*Ring-.46*Socket)-3.1*Rib)*(.45+.55*Edge);
                auto P=Lens(I ? .582+.409*U : .009+.566*U,J ? .773+.212*V : .015+.746*V,
                            .42,D,I ? Orange : J ? Scarlet : Cherry,G);
                if (Lit) {P.UV[0]=float(U); P.UV[1]=float(1.-V);}
                return P;
            },Side>0);
        }
    }

    void Lid() const
    {
        Shell();
        // Вишнёвая панель с тонкими горизонтальными рисками под лаком.
        // Каждое наружное окно крышки наклонено вместе с разъёмом двери.
        Grid(M,36,40,[&](double U,double V)
        {
            const double W=.5-20.9/(2.*(43.9+9.4*V));
            const double Groove=std::lround(40.*V)%2;
            const double Crown=16.*U*(1.-U)*V*(1.-V);
            return Lens(.5+W*(2.*U-1.),V,.52,.11+.012*Groove-.15*Crown,{0x300407,.155f,.09f},
                        .64+.16*Groove+.19*V+.14*(1.-Crown));
        },true);
        for (int S:{-1,1})
        {
            const auto Pane=[&](double A,double B,double D,Finish F,double G=1.)
            {
                return Lens(.5+S*(.5-(20.73-A)/(2.*(43.9+9.4*B))),B,.52,D,F,G);
            };
            // Стык красной секции с центральной панелью. Скос
            // узкого бортика даёт отдельный блик вдоль косой кромки.
            for (int K=0;K<4;++K)
                Grid(M,22,4,[&](double U,double V)
                {
                    constexpr double Width[]={0.,.08,.19,.31,.39};
                    constexpr double Depth[]={.15,.003,-.052,-.013,.12};
                    const int Q=int(4.*V);
                    const double A[]={U,1.,1.-U,0.},B[]={0.,U,1.,1.-U};
                    const double D=Width[Q];
                    return Pane(std::lerp(-.11+D,20.8-D,A[K]),std::lerp(D/15.46,1.-D/15.46,B[K]),
                                Depth[Q],Q==2 ? Finish{0x51080b,.145f,.12f} : Burgundy);
                },S>0);
            // Задний ход вписан в красную секцию без перекрытых граней.
            constexpr double Y[]={0.,6.2,14.6,20.68},Z[]={0.,.104,.745,1.};
            for (int I=0;I<3;++I) for (int J=0;J<3;++J)
            {
                const bool White=I==1 && J==1;
                const int W=White ? 18 : 10,H=J==1 ? 22 : 6;
                Grid(M,W,H,[&](double U,double V)
                {
                    const int K=int(std::lround(U*W)),L=int(std::lround(V*H));
                    const double B=std::lerp(Z[J],Z[J+1],V);
                    const double A=std::lerp(Y[I],Y[I+1],U);
                    const double X=2.*U-1.,T=2.*V-1.;
                    const double Rib=White ? .068*(K%2)+.012*(L%2) : .044*(K%2)+.024*(L%2);
                    const double Glow=White ? .25*(1.-X*X)*(1.-T*T) : J==2 ? .2 : .06;
                    const double Gain=White ? 1.16+Glow-3.2*Rib : .83+Glow-3.6*Rib;
                    return Pane(A,B,.061+Rib+(White ? .05 : 0.),White ? Clear : J==2 ? Scarlet : Cherry,Gain);
                },S>0);
            }
        }
    }
};

// Личинка в верхней части чёрной кнопки.
inline void Lock(FRefinedSection& M)
{
    for (int Pass=0;Pass<2;++Pass)
    {
        constexpr double Radius[]={1.,1.,.89,.81,.025},D[]={.7,-.54,-.76,-.83,-.84};
        for (int K=0;K<4;++K)
            Grid(M,32,1,[&](double U,double V)
            {
                const int J=K+int(V);
                const double A=U*2.*std::numbers::pi;
                const double Y=Radius[J]*std::cos(A),Z=Radius[J]*std::sin(A);
                const double H=Pass ? 85.14+1.14*Z : 84.17+1.61*Z+1.02*std::tanh(7.*Z);
                return At((Pass ? 1.14 : 1.66)*Y,H,D[J]-(Pass ? .52 : 0.),
                          Pass ? (K==2 ? Rubber : Silver) : Ebony);
            },true);
    }
    Grid(M,1,1,[](double U,double V){return At(.21*(2.*U-1.),84.49+1.26*V,-1.39,Rubber);},true);
}

inline void Script(FRefinedSection& M,double Y,std::string_view Text,double Step)
{
    struct Knot {double A,B;};
    for (std::size_t I=0;I<Text.size();++I)
    {
        const double Base=Y+Step*(I-.5*(Text.size()-1));
        const auto Stroke=[&](std::initializer_list<Knot> Path)
        {
            auto A=*Path.begin();
            for (auto B=Path.begin()+1;B!=Path.end();++B)
            {
                const double DX=B->A-A.A,DZ=B->B-A.B,L=std::hypot(DX,DZ);
                // Тёмный кант и отдельный полукруглый хромовый штрих.
                for (int Layer=0;Layer<2;++Layer)
                    Grid(M,1,6,[&](double U,double V)
                    {
                        const double Angle=std::numbers::pi*V;
                        const double R=(Layer ? .163 : .274)*std::cos(Angle)/L;
                        const double T=U+(U-.5)*(Layer ? .20 : .36)/L;
                        const double H=std::lerp(A.B,B->B,T)+DX*R;
                        const double X=std::lerp(A.A,B->A,T)-DZ*R+.31*H;
                        const double Depth=Layer ? -.25-.21*std::sin(Angle) : .18-.52*std::sin(Angle);
                        return At(Base+Step*.414*X,83.74+1.49*H,Depth,Layer ? Silver : Rubber);
                    });
                A=*B;
            }
        };
        const auto Dot=[&](double X,double Z)
        {
            Grid(M,16,4,[&](double U,double V)
            {
                const double T=U*2.*std::numbers::pi;
                constexpr double R[]={.48,.46,.33,.27,.02},D[]={.25,-.28,-.34,-.43,-.47};
                const int J=int(V*4.);
                return At(Base+X+R[J]*std::cos(T),83.74+Z+R[J]*std::sin(T),
                          D[J],J<2 ? Rubber : Silver);
            },true);
        };
        switch (Text[I])
        {
        case 'L': Stroke({{-.91,1},{-.91,-1},{.91,-1}}); break;
        case 'A': Stroke({{-.96,-1},{-.05,1},{.17,1},{.92,-1}}); Stroke({{-.62,-.35},{.56,-.35}}); break;
        case 'D': Stroke({{-.86,1},{.48,1},{.87,.56},{.87,-.6},{.48,-1},{-.86,-1},{-.86,1}}); break;
        case 'S': Stroke({{.86,1},{-.55,1},{-.87,.68},{-.87,.29},{-.52,0},{.56,0},
                          {.87,-.3},{.87,-.68},{.57,-1},{-.84,-1}}); break;
        case 'M': Stroke({{-.94,-1},{-.94,1},{.03,-.41},{.94,1},{.94,-1}}); break;
        case 'R': Stroke({{-.87,-1},{-.87,1},{.56,1},{.87,.7},{.87,.28},{.55,.03},
                          {-.85,.03}}); Stroke({{.02,.02},{.94,-1}}); break;
        case '1': Stroke({{-.75,.6},{-.17,1},{-.17,-1}}); Dot(.82,-1.27); break;
        case '5': Stroke({{.87,1},{-.84,1},{-.84,.02},{.51,.02},{.88,-.32},{.88,-.67},
                          {.54,-1},{-.87,-1}}); break;
        case 'i': Stroke({{-.26,-1},{-.26,.41}}); Dot(.07,1.45); break;
        }
    }
}

inline bool Donor(const FVertex& V)
{
    using Coachwork::FrontTrim::Match;
    const auto [X,Y,Z]=Vintage::Point(V);
    if (X> -192. || std::abs(Y)<30. || std::abs(Y)>67. || Z<58. || Z>84.) return false;
    return Match(V,.59,.04) || Match(V,.27,.22) || Match(V,.23,.44) || Match(V,.20,.34) ||
           (Match(V,.45,0.) && V.Color[0]==2) || (Match(V,.35,0.) && V.Color[0]==3);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=-1 && Panel!=0 && Panel!=14) return true;
    if (Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Slot)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Slot) return &Storage[I];
        return nullptr;
    };
    auto* Trim=Find(1);
    if (!Trim) return false;
    if (Panel!=14)
    {
        auto* Lit=Find(4);
        auto* Cover=Find(5);
        if (!Lit || !Cover) return false;
        Vintage::Remove(*Trim,Donor);
        // У цельного автомобиля MI_4 спойлера и MI_5 фар сохраняются.
        const auto Rear=[](const FVertex& V)
        {
            return V.Position[0]<-190.f && std::abs(V.Position[1])>30.f &&
                   V.Position[2]>58.f && V.Position[2]<84.f;
        };
        Vintage::Remove(*Lit,Rear);
        Vintage::Remove(*Cover,Rear);
        for (int Side:{-1,1}) Unit{Side,*Trim}.Wing(*Lit,*Cover);
    }
    if (Panel!=0)
    {
        Unit{0,*Trim}.Lid();
        Lock(*Trim);
        Script(*Trim,-45.5,"LADA 15i",3.55);
        Script(*Trim,46.8,"SAMARA",3.91);
    }
    for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
    return true;
}
}
