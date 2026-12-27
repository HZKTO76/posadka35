// ВАЗ-11183. Общий прозрачный рассеиватель, отдельные отражатели
// ближнего и дальнего света, указатель поворота у крыла.
#pragma once
#include "P35KalinaShape.h"

namespace PosadkaBake::KalinaLights
{
using KalinaShape::Finish;
using KalinaShape::Grid;
using KalinaShape::Lamp;
constexpr double Tau=2.*std::numbers::pi;
constexpr Finish Seal{0x020304,.61f,.02f},Case{0x101116,.47f,.05f},
    Graphite{0x0d1014,.29f,.32f},Smoke{0x25282d,.35f,.43f},
    Rim{0xb4babe,.16f,.83f},Silver{0x8e9596,.22f,.79f},Flare{0xd3d7d4,.16f,.75f},
    Shade{0x52585a,.28f,.62f},Honey{0xf07b0b,.22f,.31f},Amber{0xe15003,.18f,.18f},
    Copper{0x8a2704,.24f,.41f},Clear{0xc1ccd1,0.f,0.f},Bulb{0x424c50,0.f,0.f};

struct Unit
{
    int S,Style;
    FRefinedSection& Trim;
    FRefinedSection& Light;
    FRefinedSection& Cover;
    static constexpr double Split=.361,Turn=.725,Base=.113;

    FVertex At(double U,double V,double Depth,Finish F) const
    {
        const auto P=Lamp(S,U,V);
        FVertex A{{float(P.X-Depth),float(P.Y),float(P.Z)},{},{},{}};
        Vintage::FinishVertex(A,F);
        return A;
    }
    static FVertex UV(FVertex P,double U,double V)
    {
        P.UV[0]=float(U);
        P.UV[1]=float(1.-V);
        return P;
    }

    void Housing() const
    {
        // Герметик идёт точно по шву с крылом и решёткой. Полка
        // под внешним стеклом отделена от стенок корпуса фаской.
        struct Cut {double W,D; Finish F;};
        constexpr Cut Border[]={{0.,6.4,Case},{0.,.48,Seal},{0.,.14,Seal},
            {.08,.046,Seal},{.21,.034,Seal},{.31,.083,Case},{.39,.15,Shade},
            {.46,.22,Rim},{.54,.81,Silver},{.62,1.45,Shade}};
        for (int K=0;K<4;++K)
        {
            Grid(Trim,K%2 ? 20 : 48,int(std::size(Border))-1,[&](double U,double V)
            {
                const auto P=Border[std::lround(V*(std::size(Border)-1))];
                const double L=P.W/37.,B=P.W/14.;
                const double X=std::lerp(L,1.-L,U),Y=std::lerp(B,1.-B,U);
                const double I=K==0 ? X : K==1 ? 1.-L : K==2 ? 1.-X : L;
                const double J=K==0 ? B : K==1 ? Y : K==2 ? 1.-B : 1.-Y;
                return At(I,J,P.D,Style==2 && P.W>.34 ? Graphite : P.F);
            },S<0);
        }
        Grid(Trim,24,10,[&](double U,double V){return At(U,V,6.4,Case);},S>0);
        Grid(Cover,48,20,[&](double U,double V)
        {
            const double Bow=4.2*U*(1.-U)*V*(1.-V);
            return UV(At(U,V,-Bow,Clear),U,V);
        },S<0);
        // Рифлёная полочка под чашами и тонкие вертикальные разделители.
        Grid(Trim,160,5,[&](double U,double V)
        {
            const double Rib=std::cos(80.*Tau*U);
            return At(.014+.972*U,std::lerp(.033,Base,V),1.05+.22*V+.046*Rib,
                Style==2 ? (Rib>0. ? Smoke : Graphite) : (Rib>0. ? Rim : Silver));
        },S<0);
        for (double U0:{Split,Turn})
            Grid(Trim,6,18,[&](double U,double V)
            {
                const double Q=2.*U-1.;
                return At(U0+Q*.006,std::lerp(Base,.964,V),.48+.99*Q*Q,
                    Style==2 ? Graphite : std::abs(Q)<.35 ? Rim : Shade);
            },S<0);
    }

