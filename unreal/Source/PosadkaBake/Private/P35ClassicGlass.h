// Верх кузова седанов 2103/2105/2106/2107. Оси и габариты в сантиметрах UE.
// Стекло и рамка каждой двери уходят вместе с ней при разрыве петель.
#pragma once
#include "P35ClassicSedans.h"
#include "P35HeatedGlass.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::ClassicGlass
{
using Vintage::Grid;
using Vintage::Point;
using Troyka::Metal;
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Coachwork::FrontTrim::Match;
constexpr Finish Rubber{0x050606,.5f,.02f},Edge{0x17181a,.33f,.19f};

inline FVertex Vertex(V3 P,double U,double V,bool Glass=false)
{
    if (Glass) return {{float(P.X),float(P.Y),float(P.Z)},{},{float(2.+U),float(V)},{1,1,1,255}};
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(U),float(V)},{255,255,255,255}};
}

// Обе дуги заданы от крыши вниз. Граничные сечения используют и
// наружный лист, и посадка резины. Края не заходят на подвижные крышки.
inline V3 Front(double U,double V)
{
    const double R=1.-2.*U,Q=R*R,B=V*(1.-V);
    return {std::lerp(37.4-3.7*Q,80.6-3.8*Q,V)+3.4*B,
        R*std::lerp(56.4,69.1,V),std::lerp(140.3-1.48*Q*Q,97.62-1.54*Q,V)+.56*B};
}
inline V3 Rear(double U,double V)
{
    const double R=1.-2.*U,Q=R*R,B=V*(1.-V);
    return {-std::lerp(99.8-3.4*Q,127.5-2.4*Q,V)-2.7*B,
        R*std::lerp(56.4,68.,V),std::lerp(140.3-1.48*Q*Q,98.65-1.35*Q,V)+.46*B};
}

// Точки на торцах штатных крыльев после формовки. Для переднего
// крыла оставляем отдельную кромку на съёмной панели 8/9.
inline V3 Wing(bool Back,int S,double T)
{
    constexpr V3 A[]={{82.03336,69.11658,95.14929},{82.00384,73.93971,94.29422},
                      {82.,75.89168,92.46582},{82.,77.09481,92.42381}};
    constexpr V3 C[]={{-129.07394,68.792305,96.96014},{-129.02959,73.48734,96.194916},
                      {-129.,78.0453,94.39125}};
    const auto* P=Back ? C : A;
    const int Count=Back ? 2 : 3;
    const int K=std::min(int(T*Count),Count-1);
    const double V=T*Count-K;
    return {std::lerp(P[K].X,P[K+1].X,V),S*std::lerp(P[K].Y,P[K+1].Y,V),
            std::lerp(P[K].Z,P[K+1].Z,V)};
}

inline void Beading(const HeatedGlass::Sheet& Pane,bool Back,double L,FRefinedSection& Trim)
{
    // Замок из полированного металла в пазу профилированной резины.
    struct Bead { double Width,Height; Finish F; };
    constexpr Bead Seal[]={{-1.,-.45,Rubber},{-.85,.21,Rubber},{-.56,.46,Rubber},{-.24,.51,Rubber},
        {-.19,.42,Edge},{-.13,.54,Vintage::Nickel},{.17,.61,Vintage::Glint},{.38,.53,Vintage::Nickel},
        {.47,.39,Edge},{.6,.48,Rubber},{.94,.43,Rubber},{1.31,.24,Rubber},{1.49,-.58,Rubber}};
    for (int K=0;K<4;++K)
        Grid(Trim,K%2 ? 60 : 116,int(std::size(Seal))-1,[&](double T,double V)
        {
            const auto [Width,Height,F]=Seal[std::lround(V*(std::size(Seal)-1))];
            // Два квадратичных участка образуют скругление с общей
            // касательной в углу. Радиус меняется по ширине уплотнителя.
            const double Radius=3.9-Width;
            const double End=(K%2 ? L : 127.)-2.*Width;
            const double Run=End*std::min(T,1.-T);
            const double Cut=.25*Radius*std::pow(std::max(0.,1.-Run/Radius),2);
            const double I=Width+End*T+(T<.5 ? Cut : -Cut),J=Width+Cut;
            const double X=K==0 ? I/127. : K==1 ? 1.-J/127. : K==2 ? 1.-I/127. : J/127.;
            const double Y=K==0 ? J/L : K==1 ? I/L : K==2 ? 1.-J/L : 1.-I/L;
            return Pane.At(X,Y,Back ? Height : -Height,F);
        },Back);
}

