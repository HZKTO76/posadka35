// 2114. Верхняя полка, отвороты арок и рамка номера штатные.
// Воздуховоды, оправы и нижняя кромка составляют одну съёмную панель.
#pragma once
#include "P35TorpBumpers.h"
#include "../../Posadka35/PosadkaSamaraParts.h"

namespace PosadkaBake::TorpFrontKit
{
using TorpBumpers::Bumper;
using TorpBumpers::PaintPoint;
using TorpBumpers::Shadow;
using TorpBumpers::Seal;
using TorpBumpers::Rib;
using SamaraBumpers::Vertex;
using Coachwork::FrontTrim::Finish;
using Coachwork::Step;
using Vintage::Grid;
constexpr double Tau=2.*std::numbers::pi;
constexpr Finish Rubber{0x070809,.58f,.04f},Edge{0x25282b,.38f,.28f},
    Wire{0x393e43,.39f,.62f},Chrome{0xbbc0be,.19f,.81f},Steel{0x656970,.27f,.75f},
    Lens{0xb1bfbe,.18f,.37f},Prism{0x465357,.14f,.46f};

struct Kit
{
    bool Sprint;
    FRefinedSection& Paint;
    FRefinedSection& Trim;
    FRefinedSection* Lamps;
    static constexpr int Left=22,Right=27,Outer=38,Top=21,Bottom=37,Split=42;
    static constexpr int Last=int(std::size(Bumper::Levels))-1,End=Bumper::End;
    struct Row {double Z,D;};
    struct Span {double L,R;};

    Row Shape(int J) const
    {
        constexpr Row Street[]={{38.69,.82},{38.5,.79},{38.21,.69},{37.63,.79},
            {37.15,.89},{22.55,.89},{22.06,.97},{21.53,1.05},{21.18,1.},
            {20.87,.89},{20.74,.81},{20.64,.84},{20.54,.5},{20.48,-.03},
            {20.29,-.27},{19.83,-.32},{19.53,-.23},{19.38,.18},{19.27,1.63},{19.14,8.52}};
        constexpr Row Sport[]={{38.69,.82},{38.48,.86},{37.96,.75},{37.31,.31},
            {36.84,.18},{20.47,.18},{20.1,.06},{19.61,-.25},{19.08,-.52},
            {18.77,-.68},{18.57,-.73},{18.46,-.69},{18.38,-1.15},{18.29,-2.06},
            {18.08,-2.48},{17.61,-2.53},{17.32,-2.4},{17.09,-1.8},{16.96,-.25},{16.8,7.93}};
        const auto* P=Sprint ? Sport : Street;
        if (J<17) return {Bumper::Levels[J].Z,Bumper::Levels[J].D};
        if (J<=Top) return P[J-17];
        if (J>=Bottom) return P[J-Bottom+5];
        const auto T=double(J-Top)/(Bottom-Top);
        return {std::lerp(P[4].Z,P[5].Z,T),P[4].D};
    }
    Span Mouth(int S,double H) const
    {
        if (!S)
        {
            const double Y=Sprint ? 40.-3.61*H : 34.96+.87*H;
            return {-Y,Y};
        }
        const double L=Sprint ? 47.18-2.65*H : 43.8-.21*H;
        const double R=Sprint ? 62.34-.78*H : 62.6+.21*H;
        return S>0 ? Span{L,R} : Span{-R,-L};
    }
    double Lateral(int K,double H) const
    {
        const auto A=Mouth(0,H),B=Mouth(1,H);
        if (K<=Left) return A.R*K/Left;
        if (K<=Right) return std::lerp(A.R,B.L,double(K-Left)/(Right-Left));
        if (K<=Outer) return std::lerp(B.L,B.R,double(K-Right)/(Outer-Right));
        return 64.;
    }
    static double Face(double Y) { return 214.42-6.35*Y*Y/(64.*64.); }

