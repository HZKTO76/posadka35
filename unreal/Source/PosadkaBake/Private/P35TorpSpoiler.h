// ВАЗ-2114. Спойлер с дополнительным стоп-сигналом на пятой двери.
// Система координат после формовки torp, размеры в сантиметрах.
#pragma once
#include "P35Samara.h"

namespace PosadkaBake::TorpSpoiler
{
using Coachwork::Step;
using Coachwork::V3;
using Vintage::Point;
using Coachwork::FrontTrim::Finish;
inline constexpr Finish Seal{0x040506,.64f,.025f},Black{0x14090b,.31f,.08f};
inline constexpr double HalfSpan=64.2;

inline FVertex Enamel(double X,double Y,double Z,double U,double V)
{
    return {{float(X),float(Y),float(Z)},{},{float(U),float(V)},{255,255,255,255}};
}

// Центр пластины чуть выгнут. У наружных стоек заднее ребро
// закругляется в плане, а носок опускается вслед за листом двери.
inline V3 Surface(double Y,double Chord,double Height)
{
    const double Q=Y/HalfSpan,End=Step(43.,HalfSpan,std::abs(Y));
    const double R=Step(HalfSpan-.83,HalfSpan,std::abs(Y));
    const double X=std::lerp(Chord,9.,.078*R);
    const double Z=std::lerp(Height,-.36,.21*R);
    return {-205.67+6.38*Q*Q+6.41*End+X,Y,
            104.83-1.18*Q*Q+End*(.203*X-6.94)+Z};
}

inline void Blade(FRefinedSection& Paint)
{
    struct Cut { double Chord,Height; };
    constexpr Cut Section[]={
        {0.,-.18},{.03,-1.12},{.14,-1.54},{.39,-1.86},{.9,-2.05},{2.5,-2.18},
        {5.1,-2.22},{8.4,-2.18},{12.7,-2.04},{15.8,-1.92},{17.14,-1.79},
        {17.73,-1.59},{18.06,-1.33},{18.16,-1.03},{18.08,-.70},{17.83,-.39},
        {17.27,-.12},{16.24,.13},{13.53,.61},{10.4,1.05},{6.5,1.49},
        {3.75,1.73},{1.72,1.84},{.93,1.81},{.47,1.72},{.18,1.5},{.04,1.16},{0.,.84},{0.,-.18}
    };
    constexpr int Span=80,Rows=int(std::size(Section))-1;
    const auto First=Paint.Vertices.size();
    Vintage::Grid(Paint,Span,Rows,[&](double U,double V)
    {
        const auto C=Section[std::lround(V*Rows)];
        const auto Q=Surface(HalfSpan*std::sin((U-.5)*std::numbers::pi),C.Chord,C.Height);
        return Enamel(Q.X,Q.Y,Q.Z,U,V);
    });
    // У продольного шва совпадают нормали, но развёртка замыкается с 1 на 0.
    for (int I=0;I<=Span;++I)
    {
        auto& A=Paint.Vertices[First+I];
        auto& B=Paint.Vertices[First+Rows*(Span+1)+I];
        const auto M=Point(Paint.Vertices[First+(Rows-1)*(Span+1)+I]);
        const auto P=Point(Paint.Vertices[First+Span+1+I]);
        const auto Y=Point(Paint.Vertices[First+I+(I<Span)])-Point(Paint.Vertices[First+I-(I>0)]);
        const auto N=Y.Cross(P-M);
        const double L=std::sqrt(N.Dot(N));
        A.Normal[0]=B.Normal[0]=float(N.X/L);
        A.Normal[1]=B.Normal[1]=float(N.Y/L);
        A.Normal[2]=B.Normal[2]=float(N.Z/L);
    }
    for (int S:{-1,1})
    {
        const auto Base=std::uint32_t(Paint.Vertices.size());
        const auto Q=Surface(HalfSpan*S,9.,-.36);
        auto Center=Enamel(Q.X,Q.Y,Q.Z,.5,.5);
        Center.Normal[1]=float(S);
        Paint.Vertices.push_back(Center);
        for (int J=0;J<=Rows;++J)
        {
            const auto P=Point(Paint.Vertices[First+J*(Span+1)+(S>0 ? Span : 0)]);
            auto V=Enamel(P.X,P.Y,P.Z,Section[J].Chord/19.,.5+Section[J].Height*.2);
            V.Normal[1]=float(S);
            Paint.Vertices.push_back(V);
            if (J) Paint.Indices.insert(Paint.Indices.end(),{Base,Base+J+(S<0),Base+J+(S>0)});
        }
    }
}

// Четыре опоры. Узкие внутренние ножки расходятся к нижней поверхности
// спойлера, две широкие внешние опираются у самого края съёмного листа.
inline bool Foot(const FRefinedSection& Skin,FRefinedSection& Paint,FRefinedSection& Trim,
                 int S,bool Outer)
{
    constexpr int Count=24;
    V3 Base[Count+1],Head[Count+1];
    for (int I=0;I<Count;++I)
    {
        const double A=2.*std::numbers::pi*I/Count,C=std::cos(A),D=std::sin(A);
        const double X=Outer ? -184.8+6.5*C : -191.35+4.63*C;
        const double Y=(Outer ? 55.63 : 25.6)*S+(Outer ? 2.12 : 1.34)*D;
        const double Z=Samara::Support(Skin,X,Y);
        if (!(Z>92. && Z<100.)) return false;
        Base[I]={X,Y,Z};
        const double Span=(Outer ? 57.4 : 25.95)*S+(Outer ? 4.1 : 3.26)*D;
        Head[I]=Surface(Span,10.+(Outer ? 7.23 : 6.76)*C,-1.06);
        if (Head[I].Z-Z<.45) return false;
    }
    Base[Count]=Base[0]; Head[Count]=Head[0];
    // Полоса резины входит в штамповку и закрывает зазор под основанием.
    Vintage::Grid(Trim,Count,2,[&](double U,double V)
    {
        const auto Q=Base[std::lround(U*Count)];
        auto P=Enamel(Q.X,Q.Y,Q.Z+std::lerp(-.15,.205,V),U,V);
        Vintage::FinishVertex(P,V==.5 ? Vintage::Black : Seal);
        return P;
    });
    Vintage::Grid(Paint,Count,6,[&](double U,double V)
    {
        const auto I=std::lround(U*Count),J=std::lround(V*6.);
        constexpr double Rise[]={0.,.06,.17,.45,.73,.88,1.};
        constexpr double Flare[]={0.,.018,.06,.2,.45,.69,1.};
        const auto A=Base[I],B=Head[I];
        return Enamel(std::lerp(A.X,B.X,Flare[J]),std::lerp(A.Y,B.Y,Flare[J]),
                      std::lerp(A.Z+.205,B.Z,Rise[J]),U,V);
    });
    return true;
}

inline void Signal(FRefinedSection& Trim,FRefinedSection& Light)
{
    // Узкая рамка, тёмная подложка, рассеиватель с поперечными призмами.
    auto At=[](double U,double V,double W,double H,double Out)
    {
        const double T=2.*V-1.,R=std::max(0.,std::abs(T)-.55)/.45;
        const double Y=(2.*U-1.)*(W-.49*(1.-std::sqrt(std::max(0.,1.-R*R))));
        const auto Q=Surface(Y,-Out,T*H-.13);
        return Enamel(Q.X,Q.Y,Q.Z,U,1.-V);
    };
    Vintage::Grid(Trim,32,10,[&](double U,double V)
    {
        auto P=At(U,V,13.14,1.63,.16);
        Vintage::FinishVertex(P,Black);
        return P;
    },true);
    for (int K=0;K<4;++K)
        Vintage::Grid(Trim,K%2 ? 10 : 32,2,[&](double T,double R)
        {
            const double U[]={T,1.,1.-T,0.},V[]={0.,T,1.,1.-T};
            auto P=At(U[K],V[K],13.14+.14*R,1.63+.10*R,.16-.66*R*R);
            Vintage::FinishVertex(P,R==.5 ? Vintage::Ruby : Seal);
            return P;
        });
    auto LensAt=[&](double U,double V)
    {
        const int I=int(std::lround(U*64.)),J=int(std::lround(V*10.));
        constexpr double Rib[]={.015,.064,.082,.041};
        const double Dome=4.*V*(1.-V),Lens=Rib[I%4];
        auto P=At(U,V,12.73,1.34,.253+.096*Dome+Lens+.019*(J%2));
        const double Gain=(I==0 || I==64 || J==0 || J==10) ? .39 : .43+.35*Dome+3.6*Lens;
        P.Color[0]=std::uint8_t(227.*Gain);
        P.Color[1]=std::uint8_t(9.*Gain);
        P.Color[2]=std::uint8_t(6.*Gain);
        return P;
    };
    Vintage::Grid(Light,64,10,LensAt,true);
    for (int K=0;K<4;++K)
        Vintage::Grid(Trim,K%2 ? 10 : 64,1,[&](double T,double R)
        {
            const double U[]={T,1.,1.-T,0.},V[]={0.,T,1.,1.-T};
            auto P=R==0. ? LensAt(U[K],V[K]) : At(U[K],V[K],12.73,1.34,.13);
            Vintage::FinishVertex(P,Vintage::Ruby);
            return P;
        });
    // Утопленные винты крепления стекла. Головка и тёмная шайба
    // относятся к пластику двери и не зажигаются при торможении.
    for (int S:{-1,1})
    {
        auto Screw=[&](double Y,double Z,double Depth,Finish F)
        {
            const auto Q=Surface(12.12*S+Y,-Depth,Z-.13);
            auto P=Enamel(Q.X,Q.Y,Q.Z,0.,0.);
            Vintage::FinishVertex(P,F);
            return P;
        };
        constexpr double Radius[]={.292,.275,.20,.166,.014};
        constexpr double Out[]={.24,.47,.475,.51,.526};
        for (int I=0;I<4;++I)
            Vintage::Grid(Trim,12,1,[&](double U,double V)
            {
                const int J=I+int(V);
                const double A=2.*std::numbers::pi*U;
                return Screw(Radius[J]*std::cos(A),Radius[J]*std::sin(A),Out[J],I<2 ? Seal : Vintage::Grey);
            },true);
        for (int K:{0,1})
            Vintage::Grid(Trim,1,1,[&](double U,double V)
            {
                return Screw((U-.5)*(K ? .052 : .223),(V-.5)*(K ? .223 : .052),K ? .537 : .534,Seal);
            },true);
    }
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=14 && Panel!=-1) return true;
    if (Parts.empty() || Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Material)
    {
        return std::size_t(std::find_if(Parts.begin(),Parts.end(),[&](const auto& S)
            {return S.Material==Material;})-Parts.begin());
    };
    const auto Paint=Find(20),Trim=Find(1),Light=Find(4);
    if (Paint>=Parts.size() || Trim>=Parts.size()) return false;
    FRefinedSection Supports,Strips;
    for (int Side:{-1,1}) for (bool Outer:{false,true})
        if (!Foot(Storage[Paint],Supports,Strips,Side,Outer)) return false;
    const auto Append=[](FRefinedSection& Target,const FRefinedSection& Extra)
    {
        const auto Offset=std::uint32_t(Target.Vertices.size());
        Target.Vertices.insert(Target.Vertices.end(),Extra.Vertices.begin(),Extra.Vertices.end());
        for (const auto I:Extra.Indices) Target.Indices.push_back(I+Offset);
    };
    if (Light==Parts.size())
    {
        Storage.emplace_back();
        Parts.emplace_back();
    }
    Append(Storage[Paint],Supports);
    Append(Storage[Trim],Strips);
    Blade(Storage[Paint]);
    Signal(Storage[Trim],Storage[Light]);
    Parts[Paint]=Storage[Paint].View(20);
    Parts[Trim]=Storage[Trim].View(1);
    Parts[Light]=Storage[Light].View(4);
    return true;
}
}
