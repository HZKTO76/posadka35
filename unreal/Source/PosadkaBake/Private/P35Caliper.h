// Сменные тормозные суппорты. Все размеры в сантиметрах ступицы,
// угловая координата и зазор колодок не зависят от вылета диска.
#pragma once
#include "P35Vintage.h"
#include "P35WheelTrim.h"

namespace PosadkaBake::Caliper
{
using Coachwork::V3;
using Coachwork::Step;
using WheelTrim::Finish;
inline constexpr Finish Red{0x970304,.285f,.23f},Deep{0x500202,.36f,.24f},
    Bronze{0x393431,.44f,.68f},Iron{0x201e1b,.49f,.59f},Boot{0x050607,.71f,.02f},
    Pad{0x100e0d,.85f,.09f},Plate{0x1b1b1c,.56f,.56f},Nickel{0x878683,.29f,.87f},
    Spring{0x535859,.33f,.83f},Gap{0x030303,.51f,.1f},Label{0xdaded7,.34f,.17f};

struct Casting
{
    FRefinedSection& M;
    const int Kind,Side;
    const double R,Half;
    const Finish Paint=Kind==3 ? Bronze : Red;
    const Finish Shade=Kind==3 ? Iron : Deep;

    // Местные координаты: длина по дуге, отступ от радиуса трения,
    // вынос к спицам. Слева отражаем только Y после построения.
    V3 Arc(double U,double D,double H) const
    {
        const double A=.33+U/(.91*R);
        return {(R+D)*std::cos(A),H,(R+D)*std::sin(A)};
    }
    static double Face(double D) { return -1.10+.18*D; }

    // Литая заготовка с непрерывной нормалью по радиусам всех 12 рёбер.
    // Скругление делается до изгиба по дуге, поэтому торцы, плечи и
    // наружная поверхность в точности совпадают в общих вершинах.
    template<class Map>
    void Cast(V3 Size,double Fillet,int Along,Finish Coat,Map Form,int Steps=1)
    {
        const double Extent[]={Size.X,Size.Y,Size.Z};
        const int Count[]={Along+2*Steps,1+2*Steps,1+2*Steps};
        auto Node=[&](int K,int I)
        {
            const double L=Extent[K];
            if (I<=Steps) return -L+Fillet*I/Steps;
            if (I>=Count[K]-Steps) return L-Fillet*(Count[K]-I)/Steps;
            return std::lerp(Fillet-L,L-Fillet,double(I-Steps)/(Count[K]-2*Steps));
        };
        for (int K=0;K<3;++K) for (int S:{-1,1})
        {
            const int A=(K+1)%3,B=(K+2)%3;
            const auto Start=std::uint32_t(M.Vertices.size());
            for (int J=0;J<=Count[B];++J) for (int I=0;I<=Count[A];++I)
            {
                double Q[3],N[3];
                Q[A]=Node(A,I);Q[B]=Node(B,J);Q[K]=Extent[K]*S;
                for (int T=0;T<3;++T)
                {
                    const double F=Extent[T]-Fillet;
                    const double P=std::clamp(Q[T],-F,F);
                    N[T]=Q[T]-P;
                    Q[T]=P;
                }
                const double L=std::hypot(N[0],N[1],N[2]);
                FVertex V{};
                for (int T=0;T<3;++T)
                {
                    V.Normal[T]=float(N[T]/L);
                    V.Position[T]=float(Q[T]+Fillet*N[T]/L);
                }
                Vintage::Transform(V,Form);
                Vintage::FinishVertex(V,{Coat.RGB,Coat.Rough,Coat.Metal});
                M.Vertices.push_back(V);
                if (I==Count[A] || J==Count[B]) continue;
                const auto P=Start+J*(Count[A]+1)+I,T=P+Count[A]+1;
                if (S>0) M.Indices.insert(M.Indices.end(),{P,T,P+1,P+1,T,T+1});
                else M.Indices.insert(M.Indices.end(),{P,P+1,T,P+1,T+1,T});
            }
        }
    }

    void Block(V3 Centre,V3 Size,double Radius,int Along,Finish Coat)
    {
        Cast(Size,Radius,Along,Coat,[&](V3 P){return Arc(Centre.X+P.X,Centre.Y+P.Y,Centre.Z+P.Z);});
    }

