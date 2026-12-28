// Съёмные юбки и спойлеры седанов 2103/2105/2106/2107. Брус сохраняется целиком,
// обе опоры и площадка низкой накладки снимают высоту с реального листа.
#pragma once
#include "P35ClassicSedans.h"
#include "P35SpoilerProfile.h"
#include "P35Samara.h"

namespace PosadkaBake::ClassicRearKit
{
using Coachwork::Step;
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
using SpoilerProfile::Span;
using SpoilerProfile::Collar;
using SpoilerProfile::Tau;
using SpoilerProfile::Metal;
using Vintage::Grid;
constexpr Finish Rubber{0x030404,.64f,.02f},Plastic{0x0f1113,.45f,.08f},
    Black{0x010202,.79f,.01f},Graphite{0x191b1c,.31f,.39f};

inline FVertex Enamel(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(U),float(V)},{255,255,255,255}};
}

struct Valance
{
    int Id;
    bool Sport;
    FRefinedSection& Paint;
    FRefinedSection& Trim;

    // Центры скруглений и боковые окончания совпадают с заводским брусом.
    // T следует периметру, H — от верхней полки юбки до нижнего подворота.
    static constexpr int Corner=74,Flank=92,Tip=108,Arch=128,End=132;
    struct Row {double H,D;};
    static constexpr Row Section[]={{-.004,-5.08},{.006,-3.54},{.018,-2.76},{.034,-2.30},
        {.057,-2.02},{.092,-1.91},{.148,-1.92},{.19,-2.15},{.208,-2.38},
        {.23,-2.44},{.26,-2.41},{.37,-2.29},{.48,-2.26},{.59,-2.21},{.70,-2.03},
        {.755,-1.82},{.792,-1.46},{.823,-1.16},{.854,-1.04},{.881,-1.09},
        {.903,-1.39},{.914,-1.63},{.93,-1.70},{.951,-1.59},{.974,-1.67},
        {.99,-1.92},{1.,-2.44},{1.,-3.73},{.992,-5.04}};
    static constexpr int Last=int(std::size(Section))-1;

