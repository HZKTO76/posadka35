// Переднеприводные варианты 2108 кабриолет, 2108, 21099, 2110, 2115 и 2112.
#pragma once
#include "P35Vintage.h"
namespace PosadkaBake::Samara
{
using Coachwork::V3;
using namespace Coachwork::FrontTrim;
using Vintage::Point;

inline bool RearHandle(const FVertex& V)
{
    const auto P=Point(V);
    return P.X< -55. && P.X> -79. && P.Z>74. && P.Z<85. && std::abs(P.Y)>79. &&
        ((Match(V,.60,0.) && V.Color[0]==2) || (Match(V,.25,0.) && V.Color[0]==5));
}

inline void JoinQuarter(FVertex& V)
{
    // Возвращаем фальц наружу на 12 мм по маске эмали, включая промежуточные вершины.
    const auto P=Point(V);
    if (P.X< -85 || P.X> -75 || P.Z>94 || std::abs(P.Y)<74 ||
        V.UV[0]<.58665f || V.UV[0]>.60668f) return;
    V.Position[1]+=float(std::copysign(1.2*(1.-V.Color[3]/255.),P.Y));
    V.Color[0]=V.Color[1]=V.Color[2]=V.Color[3]=255;
    if (std::abs(V.Normal[0])>.65)
    {
        V.Normal[0]=.004f;
        V.Normal[1]=float(std::copysign(1.,P.Y));
    }
}

inline V3 Profile(int Id,V3 P,int Source=4)
{
    const auto S=Coachwork::Step;
    const double A=std::abs(P.Y),Side=P.Y<0. ? -1. : 1.;
    if (Id==12 || Id==8)
    {
        // Передняя дверь удлиняется вместе с замком, рамкой и B-стойкой.
        // На 2108 растяжка заканчивается перед стойкой A. Иначе углы
        // общего для 2108 и 2109 стекла уходят к корме почти на 9 см.
        const double Door=Id==12 ? 1.-S(-9.,18.,P.X)*S(84.,102.,P.Z) : 1.;
        P.X-=14.5*S(-94.,-41.,P.X)*(1.-S(-18.,71.,P.X))*S(29.,52.,A)*Door;
        P.Z-=1.45*S(115.,195.,P.X)*S(52.,64.,P.Z)*(1.-S(33.,74.,A));
        return P;
    }
    const bool Boxy=Id==13,Sam=Id==15,Hatch=Id==16;
    const double X=P.X,Z=P.Z;
    const double Front=S(160.,Hatch ? 192. : 196.,X);
    if (Front>0.)
    {
        // Сечения маски сняты с уже сформованного кузова. Изменяем
        // наклон верхнего угла вместе с посадочным местом и стеклом.
        const double O=S(36.,66.,A);
        const bool Tall=Source==5,Patrol=Source==6;
        const double Low=Hatch ? 55.4+.84*S(56.,70.,A) : Tall ?
            57.31+1.12*S(16.,34.,A)-2.51*S(39.,54.,A)+5.21*S(55.,73.,A) : (Patrol ? 1. : 0.)+
            54.84+1.62*S(16.,33.,A)-2.56*S(33.,51.,A)+3.7*S(54.,72.,A);
        const double High=Hatch ? 62.1+8.7*S(28.,70.,A) : Tall ?
            70.88-.95*S(11.,30.,A)+9.32*S(30.,62.,A) : (Patrol ? 1. : 0.)+
            66.37-1.24*S(14.,33.,A)+11.1*S(36.,65.,A)-3.72*S(65.,73.,A);
        const double T=std::clamp((Z-Low)/(High-Low),0.,1.);
        const double W=Front*S(48.7,Low,Z)*(1.-S(High+1.,106.,Z));
        const double Throat=S(4.,30.,A)*(1.-S(40.,63.,A));
        const double Start=Boxy ? 53.1 : Sam ? 55.4 : Hatch ? 53.9 : 55.;
        const double End=Boxy ? 66.8 : Sam ? 62.8+6.1*O : (Hatch ? 65.2 : 66.4)+1.8*O;
        P.Z+=W*std::lerp(Start-Low,End-High,T);
        P.Y+=W*Side*Throat*((.5-T)*(Sam ? 1.85 : Hatch ? 6.4 : 5.1)+(Sam ? -1.2 : 1.2));
        P.X+=W*(Hatch ? 4.2 : Boxy ? 10.45 : Sam ? 4.55 : 6.35)*S(34.,76.,A)*(.54+.46*T);
        const double Bumper=Front*(1.-S(48.,55.,Z));
        P.X+=Bumper*(Boxy ? 2.9 : Sam ? -.57 : 1.2)*S(27.,80.,A);
        P.Z+=Bumper*(Boxy ? 1.9 : Sam ? -.48 : .34)*(1.-S(18.,36.,Z));
    }
    const double Back=S(128.,201.,-X),Waist=S(38.,88.,Z);
    P.X-=Back*(Boxy ? 1.95 : Hatch ? 2.6 : Sam ? 1.15 : -.48)*Waist;
    P.Z+=Back*Waist*(Boxy ? .6 : Sam ? 2.45 : Hatch ? 1.8 : 1.45);
    if (Boxy)
    {
        // Ломаный клинообразный профиль 21099. Узкая решётка, почти
        // вертикальный торец капота, прямой скат к короткой крышке багажника.
        const double Nose=S(104.,216.,X),Sill=1.-S(35.,48.,Z);
        P.Y+=Side*(1.72*S(38.,72.,A)-1.65*S(24.,36.,A)*(1.-S(44.,52.,A)))*S(51.,68.,Z)*(1.-S(68.,95.,Z))*Nose;
        P.X+=Nose*(2.75*S(53.,71.,Z)-5.31+S(27.,78.,A)*(1.45+1.34*Sill));
        P.Z+=Nose*(-2.53*S(68.,84.,Z)*(1.-.34*S(36.,78.,A))+3.36*Sill);
        P.X+=Back*Waist*4.4+S(49.,107.,-X)*S(92.,137.,Z)*5.4;
        P.Z-=Back*S(70.,94.,Z)*2.65+S(117.,146.,Z)*2.8;
    }
    if (Id==14 || Hatch)
    {
        P.Y-=Side*1.6*S(56.,84.,A)*S(73.,99.,Z)*S(25.,120.,-X);
        P.Z+=1.34*S(99.,135.,Z)*S(-151.,-58.,X)*(1.-S(-27.,29.,X));
    }
    return P;
}

inline bool FrontPiece(const FVertex& V)
{
    const auto P=Point(V);
    return P.X>182 && std::abs(P.Y)<74 && P.Z>51.45 && P.Z<81. &&
           !Match(V,.35,0.) && !Match(V,.53,.41) && !Match(V,.59,.36);
}

inline void Head(Vintage::Optics& O,int S)
{
    const bool Hatch=O.Id==16,Single=O.Id==13,Sam=O.Id==15;
    const bool Tall=O.B.Model==5;
    const double Shift=(Tall || O.B.Model==6) ? 1. : 0.;
    const double Inner=Hatch ? 24.9 : 28.7+Shift,Outer=Hatch ? 62.1 : 63.+Shift;
    const double Low=Hatch ? 56.1 : Tall ? 58.1 : 55.82+Shift,High=Hatch ? 65.7 : Tall ? 73.6 : 67.72+Shift;
    const double Turn=Outer-(Single ? 7.8 : Sam ? 4.56 : 4.9);
    auto& M=O.B.Mesh;
    O.Sheet(M,S*Inner,S*Outer,Low,High,-1.88,Vintage::Black);
    O.Sheet(M,S*(Inner+.45),S*Turn,Low+.49,High-.49,-1.24,Vintage::Reflector,17);
    O.Sheet(M,S*Turn,S*(Outer-.55),Low+.36,High-.36,.48,Amber,9);
    if (Single)
    {
        O.Sheet(*O.Lamp,S*31.,S*54.,57.4,66.1,-.41,Vintage::Light);
        O.Round(42.9*S,61.75,4.9);
        for (int J=1;J<8;++J)
        {
            const double H=std::lerp(Low,High,J/8.);
            O.B.Rail(S*(Turn+.4),H,S*(Outer-.55),H,.19,.75,{0xff8811,.32f,.03f});
        }
    }
    else
    {
        const double Mid=.5*(Low+High);
        O.Round(S*(Inner+7.55),Mid,Hatch ? 3.73 : Sam ? 3.54 : 4.);
        O.Round(S*(Turn-7.9),Mid,Hatch ? 4.21 : Sam ? 4.34 : 4.91);
    }
    O.Sheet(*O.Lens,S*Inner,S*Outer,Low,High,1.23,Vintage::Clear,23);
    if (!Sam)
        for (int I=1;I<16;++I)
        {
            const double Y=S*std::lerp(Inner,Turn,I/16.);
            O.B.Rail(Y,Low+.6,Y,High-.6,.09,.91,Glass);
        }
    for (double Z:{Low,High}) O.B.Rail(S*Inner,Z,S*Outer,Z,.72,1.27,Single ? Rubber : Smoked);
    for (double Y:{Inner,Turn,Outer}) O.B.Rail(S*Y,Low,S*Y,High,.52,1.27,Rubber);
}

inline void Intake(Vintage::Optics& O)
{
    const bool Hatch=O.Id==16,Single=O.Id==13,Sam=O.Id==15;
    const bool Tall=O.B.Model==5;
    const double Shift=(Tall || O.B.Model==6) ? 1. : 0.;
    const double W=Hatch ? 23.53 : 27.3+Shift;
    const double Low=Hatch ? 56.2 : Tall ? 58.1 : 55.9+Shift,Top=Hatch ? 65. : Tall ? 73.05 : 66.9+Shift;
    O.Sheet(O.B.Mesh,-W,W,Low,Top,-.65,Vintage::Black);
    for (int K=-7;K<=7;++K) O.B.Rail(W*K/7.4,Low,W*K/7.4,Top,.34,-.34,Blade);
    if (Single)
    {
        O.Border(W-.9,Low+.68,Top-.52,1.76,.56,1.3,Vintage::Glint);
        O.B.Rail(-W+1.,61.53,W-1.,61.53,1.31,.93,Vintage::Glint);
        O.Badge(61.52,1.32);
        return;
    }
    const int N=Sam ? 2 : 4;
    for (int K=0;K<N;++K)
    {
        const double H=std::lerp(Low+1.31,Top-1.35,double(K)/(N-1));
        O.B.Rail(-W,H,W,H,.91,.61,Sam ? Rubber : Blade);
    }
    for (double Z:{Low+.24,Top-.23})
        O.B.Rail(-W,Z,W,Z,.73,.88,Sam ? Blade : Chrome);
    O.Badge(.5*(Low+Top),1.);
}

// Опора ставится на реальную поверхность крышки багажника. Обе ножки
// и стоп-сигнал отрываются и деформируются вместе с панелью 14.
inline double Support(const FRefinedSection& Lid,double X,double Y)
{
    double H=0;
    for (std::size_t I=0;I<Lid.Indices.size();I+=3)
    {
        auto At=[&](int J){return Point(Lid.Vertices[Lid.Indices[I+J]]);};
        const auto A=At(0),B=At(1)-A,C=At(2)-A;
        const double Det=B.X*C.Y-B.Y*C.X;
        if (std::abs(Det)<1.e-8) continue;
        const double U=((X-A.X)*C.Y-(Y-A.Y)*C.X)/Det,W=((Y-A.Y)*B.X-(X-A.X)*B.Y)/Det;
        if (U>=0 && W>=0 && U+W<=1) H=std::max(H,A.Z+U*B.Z+W*C.Z);
    }
    return H;
}

inline bool Spoiler(FRefinedSection& Painted,FRefinedSection& Metal)
{
    const double Height=Support(Painted,-197.,46.);
    if (Height<85. || Height>108.) return false;
    const auto Surface=[](double X,double Y,double Z,double U,double V)
    {
        return FVertex{{float(X),float(Y),float(Z)},{0,0,1},{float(U),float(V)},{255,255,255,255}};
    };
    for (int S:{-1,1})
    {
        const double Base=Support(Painted,-197.,46.*S);
        if (Base<85. || Base>108.) return false;
        Vintage::Grid(Painted,16,4,[&](double U,double V)
        {
            const double Phi=U*2.*std::numbers::pi;
            return Surface(-197.-5.*V+4.45*std::cos(Phi),S*(46.+3.8*V)+2.35*std::sin(Phi),
                           std::lerp(Base-1.8,Height+6.,V),U,V);
        });
    }
    struct Section {double X,Z;};
    constexpr Section Cut[]={{-7.8,1.45},{-7.9,.04},{-6.8,-.6},{1.4,-.91},{5.75,-.7},
        {7.65,-.34},{7.8,.15},{6.7,.61},{1.1,.72},{-6.41,1.53},{-7.8,1.45}};
    auto Span=[&](double U,Section P,double V)
    {
        const double T=2.*U-1.;
        return Surface(-202.+P.X+4.13*T*T,T*59.,Height+6.5+P.Z-1.12*T*T,U,V);
    };
    for (std::size_t I=1;I<std::size(Cut);++I)
        Vintage::Grid(Painted,36,1,[&](double U,double V)
        {
            const auto A=Cut[I-1],B=Cut[I];
            return Span(U,{std::lerp(A.X,B.X,V),std::lerp(A.Z,B.Z,V)},V);
        });
    for (int End:{0,1}) for (std::size_t I=1;I<std::size(Cut);++I)
    {
        const auto K=std::uint32_t(Painted.Vertices.size());
        for (auto P:{Section{0.,0.},Cut[I-1],Cut[I]})
        {
            auto V=Span(End,P,.5);
            V.Normal[1]=End ? 1.f : -1.f;
            V.Normal[2]=0;
            Painted.Vertices.push_back(V);
        }
        Painted.Indices.insert(Painted.Indices.end(),{K,K+1+!End,K+1+End});
    }
    Vintage::Grid(Metal,12,1,[&](double U,double V)
    {
        auto P=Span(.395+.21*U,{-8.01,.14+1.02*V},V);
        Vintage::FinishVertex(P,Vintage::Ruby);
        return P;
    },true);
    return true;
}

// ВАЗ-2108 «Наташа». Верхний кант ветрового стекла и поперечная дуга
// связаны с каркасом. Крышка и сложенный тент остаются на корме.
namespace Cabriolet
{
inline FVertex Surface(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{0,0,1},{float(U),float(V)},{255,255,255,255}};
}

// Замкнутое овальное сечение поперечины в плоскости, нормальной к
// направляющей. По краям дуга уходит внутрь усилителей боковины.
template<class Path>
inline void Bow(FRefinedSection& M,Path Curve,double RX,double R,Finish F)
{
    Vintage::Grid(M,68,20,[&](double U,double V)
    {
        const auto P=Curve(U),D=Curve(U+.0001)-Curve(U-.0001);
        const double A=2.*std::numbers::pi*V,L=R*std::sin(A)/std::hypot(D.Y,D.Z);
        auto W=Surface({P.X+RX*std::cos(A),P.Y-L*D.Z,P.Z+L*D.Y},U,V);
        Vintage::FinishVertex(W,F);
        return W;
    });
}

inline void Hoop(FRefinedSection& M)
{
    const auto Bar=[](double U)
    {
        const double T=2.*U-1.,Y=70.2*T,C=T*T;
        return V3{-36.7+2.*C,Y,137.6-2.3*C-49.*C*C*C*C*C*C};
    };
    Bow(M,Bar,6.4,3.73,Blade);
    Bow(M,[](double U)
    {
        const double T=2.*U-1.;
        return V3{15.7-3.93*T*T,T*56.8,134.12-1.38*T*T};
    },3.55,3.06,Rubber);

    // Мягкие складки чехла сжатого тента. Край спрятан под кулиской.
    for (int Row=0;Row<3;++Row)
    {
        const auto Roll=[&](double U)
        {
            const double T=2.*U-1.,C=T*T;
            const double F=std::sin(5.5*T+.85*Row)*std::sin(19.*T+Row);
            return V3{-132.5+5.*C+.95*F,T*(65.-Row*3.),97.5+Row*4.-7.3*C*C+.84*F};
        };
        Bow(M,Roll,17.-3.6*Row,3.62,{0x060708,.82f,.03f});
    }
}

inline double Shoulder(double X)
{
    return 92.12+4.81*Coachwork::Step(39.,164.,-X)-6.6*Coachwork::Step(171.,186.,-X);
}

inline void Deck(FRefinedSection& M,FRefinedSection& Hardware,bool Sides,bool Lid)
{
    if (Sides) for (int S:{-1,1})
    {
        // Первая контрольная линия повторяет боковину при Z=91 см.
        // Обе кромки в торце плавно тонут в штатном радиусе фонаря.
        auto Rail=[](double U,int Index)
        {
            const double X=-186.+151.9*U,D=Coachwork::Step(76.,171.,-X),E=Coachwork::Step(173.,186.,-X);
            const double H=Shoulder(X),Low=91.06-3.81*E;
            const double Edge=80.01-3.15*D-6.4*E,W=H-Low;
            const V3 Cut[]={
                {X,Edge,Low},{X,Edge-.19*W,H-.76},{X,Edge-.19*W-.85,H-.14},
                {X,Edge-.19*W-2.,H},{X,65.,H},{X,62.1,H-.63},
                {X,61.,H-1.64},{X,60.88,Low-1.45}
            };
            return Cut[Index];
        };
        for (int K=1;K<=7;++K)
            Vintage::Grid(M,64,1,[&](double U,double V)
            {
                auto P=Rail(U,V==0. ? K-1 : K);
                P.Y*=S;
                return Surface(P,U,V);
            },S>0);
        Vintage::Grid(Hardware,44,10,[&](double U,double V)
        {
            const double X=-178.6+144.5*U,A=2.*std::numbers::pi*V;
            auto P=Surface({X,S*(65.25+1.25*std::cos(A)),Shoulder(X)+.61*std::sin(A)},U,V);
            Vintage::FinishVertex(P,Rubber);
            return P;
        },S>0);
    }
    if (Lid)
    {
        Vintage::Grid(M,28,42,[&](double U,double V)
        {
            const double Y=123.4*(V-.5),X=-186.2+61.1*U;
            const double Crown=1.31*(1.-std::pow(Y/62.,2.));
            return Surface({X,Y,Shoulder(X)-.85+Crown},U,V);
        });
    }
}

// Две пары круглых приборов с отдельными параболическими отражателями.
// Внешняя секция поворотника за вертикальными призмами, как на экспортной 2108.
inline void Twin(Vintage::Optics& O,int Side)
{
    auto& M=O.B.Mesh;
    O.Sheet(M,Side*29.94,Side*61.75,50.79,61.76,-1.65,Vintage::Grey);
    O.Sheet(M,Side*56.1,Side*61.24,51.13,61.37,.25,Amber,10);
    O.Sheet(*O.Lens,Side*56.,Side*61.4,51.09,61.42,.94,Vintage::Clear,11);
    for (double Y:{36.69,49.56}) O.Round(Y*Side,56.18,4.98);
    for (double Z:{50.82,61.67}) O.B.Rail(Side*29.9,Z,Side*61.75,Z,.58,.82,Blade);
    for (double Y:{29.94,55.93,61.64}) O.B.Rail(Side*Y,50.92,Side*Y,61.7,.56,.78,Rubber);
}

inline void Grille(Vintage::Optics& O)
{
    O.Sheet(O.B.Mesh,-29.72,29.72,50.83,61.64,-1.42,Vintage::Grey);
    O.Sheet(O.B.Mesh,-24.65,24.65,52.89,59.42,-.97,Vintage::Black);
    O.Border(24.65,52.89,59.42,1.65,.07,.7,Blade);
    for (double Z:{54.3,56.12,57.94}) O.B.Rail(-24.4,Z,24.4,Z,.64,-.06,Blade);
    O.Badge(56.17,.25);
}

// Режем треугольники по линии заднего края рамки и борта. Простое удаление
// полигонов по вершинам дало бы зубцы с шагом дискретизации 6 или 13 см.
inline void CutSkin(FRefinedSection& M)
{
    auto Height=[](const FVertex& V)
    {
        const auto P=Point(V);
        return std::max({P.X-16.+.0012*P.Y*P.Y,91.94-P.Z,-178.6-P.X});
    };
    auto Along=[](const FVertex& A,const FVertex& B,double T)
    {
        FVertex V=A;
        for (int K=0;K<3;++K)
        {
            V.Position[K]=float(std::lerp(A.Position[K],B.Position[K],T));
            V.Normal[K]=float(std::lerp(A.Normal[K],B.Normal[K],T));
        }
        for (int K=0;K<2;++K) V.UV[K]=float(std::lerp(A.UV[K],B.UV[K],T));
        for (int K=0;K<4;++K) V.Color[K]=std::uint8_t(std::lround(std::lerp(A.Color[K],B.Color[K],T)));
        return V;
    };
    FRefinedSection Kept;
    std::vector<std::uint32_t> Remap(M.Vertices.size(),UINT32_MAX);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        std::uint32_t Poly[4];
        int Count=0;
        for (int J=0;J<3;++J)
        {
            const auto K=M.Indices[I+J];
            const auto& A=M.Vertices[K];
            const auto& B=M.Vertices[M.Indices[I+(J+1)%3]];
            const double U=Height(A),W=Height(B);
            if (U>=0.)
            {
                if (Remap[K]==UINT32_MAX)
                {
                    Remap[K]=std::uint32_t(Kept.Vertices.size());
                    Kept.Vertices.push_back(A);
                }
                Poly[Count++]=Remap[K];
            }
            if (U*W<0.)
            {
                Poly[Count++]=std::uint32_t(Kept.Vertices.size());
                Kept.Vertices.push_back(Along(A,B,U/(U-W)));
            }
        }
        for (int J=2;J<Count;++J)
            Kept.Indices.insert(Kept.Indices.end(),{Poly[0],Poly[J-1],Poly[J]});
    }
    M=std::move(Kept);
}

