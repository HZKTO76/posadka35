// ВАЗ-2114. Сменный фартук на штатных точках крепления заднего бампера.
// Выпуск остаётся частью кузова при отделении панели 3.
#pragma once
#include "P35TorpBumpers.h"

namespace PosadkaBake::TorpRearKit
{
using TorpBumpers::Bumper;
using TorpBumpers::Vertex;
using TorpBody::Finish;
using TorpBody::Grid;
using TorpBody::Step;

constexpr Finish Rubber{0x060709,.68f,.025f},Graphite{0x101215,.48f,.095f},
    Edge{0x191c20,.39f,.12f},Cavity{0x020203,.78f,.015f};

struct Apron
{
    bool Sprint;
    static constexpr int Bottom=int(std::size(Bumper::Levels))-1;
    static constexpr int Border=23,VentIn=42,VentOut=56;
    // До углов, а также в плоскости отбортовки у арки сохраняем шаг
    // штатной сетки. На стыках материалов совпадают даже точки загиба.
    FVertex Surface(int I,int J) const
    {
        auto P=Bumper{false}.At(I,J,false);
        const int K=std::abs(I);
        if (K>=Bumper::Wall-2 || J<=17) return P;
        const double Y=P.Position[1],A=std::abs(Y);
        const double Wrap=1.-Step(Bumper::Corner+1,Bumper::Wall-2,K);
        const double Angle=std::clamp((K-Bumper::Face)/23.,0.,1.)*std::numbers::pi*.5;
        const double Z=Bumper::Levels[J].Z;
        // Верх трубы на Y=42 доходит до 22,63 см. Подъём повторяет
        // радиус наконечника и продолжается на нижнюю внутреннюю полку.
        const double D=std::abs(Y-42.);
        const double Drop=std::lerp(-.25+.09*D*D,Sprint ? 5.95 : 2.51,Step(2.8,7.,D));
        const double Skirt=1.-Step(21.5,37.,Z);
        P.Position[2]-=float(Wrap*Skirt*Drop);
        double Inset=-(Sprint ? 1.60 : .94)*Skirt;
        if (Sprint)
        {
            // Наклонный щиток с приподнятым краем и сужением у верхних углов.
            const double Mouth=1.-Step(31.,35.14,A+1.8*(1.-Step(22.,29.,J)));
            Inset+=Mouth*(1.93*Step(21.,27.,J)+3.25*Skirt);
            // Прорези на закруглениях выполнены в самой оболочке.
            // Внутри каждой две горизонтальные лопатки с завальцовкой.
            const double Channel=Step(VentIn-1,VentIn+2,K)*(1.-Step(VentOut-2,VentOut+1,K));
            const double Slats=1.22*Step(27.,29.,J)*(1.-Step(29.,32.,J))+
                               1.13*Step(32.,34.,J)*(1.-Step(34.,37.,J));
            Inset+=Channel*(2.05*Step(22.,26.,J)*(1.-Step(37.,40.,J))-Slats);
        }
        P.Position[0]+=float(Wrap*Inset*std::cos(Angle));
        P.Position[1]-=float((I<0 ? -1. : 1.)*Wrap*Inset*std::sin(Angle));
        return P;
    }

    // Рассеиватель, кантик и посадочное гнездо образуют одну сетку.
    // Поперечная кривизна повторяет бампер, внешний конец слегка приподнят.
    void Reflector(FRefinedSection& Trim,int Side) const
    {
        constexpr Finish Garnet{0x480205,.24f,.11f},Ruby{0x980406,.18f,.13f},
                         Flash{0xec1c14,.17f,.16f};
        struct Rim { double Margin,Depth; Finish F; };
        constexpr Rim Band[]={{.78,-.57,Rubber},{.74,.20,Rubber},{.61,.35,Graphite},
            {.40,.35,Rubber},{.31,.30,Garnet},{.22,.49,Garnet},{.10,.56,Ruby},{0.,.60,Ruby}};
        constexpr int B=int(std::size(Band))-1,W=2*B+40,H=2*B+8;
        Grid(Trim,W,H,[&](double U,double V)
        {
            const int I=int(std::lround(W*U)),J=int(std::lround(H*V));
            const int L=std::min(I,W-I),T=std::min(J,H-J);
            const auto R=Band[std::min({B,L,T})];
            const double Y0=L<B ? (I<B ? -1. : 1.)*(7.2+Band[L].Margin) : (I-W*.5)*.36;
            const double Z0=T<B ? (J<B ? 1. : -1.)*(1.12+Band[T].Margin) : (H*.5-J)*.28;
            const double S=Y0*(1.-.091*std::pow(std::abs(Z0)/1.9,4.));
            const double Y=53.4+S;
            const double Z=40.2+.095*S+Z0*(1.-.24*Step(3.,8.,std::abs(S)));
            const bool Bright=L>B && T>B && (I+J)%2;
            // Линейная поправка по высоте удерживает рамку на скате фартука.
            const double X=-197.2+5.3*Y*Y/4096.+1.91-.169*(Z-40.2);
            return Vertex(X-R.Depth-(Bright ? .055 : 0.),Side*Y,Z,Bright ? Flash : R.F);
        },Side<0);
    }