    V3 At(double T,double H,double D) const
    {
        const bool Six=Id==1,Three=Id==21;
        const double A=std::abs(T),K=std::min(1.,A/Corner);
        const double Angle=Tau*.25*std::clamp((A-Corner)/(Flank-Corner),0.,1.);
        const double Side=std::clamp((A-Flank)/(Tip-Flank),0.,1.);
        const double Extension=std::clamp((A-Tip)/(Arch-Tip),0.,1.);
        const double Fold=Tau*.25*std::max(0.,(A-Arch)/(End-Arch));
        const double Y=(Six ? 71.32 : Three ? 73.95 : 73.8)*K;
        const double Heat=std::abs((Six || Three ? std::copysign(Y,T) : T)-45.);
        const double Notch=(1.-Step(4.,7.2,Heat))*(1.-.048*Step(0.,4.,Heat));
        const double Top=Three ? 41.29+.73*Side*Side-2.66*Step(0.,1.,Extension) : Six ? 39.71-.06*Side :
            45.6-(Id==11 ? 5.85 : 5.72)*(1.-.065*Side)-3.55*Step(0.,1.,Extension);
        const double Base=(Sport ? 17.65 : 22.23)+1.53*Step(73.,Tip,A)+(Sport ? 1.42 : .25)*Extension;
        double Z=std::lerp(Top,std::lerp(Base,Six || Three ? 29.05 : 34.27,Notch),H);
        if (Three)
        {
            // Между рядами 7 и 13 оставляем карман для штатного фонаря.
            const double Rim=H<=.19 ? std::lerp(Top,37.67,H/.19) :
                H<=.59 ? std::lerp(37.67,28.89,(H-.19)/.4) : std::lerp(28.89,Base,(H-.59)/.41);
            Z=std::lerp(Z,Rim,1.-Step(8.6,13.6,std::abs(T+30.5)));
        }
        const double Depth=D;
        const double Out=Step(.03,.92,H);
        // У арки верхняя полка подрезана по боковине кузова.
        if (D< -3.5 && H<.04) D=std::lerp(D,-3.5+.16*(D+3.5),Step(Flank,Tip,A));
        if (Three)
        {
            D-=1.68*(1.-Step(3.37,5.18,std::abs(Y-40.6)))*(1.-Step(.30,.49,H));
            D+=.58*Step(Corner-2.,Corner,A);
        }
        else if (Six)
        {
            // Нижний конец каждого клыка опускается ниже бруса на 18 мм.
            D-=1.34*(1.-Step(2.86,4.31,std::abs(Y-42.41)))*(1.-Step(.05,.27,H));
            D+=.55*Side;
        }
        else D+=(Id==11 ? .24 : .88)*Step(Corner-2.,Corner,A);
        D+=Out*((Sport ? 1.36 : -.51)-Side*(Sport ? 1.67 : 1.18));
        if (Sport)
        {
            // Углубление центральной тёмной вставки и боковых жалюзи.
            D-=2.31*Step(.37,.59,H)*(1.-Step(29.,36.,A));
            D-=1.72*(1.-Step(6.,9.,std::abs(A-62.)))*Step(.26,.37,H)*(1.-Step(.59,.755,H));
        }
        const double Radius=Six ? 14.25 : Three ? 10.8 : 10.5;
        const double Reach=Six ? 209.05-(.7+3.05*K)*K*K : Three ? 209.4-3.05*K*K : 209.1-2.78*K*K;
        const double X=Reach+(Radius+D)*std::cos(Angle)-Radius-(Three ? 13.6 : 16.1)*Side-
            (Six ? 18.72 : Three ? 25.8 : 21.55)*Extension-.66*std::sin(Fold);
        // За концом бруса юбка обнимает нижнюю штамповку вплоть до арки.
        // Кромка у шины заворачивает внутрь по радиусу.
        const double Edge=(Six || Three ? 82.21 : 81.66)-.095*std::max(0.,35.-Z)-.30*std::max(0.,29.-Z)+.136*(Depth+2.2);
        const double B=std::lerp(Y+(Radius+D)*std::sin(Angle),Edge,Step(0.,1.,Extension))-
            .385*(1.-std::cos(Fold));
        V3 P{-X,std::copysign(B,T),Z};
        return Three ? Troyka::Shape(P) : P;
    }

    // Съёмный фонарь заднего хода 2103 выступает из отдельной ниши.
    // Верхний паз пропускает скобу, крепящую фонарь к брусу.
    void ReversePocket() const
    {
        const auto Return=[&](int A,int B,int J,int K,bool Flip)
        {
            Grid(Trim,B-A+K-J,5,[&](double U,double V)
            {
                const double T=std::lerp(double(A),double(B),U);
                const auto Ring=std::lround(std::lerp(double(J),double(K),U));
                const auto R=Section[Ring];
                auto P=At(T,R.H,R.D);
                constexpr double Face[]={0.,.12,.22,.29,.33,.35};
                constexpr double Depth[]={0.,-.032,.02,.16,.44,1.};
                const int I=int(std::lround(5.*V));
                const double UEdge=std::abs(T+30.5);
                const double Edge=std::min(std::abs(UEdge-8.5),std::abs(UEdge-2.5));
                if (Ring!=13 || UEdge>5.) P.Y+=std::copysign(Face[I]*(1.-Step(0.,2.5,Edge)),-30.5-T);
                P.Z+=Face[I]*((1.-Step(0.,2.,13.-Ring))-(1.-Step(0.,2.,std::abs(7.-Ring))));
                P.X=std::lerp(P.X,-195.16,Depth[I]);
                return Metal(P,I<2 ? Plastic : Rubber);
            },Flip);
        };
        Return(-33,-33,0,7,true);
        Return(-28,-28,0,7,false);
        Return(-39,-33,7,7,false);
        Return(-28,-22,7,7,false);
        Return(-39,-39,7,13,true);
        Return(-22,-22,7,13,false);
        Return(-39,-22,13,13,true);
    }

