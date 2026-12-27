// Рамки дверей, стойки и проёмы раннего седана. В точках склейки
// стекла, резинового профиля и эмали нет независимых высот.
#pragma once
#include "P35KalinaShape.h"
#include "P35FactoryDetails.h"
#include "P35Windscreen.h"

namespace PosadkaBake::KalinaCabin
{
using namespace KalinaShape;

inline V3 FrontPane(double U,double V) {return ScreenPoint(true,1.-2.*U,V);}
inline V3 RearPane(double U,double V) {return ScreenPoint(false,1.-2.*U,V);}

// По две половины эллипса на каждый угол. Одинаковая крайняя точка
// соседних участков даёт ус без наложения полос у основания стоек.
inline void ScreenRim(const HeatedGlass::Sheet& Sheet,bool Nose,int K,FRefinedSection& Trim)
{
    constexpr Finish Frit{0x020303,.39f,.01f},Cord{0x08090a,.52f,.02f};
    struct Lip {double Inset,Height;Finish Material;};
    constexpr Lip Section[]={
        {-.64,-.13,Seal},{-.58,.18,Seal},{-.43,.38,Rubber},{-.24,.46,Rubber},
        {-.07,.42,Cord},{.045,.31,Seal},{.19,.37,Cord},{.41,.34,Cord},
        {.63,.21,Seal},{.79,.069,Seal}};
    const auto Ring=[&](double U,double D,double Height,Finish Material,bool Ceramic)
    {
        const double W=Ceramic ? (Nose ? .024 : .022) : D/121.;
        const double Top=Ceramic ? .043 : D/(Nose ? 84. : 65.);
        const double Foot=Ceramic ? (Nose ? .058 : .046) : Top;
        double X=K==0 ? U : K==1 ? 1. : K==2 ? 1.-U : 0.;
        double Y=K==0 ? 0. : K==1 ? U : K==2 ? 1. : 1.-U;
        X=std::lerp(W,1.-W,X);
        Y=std::lerp(Top,1.-Foot,Y);
        const double Rx=Ceramic ? (Nose ? .061 : .056) : .011;
        const double Ry=Ceramic ? (Nose ? .092 : .109) : (Nose ? .016 : .020);
        const double Dst=std::min(U,1.-U)*(K%2 ? (1.-Top-Foot)/Ry : (1.-2.*W)/Rx);
        if (Dst<1.)
        {
            const double A=(1.-Dst)*std::numbers::pi*.25;
            const double Along=1.-std::sin(A)-Dst,Across=1.-std::cos(A);
            X+=std::copysign(Rx*(K%2 ? Across : Along),.5-X);
            Y+=std::copysign(Ry*(K%2 ? Along : Across),.5-Y);
        }
        return Sheet.At(X,Y,Nose ? -Height : Height,Material);
    };
    const int N=K%2 ? 44 : 68;
    constexpr int Last=int(std::size(Section))-1;
    Grid(Trim,N,Last,[&](double U,double V)
    {
        const auto& P=Section[std::lround(V*Last)];
        return Ring(U,P.Inset,P.Height,P.Material,false);
    },!Nose);
    // Плоская керамика имеет собственные нормали. Не затягиваем в неё
    // блик с выпуклой кромки, которую прижимает резиновый молдинг.
    Grid(Trim,N,1,[&](double U,double V)
    {
        return Ring(U,Section[Last].Inset,Section[Last].Height,Frit,V>.5);
    },!Nose);
}

inline void Glazing(bool Nose,FRefinedSection& Glass,FRefinedSection& Trim)
{
    HeatedGlass::Sheet Sheet;
    Sheet.Surface=Nose ? FrontPane : RearPane;
    Grid(Glass,60,36,[&](double U,double V)
    {
        return Window(Sheet.Sample(U,V),U,V);
    },!Nose);
    if (!Nose)
    {
        Sheet.Dress(Trim,false,2006);
        // Оставляем дорожки и шины обогрева. Вместо прямоугольной
        // обводки универсального стекла строим свой замкнутый контур.
        Vintage::Remove(Trim,[](const FVertex& V)
        {
            return V.Position[0]<-80.f && V.Color[0]==2 && V.Color[1]==3 && V.Color[2]==3 &&
                Coachwork::FrontTrim::Match(V,.39,.01);
        });
    }
    for (int K=0;K<4;++K)
    {
        const auto At=[&](double U,double V)
        {
            const double A=K==0 ? U : K==1 ? 1.-V : K==2 ? 1.-U : V;
            const double B=K==0 ? V : K==1 ? U : K==2 ? 1.-V : 1.-U;
            auto P=Sheet.Sample(A,B);
            P.X+=Nose ? .11 : -.11;
            P.Z+=.086;
            return P;
        };
        ScreenRim(Sheet,Nose,K,Trim);
        // Под стеклом непрерывный посадочный фланец с перекрытием углов.
        Grid(Trim,60,5,[&](double U,double V)
        {
            const double T=std::lerp(-.004,1.004,U),R=std::lerp(-.022,.013,V);
            auto P=At(T,R);P.X+=Nose ? -1.21 : 1.21;P.Z-=1.96;
            if (K%2) P.Z-=1.67*Step(.84,.98,K==1 ? T : 1.-T);
            return Metal(P,Seal);
        },!Nose);
    }
}

inline void Canopy(FRefinedSection& Skin,FRefinedSection& Trim,FRefinedSection& Glass)
{
    for (bool Nose:{false,true}) Glazing(Nose,Glass,Trim);
    // Полка между спинкой дивана и основанием заднего окна.
    Grid(Trim,42,8,[](double U,double V)
    {
        const auto A=RearPane(U,1.);
        return Metal(Mix({-105.,63.-126.*U,103.5},{A.X,A.Y,A.Z-2.7},V),Felt);
    },true);
    Box(Trim,{-133.,0.,106.87},{6.43,13.16,2.64},Satin,.54);
    Box(Trim,{-139.,0.,107.4},{.46,11.,1.35},Claret,.4);
    Grid(Skin,60,48,[](double U,double V)
    {
        return Paint(RoofPoint(2.*U-1.,V),U,V);
    });
    for (int S:{-1,1})
    {
        Grid(Skin,48,9,[&](double U,double V)
        {
            auto A=RoofPoint(S,U);
            auto B=Mix(Post(S,0,1.),Post(S,3,1.),U);
            B.Z=RoofEdge(S,A.X).Z;
            auto P=Mix(A,B,V);
            P.Z+=.36*std::sin(std::numbers::pi*V);
            return Paint(P,U,V);
        },S>0);
        Bead(Trim,48,[&](double U)
        {
            auto P=RoofPoint(S,U); P.Y+=S*.74; P.Z+=.1; return P;
        },.31,Satin);
        for (bool Nose:{true,false})
        {
            Grid(Skin,10,36,[&](double U,double V)
            {
                const auto A=ScreenPoint(Nose,S,V);
                const auto B=Post(S,Nose ? 0 : 3,1.-V);
                auto P=Mix(A,B,U);
                const double Round=std::sin(std::numbers::pi*U)*Step(0.,.12,V)*(1.-Step(.8,1.,V));
                P.Y+=S*.92*Round;
                P.Z+=.44*Round;
                return Paint(P,U,V);
            },(S>0)==Nose);
            Grid(Trim,4,36,[&](double U,double V)
            {
                auto P=Post(S,Nose ? 0 : 3,V);
                P.X+=U*(Nose ? 1.08 : -1.08);
                P.Y-=S*(.64+2.85*U); P.Z-=1.08*U;
                return Metal(P,Seal);
            },(S<0)==Nose);
        }
        // Мягкая обивка средней стойки за швом двух закрытых дверей.
        Grid(Trim,6,24,[&](double U,double V)
        {
            auto P=Post(S,1,V);
            P.X+=(U-.5)*7.;
            P.Y-=S*1.89;
            return Metal(P,Felt);
        },S>0);
    }
}

inline V3 Aperture(int S,int Index,double U,double V,double Depth=0.)
{
    const auto A=Post(S,Index,V),B=Post(S,Index+1,V);
    auto P=Mix(A,B,U);
    const double R=U*(1.-U);
    P.Z+=V*(RoofEdge(S,P.X).Z-std::lerp(RoofEdge(S,A.X).Z,RoofEdge(S,B.X).Z,U));
    P.Y+=S*(Depth+.56*R*V);
    return P;
}

inline void WindowFrame(int S,int Index,FRefinedSection& Skin,FRefinedSection& Trim,FRefinedSection& Glass)
{
    const bool Quarter=Index==2;
    // Отдельные радиусы у зеркала и нижней задней оконной вставки.
    const auto At=[&](double U,double V,double Border,double D)
    {
        const double L=Quarter ? .071 : .042,R=Quarter ? .90 : .96;
        const double F=1.-2.*U,G=1.-2.*V;
        const double Round=std::pow(F*G,4.);
        const double A=std::lerp(L,R,U)+F*(Border*(Quarter ? .058 : .017)+Round*(Quarter ? .067 : .041));
        const double B=std::lerp(Quarter ? .073 : .042,.92,V)+G*(Border*.028+Round*(Quarter ? .052 : .042));
        return Aperture(S,Index,A,B,D);
    };
    for (int K=0;K<4;++K)
    {
        const int N=K%2 ? 26 : Quarter ? 16 : 42;
        const auto Edge=[&](double T,double W,double D,bool End=false)
        {
            const double U=K==0 ? T : K==1 ? 1. : K==2 ? 1.-T : 0.;
            const double V=K==0 ? 0. : K==1 ? T : K==2 ? 1. : 1.-T;
            return End ? Aperture(S,Index,U,V) : At(U,V,W,D);
        };
        Grid(Skin,N,5,[&](double U,double V)
        {
            auto P=Mix(Edge(U,0.,0.,true),Edge(U,-.91,-.18),V);
            P.Y+=S*.128*std::sin(std::numbers::pi*V);
            return Paint(P,U,V);
        },S<0);
        // Наружный кант, тонкий паз и прижимающая стекло внутренняя губа.
        Grid(Trim,N,9,[&](double U,double V)
        {
            constexpr double Margin[]={-.91,-.82,-.71,-.59,-.51,-.41,-.28,-.14,.01,.18};
            constexpr double Depth[]={-.18,.055,.17,.155,.038,.09,.08,-.07,-.46,-.86};
            const int I=int(std::lround(9.*V));
            return Metal(Edge(U,Margin[I],Depth[I]),I<4 ? Rubber : I==5 ? Satin : Seal);
        },S<0);
        if (Quarter)
            Grid(Trim,N,2,[&](double U,double V)
            {
                return Metal(Edge(U,.14+.56*V,-.768),Seal);
            },S<0);
        if (K==1 || (Index==0 && K==3))
            Bead(Trim,N,[&](double U){return Edge(U,0.,0.,true);},.216,Seal);
    }
    const int W=Quarter ? 16 : 42,H=26;
    const auto Start=Glass.Indices.size(),Base=Glass.Vertices.size();
    Grid(Glass,W,H,[&](double U,double V)
    {
        return Window(At(U,V,.18,-.86),U,V);
    },S<0);
    if (Quarter)
    {
        // В первой и последней ячейках скруглённой форточки штатная
        // диагональ пересекает вогнутый угол. Перекидываем её, сохраняя
        // весь проём, координаты стыка с резиной и развёртку стекла.
        for (int I:{0,W*H-1})
        {
            auto* Face=Glass.Indices.data()+Start+6*I;
            const auto Fourth=Face[0]+W+2;
            Face[5]=Face[2];
            Face[4]=Fourth;
            Face[3]=Face[0];
            Face[2]=Fourth;
        }
        for (int I:{0,W}) for (int J:{0,H})
        {
            auto& N=Glass.Vertices[Base+J*(W+1)+I].Normal;
            if (S*N[1]<0.) for (float& D:N) D=-D;
        }
    }
}

inline void DoorMirror(int S,FRefinedSection& Trim)
{
    Grid(Trim,12,12,[&](double U,double V)
    {
        auto P=Aperture(S,0,.167*(1.-.9*V)*U,.365*V,.21);
        return Metal(P,Rubber);
    },S<0);
    Box(Trim,{75.4,S*79.62,93.36},{5.2,5.42,2.13},Rubber,.64);
    Box(Trim,{74.9,S*83.01,94.75},{3.89,3.47,1.52},Seal,.69);
    // Плавный колпак с линией разъёма и отдельным бортиком. На тыльной
    // стороне обращённое к водителю зеркало заглублено за кромку корпуса.
    struct Row {double X,Width,Height,Turn; Finish Material;};
    constexpr Row Sections[]={
        {80.04,.018,.011,0.,Rubber},{79.91,2.46,1.68,.016,Rubber},
        {79.28,5.15,3.38,.035,Rubber},{78.11,7.17,4.66,.046,Rubber},
        {76.69,8.17,5.18,.055,Rubber},{74.84,8.60,5.36,.072,Rubber},
        {72.78,8.48,5.19,.088,Rubber},{72.62,8.34,5.08,.09,Seal},
        {72.45,8.49,5.18,.092,Satin},{70.42,8.38,5.11,.113,Satin},
        {69.65,8.13,4.93,.126,Rubber},{69.44,7.89,4.73,.137,Rubber},
        {69.51,7.56,4.41,.145,Seal},{70.21,7.41,4.27,.15,Seal},
        {70.31,7.17,4.08,.15,Seal}};
    const auto Surface=[&](const Row& R,double U,double Scale)
    {
        const double A=2.*std::numbers::pi*U;
        const double Y=R.Width*Power(std::cos(A),.68)*Scale;
        const double Z=R.Height*Power(std::sin(A),.73)*Scale*(1.-.008*Y);
        return V3{R.X-R.Turn*Y+.031*Z,S*(87.65+Y),98.55+Z+.047*Y};
    };
    constexpr int Last=int(std::size(Sections))-1;
    Grid(Trim,40,Last,[&](double U,double V)
    {
        const auto& R=Sections[std::lround(V*Last)];
        return Metal(Surface(R,U,1.),R.Material);
    },S>0);
    Grid(Trim,40,6,[&](double U,double V)
    {
        const double K=1.-.999*V;
        auto P=Surface(Sections[Last],U,K);
        P.X-=.24*(1.-K*K);
        return Metal(P,Mirror);
    },S>0);
}

inline double Pocket(double X,double Z)
{
    return 1.16*(1.-Step(1.7,5.3,std::hypot(X,Z*1.09)));
}

inline void Pull(FactoryDetails::Detail& Handle,bool FrontDoor)
{
    // Штампованная лунка остаётся в цвет кузова. Ручка опирается
    // только на пятки, за серединой горизонтальной скобы есть просвет.
    for (int S:{-1,1})
        Handle.Stamp(6.23*S,0.,2.74,24,{{1.97,1.59,-.23,Seal},{1.93,1.55,.23,Seal},
            {1.79,1.47,.41,Rubber},{1.61,1.39,1.64,Rubber},{1.31,1.22,1.87,Satin}});
    Grid(Handle.Mesh,24,14,[&](double U,double V)
    {
        const double T=2.*U-1.,B=1.-T*T,A=2.*std::numbers::pi*V;
        const double X=T*6.22,Z=.09*B+(1.19-.22*B)*Power(std::sin(A),.79);
        return Handle.Vertex(X,Z,Pocket(X,Z)+1.1+1.44*B+.71*Power(std::cos(A),.82),Rubber);
    },Handle.Side>0);
    if (FrontDoor) Handle.Cylinder(-6.23,0.,1.9);
}

inline bool Door(int S,int Index,FRefinedSection& Skin,FRefinedSection& Trim,FRefinedSection& Glass)
{
    const double GripX=Index ? -93.9 : -1.3,GripZ=Index ? 85.05 : 81.3;
    const auto Body=[&](double U,double V)
    {
        const double Z=std::lerp(27.1,Belt(std::lerp(Foot(Index),Foot(Index+1),U)),V);
        const double Gap=.16*(1.-Step(.88,1.,V));
        const double X=std::lerp(Cut(Index,Z)-Gap,Cut(Index+1,Z)+Gap,U);
        auto P=Side(S,X,Z);
        P.Y-=S*Pocket(X-GripX,Z-GripZ);
        if (V==1.) P=Aperture(S,Index,U,0.);
        return P;
    };
    Grid(Skin,52,38,[&](double U,double V){return Paint(Body(U,V),U,V);},S<0);
    for (int K=0;K<3;++K)
    {
        const auto At=[&](double T){return K==2 ? Body(T,0.) : Body(K,T);};
        Grid(Skin,K==2 ? 52 : 38,3,[&](double U,double V)
        {
            auto P=At(U); P.Y-=S*V*2.86;
            return Paint(P,U,V);
        },(K==1)==(S>0));
        Bead(Trim,K==2 ? 52 : 38,[&](double U)
        {
            auto P=At(U); P.Y+=S*.008; return P;
        },.215,Seal);
    }
    Grid(Trim,24,14,[&](double U,double V)
    {
        auto P=Body(U,V);
        P.Y-=S*(2.54+6.3*std::sin(U*std::numbers::pi)*std::sin(V*std::numbers::pi));
        return Metal(P,Felt);
    },S>0);
    const FactoryDetails::Patch Panel(Skin,S,GripX,GripZ);
    FactoryDetails::Detail Handle{Trim,Panel,S,GripX,GripZ};
    Pull(Handle,Index==0);
    WindowFrame(S,Index,Skin,Trim,Glass);
    // Бархотка вдоль пояса двери с тонким выступающим скребком.
    Grid(Trim,44,6,[&](double U,double V)
    {
        constexpr double Level[]={-.009,-.005,.005,.013,.021,.026,.031};
        constexpr double Lift[]={-.07,.23,.38,.41,.34,.21,-.37};
        const int I=int(std::lround(6.*V));
        return Metal(Aperture(S,Index,U,Level[I],Lift[I]),I<2 || I>4 ? Seal : Rubber);
    },S<0);
    if (!Index) DoorMirror(S,Trim);
    return Handle.Valid;
}
}