    FVertex Skin(int I,int J) const
    {
        const int K=std::abs(I),S=I<0 ? -1 : 1;
        const auto V=Bumper{true}.At(I,J,false);
        auto [X,Y,Z]=Vintage::Point(V);
        const auto R=Shape(J);
        if (K<=Bumper::Face && J>9)
        {
            const double H=std::clamp(1.-2.*(J-Top)/(Bottom-Top),-1.,1.);
            Y=std::lerp(Y,S*Lateral(K,H),Step(9.,17.,J));
            X=Face(Y)-R.D;
            Z=R.Z;
        }
        else if (K>Bumper::Face && K<Bumper::Wall && J>17)
        {
            const double Angle=std::min(1.,double(K-Bumper::Face)/(Bumper::Corner-Bumper::Face))*Tau*.25;
            const auto Stock=Bumper::Levels[J];
            const double Side=1.-Step(Bumper::Corner-5,Bumper::Wall-2,K);
            const double D=(Stock.D-R.D)*Side;
            X+=D*std::cos(Angle);
            Y+=S*D*std::sin(Angle)*(1.-.37*Step(Bumper::Face,Bumper::Corner,K));
            Z+=(R.Z-Stock.Z)*Side;
        }
        if (J>=Split) return Vertex(X,Y,Z,J==Split ? Shadow : J==Split+4 ? Rib : Rubber);
        return PaintPoint(X,Y,Z,.5+.5*I/End,std::clamp((Z-16.)/36.24,0.,1.));
    }

    // Сквозные вырезы вместо тёмных полигонов поверх бампера. В сетку для
    // деформации переносятся только вершины, используемые треугольниками.
    void Envelope() const
    {
        FRefinedSection Sheet;
        Grid(Sheet,End*2,Split,[&](double U,double V)
        {
            const int I=int(std::lround(2*End*U))-End,J=int(std::lround(Split*V));
            auto P=Skin(I,J);
            if (J==Split)
            {
                const auto [X,Y,Z]=Vintage::Point(P);
                P=PaintPoint(X,Y,Z,.5+.5*I/End,(Z-16.)/36.24);
            }
            return P;
        },true);
        std::vector<std::uint32_t> Used(Sheet.Vertices.size(),UINT32_MAX);
        for (int J=0;J<Split;++J) for (int I=-End;I<End;++I)
        {
            const int K=I<0 ? -I-1 : I;
            if (J>=Top && J<Bottom && (K<Left || (K>=Right && K<Outer))) continue;
            for (int N=0;N<6;++N)
            {
                const auto Index=Sheet.Indices[((J*2+1)*End+I)*6+N];
                if (Used[Index]==UINT32_MAX)
                {
                    Used[Index]=std::uint32_t(Paint.Vertices.size());
                    Paint.Vertices.push_back(Sheet.Vertices[Index]);
                }
                Paint.Indices.push_back(Used[Index]);
            }
        }
        Grid(Trim,End*2,Last-Split,[&](double U,double V)
        {
            return Skin(int(std::lround(End*2*U))-End,Split+int(std::lround((Last-Split)*V)));
        },true);
        Bumper::Plate(Trim);
    }

    struct UV {double U,V;};
    struct Duct
    {
        const Kit& B;
        int Side;
        static constexpr int Height=Bottom-Top;
        int Width() const { return Side ? Outer-Right : 2*Left; }
        int Count() const { return 2*(Height+Width()); }
        UV Border(int N) const
        {
            const int W=Width();
            if (N<W) return {-1.+2.*N/W,-1.};
            if (N<W+Height) return {1.,-1.+2.*(N-W)/Height};
            if (N<2*W+Height) return {1.-2.*(N-W-Height)/W,1.};
            return {-1.,1.-2.*(N-2*W-Height)/Height};
        }
        double Norm(UV T) const
        {
            const int Power=!Side ? 10 : B.Sprint ? 6 : 4;
            return std::pow(std::pow(T.U,Power)+std::pow(T.V,Power),1./Power);
        }
        FVertex At(UV T,double D,Finish F,bool Body=false) const
        {
            const auto Range=B.Mouth(Side,T.V);
            const double Y=std::lerp(Range.L,Range.R,.5+.5*T.U);
            const double Z=std::lerp(B.Shape(Bottom).Z,B.Shape(Top).Z,.5+.5*T.V);
            const double X=Face(Y)-B.Shape(Top).D-D;
            return Body ? PaintPoint(X,Y,Z,.5+.5*Y/82.5,(Z-16.)/36.24) : Vertex(X,Y,Z,F);
        }