inline void Screen(bool Back,int Year,FRefinedSection& Glass,FRefinedSection& Trim,FRefinedSection& Paint)
{
    HeatedGlass::Sheet Pane;
    Pane.Surface=Back ? Rear : Front;
    const int H=Back ? 42 : 36;
    Grid(Glass,80,H,[&](double U,double V){return Vertex(Pane.Sample(U,V),U,V,true);},Back);
    if (Back) Pane.Dress(Trim,false,Year);
    Beading(Pane,Back,Back ? 50. : 61.,Trim);
    // Неподвижный фланец под стеклом до кромки крышки.
    Grid(Paint,80,6,[&](double U,double V)
    {
        auto P=Pane.Sample(U,1.);
        const double Q=std::pow(1.-2.*U,2);
        const auto W=Wing(Back,U<.5 ? 1 : -1,0.);
        const double Corner=Step(.87,1.,Q);
        P.X=std::lerp(P.X,std::lerp(Back ? -128.98 : 81.96,W.X,Corner),V);
        P.Y=std::lerp(P.Y,W.Y,V*Corner);
        P.Z=std::lerp(P.Z,std::lerp(Back ? 98.53-1.35*Q : 97.06-1.91*Q,W.Z,Corner),V);
        return Vertex(P,U,V);
    },Back);
}

inline double Breadth(double T)
{
    return std::lerp(60.15,74.25,T)+1.25*T*(1.-T);
}
inline double Post(bool RearDoor,double T)
{
    return RearDoor ? -78.9-23.5*T+2.22*Step(.2,0.,T) : 26.7+45.7*T-2.15*Step(.19,0.,T);
}