    void Vent(int S) const
    {
        // Косые лопатки между двумя торцевыми рёбрами. Их задние кромки
        // уходят внутрь углублённой стенки, передние ловят узкую полоску света.
        const auto Point=[&](double U,double V,double D,Finish F)
        {
            return Metal(At(S*(62.+U-.8*V),.48+.11*V,-2.24+D),F);
        };
        for (int I=-1;I<=1;++I)
            Grid(Trim,18,6,[&](double U,double V)
            {
                const double Q=2.*U-1.;
                constexpr double Depth[]={-.41,.38,1.08,1.28,1.29,.84,-.46};
                const int J=int(std::lround(V*6.));
                return Point(5.95*Q,.67*I+.32*(V-.5),Depth[J]-.22*Q*Q,J<3 ? Graphite : Rubber);
            },S<0);
        for (int I:{-1,1})
            Grid(Trim,6,12,[&](double U,double V)
            {
                const double T=U*2.-1.;
                return Point(5.95*I+.47*T,2.*V-1.,1.48-1.86*T*T,Plastic);
            },S<0);
    }

    void Fin(double Centre) const
    {
        Grid(Trim,8,12,[&](double U,double V)
        {
            constexpr double W[]={-.42,-.42,-.39,-.27,0.,.27,.39,.42,.42};
            constexpr double D[]={-1.1,1.2,2.1,2.38,2.50,2.38,2.1,1.2,-1.1};
            const auto I=std::lround(U*8.);
            const double H=.555+.43*V;
            const double Span=Centre*(1.+.048*V)+W[I];
            const double Out=std::lerp(-.61+.09*D[I],D[I],Step(0.,.85,V));
            auto P=At(Span,H,-2.11+Out);
            P.Z-=1.16*V*V;
            return Metal(P,I==4 ? Graphite : Plastic);
        });
    }

    void Build() const
    {
        const auto Band=[&](int Start,int Stop,int Upper,int Lower,bool Dark)
        {
            Grid(Dark ? Trim : Paint,Stop-Start,Lower-Upper,[&](double U,double V)
            {
                const double T=std::lerp(double(Start),double(Stop),U);
                const int J=Upper+int(std::lround(V*(Lower-Upper)));
                const auto R=Section[J];
                const V3 P=At(T,R.H,R.D);
                if (!Dark) return Enamel(P,.5+.5*T/End,R.H);
                if ((Id==1 || Id==21) && !Sport && (J==8 || J==9))
                    return Metal(P,J==8 ? Vintage::Glint : Vintage::Nickel);
                return Metal(P,J==8 || J==9 || J==22 ? Rubber : J<=14 ? Black : Plastic);
            });
        };
        const auto Strip=[&](int Start,int Stop,int Upper,int Lower,bool Dark)
        {
            if (Id!=21 || Upper>=13 || Start>=-22 || Stop<=-39)
                return Band(Start,Stop,Upper,Lower,Dark);
            const int L=Upper<7 ? -33 : -39,R=Upper<7 ? -28 : -22;
            if (Start<L) Band(Start,L,Upper,Lower,Dark);
            if (R<Stop) Band(R,Stop,Upper,Lower,Dark);
        };
        if (Id==21)
        {
            Strip(-End,End,0,7,false);
            Strip(-End,End,7,8,false);
            ReversePocket();
        }
        else Strip(-End,End,0,8,false);
        Strip(-End,End,8,9,true);
        if (!Sport && Id==21)
        {
            Strip(-End,End,9,13,false);
            Strip(-End,End,13,21,false);
        }
        else if (!Sport) Strip(-End,End,9,21,false);
        else
        {
            Strip(-End,End,9,11,false);
            int Start=-End;
            for (int Edge:{-69,-55,55,69,End})
            {
                Strip(Start,Edge,11,13,Edge==-55 || Edge==69);
                Start=Edge;
            }
            Strip(-End,-31,13,21,false);
            Strip(-31,31,13,21,true);
            Strip(31,End,13,21,false);
            for (int S:{-1,1}) Vent(S);
            for (int I:{-2,-1,0,1,2}) Fin((Id==21 ? 9.85 : 11.72)*I);
        }
        Strip(-End,End,21,Last,true);
        for (int S:{-1,1})
            Grid(Trim,3,Last,[&](double U,double V)
            {
                const auto R=Section[std::lround(V*Last)];
                auto P=At(S*End,R.H,R.D);
                const double Width=.23+.25*(1.-Step(31.,36.,P.Z))+.4*(1.-Step(22.,28.,P.Z));
                P.X+=.085*U;
                P.Y-=S*U*Width;
                return Metal(P,U<.4 ? Plastic : Rubber);
            },S<0);
    }
};