        void Wall() const
        {
            struct Ring {double R,D;Finish F;};
            constexpr Ring Path[]={{1.,0.,Seal},{.964,-.09,Seal},{.927,-.026,Seal},
                {.901,.17,Seal},{.882,.54,Seal},{.869,.89,Rib},{.854,1.12,Edge},
                {.84,1.59,Rubber},{.813,3.41,Seal},{.778,6.02,Shadow},{.75,6.31,Shadow}};
            const auto Rim=[&](int L,int R,bool Coloured)
            {
                Grid(Coloured ? B.Paint : B.Trim,Count(),R-L,[&](double U,double V)
                {
                    const int I=L+int(std::lround((R-L)*V));
                    const auto C=Border(int(std::lround(Count()*U)));
                    const auto P=Path[I];
                    const double W=I ? P.R/Norm(C) : 1.;
                    return At({W*C.U,W*C.V},P.D,P.F,Coloured);
                });
            };
            Rim(0,4,true);
            Rim(4,10,false);
            const int Rows=Side ? 3 : 8;
            Grid(B.Trim,Count(),Rows,[&](double U,double V)
            {
                const auto C=Border(int(std::lround(Count()*U)));
                const double F=.75*(1.-V*Rows/(Rows+1))/Norm(C);
                return At({C.U*F,C.V*F},6.31,Shadow);
            });
            const auto N=std::uint32_t(B.Trim.Vertices.size()),Start=N-Count()-1;
            auto Center=At({0.,0.},6.31,Shadow);
            Center.Normal[0]=1.f;
            B.Trim.Vertices.push_back(Center);
            for (int I=0;I<Count();++I)
                B.Trim.Indices.insert(B.Trim.Indices.end(),{N,Start+I+1,Start+I});
        }

        // Концы прутков утапливаются в стенку канала по его кривому контуру.
        void Mesh() const
        {
            const int CountY=Side ? 4 : 20;
            const double StepY=Side ? .34 : .054;
            for (int Tilt:{-1,1}) for (int N=-CountY;N<=CountY;++N)
            {
                const double Slope=Tilt*(Side ? .94 : .235),Offset=StepY*N;
                const auto Inside=[&](double H){return Norm({Offset+Slope*H,H})<.835;};
                const double Middle=std::clamp(-Offset*Tilt,-.68,.68);
                if (!Inside(Middle)) continue;
                const auto EndPoint=[&](double Limit)
                {
                    double A=Middle,C=Limit;
                    for (int I=0;I<18;++I)
                    {
                        const double D=.5*(A+C);
                        if (Inside(D)) A=D; else C=D;
                    }
                    return C;
                };
                const double L=EndPoint(-1.),R=EndPoint(1.);
                Grid(B.Trim,2,6,[&](double U,double V)
                {
                    const double T=std::lerp(L,R,V);
                    const double D=(Side ? 4.54 : 2.84)+.113*Tilt+.143*std::abs(2.*U-1.);
                    return At({Offset+Slope*T+(U-.5)*(Side ? .041 : .0065),T},D,U==.5 ? Wire : Seal);
                });
            }
        }

        void Louvres() const
        {
            if (!Side)
                for (int S:{-1,1})
                    Grid(B.Trim,4,8,[&](double U,double V)
                    {
                        const double D=B.Sprint ? 3.47 : 2.57;
                        return At({S*.393+.024*(U-.5),.84*(2.*V-1.)},D+2.89*std::pow(2.*U-1.,4.),Rubber);
                    });
            for (int K:{-1,0,1})
            {
                if ((Side && !K) || (!Side && B.Sprint)) continue;
                Grid(B.Trim,Width(),6,[&](double U,double V)
                {
                    constexpr double D[]={3.92,2.18,1.57,1.46,1.52,1.74,3.21};
                    const double H=(Side ? .278*K+.38*Side*(U-.5) : .414*K)+(V-.5)*(Side ? .168 : .107);
                    const double L=.86*(2.*U-1.);
                    return At({L,H},D[int(std::lround(V*6))],V==.5 ? Edge : V>.5 ? Rib : Rubber);
                });
            }
        }