    // Ребро охватывает нижнюю кромку. При переходе на полку выпуск
    // профиля меняет направление с продольного на вертикальное.
    void Fin(FRefinedSection& Trim,int I) const
    {
        struct Bevel {double Y,Factor;};
        constexpr Bevel Arc[]={{-.59,0.},{-.48,.12},{-.34,.92},{-.28,.982},{-.20,1.},
                               {.20,1.},{.28,.982},{.34,.92},{.48,.12},{.59,0.}};
        constexpr int N=int(std::size(Arc))-1,First=24;
        Grid(Trim,N,Bottom-First,[&](double U,double V)
        {
            const auto R=Arc[std::lround(N*U)];
            const int J=First+int(std::lround((Bottom-First)*V));
            const auto [X,Y,Z]=Vintage::Point(Surface(I,J));
            const double T=Step(41.,49.,J)*std::numbers::pi*.5;
            const double Height=Step(First,39.,J)*(1.-Step(48.,Bottom,J));
            const double D=-.24+R.Factor*Height;
            return Vertex(X+.002588*Y*R.Y-3.61*D*std::cos(T),Y+R.Y,
                          Z-1.24*D*std::sin(T),R.Factor>.97 ? Edge : Graphite);
        });
    }

    enum class Skin { Colour,Seal,Hem,Shield,Louvre };
    void Build(FRefinedSection& Paint,FRefinedSection& Trim) const
    {
        constexpr int End=Bumper::End;
        const auto Band=[&](int Left,int Right,int Top,int Base,Skin Type)
        {
            Grid(Type==Skin::Colour ? Paint : Trim,Right-Left,Base-Top,[&](double U,double V)
            {
                const int I=Left+int(std::lround(U*(Right-Left))),J=Top+int(std::lround(V*(Base-Top)));
                auto P=Surface(I,J);
                if (Type==Skin::Colour) return P;
                Finish F=Graphite;
                if (Type==Skin::Seal) F=J==16 ? Graphite : Rubber;
                if (Type==Skin::Hem) F=J==47 ? Edge : Rubber;
                if (Type==Skin::Shield && (J<26 || std::abs(I)>=Border-1)) F=Rubber;
                if (Type==Skin::Louvre)
                    F=J==29 || J==34 ? Edge : J==30 || J==35 ? Graphite : Cavity;
                Vintage::FinishVertex(P,F);
                return P;
            });
        };
        Band(-End,End,0,15,Skin::Colour);
        Band(-End,End,15,18,Skin::Seal);
        if (Sprint)
        {
            Band(-End,End,18,23,Skin::Colour);
            Band(-Border,Border,23,Bottom,Skin::Shield);
            for (int Side:{-1,1})
            {
                const auto Strip=[&](int A,int B,int J,int K,Skin Type)
                { Band(Side<0 ? -B : A,Side<0 ? -A : B,J,K,Type); };
                Strip(Border,VentIn,23,45,Skin::Colour);
                Strip(VentIn,VentOut,23,39,Skin::Louvre);
                Strip(VentIn,VentOut,39,45,Skin::Colour);
                Strip(VentOut,End,23,45,Skin::Colour);
                Strip(Border,End,45,Bottom,Skin::Hem);
                for (int I:{10,13,16}) Fin(Trim,I*Side);
            }
        }
        else
        {
            Band(-End,End,18,46,Skin::Colour);
            Band(-End,End,46,Bottom,Skin::Hem);
            for (int Side:{-1,1}) Reflector(Trim,Side);
        }
    }
};

inline bool Apply(int Style,FRefinedSection& Paint,FRefinedSection& Trim)
{
    if (Style<1 || Style>2) return false;
    Paint={};
    Trim={};
    Apron{Style==2}.Build(Paint,Trim);
    TorpBody::FinishFaces(Paint);
    TorpBody::FinishFaces(Trim);
    return true;
}
}