inline bool Lip(const FRefinedSection& Lid,FRefinedSection& Paint,FRefinedSection& Trim,int Id)
{
    const bool Early=Id==1 || Id==21;
    constexpr int N=92;
    constexpr double Chord[]={0.,.4,1.3,2.7,4.6,6.55,8.12,8.48};
    constexpr int M=int(std::size(Chord))-1;
    struct Rail {double X,Y,W,Rise,Z[M+1];};
    Rail Profile[N+1];
    for (int I=0;I<=N;++I)
    {
        const double Sample=std::sin(Tau*.5*(double(I)/N-.5));
        // У 2103 и 2106 есть узкое продольное ребро посередине крышки.
        const double T=Early ? std::copysign(std::pow(std::abs(Sample),1.32),Sample) : Sample;
        const double A=std::abs(T);
        auto& R=Profile[I];
        const double Side=Step(.66,1.,A),Tip=Step(.943,1.,A);
        R.Y=(Early ? 60.75 : 61.65)*T;
        R.W=1.-.11*Side-.46*Tip;
        R.X=(Early ? -193.84+3.66*A*A : -194.65+3.25*A*A)+1.99*Tip+(Id==21 ? 7.70 : 0.);
        R.Rise=1.-.29*Side-.36*Tip;
        for (int J=0;J<=M;++J)
        {
            R.Z[J]=Samara::Support(Lid,R.X+Chord[J]*R.W,R.Y);
            if (R.Z[J]<(Early ? 93. : 94.1) || R.Z[J]>99.) return false;
        }
    }
    // Шесть продольных линий контакта. На торцах накладка сходит
    // на нет до водостока, а на подштамповках прижимается всей подошвой.
    struct Seal {int J;double D,H;};
    constexpr Seal Pad[]={{1,0.,-.063},{2,0.,-.063},{3,0.,-.063},{4,0.,-.063},
        {5,0.,-.063},{6,0.,-.063},{6,.083,.062},{6,.05,.18},{6,-.08,.26},
        {5,0.,.26},{4,0.,.26},{3,0.,.26},{2,0.,.26},{1,.055,.26},
        {1,-.047,.18},{1,-.074,.088},{1,0.,-.063}};
    Span(Trim,N,int(std::size(Pad))-1,[&](int I,int J,double,double)
    {
        const auto& R=Profile[I];
        const auto F=J<0 ? Seal{4,0.,.10} : Pad[J];
        return Metal({R.X+(Chord[F.J]+F.D)*R.W,R.Y,R.Z[F.J]+F.H},Rubber);
    });
    struct Roll {double D,H;};
    constexpr Roll Edge[]={{8.65,.08},{8.81,.29},{8.82,.51},{8.64,.69},{8.31,.79},
        {7.2,.91},{5.48,1.23},{3.66,1.85},{2.18,2.62},{.79,3.39},{.0,3.62},
        {-.82,3.65},{-1.31,3.54},{-1.61,3.26},{-1.64,2.93},{-1.51,2.13},
        {-1.19,1.14},{-.84,.49},{-.4,.12},{0.,0.}};
    Span(Paint,N,M+int(std::size(Edge)),[&](int I,int J,double U,double V)
    {
        const auto& R=Profile[I];
        if (J>=0 && J<=M) return Enamel({R.X+R.W*Chord[J],R.Y,R.Z[J]+.148},U,V);
        const auto F=J<0 ? Roll{3.54,1.14} : Edge[J-M-1];
        const double L=std::clamp(F.D/Chord[M],-.13,1.);
        const double H=std::lerp(R.Z[0],R.Z[M],L)+.148+R.Rise*F.H;
        return Enamel({R.X+R.W*F.D,R.Y,H},U,V);
    });
    return true;
}

