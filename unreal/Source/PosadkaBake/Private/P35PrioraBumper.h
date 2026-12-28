// 2170 первого выпуска. Сквозное нижнее окно с двумя круглыми ПТФ,
// узкое ребро над ним и борт, завальцованный в проём колеса.
#pragma once
#include "P35PrioraLights.h"
#include "P35TenBumpers.h"

namespace PosadkaBake::PrioraBumper
{
using TorpBumpers::PaintPoint;
using TorpBumpers::Vertex;
using TorpBody::Grid;
using TorpBody::Step;
using TorpBody::Finish;
using TenBumpers::Rubber;
using TenBumpers::Bright;
using TenBumpers::Silver;
using TenBumpers::Low;
using TenBumpers::Lip;
using TenBumpers::Anthracite;
using PrioraFront::Base;
using PrioraFront::Outside;
using PrioraFront::Face;
using PrioraFront::Tau;

struct Row {double Z,X;};
inline constexpr Row Upper[]={{56.15,-5.46},{56.15,-1.39},{56.11,-.57},{55.96,-.04},
    {55.78,.29},{55.44,.56},{54.78,.91},{53.73,1.25},{51.,1.82},{48.,2.13},
    {46.82,2.17},{46.2,2.16},{45.92,2.09},{45.68,1.91},{45.37,1.75},
    {44.93,1.7},{44.,1.66},{42.,1.49},{40.,1.31},{38.4,1.11},
    {37.,.88},{36.2,.69},{35.37,.42},{34.94,.24},{34.71,.06}};
inline constexpr Row Lower[]={{24.25,-2.75},{23.94,-2.72},{23.48,-2.77},
    {22.35,-2.97},{21.,-3.25},{20.12,-3.58},{19.84,-3.8},{19.61,-4.24},
    {19.48,-4.91},{19.43,-6.88},{19.39,-10.95}};
inline constexpr double LampY=42.4,LampZ=29.45;

struct Mould
{
    FRefinedSection& Paint;
    FRefinedSection& Trim;
    FRefinedSection& Lamps;
    int Style;
    double Width(double V) const
    {
        return (Style==2 ? 59.2 : 56.15)+9.74*(1.-std::pow(1.-V,3.68))-1.53*std::pow(V,12.);
    }
    static Row Window(double V)
    {
        return {std::lerp(24.25,34.71,V),std::lerp(-2.75,.06,V)+.11*std::sin(V*.5*Tau)};
    }
    double Drop(double Z) const
    {
        return (Style==2 ? 3.15 : Style ? 1.73 : 0.)*(1.-Step(19.6,24.25,Z));
    }
    FVertex Outer(double A,Row R) const
    {
        const double Y=std::abs(A),Z=R.Z,Side=Step(58.,Outside,Y);
        const double Bottom=1.-Step(20.,24.25,Z);
        const double D=R.X+(Style==2 ? 4.56 : Style ? 2.6 : 0.)*Bottom;
        const double X=Face(Y,Base)+D*(1.-.56*Side);
        const double H=Z-42.65;
        const double Plate=(1.-Step(28.47,31.9,Y+.012*H*H))*(1.-Step(6.74,8.32,std::abs(H)));
        return PaintPoint(std::lerp(X,215.22,Plate),A+std::copysign(Side,A)*D*.47,
            Z-Drop(Z),.5+.5*A/Outside,(Z-19.)/38.);
    }
    FVertex SidePoint(double U,Row R,int S) const
    {
        const auto P=Outer(S*Outside,R);
        const double H=Step(21.,51.,R.Z),T=std::min(1.,U*2.);
        const double X0=P.Position[0],Y0=std::abs(P.Position[1]);
        const double Z=P.Position[2]-Step(.04,.94,U)*(3.38*H+.18*(1.-H)-Drop(R.Z));
        const double Wheel=130.6+std::sqrt(35.55*35.55-(Z-28.08)*(Z-28.08))+.49;
        const double Rim=std::lerp(83.38+.16*R.X+.11*H,
            80.66+.44*R.X+1.95*Step(.56,1.,U),Step(46.8,56.,R.Z));
        const double Curve=std::clamp(.53*(X0-177.)/std::max(.5,Rim-Y0),1.81,6.);
        const double Y=std::lerp(Y0,Rim,1.-std::pow(1.-T,Curve))-.31*Step(.62,1.,U);
        const double X=U<=.5 ? std::lerp(X0,177.,T) : std::lerp(177.,Wheel+1.,2.*U-1.);
        return PaintPoint(X,S*Y,Z,.5+.5*S*(1.-U*.2),(R.Z-19.)/38.);
    }
    void Band(Row (*At)(double),int Rows,int WindowSide) const
    {
        // Верхняя и нижняя полосы оканчиваются точно на кромке окна.
        if (WindowSide)
            Grid(Paint,120,Rows,[&](double U,double V)
            {
                return Outer((2.*U-1.)*Width(WindowSide>0 ? 1. : 0.),At(V));
            },true);
        for (int S:{-1,1})
        {
            Grid(Paint,24,Rows,[&](double U,double V)
            {
                const double W=Width(WindowSide ? (WindowSide>0 ? 1. : 0.) : 1.-V);
                return Outer(S*std::lerp(W,Outside,U),At(V));
            },S>0);
            Grid(Paint,20,Rows,[&](double U,double V)
            {
                return SidePoint(U,At(V),S);
            },S>0);
            Grid(Paint,8,Rows,[&](double U,double V)
            {
                auto Q=SidePoint(1.,At(V),S);
                Q.Position[0]-=float(.94*std::sin(U*Tau*.25));
                Q.Position[1]-=float(S*3.24*(1.-std::cos(U*Tau*.25)));
                return Q;
            },S>0);
        }
    }
    FVertex Port(double Y,double V,double Depth,Finish Shade) const
    {
        const auto Q=Outer(Y,Window(V));
        return Vertex(Q.Position[0]-Depth,Q.Position[1],Q.Position[2],Shade);
    }
    void Duct() const
    {
        // Вытянутая отбортовка со скруглённым выходом на боковины.
        struct Fold {double W,D;};
        constexpr Fold LipEdge[]={{0.,0.},{.21,.14},{.39,.39},{.57,.96},{.63,1.59},{.78,6.14}};
        for (int K=0;K<4;++K)
        {
            const int Steps=K%2 ? 20 : 120;
            const auto PointAt=[&](double U,int I)
            {
                const auto R=LipEdge[I];
                const double V=K==0 ? 0. : K==1 ? U : K==2 ? 1. : 1.-U;
                const double Y=K==0 ? U*2.-1. : K==1 ? 1. : K==2 ? 1.-2.*U : -1.;
                return Port(Y*(Width(V)-R.W),std::lerp(V,1.-V,R.W/10.46),R.D,
                    I<4 ? Anthracite : Rubber);
            };
            Grid(Paint,Steps,3,[&](double U,double V)
            {
                auto Q=PointAt(U,int(std::lround(3.*V)));
                return PaintPoint(Q.Position[0],Q.Position[1],Q.Position[2],.5+Q.Position[1]/168.,(Q.Position[2]-19.)/38.);
            });
            Grid(Trim,Steps,2,[&](double U,double V){return PointAt(U,3+int(std::lround(2.*V)));});
        }
        Grid(Trim,80,20,[&](double U,double V)
            {return Port((2.*U-1.)*Width(V),V,5.75,Low);});
        const int Count=Style==2 ? 5 : 3;
        for (int I=1;I<=Count;++I)
        {
            const double H=double(I)/(Count+1);
            for (int J=-1;J<=1;++J)
            {
                const double L=J<0 ? -Width(H)+.63 : J ? LampY+4.15 : -LampY+4.15;
                const double R=J>0 ? Width(H)-.63 : J ? -LampY-4.15 : LampY-4.15;
                Grid(Trim,J ? 16 : 40,6,[&](double U,double V)
                {
                    constexpr double D[]={5.75,2.26,1.84,1.78,1.91,2.26,5.75};
                    const auto N=std::lround(V*6.);
                    return Port(std::lerp(L,R,U),H+.053*(V-.5),D[N],
                        N==3 && Style==1 ? Bright : N>=2 && N<=4 ? Lip : Rubber);
                });
            }
        }
        for (int J=-5;J<=5;++J)
            Grid(Trim,4,5,[&](double U,double V)
                {return Port(J*10.83+.42*(U-.5),.055+.89*V,2.43+11.*(U-.5)*(U-.5),Anthracite);});
    }
    void Fog(int S) const
    {
        struct BandRow {double W,H,D;Finish F;};
        constexpr BandRow R[]={{5.74,4.86,5.94,Rubber},{5.5,4.8,2.76,Anthracite},
            {5.11,4.71,1.12,Lip},{4.86,4.61,.86,Anthracite},{4.61,4.49,.79,Lip},
            {4.11,4.06,.91,Anthracite},{3.92,3.88,1.21,Rubber},{3.86,3.84,1.85,Rubber},
            {3.72,3.72,1.58,Bright},{3.51,3.51,1.43,Silver},{3.32,3.32,1.54,Bright}};
        Grid(Trim,44,10,[&](double U,double V)
        {
            const auto P=R[std::lround(V*10.)];
            return Port(S*(LampY+P.W*std::cos(Tau*U)),(LampZ-24.25+P.H*std::sin(Tau*U))/10.46,
                P.D,Style==1 && V>.28 && V<.59 ? Bright : P.F);
        },S<0);
        Grid(Lamps,44,10,[&](double U,double V)
        {
            const double A=std::cos(Tau*U)*(1.-.997*V),B=std::sin(Tau*U)*(1.-.997*V);
            const double Flute=.042*std::cos(22.*Tau*U)*std::sin(.5*Tau*V);
            auto P=Port(S*(LampY+3.34*A),(LampZ-24.25+3.34*B)/10.46,
                1.54-.64*V*(2.-V)+Flute,V<.18 ? Silver : V<.4 ? Bright : TenBumpers::Lens);
            P.UV[0]=float(.5+.5*A*S); P.UV[1]=float(.5-.5*B);
            return P;
        },S<0);
        const auto Cap=std::uint32_t(Lamps.Vertices.size()-45);
        for (unsigned I=1;I<43;++I)
            Lamps.Indices.insert(Lamps.Indices.end(),{Cap,Cap+I+(S>0),Cap+I+(S<0)});
    }
    void Splitter() const
    {
        Grid(Trim,128,5,[&](double U,double V)
        {
            const double Y=(2.*U-1.)*Outside;
            const auto P=Outer(Y,Lower[6]);
            constexpr double Off[]={-1.92,.75,1.25,1.4,.88,-5.85};
            const double D=Off[std::lround(5.*V)];
            return Vertex(P.Position[0]+D,P.Position[1]+Y*.013,P.Position[2]+.77-2.1*V,V>.68 ? Rubber : Lip);
        },true);
    }
};

inline bool Build(FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection& Number,FRefinedSection& Lamps,int Style=0)
{
    if (Style<0 || Style>2) return false;
    if (Style) { Paint={}; Trim={}; Number={}; Lamps={}; }
    const Mould B{Paint,Trim,Lamps,Style};
    B.Band([](double V){return Upper[std::lround((std::size(Upper)-1)*V)];},int(std::size(Upper))-1,1);
    B.Band([](double V){return Mould::Window(1.-V);},20,0);
    B.Band([](double V){return Lower[std::lround((std::size(Lower)-1)*V)];},int(std::size(Lower))-1,-1);
    B.Duct();
    B.Fog(-1); B.Fog(1);
    if (Style==2) B.Splitter();
    const auto Start=Trim.Vertices.size(),Initial=Number.Vertices.size();
    TenBumpers::Bumper{true}.Mount(Trim,&Number);
    const auto Shift=[](auto& M,std::size_t From)
    {
        for (auto I=From;I<M.Vertices.size();++I)
        {
            M.Vertices[I].Position[0]+=3.10f;
            M.Vertices[I].Position[2]-=.59f;
        }
    };
    Shift(Trim,Start);
    Shift(Number,Initial);
    if (Style)
    {
        TorpBody::FinishFaces(Paint);
        TorpBody::FinishFaces(Trim,1.e-8);
    }
    return true;
}
}