        void Fog() const
        {
            constexpr auto Mount=PosadkaSamara::FogPosition(PosadkaLineup::Torp);
            constexpr double Z=Mount.Z,Radius=3.96,Seat=Mount.X-1.11;
            const double Y=Mount.Y*Side;
            struct Bead {double R,X;Finish F;};
            constexpr Bead Rings[]={{5.24,201.62,Shadow},{5.24,206.41,Seal},{5.19,207.3,Rubber},
                {5.04,207.75,Edge},{4.84,207.93,Rib},{4.64,207.88,Rubber},{4.48,207.61,Seal},
                {4.39,207.52,Steel},{4.23,207.58,Chrome},{4.06,207.47,Steel},{Radius,Seat,Prism}};
            Grid(B.Trim,48,int(std::size(Rings))-1,[&](double U,double V)
            {
                const auto R=Rings[int(std::lround(V*(std::size(Rings)-1)))];
                return Vertex(R.X,Y+R.R*std::cos(Tau*U),Z+R.R*std::sin(Tau*U),R.F);
            });
            for (double Shift:{-6.08,6.08})
                Grid(B.Trim,12,4,[&](double U,double V)
                {
                    constexpr double R[]={.61,.61,.53,.28,.066},D[]={6.57,5.63,5.51,5.55,5.75};
                    const int K=int(std::lround(V*4));
                    const double T=Tau*U;
                    const double A=Y+Shift+R[K]*std::cos(T);
                    return Vertex(Face(A)-.89-D[K],A,Z+R[K]*std::sin(T),K==2 ? Steel : Rubber);
                });

            // Сферическое стекло с вертикальным рифлением. MI_3 использует
            // нормированные координаты диска, свет включается вместе с ПТФ.
            auto& Glass=B.Lamps ? *B.Lamps : B.Trim;
            const auto LensPoint=[&](double A,double H)
            {
                const double Q=std::max(0.,1.-A*A-H*H);
                const double Groove=std::sin(A*Tau*6.);
                auto P=Vertex(Seat+Q*(.76-.065*Groove*Groove),Y+Radius*A,Z+Radius*H,
                    Groove*Groove>.47 ? Prism : Lens);
                if (B.Lamps)
                {
                    P.UV[0]=float(.5+.5*A);
                    P.UV[1]=float(.5-.5*H);
                }
                return P;
            };
            constexpr int Segments=48,Steps=14;
            Grid(Glass,Segments,Steps-1,[&](double U,double V)
            {
                const double R=1.-V*(Steps-1)/Steps;
                return LensPoint(R*std::cos(Tau*U),R*std::sin(Tau*U));
            });
            auto P=LensPoint(0.,0.);
            P.Normal[0]=1.f;
            const auto N=std::uint32_t(Glass.Vertices.size()),First=N-Segments-1;
            Glass.Vertices.push_back(P);
            for (int I=0;I<Segments;++I)
                Glass.Indices.insert(Glass.Indices.end(),{N,First+I+1,First+I});
        }
    };

    void Build() const
    {
        Envelope();
        for (int S:{0,-1,1})
        {
            const Duct Hole{*this,S};
            Hole.Wall();
            if (S && !Sprint) Hole.Fog();
            else
            {
                if (Sprint) Hole.Mesh();
                Hole.Louvres();
            }
        }
    }
};

inline bool Apply(int Style,FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection* Lamps)
{
    if (!Style) return true;
    if (Style<1 || Style>2 || Paint.Indices.empty() || Trim.Indices.empty() ||
        Lamps==&Paint || Lamps==&Trim) return false;
    Paint={}; Trim={};
    if (Lamps) *Lamps={};
    Kit{Style==2,Paint,Trim,Lamps}.Build();
    return true;
}
}