    void Shoes()
    {
        // Между каждой фрикционной накладкой и торцом ротора 0,2 мм.
        // Фаски торцов и разделительный паз двух половин остаются видны
        // через проёмы между перемычками.
        const double W=Half-.68;
        for (int S:{-1,1}) for (int J:{-1,1})
        {
            const double T=J>0 ? -3.36 : -4.95;
            const double G=J>0 ? .19 : .13;
            Block({S*(W+.045)*.5,-1.63,T},{(W-.045)*.5,1.34,G},.074,6,Pad);
        }
        Block({0.,-1.57,-3.03},{W+.14,1.46,.155},.088,12,Plate);
        Block({0.,-1.56,-5.19},{W+.14,1.43,.124},.073,12,Plate);
        // Внутренняя щека отлита за диском, выступает до плоскости -5,6.
        Cast({Half-.15,1.68,.18},.13,14,Shade,[&](V3 P)
        {
            const double A=P.X/Half;
            return Arc(P.X,-1.39+P.Y*(1.-.34*A*A*A*A),-5.42+P.Z);
        });
    }

    void Bridge(int S)
    {
        // Скоба огибает кромку ротора, а уже за ним заходит в щёки.
        const double H=Kind ? .73 : .93;
        const double U=S*(Half-H-.85);
        Cast({H,.243,2.13},.152,3,Paint,[&](V3 P)
        {
            const double T=P.Z/2.13;
            return Arc(U+P.X*(.78+.22*T*T),.413+P.Y,-3.44+P.Z);
        });
        for (double Y:{-5.37,-1.75})
            Block({U,-.063,Y},{H+.145,.65,Y< -5. ? .18 : .43},.16,3,Paint);
        if (Kind==3)
        {
            if (S>0) Block({.0,.372,-3.44},{.49,.226,2.08},.15,2,Shade);
            // Две поперечные оси быстросъёмной пружины.
            const auto P=Arc(S*.31,.50,0.);
            WheelTrim::Builder B{M,1,P.X,P.Z};
            B.Band(.127,-5.46,.127,-1.26,12,Nickel);
            B.Band(.176,-1.35,.176,-1.19,12,Spring);
            B.Band(.176,-1.19,.143,-1.135,12,Nickel);
            B.Band(.143,-1.135,.092,-1.135,12,Spring);
            B.Band(.092,-1.135,0.,-1.162,6,Gap);
        }
        if (Kind)
        {
            // Литые косынки по обе стороны перемычки. У спортивных
            // суппортов они переходят в рёбра у головок стяжных болтов.
            for (int K:{-1,1})
                Cast({.57,.137,.36},.085,2,Paint,[&](V3 P)
                {
                    const double T=K*P.X;
                    return Arc(U+.69*K+P.X,.045+P.Y-.63*T,-1.62+P.Z-.14*T);
                });
        }
    }

    // Воронёная шайба, головка со скосом, шестигранник под ключ.
    void Bolt(double U,double D,double Base,double Size)
    {
        const auto P=Arc(U,D,0.);
        WheelTrim::Builder B{M,1,P.X,P.Z};
        const auto Ring=[&](double R0,double H0,double R1,double H1,int N,Finish F)
        {
            B.Band(R0*Size,Base+H0*Size,R1*Size,Base+H1*Size,N,F);
        };
        Ring(.50,-.55,.50,.012,16,Shade);
        Ring(.50,.012,.45,.065,16,Paint);
        Ring(.45,.065,.32,.065,16,Gap);
        Ring(.342,.03,.342,.164,12,Spring);
        Ring(.342,.164,.29,.221,12,Nickel);
        Ring(.29,.221,.155,.221,12,Spring);
        Ring(.161,.223,.136,.184,6,Nickel);
        Ring(.136,.184,.136,.112,6,Iron);
        Ring(.136,.112,0.,.112,6,Gap);
    }