inline void Top(FRefinedSection& Paint,FRefinedSection& Trim,int Id)
{
    Grid(Paint,80,56,[](double U,double V)
    {
        const auto A=Front(U,0.),C=Rear(U,0.);
        const double R=1.-2.*U,W=4.*V*(1.-V),Q=R*R;
        return Vertex({std::lerp(A.X,C.X,V),A.Y,A.Z+W*(5.2-1.64*Q-1.4*Q*Q)},U,V);
    },true);
    for (int S:{-1,1})
    {
        // Боковой заворот крыши до дверного проёма, с продольным желобком.
        const auto Rail=[&](double T,double V)
        {
            const double A=4.*T*(1.-T),H=V*std::numbers::pi*.5;
            return V3{std::lerp(std::lerp(33.7,-96.4,T),std::lerp(Post(false,0.),Post(true,0.),T),1.-std::cos(H)),S*(56.4+3.75*std::sin(H)),
                138.82+2.16*A-(1.-std::cos(H))*(1.62+2.16*A)};
        };
        Grid(Paint,56,10,[&](double T,double V){return Vertex(Rail(T,V),T,V);},S>0);
        Grid(Trim,56,12,[&](double T,double V)
        {
            auto P=Rail(T,.85);
            const double A=2.*std::numbers::pi*V;
            P.Y+=S*(.58+.46*std::cos(A));
            P.Z+=.53*std::sin(A);
            return Metal(P,Id!=10 ? Vintage::Nickel : Edge);
        },S<0);
        for (bool Back:{false,true})
        {
            // На задней стойке замкнутый окрашенный лист до самой двери.
            const auto Side=[&](double U,double V)
            {
                const auto P=(Back ? Rear : Front)(S>0 ? 0. : 1.,V);
                const double D=std::lerp(137.2,94.94,V);
                const double Blend=1.-(1.-V)*(1.-V);
                const double Corner=U;
                const double W=std::sin(Corner*std::numbers::pi*.5);
                const double H=1.-std::cos(Corner*std::numbers::pi*.5);
                return V3{std::lerp(P.X,Post(Back,V),std::lerp(H,U,Blend)),
                    std::lerp(P.Y,S*Breadth(V),W),std::lerp(P.Z,D,H)+.25*Blend*U*(1.-U)};
            };
            Grid(Paint,32,Back ? 42 : 36,[&](double U,double V){return Vertex(Side(U,V),U,V);},Back!=(S>0));
            // Закрытая отбортовка от подошвы стойки до полки
            // подвижной панели. Первая строка совпадает с торцом стекла.
            const auto Foot=[&](double U)
            {
                const auto P=Side(U,1.);
                const auto W=Wing(Back,S,0.);
                const double X=std::lerp(W.X,Post(Back,1.),U);
                const double Z=std::lerp(W.Z,Back ? 95.84 : 94.96,U);
                return V3{X,std::lerp(W.Y,P.Y+S*.9*U,Step(0.,.26,U)),Z};
            };
            Grid(Paint,32,6,[&](double U,double V)
            {
                const auto P=Side(U,1.),Q=Foot(U);
                return Vertex({std::lerp(P.X,Q.X,V),std::lerp(P.Y,Q.Y,V),std::lerp(P.Z,Q.Z,V)},U,V);
            },Back!=(S>0));
            Grid(Paint,32,12,[&](double U,double V)
            {
                const auto P=Foot(U);
                const double A=V*std::numbers::pi*.5;
                const auto W=Wing(Back,S,V),L=Wing(Back,S,0.);
                const double Blend=Step(0.,.46,U);
                const double Y=std::lerp(P.Y,S*78.18,std::sin(A));
                const double Z=std::lerp(93.63,P.Z,std::cos(A));
                return Vertex({P.X+(1.-Blend)*(W.X-L.X),
                    std::lerp(W.Y+(P.Y-L.Y)*(1.-V),Y,Blend),
                    std::lerp(W.Z+(P.Z-L.Z)*(1.-V),Z,Blend)},U,V);
            },Back!=(S>0));
            if (!Back) continue;
            // Наклонная рамка вытяжки. Ламели идут поперёк стойки и
            // сохраняют отступ от металла при его поперечной кривизне.
            const auto Vent=[&](double U,double V,double D,Finish F)
            {
                const bool Three=Id==PosadkaLineup::Troyka;
                auto P=Three ? Side(.305+.473*U,.687+.161*V) : Side(.28+.55*U,.716+.192*V);
                P.Y+=S*D;
                return Metal(P,F);
            };
            Grid(Trim,20,12,[&](double U,double V){return Vent(U,V,.31,Rubber);},S<0);
            if (Id==PosadkaLineup::Troyka)
            {
                // Поздняя 2103. Низкая чёрная решётка с кантом из пластика.
                // Передняя грань каждой ламели выступает над следующей.
                for (int J=0;J<4;++J)
                    Grid(Trim,26,8,[&](double U,double V)
                    {
                        const double A=J<2 ? U : 1.-U;
                        const double B=(J==1 || J==2) ? 1.-.068*V : .068*V;
                        return Vent(J%2 ? B : A,J%2 ? A : B,.26+.39*std::sin(V*std::numbers::pi),
                                    V<.42 ? Vintage::Nickel : Rubber);
                    },S<0);
                for (int J=0;J<5;++J)
                    Grid(Trim,22,7,[&](double U,double V)
                    {
                        const double T=.52*std::sin(2.41*V)*Step(0.,.08,U)*Step(1.,.92,U);
                        return Vent(.057+.886*U,.06+.176*(J+.84*V),.32+T,
                                    V<.54 ? Edge : Vintage::Black);
                    },S<0);
                continue;
            }
            if (Id==1)
            {
                // На 2106 чёрные вертикальные жалюзи в светлом ободке.
                for (int J=0;J<4;++J)
                    Grid(Trim,20,6,[&](double U,double V)
                    {
                        const double D=.49+.13*std::sin(std::numbers::pi*V);
                        const double A=std::lerp(J>=2 ? 1. : 0.,J>=2 ? 0. : 1.,U);
                        const double B=J==1 || J==2 ? 1.-.05*V : .05*V;
                        return Vent(J%2 ? B : A,J%2 ? A : B,D,Vintage::Nickel);
                    },S<0);
                for (int J=0;J<12;++J)
                    Grid(Trim,6,10,[&](double U,double V)
                    {
                        const double H=.44+.36*std::sin(U*std::numbers::pi)*Step(0.,.08,V)*Step(1.,.92,V);
                        return Vent(.06+.88*(J+.81*U)/12.,.06+.88*V,H,U>.5 ? Vintage::Black : Edge);
                    },S<0);
                continue;
            }
            for (int K=0;K<6;++K)
                Grid(Trim,18,6,[&](double U,double V)
                {
                    const double W=.05+.9*U;
                    const double Rise=.71*std::sin(V*std::numbers::pi*.76)*Step(0.,.1,U)*Step(1.,.9,U);
                    return Vent(W,(K+.07+.84*V)/6.,.34+Rise,V<.51 ? Rubber : Vintage::Black);
                },S<0);
        }
    }
}

