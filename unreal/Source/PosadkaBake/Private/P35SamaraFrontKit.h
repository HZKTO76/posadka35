// Передний обвес 2108, 2109, 21099. Верх, пояс и отдельное крепление
// номерного знака остаются штатными. Съёмная юбка строится от шва пояса.
#pragma once
#include "P35SamaraBumpers.h"
#include "../../Posadka35/PosadkaSamaraParts.h"

namespace PosadkaBake::SamaraFrontKit
{
using SamaraBumpers::Shell;
using SamaraBumpers::Vertex;
using SamaraBumpers::Rubber;
using SamaraBumpers::Shadow;
using SamaraBumpers::Rib;
using Coachwork::FrontTrim::Finish;
constexpr Finish Gunmetal{0x191c20,.38f,.38f},Edge{0x33373a,.33f,.51f},
    Bezel{0x82898e,.19f,.86f},Glass{0xafb8b4,.14f,.35f},Prism{0x454f52,.18f,.48f},
    Lip{0x08090b,.52f,.027f};

struct Apron
{
    Shell Stock;
    bool Sprint;
    FRefinedSection& Paint;
    FRefinedSection& Trim;
    FRefinedSection* Lamps=nullptr;
    static constexpr int Top=3,Bottom=11,Left=15,Right=18,Outer=27,Split=16;
    struct Section {double Z,D;};

    Section Profile(int J) const
    {
        constexpr Section Street[]={{45.86,0},{45.43,.19},{44.2,.33},{41.65,.44},
            {28.05,.44},{27.51,.63},{26.04,1.01},{24.28,1.17},{23.5,1.01},{23.16,.83},
            {23.07,.62},{22.91,.05},{22.68,-.23},{22.32,-.25},{22.11,.06},{21.99,1.04},{21.88,6.58}};
        constexpr Section Sport[]={{45.86,0},{45.49,.24},{44.04,.17},{42.47,-.12},
            {23.82,-.12},{23.12,.26},{22.31,.29},{20.81,-.56},{19.31,-1.13},{18.84,-1.25},
            {18.67,-1.29},{18.52,-3.61},{18.26,-4.02},{17.65,-4.08},
            {17.31,-3.79},{17.12,-2.41},{16.94,6.58}};
        const auto* Shape=Sprint ? Sport : Street;
        if (J<=Top) return Shape[J];
        if (J>=Bottom) return Shape[J-Bottom+4];
        return {std::lerp(Shape[3].Z,Shape[4].Z,double(J-Top)/(Bottom-Top)),Shape[3].D};
    }
    static constexpr int Last=Split+7;

    struct Opening {double L,R;};
    Opening Span(int S,double V) const
    {
        if (!S)
        {
            const double W=Sprint ? 39.01+1.98*V : 34.76+1.11*V;
            return {-W,W};
        }
        const auto L=Sprint ? 44.55+1.67*V : 45.94-.32*V;
        const auto R=Sprint ? 67.17+.71*V : 66.67+.31*V;
        return S>0 ? Opening{L,R} : Opening{-R,-L};
    }
    double Side(int I,double V) const
    {
        const auto A=Span(0,V),B=Span(1,V);
        if (I<=Left) return A.R*I/Left;
        if (I<=Right) return std::lerp(A.R,B.L,double(I-Left)/(Right-Left));
        if (I<=Outer) return std::lerp(B.L,B.R,double(I-Right)/(Outer-Right));
        return 70.;
    }
    static double Nose(double Y) {return 205.77-1.54*(Y/70.)*(Y/70.);}
    static FVertex Tint(double X,double Y,double Z,double U)
    {
        return {{float(X),float(Y),float(Z)},{},{float(U),float((Z-15.)/46.)},{255,255,255,255}};
    }

    FVertex Skin(int I,int J,bool Lower) const
    {
        using Coachwork::Step;
        const int K=std::abs(I),S=I<0 ? -1 : 1;
        const auto [X0,Y0,Z0]=Vintage::Point(Stock.At(I,16,true));
        const auto [H,D]=Profile(J);
        const double W=std::clamp(double(K-Shell::Corner)/(Shell::Side-Shell::Corner),0.,1.);
        const double Blend=std::min(1.,double(J)/Top);
        const double T=std::clamp(1.-2.*(J-Top)/(Bottom-Top),-1.,1.);
        const double Angle=std::clamp(double(K-Shell::Face)/(Shell::Corner-Shell::Face),0.,1.)*
            .5*std::numbers::pi;
        const double Damping=1.-.84*Step(.01,.97,W);
        const double Y=K<=Shell::Face ? std::lerp(Y0,S*Side(K,T),Blend) :
            Y0-S*D*std::sin(Angle)*Damping;
        const double X=K<=Shell::Face ? std::lerp(X0,Nose(Y),Blend)-D :
            X0-D*std::cos(Angle);
        const double Z=H+(Z0-45.86)*(1.-(Z0>45.86 ? Blend : Step(0.,9.,J)))+
            (Sprint ? 2.18 : .33)*Step(0.,1.,W)*Step(44.,55.,68.-H);
        const double F=double(I+Shell::End)/(2*Shell::End);
        if (Lower) return Vertex(X,Y,Z,J==Split ? Shadow : J==Split+2 ? Rib : Lip);
        return Tint(X,Y,Z,F);
    }