inline bool Open(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel>0 && Panel<10) return true;
    const bool Frame=Panel<=0,Lid=Panel<0 || Panel==14;
    FRefinedSection *Paint=nullptr,*Trim=nullptr;
    for (std::size_t I=0;I<Storage.size();++I)
    {
        auto& M=Storage[I];
        const auto Mat=Parts[I].Material;
        if (Mat==19)
        {
            Paint=&M;
            if (Frame) CutSkin(M);
        }
        if (Mat==2)
        {
            if (!Frame) M={};
            else Vintage::Remove(M,[](const FVertex& V){ return V.Position[0]<0 || std::abs(V.Normal[1])>.71; });
        }
        if (Mat!=1) continue;
        Trim=&M;
        Vintage::Remove(M,[](const FVertex& V)
        {
            const auto P=Point(V);
            if (Match(V,.95,0.) && V.Color[0]==107) return true;
            if (Match(V,.9,0.) && V.Color[0]==97) return true;
            if (Match(V,.37,.36) || Match(V,.51,.08) || Match(V,.51,0.) || Match(V,.49,.28))
                return P.Z>89. && std::abs(P.Y)>51.;
            if (Match(V,.9,0.) && V.Color[0]==19 && std::abs(P.Y)>54. && P.Z>88.) return true;
            if (Match(V,.35,0.) && V.Color[0]==4 && P.X< -24. && P.Z>88.) return true;
            if (P.X< -110. && P.Z>94. && !Match(V,.92,0.) && !Match(V,.95,0.)) return true;
            return false;
        });
    }
    if (Frame || Lid)
    {
        if (!Paint || !Trim) return false;
        Deck(*Paint,*Trim,Frame,Lid);
        if (Frame) Hoop(*Trim);
    }
    // Двери без рамок и опущенные стёкла. Не экспортируем пустые секции.
    for (std::size_t I=Storage.size();I-->0;)
    {
        if (!Storage[I].Indices.empty()) continue;
        if (Parts[I].Material!=2) return false;
        Storage.erase(Storage.begin()+I);
        Parts.erase(Parts.begin()+I);
    }
    return true;
}
}