inline void Door(int S,bool Back,int Id,FRefinedSection& Glass,FRefinedSection& Trim)
{
    // Стойка B цельная. На «шестёрке» добавляются разделители и защёлки.
    const auto At=[&](double U,double V,double D)
    {
        const double End=Post(Back,V);
        const double Mid=Back ? -24.18 : -23.82;
        return V3{Back ? std::lerp(Mid,End,U) : std::lerp(End,Mid,U),
            S*(Breadth(V)-1.65+.97*U*(1.-U)+D),std::lerp(137.2,94.94,V)};
    };
    Grid(Glass,32,18,[&](double U,double V){return Vertex(At(U,V,0.),U,V,true);},S>0);
    struct Lip {double W,H;Finish F;};
    const Finish Strip=Id!=10 ? Vintage::Nickel : Edge;
    const Lip Profile[]={{.0,-.27,Vintage::Black},{.02,1.65,Rubber},{.28,1.91,Edge},
        {.56,1.94,Strip},{1.04,1.96,Strip},{1.27,1.87,Edge},{1.35,1.42,Rubber},
        {2.17,1.38,Rubber},{2.41,.72,Rubber},{2.64,.16,Vintage::Black},{2.66,-.33,Vintage::Black}};
    for (int K=0;K<4;++K)
        Grid(Trim,K%2 ? 24 : 32,int(std::size(Profile))-1,[&](double T,double L)
        {
            const auto [W,H,F]=Profile[std::lround(L*(std::size(Profile)-1))];
            const double A=W/(Back ? 68. : 80.),B=W/42.26;
            const double I=std::lerp(A,1.-A,T),J=std::lerp(B,1.-B,T);
            return Metal(At(K==0 ? I : K==1 ? 1.-A : K==2 ? 1.-I : A,
                            K==0 ? B : K==1 ? J : K==2 ? 1.-B : 1.-J,H),F);
        },S>0);
    if (Id!=1 && Id!=PosadkaLineup::Troyka) return;
    // Форточка у зеркала и неподвижное треугольное стекло задней
    // двери. Поперечный наклон соответствует кривизне самой двери.
    const auto Split=[&](double X,double V,double D,Finish F)
    {
        const double End=Post(Back,V);
        const double U=Back ? (X+24.18)/(End+24.18) : (End-X)/(End+23.82);
        return Metal(At(U,V,D),F);
    };
    const auto Axis=[&](double T){return Back ? -76.65-2.1*T : 47.15+1.62*T;};
    const double Upper=Back ? .055 : .476;
    const Lip Channel[]={{-1.36,-.32,Rubber},{-1.28,.86,Rubber},{-.95,1.25,Edge},
        {-.86,1.42,Vintage::Nickel},{-.63,1.55,Vintage::Glint},{.63,1.55,Vintage::Glint},
        {.86,1.42,Vintage::Nickel},{.95,1.25,Edge},{1.28,.86,Rubber},{1.36,-.32,Rubber}};
    Grid(Trim,int(std::size(Channel))-1,26,[&](double U,double V)
    {
        const auto [W,H,F]=Channel[std::lround(U*(std::size(Channel)-1))];
        const double T=std::lerp(Upper,.973,V);
        return Split(Axis(T)+W,T,H,F);
    },S<0);
    if (Back) return;
    // Пятка поворотного замка, ось и никелированный флажок со скосом.
    Grid(Trim,28,8,[&](double U,double V)
    {
        const double A=2.*std::numbers::pi*U;
        const double R=1.4-.2*V-1.16*Step(.63,1.,V);
        return Split(Axis(.817)+3.1+R*std::cos(A),.817+R*std::sin(A)/42.26,
            -.18+1.16*V,V<.38 ? Rubber : Vintage::Nickel);
    },S<0);
    Grid(Trim,16,12,[&](double U,double V)
    {
        const double A=2.*std::numbers::pi*V;
        const double R=.55-.48*std::pow(U,8);
        return Split(Axis(.817)+3.1-4.3*U,.817+(.28*U+R*std::sin(A))/42.26,
            1.09+.62*U+R*std::cos(A),Vintage::Nickel);
    },S>0);
}