    // Две направляющие и подпружиненная пластина над рабочей кромкой.
    // Середина выгнута дугой. Торцы защёлкнуты под поперечными пальцами.
    void Retainer()
    {
        const double U=Kind==3 ? 1.91 : 1.53;
        for (int S:{-1,1})
        {
            const auto P=Arc(S*U,.338,.0);
            for (double Y:{-5.38,-1.79})
                Block({S*U,.114,Y},{.31,.416,.195},.114,2,Paint);
            WheelTrim::Builder B{M,1,P.X,P.Z};
            B.Band(.126,-5.54,.126,-1.62,12,Spring);
            B.Band(.171,-1.64,.171,-1.56,12,Nickel);
            B.Band(.171,-1.56,.13,-1.504,12,Spring);
            B.Band(.13,-1.504,.052,-1.504,12,Nickel);
            B.Band(.052,-1.504,0.,-1.519,12,Gap);
        }
        for (int S:{-1,1})
        {
            Cast({U+.145,.046,.174},.024,16,Nickel,[&](V3 P)
            {
                const double T=P.X/U;
                return Arc(P.X,.212+P.Y+.245*(1.-T*T)*(1.-T*T),-3.53+S*.36+P.Z);
            });
        }
        Block({.0,.423,-3.53},{.57,.051,.31},.034,3,Spring);
    }

    void Floating()
    {
        // Плавающая скоба. В центральном окне видна тыльная пластина
        // колодки и гнутая стальная пружина, удерживаемая с двух сторон.
        Cast({Half-.12,.72,.71},.39,12,Paint,[&](V3 P)
        {
            const double T=P.X/Half;
            return Arc(P.X,-.43+P.Y-.29*T*T,-2.23+P.Z-.24*T*T);
        },2);
        for (int S:{-1,1})
        {
            const double X=S*(Half-1.72);
            Cast({1.68,1.51,.89},.54,5,Paint,[&](V3 P)
            {
                return Arc(X+P.X*(1.+.065*P.Y),-1.48+P.Y,-2.05+P.Z+.15*P.Y);
            },2);
            Bolt(X,-1.56,-1.18,.87);
        }
        constexpr double X[]={0.,1.03,1.25,1.55,1.88,3.36};
        constexpr double Y[]={-2.72,-2.67,-2.34,-1.09,-.965,-.964};
        for (int S:{-1,1}) for (unsigned I=1;I<std::size(X);++I)
        {
            const double DX=X[I]-X[I-1],DY=Y[I]-Y[I-1],L=std::hypot(DX,DY);
            const double U=.5*(X[I]+X[I-1]),H=.5*(Y[I]+Y[I-1]);
            Cast({L*.5+.025,.156,.051},.025,2,Nickel,[&](V3 P)
            {
                return Arc(S*U+(DX*P.X-S*DY*P.Z)/L,-1.86+P.Y,H+(S*DY*P.X+DX*P.Z)/L);
            });
        }
        Block({0.,-1.86,-2.83},{.83,.34,.11},.08,3,Spring);
    }

    void Fixed()
    {
        const bool Race=Kind==3;
        const int N=Kind==1 ? 2 : 3;
        // Литое основание и округлые приливы пар встречных цилиндров.
        Cast({Half,1.66,.76},.55,18,Paint,[&](V3 P)
        {
            const double X=P.X/Half,T=X*X*X*X;
            const double D=-1.41+P.Y*(1.-.42*T)-.21*T;
            return Arc(P.X,D,std::lerp(-2.93,Face(D)-.43-.48*T,.5+.5*P.Z/.76));
        },2);
        for (int I=0;I<N;++I)
        {
            const double U=(2.*I+1.-N)*(Half-1.33)/N;
            const double Width=(Half-1.53)/N*(1.05-.11*I/N);
            Cast({1.,1.,1.},.75,2,Paint,[&](V3 P)
            {
                const double D=-1.48+1.68*P.Y;
                return Arc(U+P.X*Width,D,Face(D)-.53+.44*P.Z);
            },2);
        }
        // Наклонная площадка под эмалью, две боковые площадки болтов.
        const double Width=Half*(Race ? .59 : .58);
        Cast({Width,.817,.313},.21,12,Paint,[&](V3 P)
        {
            const double T=P.X/Width,D=-1.46+P.Y*(1.-.27*T*T*T*T);
            return Arc(P.X,D,Face(D)-.265+P.Z);
        },2);
        for (int S:{-1,1})
        {
            const double X=S*(Half-1.03);
            for (double D:{-2.22,-.81}) Bolt(X,D,Face(D)-.42,.85);
        }
        Retainer();
        Mark();
    }