inline void Foil(FRefinedSection& Paint,double Offset)
{
    // Тонкое крыло с почти прямой задней кромкой и отгибом вверх.
    struct Shape {double X,Z;};
    constexpr Shape Lines[]={{0.,.82},{.05,.49},{.26,.18},{1.06,-.05},{2.49,-.26},
        {5.87,-.81},{9.04,-1.15},{12.33,-1.27},{14.84,-1.14},{16.49,-.89},
        {17.46,-.51},{17.88,-.08},{17.98,.39},{17.83,.82},{17.42,1.15},
        {16.23,1.48},{13.3,1.71},{9.34,1.76},{5.17,1.84},{2.98,1.97},
        {1.74,2.19},{.92,2.36},{.38,2.32},{.11,2.04},{0.,1.51},{0.,.82}};
    Span(Paint,108,int(std::size(Lines))-1,[&](int,int J,double U,double V)
    {
        const double T=std::sin(Tau*.5*(U-.5)),R=std::abs(T);
        const double Tip=Step(.946,1.,R),Turn=Step(.73,1.,R);
        const auto F=J<0 ? Shape{8.3,.51} : Lines[J];
        const double D=std::lerp(F.X,8.4,.091*Turn+.63*Tip);
        return Enamel({-200.7+Offset+4.76*T*T+D,67.15*T,106.61-1.22*T*T-1.72*Turn+
            F.Z*(1.-.49*Tip)+.05*Turn*(D-8.)},U,V);
    });
}