// Над аркой торец задней двери отходит назад. Общая формула для
// наружного листа, торца, ручки и неподвижной части крыла.
inline V3 Flank(V3 P)
{
    const double A=Step(-125.,-77.8,P.X)*Step(-26.,-70.,P.X);
    P.X-=24.7*A*Step(60.,92.,P.Z)*Step(59.,73.,std::abs(P.Y))*Step(100.,96.,P.Z);
    return P;
}
inline bool OldTrim(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (Z<90. || X< -141. || X>90.) return false;
    if (X>30. && V.Color[0]==2 && Match(V,.30,0.)) return true;
    if (std::abs(Y)<50. || std::abs(Y)>81.) return false;
    if (X< -77.7 && Z>95. && std::abs(Y)>73. && (Match(V,.15,1.) || Match(V,.5,0.))) return true;
    if (X< -95. && Z>96. && (Match(V,.58,.04) || Match(V,.23,.88))) return true;
    if (X< -55. && Z>92. && Match(V,.35,0.) && V.Color[0]==4) return true;
    return Match(V,.51,0.) || Match(V,.18,.96) || Match(V,.37,.36) ||
           Match(V,.51,.08) || Match(V,.49,.28) || Match(V,.5,.07);
}

inline bool ExtendDoors(FRefinedSection* Paint,FRefinedSection* Trim)
{
    for (auto* M:{Paint,Trim}) for (auto& V:M->Vertices)
    {
        // Перенос жёсткой ручки по центру площадки. Иначе при вытяжке
        // листа у арки основание и хромированная клавиша изгибаются.
        if (M==Trim && V.Position[0]< -56. && V.Position[0]> -74. && std::abs(V.Position[1])>79.8 &&
            V.Position[2]>80. && V.Position[2]<86.5)
        {
            V.Position[0]-=15.5f;
            continue;
        }
        if (V.Position[0]< -24. && V.Position[0]> -124. && V.Position[2]>59. &&
            std::abs(V.Position[1])>58. && !Vintage::Transform(V,Flank)) return false;
    }
    return true;
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel>0 && (Panel<10 || Panel>13)) return true;
    if (Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned M)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==M) return &Storage[I];
        return nullptr;
    };
    auto *Paint=Find(17),*Trim=Find(1),*Glass=Find(2);
    if (!Paint || !Trim || !Glass || Glass->Vertices.empty()) return false;
    *Glass={};
    Vintage::Remove(*Trim,OldTrim);
    if (Panel<=0)
    {
        // Сохраняем крышки и их отбортовки на цельном кузове.
        if (!Vintage::Remove(*Paint,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            const auto Exact=[](double F){return std::abs(F-std::round(F))<.0005;};
            const double U=V.UV[0],T=V.UV[1];
            // Старые водостоки проходят ниже пояса. Снимаем оба крайних
            // пролёта по развёртке, чтобы у подошвы не остались клинья.
            const bool Tube=std::abs(X+25.)<114. && std::abs(Y)>50. && Z>85. &&
                Exact(U*224.) && Exact(T*192.) && (U<.072 || U>.928);
            const bool Stamp=X< -75. && X> -133. && std::abs(Y)>52. && Z>93. &&
                Exact(U*10.) && Exact(T*16.);
            return Tube || Stamp || (Z>97.07 && (Z>98.6 || (X> -129. && X<82.)));
        })) return false;
    }
    if (!ExtendDoors(Paint,Trim)) return false;
    // На 2103 молдинг проходит по нижней кромке лючка бензобака.
    if (Id==PosadkaLineup::Troyka && Panel<=0 && !ClassicSedans::Quarter(*Trim,*Paint,-140.,80.15))
        return false;
    if (Panel<=0)
    {
        Top(*Paint,*Trim,Id);
        for (bool Back:{false,true}) Screen(Back,PosadkaLineup::Year[Id],*Glass,*Trim,*Paint);
    }
    for (int K=10;K<=13;++K)
        if (Panel<0 || Panel==K) Door(K%2 ? 1 : -1,K>11,Id,*Glass,*Trim);
    ClassicSedans::HardwareNormals(*Paint);
    ClassicSedans::HardwareNormals(*Trim);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