    // Проёмы вырезаны из одной сетки. Не оставляем внутри ни старых
    // полигонов, ни неиспользуемых вершин для симуляции повреждений.
    void Envelope() const
    {
        const int E=Shell::End;
        Vintage::Grid(Paint,2*E,12,[&](double U,double V)
            {return Stock.At(int(std::lround(U*2*E))-E,int(std::lround(12*V)),false);},true);
        FRefinedSection Blank;
        Vintage::Grid(Blank,2*E,Split,[&](double U,double V)
            {return Skin(int(std::lround(U*2*E))-E,int(std::lround(V*Split)),false);},true);
        std::vector<std::uint32_t> Map(Blank.Vertices.size(),UINT32_MAX);
        for (int J=0;J<Split;++J) for (int I=-E;I<E;++I)
        {
            const int K=I<0 ? -I-1 : I;
            if (J>=Top && J<Bottom && (K<Left || (K>=Right && K<Outer))) continue;
            for (int L=0;L<6;++L)
            {
                const auto N=Blank.Indices[(J*2*E+I+E)*6+L];
                if (Map[N]==UINT32_MAX)
                {
                    Map[N]=std::uint32_t(Paint.Vertices.size());
                    Paint.Vertices.push_back(Blank.Vertices[N]);
                }
                Paint.Indices.push_back(Map[N]);
            }
        }
        Vintage::Grid(Trim,2*E,Last-Split,[&](double U,double V)
            {return Skin(int(std::lround(U*2*E))-E,Split+int(std::lround(V*(Last-Split))),true);},true);
    }

    struct Coord {double U,V;};
    struct Port
    {
        const Apron& A;
        int S;
        int Width() const {return S ? Outer-Right : Left*2;}
        int Count() const {return 2*(Width()+Bottom-Top);}
        Coord Border(int Index) const
        {
            constexpr int H=Bottom-Top;
            const auto W=Width();
            if (Index<W) return {2.*Index/W-1.,-1.};
            if (Index<W+H) return {1.,2.*(Index-W)/H-1.};
            if (Index<2*W+H) return {1.-2.*(Index-W-H)/W,1.};
            return {-1.,1.-2.*(Index-2*W-H)/H};
        }
        double Norm(Coord C) const
        {
            const int Power=S ? A.Sprint ? 8 : 4 : 8;
            return std::pow(std::pow(C.U,Power)+std::pow(C.V,Power),1./Power);
        }
        FVertex At(Coord C,double D,Finish F,bool Colour=false) const
        {
            const auto B=A.Span(S,C.V);
            const double Y=std::lerp(B.L,B.R,.5+.5*C.U);
            const double Z=std::lerp(A.Profile(Bottom).Z,A.Profile(Top).Z,.5+.5*C.V);
            const double X=Nose(Y)-A.Profile(Top).D-D;
            return Colour ? Tint(X,Y,Z,.5+.5*Y/82.) : Vertex(X,Y,Z,F);
        }
        void Wall() const
        {
            struct Row {double Scale,Depth;Finish F;};
            constexpr Row Profile[]={{1.,0.,Rubber},{.954,-.063,Rubber},{.913,.04,Rubber},
                {.88,.39,Rubber},{.866,.61,Shadow},{.843,.81,Rib},{.82,1.26,Rubber},
                {.789,3.94,Shadow},{.756,4.26,Shadow}};
            const auto Section=[&](int Start,int End,bool Colour)
            {
                Vintage::Grid(Colour ? A.Paint : A.Trim,Count(),End-Start,[&](double U,double V)
                {
                    const auto B=Border(int(std::lround(U*Count())));
                    const auto J=Start+int(std::lround(V*(End-Start)));
                    const auto R=Profile[J];
                    const auto Q=J ? R.Scale/Norm(B) : 1.;
                    return At({B.U*Q,B.V*Q},R.Depth,R.F,Colour);
                });
            };
            Section(0,3,true);
            Section(3,8,false);
            // Замкнутая задняя стенка канала. Кольца продолжают контур
            // раструба и ограничивают длину рёбер при деформации.
            const int N=S ? 2 : 6;
            auto& M=A.Trim;
            Vintage::Grid(M,Count(),N,[&](double U,double V)
            {
                const auto B=Border(int(std::lround(U*Count())));
                const double Q=.756*(1.-V*N/(N+1))/Norm(B);
                return At({B.U*Q,B.V*Q},4.26,Shadow);
            });
            const auto Center=std::uint32_t(M.Vertices.size()),First=Center-Count()-1;
            auto Cap=At({0.,0.},4.26,Shadow);
            Cap.Normal[0]=1.f;
            M.Vertices.push_back(Cap);
            for (int I=0;I<Count();++I)
                M.Indices.insert(M.Indices.end(),{Center,First+I+1,First+I});
        }