    // В координатах стекла ближняя чаша наклонена против подъёма
    // капота. В проекции спереди её кромка круглая, у дальнего света
    // она вытянута по горизонтали и приподнята к ближней лампе.
    struct Focus
    {
        double U,V,Width,Height,Tilt;
    };
    void Reflector(Focus F,bool Low) const
    {
        constexpr int Count=64;
        struct Ray {double A,B,Radius;};
        Ray Rays[Count+1];
        for (int I=0;I<=Count;++I)
        {
            const double Angle=Tau*(I%Count)/Count,C=std::cos(Angle),D=std::sin(Angle);
            const double R=std::max(std::abs(C),std::abs(D));
            const double A=std::lerp(Low ? Split : .014,Low ? Turn : Split,.5+.5*C/R)-F.U;
            const double B=std::lerp(Base,.964,.5+.5*D/R)-F.V;
            const double X=A/F.Width,Y=(B-F.Tilt*X)/F.Height;
            const double H=Low ? std::hypot(X,Y) : std::pow(std::pow(std::abs(X),2.6)+std::pow(std::abs(Y),2.6),1./2.6);
            Rays[I]={A/H,B/H,H};
        }
        struct Band {double Radius,Depth; Finish F;};
        constexpr Band Collar[]={{1.045,1.15,Shade},{1.031,1.02,Case},{1.021,.83,Silver},
            {.999,.73,Rim},{.975,.746,Flare},{.956,.86,Silver},{.948,1.17,Shade}};
        Grid(Trim,Count,int(std::size(Collar)),[&](double U,double V)
        {
            const auto Q=Rays[std::lround(U*Count)];
            const int K=int(std::lround(V*std::size(Collar)));
            const auto P=K ? Collar[K-1] : Band{Q.Radius,1.27,Silver};
            const auto Material=Style!=2 ? P.F : (K==4 ? Smoke : Graphite);
            return At(F.U+P.Radius*Q.A,F.V+P.Radius*Q.B,P.Depth,Material);
        },S<0);
        // Полированные сектора параболического отражателя. В центре
        // чаша уходит под цоколь, по краю подходит к ободку маски.
        Grid(Trim,Count,14,[&](double U,double V)
        {
            const auto Q=Rays[std::lround(U*Count)];
            const double R=1.-.92*V;
            const double Groove=std::cos(16.*Tau*U)*(.72+.28*std::cos(7.*Tau*V));
            const double Depth=1.17+4.24*(1.-R*R)+.145*Groove*R*(1.-R)*4.;
            return At(F.U+.948*R*Q.A,F.V+.948*R*Q.B,Depth,
                Groove>.15 ? Flare : Groove<-.44 ? Silver : Rim);
        },S<0);
        const auto Pin=std::uint32_t(Trim.Vertices.size()),Start=Pin-Count-1;
        auto Center=At(F.U,F.V,5.41,Silver);
        Center.Normal[0]=1.f;
        Trim.Vertices.push_back(Center);
        for (unsigned I=0;I<Count;++I)
            Trim.Indices.insert(Trim.Indices.end(),{Pin,Start+I+(S>0),Start+I+(S<0)});
    }

    void Socket(Focus F,double Scale,bool Signal) const
    {
        // Ось лампы параллельна продольной оси кузова. У поворотника
        // наклон наружного стекла особенно велик, колба остаётся круглой.
        const auto Center=Lamp(S,F.U,F.V);
        auto Polar=[&](double U,double R,double D,Finish Material)
        {
            const double A=R*Scale*std::cos(Tau*U),B=R*Scale*std::sin(Tau*U);
            return KalinaShape::Metal({Center.X-D,Center.Y+S*A,Center.Z+B},Material);
        };
        struct Ring {double R,D; Finish F;};
        constexpr Ring Sleeve[]={{1.52,5.52,Case},{1.52,4.67,Shade},{1.46,4.53,Rim},
            {1.26,4.47,Silver},{1.19,4.54,Seal},{1.08,4.52,Case},{1.05,4.13,Shade},
            {1.12,4.04,Rim},{1.07,3.96,Silver},{.86,3.92,Seal}};
        Grid(Trim,32,int(std::size(Sleeve))-1,[&](double U,double V)
        {
            const auto R=Sleeve[std::lround(V*(std::size(Sleeve)-1))];
            return Polar(U,R.R,R.D,R.F);
        },S<0);
        constexpr Ring Globe[]={{.88,4.01,Copper},{.9,3.7,Amber},{1.04,3.41,Honey},
            {1.09,3.18,Amber},{1.07,2.83,Amber},{.93,2.54,Honey},{.72,2.32,Amber},
            {.45,2.18,Honey},{.19,2.12,Amber},{.07,2.11,Amber}};
        auto& M=Signal ? Trim : Light;
        Grid(M,32,int(std::size(Globe))-1,[&](double U,double V)
        {
            const auto R=Globe[std::lround(V*(std::size(Globe)-1))];
            auto P=Polar(U,R.R,R.D,Signal ? R.F : Bulb);
            return Signal ? P : UV(P,.5+.45*R.R*std::cos(Tau*U),.5+.45*R.R*std::sin(Tau*U));
        },S<0);
        const auto Cap=std::uint32_t(M.Vertices.size()-33);
        for (unsigned I=1;I<31;++I)
            M.Indices.insert(M.Indices.end(),{Cap,Cap+I+(S>0),Cap+I+(S<0)});
    }

    void Indicator() const
    {
        // Отдельная янтарная секция над гранёным нижним отражателем.
        // У «Хрусталя» и «Графита» цвет даёт только колба.
        constexpr Focus Signal{.853,.672,0.,0.,0.};
        Grid(Trim,40,32,[&](double U,double V)
        {
            const double I=std::lerp(Turn,.986,U),J=std::lerp(Base,.964,V);
            const double A=(I-Signal.U)/.125,B=(J-Signal.V)/.283;
            const double R=A*A+B*B;
            const double Facet=.113*std::cos(10.*Tau*U)+.083*std::cos(8.*Tau*V);
            const double Bowl=4.35*std::pow(std::max(0.,1.-R),1.58);
            const bool Dark=Style==2 && (R>1.14 || U<.065 || U>.94);
            const auto F=Dark ? Graphite : !Style && R<1.14 ? (Facet>0. ? Honey : Copper) :
                Facet>.06 ? Flare : Facet<-.13 ? Shade : Silver;
            return At(I,J,1.27+Bowl+Facet,F);
        },S<0);
        Socket(Signal,1.15,true);
    }
};

inline void Build(int S,int Style,FRefinedSection& Trim,FRefinedSection& Light,FRefinedSection& Cover)
{
    const Unit Block{S,Style,Trim,Light,Cover};
    constexpr Unit::Focus Low{.531,.543,.146,.378,-.063},High{.205,.522,.126,.267,.033};
    Block.Housing();
    Block.Reflector(Low,true);
    Block.Reflector(High,false);
    Block.Socket(Low,1.,false);
    Block.Socket(High,.82,false);
    Block.Indicator();
}
}