inline bool Build(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,int Donor=4)
{
    if (Donor<4 || Donor>6 || (Donor!=4 && Id!=14) || (Id!=8 && (Id<12 || Id>16)) || Panel< -1 || Panel>14 ||
        Parts.size()!=Storage.size() || Parts.empty()) return false;
    const int Source=Id==12 || Id==8 ? 2 : Id==16 ? 3 : Donor;
    const bool Whole=Panel<0;
    if (Id==8 && !Cabriolet::Open(Panel,Parts,Storage)) return false;
    FRefinedSection *Metal=nullptr,*Lamp=nullptr,*Lens=nullptr,*Painted=nullptr;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto M=Parts[I].Material;
        if (M==1) Metal=&Storage[I];
        if (M==3) Lamp=&Storage[I];
        if (M==5) Lens=&Storage[I];
        if (M==19 || M==20 || M==21) Painted=&Storage[I];
    }
    if (Id==12 || Id==8)
    {
        if ((Whole || Panel==12 || Panel==13) && (!Metal || !Vintage::Remove(*Metal,RearHandle))) return false;
        if (Id==12 && (Panel==7 || Whole))
        {
            if (!Metal) return false;
            Builder B{2,*Metal};
            for (double Z:{51.45,60.04}) B.Rail(-27.2,Z,27.2,Z,1.12,1.14,Vintage::Grey);
            if (!B.Valid) return false;
        }
    }
    if (Id!=12 && (Whole || (Panel>=5 && Panel<=7)))
    {
        if (!Metal || (Panel!=7 && (!Lens || !Lamp))) return false;
        if (Whole)
        {
            if (Id==8)
            {
                Vintage::Remove(*Metal,[](const FVertex& V)
                {
                    const auto P=Point(V);
                    return P.X>183. && std::abs(P.Y)<70 && P.Z>49.88 && P.Z<68. &&
                        !Match(V,.35,0.) && !Match(V,.53,.41) && !Match(V,.59,.36);
                });
            }
            else if (!Vintage::Remove(*Metal,FrontPiece)) return false;
            Vintage::Remove(*Lamp,[](const FVertex& V){return V.Position[0]>176.;});
            Vintage::Remove(*Lens,[](const FVertex& V){return V.Position[0]>176.;});
        }
        else for (auto& M:Storage) M={};
        Vintage::Optics O{Id,{Source,*Metal},Lamp,Lens};
        if (Id==8)
        {
            if (Panel==7 || Whole) Cabriolet::Grille(O);
            if (Panel==5 || Whole) Cabriolet::Twin(O,-1);
            if (Panel==6 || Whole) Cabriolet::Twin(O,1);
        }
        else
        {
            if (Panel==7 || Whole) Intake(O);
            if (Panel==5 || Whole) Head(O,-1);
            if (Panel==6 || Whole) Head(O,1);
        }
        if (!O.B.Valid) return false;
    }
    if (Id==15 && (Whole || Panel==14) && (!Painted || !Metal || !Spoiler(*Painted,*Metal))) return false;
    for (std::size_t I=0;I<Storage.size();++I)
    {
        auto& M=Storage[I];
        if (M.Indices.empty()) return false;
        for (auto& V:M.Vertices)
        {
            const auto P=Point(V);
            if (&M==Painted)
            {
                if (Id==12 || Id==8) JoinQuarter(V);
                if ((Id==12 || Id==13) && (Panel==2 || Panel==3 ||
                    (Whole && std::abs(P.X)>199. && P.Z<50.3 && P.Z>20.5)))
                {
                    V.Color[0]=6;
                    V.Color[1]=7;
                    V.Color[2]=8;
                    V.Color[3]=0;
                }
            }
            if (!Vintage::Transform(V,[&](V3 Q){return Profile(Id,Q,Source);})) return false;
        }
        Parts[I]=M.View(Parts[I].Material);
    }
    return true;
}
}