        // Длина каждого прутка по внутреннему контуру воздуховода.
        void Lattice() const
        {
            for (int Tilt:{-1,1}) for (int N=-9;N<=9;++N)
            {
                const double B=.104*N,M=.31*Tilt;
                const auto Hit=[&](double V){return Norm({B+M*V,V})<.807;};
                const double Mid=std::clamp(-B*1.07*Tilt,-.64,.64);
                if (!Hit(Mid)) continue;
                const auto End=[&](double EdgeV)
                {
                    double In=Mid,Out=EdgeV;
                    for (int K=0;K<15;++K)
                    {
                        const auto T=(In+Out)*.5;
                        if (Hit(T)) In=T; else Out=T;
                    }
                    return Out;
                };
                const double Lo=End(-1.),Hi=End(1.);
                Vintage::Grid(A.Trim,2,6,[&](double U,double V)
                {
                    const double Z=std::lerp(Lo,Hi,V);
                    return At({B+M*Z+.009*(U-.5),Z},3.22+.105*Tilt+.12*std::abs(2.*U-1.),
                              U==.5 ? Edge : Rubber);
                });
            }
        }
        void Vanes() const
        {
            for (int J:{-1,1})
            {
                Vintage::Grid(A.Trim,Width(),4,[&](double U,double V)
                {
                    const double Depth[]={2.89,1.94,1.83,1.94,2.97};
                    const double Z=.29*J+(V-.5)*.127+(S ? .21*S*(U-.5) : 0.);
                    return At({(U*2.-1.)*.824,Z},Depth[int(V*4)],V==.5 ? Gunmetal : Rubber);
                });
            }
        }
        void Fog() const
        {
            const double Y=PosadkaSamara::FogCenter.Y*S,Z=PosadkaSamara::FogCenter.Z;
            struct Ring {double R,D;Finish F;};
            constexpr Ring Rings[]={{4.91,4.91,Shadow},{4.91,1.52,Rubber},{4.83,1.1,Rib},
                {4.58,.99,Gunmetal},{4.22,1.1,Rubber},{4.09,1.19,Bezel},
                {3.91,1.22,Bezel},{3.81,1.44,Gunmetal},{3.73,1.49,Prism}};
            Vintage::Grid(A.Trim,40,int(std::size(Rings))-1,[&](double U,double V)
            {
                const auto R=Rings[int(std::lround(V*(std::size(Rings)-1)))];
                const double T=2.*U*std::numbers::pi;
                return Vertex(Nose(Y)-R.D,Y+R.R*std::cos(T),Z+R.R*std::sin(T),R.F);
            });
            for (int Side:{-1,1})
            {
                const double PinY=Y+6.4*Side;
                Vintage::Grid(A.Trim,12,3,[&](double U,double V)
                {
                    constexpr double Width[]={.54,.54,.42,.04},Depth[]={4.86,3.89,3.73,3.71};
                    const auto I=int(std::lround(V*3));
                    const double Angle=2.*std::numbers::pi*U;
                    return Vertex(Nose(PinY)-Depth[I],PinY+Width[I]*std::cos(Angle),
                        Z+Width[I]*std::sin(Angle),I<2 ? Rubber : I==2 ? Edge : Shadow);
                });
            }
            Vintage::Grid(A.Lamps ? *A.Lamps : A.Trim,34,12,[&](double U,double V)
            {
                const double L=2.*U-1.,H=(2.*V-1.)*std::sqrt(1.-.997*L*L);
                const int K=int(std::lround(34.*U));
                const double Dome=.82*(1.-L*L-H*H);
                auto P=Vertex(Nose(Y)-1.52+Dome+(K%2)*.082,Y+L*3.78,Z+H*3.78,
                              K%2 ? Glass : Prism);
                if (A.Lamps)
                {
                    P.UV[0]=float(U);
                    P.UV[1]=float(1.-V);
                }
                return P;
            });
        }
    };

    void Build() const
    {
        Envelope();
        for (int S:{0,-1,1})
        {
            Port P{*this,S};
            P.Wall();
            if (S && !Sprint) P.Fog();
            else if (!S && Sprint) P.Lattice();
            else P.Vanes();
        }
    }
};

inline bool Apply(int Id,int Style,FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection* Lamps=nullptr)
{
    if (!Style) return true;
    if ((Id!=2 && Id!=12 && Id!=13) || Style<1 || Style>2 || Paint.Indices.empty() || Trim.Indices.empty())
        return false;
    Paint={};
    Apron{{true,Id==13},Style==2,Paint,Trim,Lamps}.Build();
    return true;
}
}
