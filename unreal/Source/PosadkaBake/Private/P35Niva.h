// Кузова 21213 и 2131 рубежа 2000-х. Сантиметры UE: вперёд X, вправо Y.
// Донор 2106 проходит общий Bake, сохраняются салон, силовой агрегат и материалы.
// Укороченные штамповки собираем из одних сечений для потока и раздельных панелей.
#pragma once

#include "P35Refine.h"
#include <array>
#include <numbers>

namespace PosadkaBake::Niva
{
inline constexpr double Front=116.5,Rear=-103.5,Radius=34.32,Arch=41.;
inline constexpr double Belt=108.,Gutter=159.5,First=68.,Pillar=-42.,Tail=-177.,Nose=178.;
inline constexpr double Pi=std::numbers::pi;

struct Vec
{
    double X,Y,Z;
    Vec operator+(Vec V) const { return {X+V.X,Y+V.Y,Z+V.Z}; }
    Vec operator-(Vec V) const { return {X-V.X,Y-V.Y,Z-V.Z}; }
    Vec operator*(double D) const { return {X*D,Y*D,Z*D}; }
    Vec Cross(Vec V) const {return {Y*V.Z-Z*V.Y,Z*V.X-X*V.Z,X*V.Y-Y*V.X};}
    double Dot(Vec V) const { return X*V.X+Y*V.Y+Z*V.Z; }
    Vec Unit() const { const double L=std::sqrt(Dot(*this)); return *this*(L>1.e-12 ? 1./L : 0.); }
};
inline Vec Point(const FVertex& V) { return {V.Position[0],V.Position[1],V.Position[2]}; }
inline constexpr Vec Forward{1,0,0},Right{0,1,0},Up{0,0,1};
inline double Smooth(double A,double B,double X)
{
    const double T=std::clamp((X-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}

struct Surface
{
    unsigned Id,RGB;
    float R=0,M=0;
};
inline constexpr Surface BlueLamp{26,0x040867},RedLamp{26,0x670404};
inline constexpr Surface Paint{17,0xffffff},Glass{2,0x010101},Lamp{3,0x7e8a8c},
    Stop{4,0x940203},Lens{5,0xbccad2},Plate{18,0xffffff},Dark{1,0x030304,.63f,.05f},
    Seal{1,0x060607,.44f,.09f},Black{1,0x08090b,.33f,.25f},Steel{1,0x73787b,.30f,.85f},
    Chrome{1,0xb4bbc2,.20f,.91f},Barrel{1,0x191b20,.42f,.68f},Felt{1,0x0e0c0c,.92f,0},
    Amber{1,0xf54703,.2f,.27f},White{1,0xbcc2c4,.2f,.44f},Red{1,0x780104,.23f,.12f},
    Blue{1,0x03208a,.27f,.25f},Ink{1,0xd7dadc,.41f,.05f};

struct Car
{
    bool Police;
    int Panel;
    bool Extended=false;
    // Вставку 2131 размещаем между аркой и передней дверью. Передок,
    // моторный отсек, арки, задний свес и сами фонари остаются штатными.
    double Axis(double X) const
    {
        if (!Extended) return X;
        return X+50.*std::clamp((X+58.)/29.,0.,1.)-25.;
    }
    static double ToLocal(double X) {return X+25.-50.*std::clamp((X+83.)/79.,0.,1.);}
    static double RearEdge(double Z) {return -83.-17.*Smooth(75.32,96.,Z);}
    double DoorPost() const {return Extended ? -29. : Pillar;}
    std::array<FRefinedSection,27> Out{};
    bool Valid=true;
    bool Has(int K) const {return Panel==-1 || Panel==K;}

    using Id=std::uint32_t;
    // В P35M направление обхода противоположно внешней нормали.
    // Торцевые и боковые грани остаются разделены на изломах штамповки.
    template<class Sample>
    void Grid(Surface Mat,int W,int H,Vec Outside,Sample At)
    {
        auto& G=Out[Mat.Id];
        auto& V=G.Vertices;
        const Id Start=Id(V.size());
        const auto Index=[&](int I,int J){return Start+Id(J*(W+1)+I);};
        for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
        {
            const double U=double(I)/W,T=double(J)/H;
            const auto P=At(U,T);
            V.push_back({{float(Axis(P.X)),float(P.Y),float(P.Z)},{0,0,0},
                {Mat.Id==1 ? -12.f-Mat.R : float(Mat.Id==2 ? U+2. : U),Mat.Id==1 ? -12.f-Mat.M : float(1.-T)},
                {std::uint8_t(Mat.RGB>>16),std::uint8_t(Mat.RGB>>8),std::uint8_t(Mat.RGB),255}});
        }
        const auto P=[&](int I,int J){return Point(V[Index(I,J)]);};
        const bool Inward=(P(1,0)-P(0,0)).Cross(P(0,1)-P(0,0)).Dot(Outside)<0;
        for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
        {
            const auto U=P(std::min(I+1,W),J)-P(std::max(0,I-1),J);
            const auto T=P(I,std::min(J+1,H))-P(I,std::max(0,J-1));
            const auto N=(Inward ? T.Cross(U) : U.Cross(T)).Unit();
            if (N.Dot(N)<.99) Valid=false;
            const auto A=Index(I,J);
            auto& D=V[A].Normal;
            D[0]=float(N.X); D[1]=float(N.Y); D[2]=float(N.Z);
            if (J==H || I==W) continue;
            const auto B=Index(I+1,J),C=Index(I,J+1),E=Index(I+1,J+1);
            if (Inward) G.Indices.insert(G.Indices.end(),{A,B,C,B,E,C});
            else G.Indices.insert(G.Indices.end(),{A,C,B,B,C,E});
        }
    }

    void Box(Vec C,Vec Size,Surface Mat,double R=0.)
    {
        const Vec Half=Size*.5;
        R=std::min({R,Half.X*.90,Half.Y*.90,Half.Z*.90});
        const Vec Span[]={Forward*Half.X,Right*Half.Y,Up*Half.Z};
        const auto Dim=[](Vec D){return std::sqrt(D.Dot(D));};
        for (int K=0;K<3;++K) for (double S:{1.,-1.})
        {
            const auto N=Span[K]*S,A=Span[(K+1)%3],B=Span[(K+2)%3];
            const auto Count=[&](Vec D){return int(std::ceil(Dim(D)/3.))+(R>0 ? 2 : 0);};
            const int W=Count(A),H=Count(B);
            Grid(Mat,W,H,N,[&](double U,double V)
            {
                auto Coord=[&](double T,Vec D,int Steps)
                {
                    if (R==0 || T==0 || T==1) return 2.*T-1.;
                    return (1.-R/Dim(D))*(2.*(T*Steps-1.)/(Steps-2)-1.);
                };
                const auto Q=N+A*Coord(U,A,W)+B*Coord(V,B,H);
                if (!R) return C+Q;
                const auto Fit=[&](double T,double Max){return std::clamp(T,R-Max,Max-R);};
                const Vec Inner{Fit(Q.X,Half.X),Fit(Q.Y,Half.Y),Fit(Q.Z,Half.Z)};
                return C+Inner+(Q-Inner).Unit()*R;
            });
        }
    }

    void Rod(Vec A,Vec B,double R,Surface Mat,int N=8)
    {
        const auto D=(B-A).Unit(),X=D.Cross(std::abs(D.Z)<.92 ? Up : Right).Unit(),Y=D.Cross(X);
        const int W=int(std::ceil(std::sqrt((B-A).Dot(B-A))/5.));
        Grid(Mat,W,N,X,[&](double U,double V)
        {
            return A+(B-A)*U+(X*std::cos(2*Pi*V)+Y*std::sin(2*Pi*V))*R;
        });
    }

    // Салон не масштабируется, посадка водителя и место раздельного руля
    // поднимаются вместе с полом на 12 см. Запираем агрегат внутри лонжеронов.
    void Donor(const FRefinedSection& Original)
    {
        if (!Has(0) && Panel!=4) return;
        auto& G=Out[1];
        std::vector<Id> Remap(Original.Vertices.size(),~Id(0));
        const bool Engine=Panel==4;
        const auto Keep=[&](const FVertex& V)
        {
            const auto [X,Y,Z]=V.Position;
            const auto A=std::abs(Y);
            if (Engine) return X>83 && X<203 && A<58 && Z<92;
            return X>-112 && X<77 && A<69 && Z>=22 && Z<120 &&
                !(A>55 && (Z>94 || (X<-60 && Z<69) || X>67));
        };
        for (std::size_t I=0;I<Original.Indices.size();I+=3)
        {
            const auto* Face=Original.Indices.data()+I;
            if (!Keep(Original.Vertices[Face[0]]) || !Keep(Original.Vertices[Face[1]]) ||
                !Keep(Original.Vertices[Face[2]])) continue;
            for (int J=0;J<3;++J)
            {
                const auto K=Face[J];
                auto& Index=Remap[K];
                if (Index==~Id(0))
                {
                    auto V=Original.Vertices[K];
                    if (Engine)
                    {
                        V.Position[0]=78.f+(V.Position[0]-83.f)*.78f;
                        V.Position[1]*=.91f;
                        V.Position[2]=12.f+V.Position[2]*.95f;
                        const auto N=Vec{V.Normal[0]/.78,V.Normal[1]/.91,V.Normal[2]/.95}.Unit();
                        V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
                    }
                    else V.Position[2]+=12.f;
                    // Интервал между креслом и задним диваном увеличивается
                    // целиком в пространстве ног, посадка водителя сохраняется.
                    if (Extended)
                    {
                        const auto X=V.Position[0];
                        V.Position[0]=float(Axis(X));
                        if (X> -58 && X< -29)
                        {
                            const auto N=Vec{V.Normal[0]*29./79.,V.Normal[1],V.Normal[2]}.Unit();
                            V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
                        }
                    }
                    Index=Id(G.Vertices.size());
                    G.Vertices.push_back(V);
                }
                G.Indices.push_back(Index);
            }
        }
    }

    static double Deck(double X)
    {
        const double U=std::clamp((X-77.)/(Nose-77.),0.,1.);
        return Belt-7.6*U*U-1.4*std::pow(U,12.);
    }
    // Под бамперами листы уходят внутрь, чтобы не цеплять грунт.
    static double Apron(double X,double Z)
    {
        const double End=X>0 ? Nose : -Tail;
        return X-(X>0 ? 6.5 : -5.25)*Smooth(End-16.,End,std::abs(X))*Smooth(54.,32.,Z);
    }
    static double Width(double X,double Z)
    {
        const double Axle=X>0 ? Front : Rear;
        const double Distance=std::hypot(X-Axle,Z-Radius);
        const double ArchLip=2.8*(1.-Smooth(Arch+.7,Arch+8.,Distance));
        const double Round=std::max({0.,X-Nose+8.,Tail+8.-X});
        const double Corner=7.1*(1.-std::sqrt(std::max(0.,1.-.986*Round*Round/64.)));
        return 81.2+ArchLip-Corner-4.6*(1.-Smooth(32.,46.,Z))-
               2.35*Smooth(92.,108.,Z)+.67*(1.-Smooth(.14,1.25,std::abs(Z-91.)));
    }
    static double GlassY(double T) {return 78.85-13.85*T+.76*std::sin(Pi*T);}
    static double GlassX(bool Back,double T)
    {
        return Back ? std::lerp(Tail,-150.,T) : std::lerp(First,21.,T);
    }

    // Боковина. У обоих проёмов полукруг от реальной оси, полка и подкрылок
    // уходят внутрь. Между протектором и кромкой остаётся 66,8 мм по радиусу.
    void Flank(int S,bool FrontWing,bool Door)
    {
        const double Hub=FrontWing ? Front : Rear;
        const auto Side=Right*S;
        auto Skin=[&](double L,double R,int N,bool OverWheel=false)
        {
            auto XAt=[&](double U){return OverWheel ? Hub-Arch*std::cos(Pi*U) : std::lerp(L,R,U);};
            auto Bottom=[&](double U){return OverWheel ? Radius+Arch*std::sin(Pi*U) : Radius;};
            for (int Row=0;Row<3;++Row)
                Grid(Paint,N,Row==0 ? 33 : Row==1 ? 5 : 6,Side,[&](double U,double T)
                {
                    const double X=XAt(U);
                    const double Levels[]={Bottom(U),89.5,92.5,Deck(X)};
                    const double Z=std::lerp(Levels[Row],Levels[Row+1],T);
                    // В 2131 проём задней двери повторяет дугу крыла
                    // выше верхней точки шины. Подворот арки не сдвигаем.
                    double Station=X;
                    if (Extended && !Door && !FrontWing)
                    {
                        // В верхней половине листа выравниваем шаг крайних
                        // столбцов арки перед изгибом шва задней двери.
                        if (OverWheel)
                            Station+=.45*Arch*(2.*U-1.+std::cos(Pi*U))*Smooth(.7,.96,U)*Smooth(69.,75.,Z);
                        Station+=Smooth(Rear,-58.18,Station)*(RearEdge(Z)+83.);
                    }
                    return Vec{Apron(Station,Z),S*Width(Station,Z),Z};
                });
            if (Police) Grid(Blue,N,8,Side,[&](double U,double V)
            {
                const double X=XAt(U);
                const double Z=std::lerp(std::max(70.2,Bottom(U)+.28),87.6,V);
                return Vec{X,S*(Width(X,Z)+.18),Z};
            });
            if (!Door && XAt(.5)>First)
                Grid(Paint,N,6,Up,[&](double U,double T)
                {
                    const double X=XAt(U),Z=Deck(X);
                    const double Y=std::lerp(69.,Width(X,Z),T);
                    return Vec{X,S*Y,Z+1.22*(1.-T*T)*std::clamp((X-First)/9.,0.,1.)};
                });
        };
        if (Door) Skin(DoorPost()+.18,First-.18,27);
        else
        {
            const double Start=FrontWing ? First+.18 : Tail;
            const double End=FrontWing ? Nose : (Extended ? -58.18 : Pillar-.18);
            Skin(Start,Hub-Arch,FrontWing ? 4 : 17);
            Skin(0,0,40,true);
            Skin(Hub+Arch,End,FrontWing ? 15 : 6);
            auto Arc=[&](double U,double R,double D)
            {
                const double X=Hub-R*std::cos(Pi*U),Z=Radius+R*std::sin(Pi*U);
                return Vec{X,S*(Width(X,Z)-D),Z};
            };
            Grid(Paint,40,2,Forward,[&](double U,double T){return Arc(U,Arch,1.7*T);});
            Grid(Dark,40,6,Forward,[&](double U,double T){return Arc(U,Arch,1.7+T*26.8);});
            Grid(Dark,40,8,Side,[&](double U,double T)
            {
                const auto P=Arc(U,Arch,28.5);
                return Vec{P.X,P.Y,std::lerp(P.Z,Radius-3.,T)};
            });
        }
    }

    // Оконная рамка, уплотнитель, стекло. Все четыре контура делят
    // одни граничные точки. X по кромке задней двери учитывает скругление крыла.
    static double CabinY(double X,double T)
    {
        return GlassY(T)+Width(X,Belt)-78.85;
    }
    template<class Sample>
    void Window(Vec Outside,int W,Sample At,Surface Bead=Steel,int H=12)
    {
        // Отступ внутрь штамповки и высота уплотнителя в сантиметрах.
        constexpr double Edge[]={-1.,0.,.74,1.02,2.34,2.68};
        constexpr double Lift[]={0.,0.,.48,.71,.66,-.08};
        const Surface Band[]={Paint,Seal,Bead,Seal,Black};
        for (int K=0;K<4;++K)
        {
            const int N=K%2 ? H : W;
            auto Border=[&](double U,int Ring)
            {
                const double A=K==1 || K==2 ? 1.-U : U;
                const double B=K==0 || K==3 ? 0. : 1.;
                return At(K%2 ? B : A,K%2 ? A : B,Edge[Ring],Lift[Ring]);
            };
            for (int J=0;J<5;++J)
                Grid(Band[J],N,1,Outside,[&](double U,double T){return Border(U,J+int(T));});
        }
        Grid(Glass,W,H,Outside,[&](double U,double T){return At(U,T,Edge[5],Lift[5]);});
    }

    static Vec SideAt(int S,double X,double T,double Lift)
    {
        return {X,S*(CabinY(X,T)+Lift),std::lerp(Belt,Gutter,T)};
    }
    void SideWindow(int S,bool Back)
    {
        const auto SurfaceAt=[&](double U,double V,double Inset,double Lift)
        {
            const bool Outer=Inset<0.;
            const double T=Outer ? V : std::lerp(3.6+Inset,47.8-Inset,V)/(Gutter-Belt);
            const double Edge=GlassX(Back,T);
            const double L=Back ? Edge+(Outer ? 0. : 15.+Inset) : DoorPost()+(Outer ? .18 : 3.8+Inset);
            const double R=Back ? (Extended ? -75. : Pillar)-(Outer ? .18 : 4.2+Inset) : Edge-(Outer ? 0. : 5.3+Inset);
            return SideAt(S,std::lerp(L,R,U),T,Lift);
        };
        Window(Right*S,24,SurfaceAt);
        if (Back)
        {
            for (int K=0;K<5;++K)
            {
                const double T=.42+.048*K;
                Grid(Black,3,1,Right*S,[&](double U,double V)
                {
                    const double H=T+.026*V;
                    return SideAt(S,GlassX(true,H)+4.1+7.7*U,H,.35);
                });
            }
            return;
        }
        // Стойка поворотной форточки и её защёлка.
        Grid(Black,2,12,Right*S,[&](double U,double V)
        {
            const double T=.075+.85*V;
            return SideAt(S,12.+2.5*U,T,.38);
        });
        Box({15.5,72.6*S,123.8},{5,2,1.4},Steel,.42);
    }

    static Vec ScreenAt(bool Back,double U,double V,double Inset,double Lift)
    {
        const bool Outer=Inset<0.;
        const double T=Outer ? V : std::lerp((Back ? 6. : 3.5)+Inset,48.-Inset,V)/(Gutter-Belt);
        const double X=GlassX(Back,T);
        const double Span=CabinY(X,T)-(Outer ? 0. : (Back ? 10. : 4.8)+Inset);
        const double Crown=(Back ? 1.1 : 2.45)*16.*T*(1.-T)*U*(1.-U);
        return {X+(Back ? -1. : 1.)*(Crown+Lift),Span*(2.*U-1.),std::lerp(Belt,Gutter,T)};
    }
    void Screen(bool Back)
    {
        Window(Forward*(Back ? -1. : 1.),32,[&](double U,double V,double Inset,double Lift)
            {return ScreenAt(Back,U,V,Inset,Lift);});
        if (Back) return;
        for (double Base:{.40,.84})
        {
            const auto Foot=ScreenAt(false,Base,.034,-1.,.65);
            const auto Link=ScreenAt(false,Base-.18,.151,-1.,1.18);
            Rod(Foot,Link,.44,Black);
            Rod(Foot-Forward*1.3,Foot+Forward*.7,1.23,Barrel,12);
            const auto Blade=[&](double T)
                {return ScreenAt(false,Base-.335+.31*T,.169-.036*T,-1.,1.23);};
            for (int K=0;K<5;++K) Rod(Blade(K*.2),Blade((K+1)*.2),.61,Black);
        }
    }

    void Roof()
    {
        Grid(Paint,40,32,Up,[&](double U,double V)
        {
            const double X=std::lerp(GlassX(true,1.),GlassX(false,1.),U);
            const double Y=(2.*V-1.)*GlassY(1.);
            const double Crown=4.5*(1.-std::pow(2.*U-1.,8.))*(1.-std::pow(Y/65.,4.));
            return Vec{X,Y,Gutter+Crown};
        });
        for (int S:{-1,1})
        {
            Rod({-150,65.*S,Gutter},{21,65.*S,Gutter},.78,Steel);
            Rod({21,65.*S,Gutter},{68,78.85*S,Belt},.55,Steel);
            Rod({DoorPost(),78.5*S,Belt},{DoorPost(),65.*S,Gutter},.56,Dark);
            if (Extended) Rod({-75.,78.5*S,Belt},{-75.,65.*S,Gutter},.56,Dark);
        }
        if (!Police) return;
        for (int S:{-1,1})
        {
            Box({-20,S*41.,164.35},{13,7,3.45},Seal,.7);
            Box({-20,S*36.5,171},{22,29,9.5},S<0 ? BlueLamp : RedLamp,2.5);
            for (int K=-2;K<=2;++K)
                Box({-20,S*36.5+K*4.8,171},{22.4,1.45,6.8},S<0 ? BlueLamp : RedLamp,.61);
        }
        Box({-20,0,166.15},{23,103,1.6},Black,.73);
        Box({-20,0,171},{22,44,8.4},White,.8);
        Box({-20,0,175.6},{22,101.7,.8},Barrel,.29);
    }

    // Буквы проходят по кривизне двери. Отражение зависит от борта.
    void Marking(int S)
    {
        struct Stroke {double L,B,R,T;};
        constexpr Stroke Strokes[]={
            {-21,-5,-19,-1},{-21,-3,-8,-1},{-10,-5,-8,-1},
            {-19,-1,-17,5},{-19,3,-10,5},{-12,-1,-10,3},
            {-5,-4,-3,5},{-3,3,5,5},{3,-4,5,3},
            {8,-4,10,5},{10,3,18,5},{10,-4,18,-2}};
        for (const auto& G:Strokes)
            Grid(Ink,2,1,Right*S,[&](double U,double V)
            {
                const double X=12.+S*std::lerp(G.L,G.R,U),Z=79.+std::lerp(G.B,G.T,V);
                return Vec{X,S*(Width(X,Z)+.36),Z};
            });
    }

    void Door(int S)
    {
        Flank(S,false,true);
        SideWindow(S,false);
        Box({(First+DoorPost())*.5,S*74.8,72},{First-DoorPost()-2.,5,66},Felt,1.4);
        Box({DoorPost()+16.,S*80.94,96.4},{14,1.7,4.7},Seal,.75);
        Box({DoorPost()+16.,S*81.9,97.2},{12,.9,1.48},Chrome,.32);
        Rod({DoorPost()+7.,80.*S,96.6},{DoorPost()+7.,81.8*S,96.6},1.2,Steel,16);
        Rod({41,78.*S,106.1},{36,88.*S,116.6},1.26,Black,12);
        Box({35,90.*S,116.7},{5.8,16.4,10.8},Black,2.3);
        Box({32.15,90.*S,116.7},{.5,14.6,9.1},Chrome,.23);
        if (Police) Marking(S);
    }

    // Самостоятельная створка 2131 с картой, ручкой, стеклом и рамкой.
    // Её край и штамповка крыла строятся по одной линии с зазором 3,6 мм.
    void RearDoor(int S)
    {
        constexpr double Levels[]={Radius,89.5,92.5,Belt};
        for (int Row=0;Row<3;++Row)
            Grid(Paint,23,Row==0 ? 33 : Row==1 ? 5 : 6,Right*S,[&](double U,double T)
            {
                const double Z=std::lerp(Levels[Row],Levels[Row+1],T);
                const double X=std::lerp(RearEdge(Z)+.18,-4.18,U);
                return Vec{ToLocal(X),S*Width(X+25.,Z),Z};
            });
        Window(Right*S,22,[&](double U,double V,double Inset,double Lift)
        {
            const double D=Inset<0 ? .18 : 4.+Inset;
            const double T=Inset<0 ? V : std::lerp(3.6+Inset,47.8-Inset,V)/(Gutter-Belt);
            return SideAt(S,ToLocal(std::lerp(-100.+D,-4.-D,U)),T,Lift);
        });
        Box({ToLocal(-43.5),S*74.8,72},{27.7,5,66},Felt,.67);
        Box({-59.,S*80.94,96.4},{8.,1.7,4.7},Seal,.74);
        Box({-59.,S*81.9,97.2},{7.1,.9,1.48},Chrome,.32);
    }

    // Лист торца с проёмом под оптику и узел двери. Высота и ширина
    // вычисляются тем же сечением, что у оконечностей боковин.
    void Face(bool Back,double Low,double High,double Hole=0.)
    {
        const double X=Back ? Tail : Nose;
        const Vec Outside=Forward*(Back ? -1. : 1.);
        for (int S:{-1,1})
            Grid(Paint,Hole==0 ? 18 : 5,int(std::ceil((High-Low)/2.)),Outside,[&](double U,double T)
            {
                const double Z=std::lerp(Low,High,T);
                return Vec{Apron(X,Z),S*std::lerp(Hole,Width(X,Z),U),Z};
            });
    }
    void Number(bool Back,double X,double Z)
    {
        const double D=Back ? -1. : 1.;
        Box({X-D*.72,0,Z},{1.16,53.5,12.5},Black,.52);
        Grid(Plate,12,3,Forward*D,[&](double U,double T)
            {return Vec{X,D*(.5-U)*52.,Z+(T-.5)*11.2};});
    }

    void RearLamps()
    {
        Face(true,Radius,64.);
        Face(true,64.,Belt,54.7);
        for (int S:{-1,1})
        {
            const double Y=S*63.;
            Box({-177.7,Y,85.},{2.1,15.3,35.5},Seal,1.04);
            // Раздельные вертикальные поля 21213. Задний ход, стоп,
            // габарит и указатель под общим рифлёным поликарбонатом.
            constexpr double Z[]={68.4,74.6,80.,84.8,93.,101.6};
            constexpr Surface Cell[]={Red,Red,White,Stop,Amber};
            for (int K=0;K<5;++K)
            {
                const double Mid=.5*(Z[K]+Z[K+1]);
                const auto Height=Z[K+1]-Z[K]-.29;
                Box({-178.95,Y,Mid},{.96,13.5,Height},Cell[K],.43);
                Grid(Lens,24,4,Forward*-1.,[&](double U,double T)
                {
                    const double X=-179.5-.38*4.*U*(1.-U)-.07*std::cos(U*24.*Pi);
                    return Vec{X,Y+13.65*(U-.5),Mid+(Height+.15)*(T-.5)};
                });
            }
            Box({-176.7,S*54.42,86.},{.42,1.4,44},Dark);
        }
    }

    void Hatch()
    {
        // Номер и стекло движутся с дверью, фонари остаются на кузове.
        Screen(true);
        Grid(Paint,40,22,Forward*-1.,[&](double U,double T)
        {
            const double Y=108.6*(U-.5),Z=64.2+T*43.8;
            const double Crown=16.*T*(1.-T)*U*(1.-U);
            const double Stamp=Smooth(32.,28.,std::abs(Y))*Smooth(10.,7.,std::abs(Z-79.));
            return Vec{Tail-Crown*(2.4-2.05*Stamp),Y,Z};
        });
        Box({-175.,0,85.4},{3.5,108,42},Felt,.96);
        Box({-179.7,0,89.},{2.6,46,3.2},Black,1.12);
        Box({-180.98,0,89.2},{.24,43,1.1},Steel);
        Number(true,-178.81,79.);
        Rod({-178.3,0,104.},{-181.1,0,104.},1.65,Black,12);
        Rod({-181.1,0,104.},{-175.72,29.,117.9},.64,Barrel);
        Rod({-176.25,4.,117.4},{-174.59,54.,118.7},.75,Black);
    }

    void Bumper(bool Back)
    {
        const double D=Back ? -1. : 1.,Z=Back ? 57. : 59.;
        Box({D*181.9,0,Z},{9.,145.,10.8},Steel,1.5);
        Box({D*186.2,0,Z},{1.5,145.,5.3},Seal,.65);
        for (int S:{-1,1})
        {
            Box({D*181.3,S*76.,Z},{11.4,14.6,11.7},Black,2.);
            Box({D*174.,S*80.7,Z},{12.,5.,11.3},Black,1.35);
            Box({D*173.,S*46.,Z},{14.,5.,6.3},Barrel);
        }
        if (!Back) Number(false,187.,58.5);
    }

    static double HoodZ(double X,double Y)
    {
        const double Camber=1.-(Y/69.)*(Y/69.);
        const double Rib=Smooth(7.,1.,std::abs(std::abs(Y)-(.176*X+18.)));
        const double Run=Smooth(77.,94.,X)*Smooth(Nose,164.,X);
        return Deck(X)+1.22+1.13*Camber+Run*Rib*.91;
    }
    void Hood()
    {
        const auto Top=[&](double U,double V)
        {
            const double X=std::lerp(77.15,Nose,U),Y=137.3*(V-.5);
            return Vec{X,Y,HoodZ(X,Y)};
        };
        Grid(Paint,32,60,Up,Top);
        Grid(Barrel,22,30,Up*-1.,[&](double U,double V){return Top(U,V)-Up*.86;});
        for (int S:{-1,1})
        {
            Grid(Paint,32,1,Right*S,[&](double U,double T){return Top(U,.5+S*.5)-Up*T*.87;});
            Grid(Paint,60,1,Forward*S,[&](double U,double T){return Top(.5+S*.5,U)-Up*T*1.4;});
            Rod({86,S*54.,108.2},{163,S*54.,102.1},1.06,Barrel);
            // Две группы выштамповок воздухозаборников у стекла.
            for (int K=0;K<13;++K)
            {
                const double Y=S*(4.+K*2.26);
                Grid(Black,3,2,Up,[&](double U,double V)
                {
                    const double X=83.+7.4*U,L=Y+1.16*(V-.5);
                    return Vec{X,L,HoodZ(X,L)+.17+.11*std::sin(Pi*V)};
                });
            }
        }
    }
    void Scuttle()
    {
        Grid(Paint,5,32,Up,[&](double U,double V)
        {
            const double X=std::lerp(First,76.84,U),Y=(V-.5)*138.;
            return Vec{X,Y,std::lerp(Belt,HoodZ(77.,Y),U)};
        });
        Box({77.,0,108.77},{1.16,138.4,.59},Dark);
        for (int S:{-1,1})
        {
            Grid(Dark,34,1,Up,[&](double U,double V)
            {
                const double X=std::lerp(77.,Nose,U);
                return Vec{X,S*(67.15+V*3.15),Deck(X)+.73};
            });
        }
    }

    void Valance()
    {
        // Прорези вентиляции фартука и проушины буксировки под бампером.
        for (int K=-4;K<=4;++K)
            Grid(Dark,4,5,Forward,[&](double U,double V)
            {
                const double Z=42.5+6.1*V;
                return Vec{Apron(Nose,Z)+.32,K*8.1+(U-.5)*(6.1+.68*std::sin(Pi*V)),Z};
            });
        for (int S:{-1,1})
        {
            for (double X:{-175.,176.})
            {
                const double D=X>0 ? 1. : -1.;
                const auto Lug=[&](double Angle)
                {
                    return Vec{X+D*(1.9+2.9*std::cos(Angle)),S*54.,41.+2.9*std::sin(Angle)};
                };
                for (int K=0;K<12;++K)
                    Rod(Lug(Pi*K/6.),Lug(Pi*(K+1)/6.),.76,Barrel);
                Rod(Lug(0.),{X-5.*D,S*54.,42.},.92,Barrel);
            }
            for (double X:{Rear,Front})
                Grid(Seal,6,5,Forward*-1.,[&](double U,double T)
                {
                    return Vec{X-42.-3.1*(1.-T),S*(58.+20.*U),22.6+T*13.8};
                });
        }
    }

    void Grille()
    {
        // Чёрная эмаль щитка с металлической монограммой «Т».
        Box({180.4,0,79.9},{1.7,8.8,11.6},Chrome,.71);
        Box({181.12,0,79.9},{.69,7.94,10.55},Black,.29);
        Box({181.53,0,82.9},{.44,6.33,1.14},Steel,.17);
        Box({181.53,0,79.1},{.44,1.45,6.63},Chrome,.17);
        Box({176.8,0,79.9},{2.8,89.8,23.85},Dark,.96);
        for (int K=-3;K<=3;++K)
            Box({178.9,0,79.9+K*3.2},{2.45,89.9,1.22},Black,.48);
        for (int K=-4;K<=4;++K)
            Box({178.41,K*9.73,79.9},{1.4,.92,22.},Seal);
        for (int S:{-1,1})
        {
            Box({179.1,0,79.9+S*11.6},{2.3,90.2,.92},Barrel,.38);
            Box({180.1,0,79.9+S*11.6},{.6,90.1,.42},Chrome);
        }
    }

    void Headlight(int S)
    {
        const double Y=S*57.2,Z=79.9;
        Box({177.35,Y,Z},{4.9,24.3,24.4},Black,1.75);
        for (int D:{-1,1})
            Rod({180.12,Y-12.,Z+D*11.6},{180.12,Y+12.,Z+D*11.6},.24,Chrome);
        // Ступенчатый обод, параболический отражатель, лампа и выпуклое стекло.
        const auto Ring=[&](Surface Mat,double R1,double R2,double X1,double X2,double Bulge=0.)
        {
            Grid(Mat,44,4,Forward,[&](double U,double T)
            {
                const double R=std::lerp(R1,R2,T),X=std::lerp(X1,X2,T)+4.*Bulge*T*(1.-T);
                return Vec{X,Y+R*std::cos(2.*Pi*U),Z+R*std::sin(2.*Pi*U)};
            });
        };
        Ring(Barrel,9.8,10.63,180.6,179.61);
        Ring(Chrome,9.23,9.8,181.26,180.6);
        Ring(Steel,8.73,9.23,180.94,181.26);
        Ring(Lamp,1.72,8.73,179.98,180.94,-.24);
        // Призматические борозды рассеивателя дают несколько узких бликов.
        for (int K=-5;K<=5;++K)
        {
            Grid(White,2,8,Forward,[&](double U,double T)
            {
                const double L=K*1.46+(U-.5)*.134;
                const double H=std::sqrt(8.52*8.52-L*L)*(2.*T-1.);
                const double R=std::hypot(L,H)/8.73;
                return Vec{180.21+1.13*R*R+.17*std::sin(U*Pi),Y+L,Z+H};
            });
        }
        Ring(Lamp,.01,1.72,181.3,180.);
        Ring(Lens,.01,8.73,182.74,181.03,.34);
        Box({178.2,Y,95.65},{2.1,21.5,7.24},Black,.88);
        for (int D:{-1,1})
        {
            Box({179.35,Y+S*D*4.78,95.65},{1.4,9.3,5.4},D<0 ? White : Amber,.51);
            Grid(Lens,18,2,Forward,[&](double U,double T)
                {return Vec{180.22+.06*std::cos(U*Pi*18.),Y+S*D*4.78+9.5*(U-.5),95.65+5.5*(T-.5)};});
        }
    }

    void Chassis()
    {
        Box({0,0,35.},{352.,111.,4.},Barrel);
        Box({5,0,36.},{132.,152.,3.},Felt);
        Box({-141.,0,67.},{70.,108.,3.},Felt);
        Box({-107.,0,51.},{2.,108.,31.},Felt);
        Box({-129.,0,98.},{72.,114.,1.6},Felt,.58);
        Box({72.,0,74.},{3.,132.,67.},Felt);
        for (int S:{-1,1})
        {
            Box({5.,S*43.,31.8},{318.,8.,8.4},Barrel);
            Box({8,S*73.4,37.1},{132.,6.4,6.2},Dark);
            Rod({-59.,S*77.2,35.},{72.,S*77.2,35.},1.37,Black);
            for (double X:{DoorPost(),First})
            {
                Grid(Dark,2,24,Right*S,[&](double U,double T)
                {
                    const double Z=std::lerp(Radius,Belt,T);
                    return Vec{X+2.5*(U-.5),S*(Width(X,Z)-.68),Z};
                });
            }
            if (Extended)
                Grid(Dark,2,42,Right*S,[&](double U,double T)
                {
                    const double Z=std::lerp(Radius,Belt,T),X=RearEdge(Z)+2.2*(U-.5);
                    return Vec{ToLocal(X),S*(Width(X+25.,Z)-.68),Z};
                });
            // Защитные экраны за подкрылками и внутренние боковины багажника.
            Box({-111.,S*64.,91.4},{126.,22.,29.8},Felt,1.7);
            Box({-47.,S*73.,57.},{9.,4.5,43.},Felt);
            Box({-162.,S*65.,49.},{18.,8.,28.},Barrel);
            Box({165.,S*62.,50.},{12.,15.,30.},Barrel);
            Box({123.,S*61.,88.},{92.,8.,23.},Barrel);
            for (double X:{Rear,Front})
                Rod({X-23.,S*41.,32.},{X,S*55.,34.32},2.65,Barrel);
        }
        for (double X:{Rear,Front})
        {
            Rod({X,-58.,Radius},{X,58.,Radius},4.56,Barrel,14);
            Box({X,0,33.5},{23.,19.,23.},Barrel,6.);
        }
        Rod({Rear,0,Radius},{Front,0,Radius},3.44,Barrel,14);
        Box({167.,0,76.3},{5.,108.,41.},Dark);
        for (int I=-10;I<=10;++I)
            Box({169.6,I*5.,76.3},{1.3,.84,37.4},Barrel);
        Rod({-187,-43.,35.},{-127,-43.,35.},2.6,Steel,18);
        Rod({-187,-43.,35.},{-178,-43.,35.},2.25,Dark,18);
        Grid(Chrome,18,1,Forward*-1.,[&](double U,double T)
        {
            const double R=2.25+.35*T;
            return Vec{-187.,-43.+R*std::cos(2.*Pi*U),35.+R*std::sin(2.*Pi*U)};
        });
    }

    void Body()
    {
        if (Has(0))
        {
            Chassis();
            Valance();
            Face(false,Radius,67.9);
            Face(false,67.9,91.95,69.25);
            Face(false,91.95,Deck(Nose));
            Box({177.1,0,99.2},{1.65,138.7,1.67},Dark);
            Scuttle();
            Screen(false);
            Roof();
            RearLamps();
        }
        if (Has(1)) Hood();
        if (Has(2)) Bumper(false);
        if (Has(3)) Bumper(true);
        if (Has(7)) Grille();
        for (int I=0;I<2;++I)
        {
            const int S=I*2-1;
            if (Has(5+I)) Headlight(S);
            if (Has(8+I))
            {
                Flank(S,true,false);
                Box({151.,S*81.54,85.},{8.4,1.3,3.3},Black,.57);
                Box({151.,S*82.12,85.},{7.2,1.,2.5},Amber,.42);
            }
            if (Has(10+I)) Door(S);
            if (Extended && Has(12+I)) RearDoor(S);
            if (Has(Extended ? 0 : 12+I))
            {
                Flank(S,false,false);
                SideWindow(S,true);
            }
        }
        if (Has(14)) Hatch();
    }
};

// Геометрия 2106 к этому моменту уже прошла Finish. Временные ссылки
// на исходные секции не должны пережить замену векторов на новую развертку.
inline bool Assemble(bool Police,bool Extended,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    Car B{Police,Panel,Extended};
    if (B.Has(0) || Panel==4)
    {
        const auto It=std::find_if(Parts.begin(),Parts.end(),[](const auto& P){return P.Material==1;});
        if (It==Parts.end()) return false;
        const auto& Original=Storage[It-Parts.begin()];
        if (Original.Indices.empty() || Original.Indices.size()%3!=0 ||
            *std::max_element(Original.Indices.begin(),Original.Indices.end())>=Original.Vertices.size()) return false;
        B.Donor(Original);
        if (B.Out[1].Indices.empty()) return false;
    }
    B.Body();
    if (!B.Valid) return false;
    Storage.clear();
    Parts.clear();
    for (const unsigned M:{17,1,2,3,4,5,18,26})
    {
        if (B.Out[M].Indices.empty()) continue;
        Storage.push_back(std::move(B.Out[M]));
        Parts.push_back({M,0,0,nullptr,nullptr});
    }
    for (std::size_t I=0;I<Storage.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return !Parts.empty();
}


inline bool Build(bool Police,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    return Assemble(Police,false,Panel,Parts,Storage);
}
inline bool Long(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    return Assemble(false,true,Panel,Parts,Storage);
}
}