inline bool Bracket(int S,const FRefinedSection& Lid,const FRefinedSection& Underside,FRefinedSection& Trim,int Id)
{
    constexpr int N=48;
    const bool Early=Id==1 || Id==21;
    const double Shift=Id==21 ? 7.7 : 0.;
    const double BaseX=-184.18+Shift,HeadX=-189.94+Shift;
    constexpr double BaseY=44.85,HeadY=47.02;
    constexpr double A=7.14,B=2.96,C=5.89,D=2.12;
    struct Bearing {double U,V,Low,High;};
    Bearing P[N+1];
    for (int I=0;I<=N;++I)
    {
        const auto Flat=[](double T){return std::copysign(std::pow(std::abs(T),.615),T);};
        const double T=Tau*(I%N)/N,U=Flat(std::cos(T)),V=Flat(std::sin(T));
        const double Low=Samara::Support(Lid,BaseX+A*U,S*(BaseY+B*V));
        const double High=125.-Samara::Support(Underside,HeadX+C*U,S*(HeadY+D*V));
        if (Low<(Early ? 93. : 94.) || Low>99. || High<102. || High>108.) return false;
        P[I]={U,V,Low,High};
    }
    const double Level=Samara::Support(Lid,BaseX,S*BaseY);
    struct Pad {double W,H; Finish F;};
    constexpr Pad Rim[]={{.996,-.071,Rubber},{1.,.058,Rubber},{1.,.17,Rubber},{.992,.238,Rubber},
        {.962,.28,Black},{.954,.47,Plastic},{.927,.61,Graphite},{.856,.68,Plastic},
        {.687,.68,Plastic},{.395,.68,Plastic},{.22,.68,Plastic}};
    Collar(Trim,N,int(std::size(Rim))-1,S<0,[&](double U,double V)
    {
        const auto L=P[std::lround(N*U)];
        const auto R=Rim[std::lround(V*(std::size(Rim)-1))];
        const double X=BaseX+A*R.W*L.U,Y=S*(BaseY+B*R.W*L.V);
        const double Z=Early ? Samara::Support(Lid,X,Y) : std::lerp(Level,L.Low,R.W);
        return Metal({X,Y,Z+R.H},R.F);
    });
    struct Support {double T,Offset,W,H;};
    constexpr Support Post[]={{.055,0.,4.15,2.32},{.088,.014,4.07,2.21},{.108,.039,3.87,1.97},
        {.132,.053,3.77,1.89},{.193,.124,3.41,1.72},{.41,.402,3.2,1.58},
        {.65,.691,3.31,1.62},{.805,.891,3.91,1.73},{.87,.962,4.46,1.83},
        {.924,.988,5.44,2.04},{.964,1.,C,D},{.991,1.,C,D},{1.009,1.,C,D}};
    Collar(Trim,N,int(std::size(Post))-1,S<0,[&](double U,double V)
    {
        const auto L=P[std::lround(N*U)];
        const auto R=Post[std::lround(V*(std::size(Post)-1))];
        const double Z=Early && R.T>1. ? L.High+.08 : std::lerp(std::lerp(Level,L.Low,.59),L.High,R.T);
        return Metal({std::lerp(BaseX,HeadX,R.Offset)+R.W*L.U,
                      S*(std::lerp(BaseY,HeadY,R.Offset)+R.H*L.V),
                      Z},
                     R.T>.96 ? Rubber : R.T>.86 || R.T<.14 ? Graphite : Plastic);
    });
    for (int K:{-1,1})
    {
        const double X=BaseX+K*5.58,Y=S*BaseY;
        const auto Z=[&](double Offset){return Samara::Support(Lid,X+Offset,Y);};
        SpoilerProfile::Bolt(Trim,{X,Y,Z(0.)+.68},(Z(.42)-Z(-.42))/.84);
    }
    return true;
}

inline bool Apply(int Id,int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if ((Id!=1 && Id!=10 && Id!=11 && Id!=21) || (Panel!=3 && Panel!=14) || Style<1 || Style>2 ||
        Parts.size()!=Storage.size()) return false;
    std::size_t Skin=Parts.size(),Hardware=Parts.size();
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Parts[I].Material==17) Skin=I;
        if (Parts[I].Material==1) Hardware=I;
    }
    if (Hardware==Parts.size()) return false;
    FRefinedSection Paint,Trim;
    if (Panel==3) Valance{Id,Style==2,Paint,Trim}.Build();
    else
    {
        if (Skin==Parts.size() || Storage[Skin].Indices.empty()) return false;
        const auto& Lid=Storage[Skin];
        if (Style==1)
        {
            if (!Lip(Lid,Paint,Trim,Id)) return false;
        }
        else
        {
            Foil(Paint,Id==21 ? 7.7 : 0.);
            auto Under=Paint;
            for (auto& V:Under.Vertices) V.Position[2]=125.f-V.Position[2];
            for (int S:{-1,1}) if (!Bracket(S,Lid,Under,Trim,Id)) return false;
        }
    }
    ClassicSedans::HardwareNormals(Paint);
    ClassicSedans::HardwareNormals(Trim);
    const auto Append=[](FRefinedSection& To,const FRefinedSection& From)
    {
        const auto Start=std::uint32_t(To.Vertices.size());
        To.Vertices.insert(To.Vertices.end(),From.Vertices.begin(),From.Vertices.end());
        for (auto I:From.Indices) To.Indices.push_back(Start+I);
    };
    if (Skin==Parts.size())
    {
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(17));
    }
    Append(Storage[Skin],Paint);
    Append(Storage[Hardware],Trim);
    for (std::size_t I=0;I<Parts.size();++I)
        Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