    void Mark()
    {
        // Фирменная эмаль мастерской «35» на криволинейной стенке.
        const auto Stroke=[&](double X,double Z,double W,double H)
        {
            Vintage::Grid(M,2,1,[&](double U,double V)
            {
                const double T=Z+H*(2.*V-1.),D=-1.46-T;
                const auto P=Arc(Side*(X+.14*T+W*(2.*U-1.)),D,Face(D)+.073);
                FVertex F{{float(P.X),float(P.Y),float(P.Z)},{},{},{}};
                Vintage::FinishVertex(F,{Label.RGB,Label.Rough,Label.Metal});
                return F;
            },Side>0);
        };
        for (double X:{-.425,.425})
        {
            for (double Z:{-.48,0.,.48}) Stroke(X,Z,.35,.095);
            Stroke(X+(X>0.?-.255:.255),.24,.095,.144);
            Stroke(X+.255,-.24,.095,.144);
        }
        for (int S:{-1,1}) for (double D:{-.09,.09})
            Stroke(S*1.66,D,.61,.048);
    }

    void Bleed()
    {
        // Штуцер прокачки с шестигранным основанием и резиновой пробкой.
        const auto Start=M.Vertices.size();
        WheelTrim::Builder B{M,1};
        B.Band(.337,-.72,.337,-.33,12,Shade);
        B.Band(.30,-.34,.30,-.11,6,Nickel);
        B.Band(.30,-.11,.21,-.08,6,Spring);
        B.Band(.21,-.08,.195,.14,12,Iron);
        B.Band(.246,.11,.248,.18,12,Boot);
        B.Band(.248,.18,.212,.245,12,Iron);
        B.Band(.212,.245,.212,.41,12,Boot);
        B.Band(.212,.41,.157,.48,12,Iron);
        B.Band(.157,.48,0.,.49,12,Boot);
        for (auto I=Start;I<M.Vertices.size();++I)
            Vintage::Transform(M.Vertices[I],[&](V3 P)
            {
                return Arc(Half-.54+P.Y,-1.49+P.Z,-1.65+P.X);
            });
    }

    void Build()
    {
        Shoes();
        for (int S:{-1,1}) Bridge(S);
        if (Kind) Fixed(); else Floating();
        Bleed();
        if (Side<0)
        {
            for (auto& V:M.Vertices)
            {
                V.Position[1]*=-1.f;
                V.Normal[1]*=-1.f;
            }
            for (std::size_t K=0;K<M.Indices.size();K+=3) std::swap(M.Indices[K+1],M.Indices[K+2]);
        }
    }
};

inline bool Prepare(std::string_view Name,std::vector<FSection>& Parts,FRefinedSection& Out)
{
    constexpr std::string_view Prefix="mod_caliper_";
    if (!Name.starts_with(Prefix)) return true;
    Name.remove_prefix(Prefix.size());
    if (Name.empty() || Name.front()<'0' || Name.front()>'3') return true;
    const int Kind=Name.front()-'0';
    Name.remove_prefix(1);
    const bool Small=Name.starts_with("_s2"),Medium=Name.starts_with("_s3");
    if (Small || Medium) Name.remove_prefix(3);
    const int Side=Name=="_r" ? 1 : Name=="_l" ? -1 : 0;
    if (!Side || Parts.size()!=1 || Parts[0].Material!=1) return true;
    const auto& S=Parts.front();
    const auto Expected=Kind<2 ? 1266u : 1476u;
    if (S.NumVertices!=Expected || S.NumIndices!=Expected) return true;
    const double R=Small ? 13.4 : Medium ? 16. : 16.5;
    double Outer=0.,Rear=0.;
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto V=S.Vertex(I);
        Outer=std::max(Outer,std::hypot(double(V.Position[0]),double(V.Position[2])));
        Rear=std::min(Rear,Side*double(V.Position[1]));
    }
    if (std::abs(Outer-(.91*R+2.2))>.002 || std::abs(Rear+5.6)>.002) return true;
    constexpr double Span[]={5.15,6.4,7.45,8.45};
    FRefinedSection Next;
    Casting{Next,Kind,Side,R,Span[Kind]}.Build();
    Out=std::move(Next);
    Parts.front()=Out.View(1);
    return true;
}
}
