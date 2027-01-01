// №88. Продольные профили, шпангоуты и обшивка лёгкого вертолёта.
// Кабина, кронштейны и детали шасси объединены в одну неподвижную секцию.
#pragma once
#include "PosadkaRotorCraftPose.h"
#include "PosadkaBackwaterSet.h"

namespace PosadkaRotor::Craft
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaStudio::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;

constexpr Finish Pearl{0xbac4ba,.37f,.22f},Ocean{0x052531,.36f,.24f},
    Belly{0x03141f,.47f,.31f},Orange{0xc92804,.38f,.13f},Signal{0xffb82f,.39f,.07f},
    Inox{0x78756e,.27f,.81f},Frame{0x1a2429,.42f,.38f},Seal{0x060808,.78f,.001f},
    Lining{0x302f29,.93f,.016f},Stitch{0x555042,.89f,.009f},Faceplate{0x0b1215,.53f,.29f},
    Lamp{0xfdf4c6,.17f,.12f},Port{0xdf0302,.15f,.06f},Starboard{0x03de82,.17f,.09f},
    SkyTint{0x425e6e,.14f,.31f},Phosphor{0x79e3bc,.28f,.081f},
    Foil{0x292729,.46f,.67f},Carbon{0x0b0d10,.51f,.11f},Titanium{0x635f55,.32f,.7f};

// Карта сечения строится по обходу против часовой стрелки при взгляде
// на положительный конец оси. Торцы имеют собственные нормали у кромки.
template<class Shape,class Colour>
inline void Skin(Mesh& M,int Steps,int Sides,Shape At,Colour Dye,bool Close=true)
{
    Drapery(M,Steps,Sides,At,Dye);
    for (int Last:{0,1})
    {
        if (Last && !Close) break;
        const auto Start=Mesh::Index(M.Vertices.size());
        const double U=Last;
        const auto A=At(U,0.),B=At(U,.25),C=At(U,.5);
        const auto N=Scale(Unit(Cross(Minus(B,A),Minus(C,A))),Last ? 1.:-1.);
        Point Centre{};
        for (int K=0;K<Sides;++K)
        {
            const double V=double(K)/Sides;
            Centre=Plus(Centre,At(U,V));
            M.Add(At(U,V),N,Dye(U,V));
        }
        const auto Middle=Mesh::Index(M.Vertices.size());
        M.Add(Scale(Centre,1./Sides),N,Dye(U,0.));
        for (int K=0;K<Sides;++K)
        {
            const auto I=Start+K,J=Start+(K+1)%Sides;
            M.Indices.insert(M.Indices.end(),{Middle,Last ? J:I,Last ? I:J});
        }
    }
}

struct Ring
{
    double Height,Width,Front,Rear,Shoulder,Back;
};

// Эрмитово сопряжение с горизонтальной касательной в точках экстремума
// удерживает плоскую панель двери между поясами без волны по краям.
inline Ring Profile(std::initializer_list<Ring> Frames,double U)
{
    const int Last=int(Frames.size())-1;
    const int K=std::clamp(int(U*Last),0,Last-1);
    const double T=U*Last-K;
    const auto* A=Frames.begin()+K;
    const auto Slope=[](double B,double C)
    {
        return B*C<=0. ? 0.:2.*B*C/(B+C);
    };
    const auto Curve=[&](double Ring::*Field)
    {
        const double B=A[0].*Field,C=A[1].*Field,D=C-B;
        const double L=K ? Slope(B-A[-1].*Field,D):D;
        const double R=K+1<Last ? Slope(D,A[2].*Field-C):D;
        return B+T*(L+T*((3.*D-2.*L-R)+T*(L+R-2.*D)));
    };
    return {Curve(&Ring::Height),Curve(&Ring::Width),Curve(&Ring::Front),
            Curve(&Ring::Rear),Curve(&Ring::Shoulder),Curve(&Ring::Back)};
}

inline Point Outline(Ring R,double V)
{
    const double Phase=6.*(V-std::floor(V));
    const double W=Phase>3. ? 6.-Phase:Phase;
    const double Side=Phase>3. ? -1.:1.;
    if (W<1.) return {R.Shoulder+(R.Front-R.Shoulder)*std::cos(.5*Pi*W),
                        31.+Side*R.Width*std::sin(.5*Pi*W),R.Height};
    if (W<2.) return {R.Shoulder+(R.Back-R.Shoulder)*(W-1.),31.+Side*R.Width,R.Height};
    return {R.Back+(R.Rear-R.Back)*std::sin(.5*Pi*(W-2.)),
            31.+Side*R.Width*std::cos(.5*Pi*(W-2.)),R.Height};
}
inline auto Solid(Finish F){return [F](double,double){return F;};}

inline void Body(Mesh& M)
{
    const std::initializer_list<Ring> Keel={
        {-27.,41.,69.,-132.,24.,-92.},{-24.,61.,97.,-163.,35.,-111.},
        {-17.,74.,119.,-178.,46.,-122.},{-6.,81.,139.,-189.,56.,-133.},
        {9.,84.4,151.,-196.,60.,-139.},{25.,85.,158.,-203.,62.,-142.},
        {42.,85.,161.54,-208.,62.,-142.},{49.,85.,162.,-210.,62.,-142.},
        {59.,85.,160.8,-213.,62.,-142.},{64.,84.7,159.,-214.,62.,-142.}};
    Skin(M,54,96,[=](double U,double V){return Outline(Profile(Keel,U),V);},
        [=](double U,double V)
        {
            const auto P=Outline(Profile(Keel,U),V);
            const double Belt=P.Z;
            const auto Paint=Belt<1. ? Belly:Belt<30. ? Ocean:Pearl;
            return Shade(Paint,.95+.045*std::cos(P.X*.063+P.Z*.086));
        },false);
    // Лента на скруглённых участках носа и кормы. Радиальный вынос
    // не даёт ей мерцать на совпадающих треугольниках окрашенной обшивки.
    for (int K=0;K<2;++K)
        Drapery(M,5,96,[&](double U,double V)
        {
            const double H=K ? 38.+2.*U:29.+9.*U;
            double A=0.,B=1.;
            for (int J=0;J<24;++J)
            {
                const double T=.5*(A+B);
                if (Profile(Keel,T).Height<H) A=T;else B=T;
            }
            auto R=Profile(Keel,A);
            R.Width+=.31;R.Front+=.31;R.Rear-=.31;
            return Outline(R,V);
        },Solid(K ? Signal:Orange));
    // Сверху закрыта только носовая часть перед педалями.
    Drapery(M,3,48,[](double U,double V)
    {
        const double A=Pi*(V-.5);
        return Point{62.+97.*std::cos(A)*(1.-.82*U),31.+84.7*std::sin(A)*(1.-.04*U),64.};
    },Solid(Frame));

    // Верхняя крышка над рамами и переход к капоту редуктора.
    const std::initializer_list<Ring> Roof={
        {151.,81.,78.,-214.,43.,-142.},{155.,81.5,76.,-218.,43.,-142.},
        {162.,79.,67.,-216.,41.,-141.},{168.,73.,54.,-209.,35.,-138.},
        {171.,63.,39.,-194.,19.,-133.},{172.4,51.,26.,-183.,12.,-130.}};
    Skin(M,26,96,[=](double U,double V){return Outline(Profile(Roof,U),V);},
        [](double U,double){return U<.14 ? Frame:U<.33 ? Orange:Pearl;});
    const auto Back=[](double U,double V)
    {
        const double A=Pi*V;
        return Point{-142.-(72.+6.*std::sin(Pi*U))*std::sin(A),
                     31.+(84.7-3.7*U)*std::cos(A),64.+87.*U};
    };
    Drapery(M,26,52,[=](double U,double V){return Back(U,V);},
        [](double U,double V){return U<.16 ? Pearl:V>.29 && V<.71 ? Ocean:Pearl;});
    // Пол ровно на Z=0. Задняя стенка отнесена за место собаки.
    Shell(M,{-24.,31.,-6.},Axis::Top,164.,246.,5.68,12.,Frame,6,1.42);
    Shell(M,{-24.,31.,-.32},Axis::Top,162.,244.,.32,10.,Seal,5,.111);
    Shell(M,{-150.,31.,76.},Axis::Back,161.,151.,6.,11.5,Frame,6,1.78);
    for (double S:{-1.,1.})
    {
        const double Y=31.+85.*S;
        const auto LightStart=M.Vertices.size();
        Disk(M,{0.,0.,0.},5.62,3.6,Carbon,7);
        Disk(M,{.74,0.,0.},4.18,1.33,Inox,7);
        Disk(M,{1.54,0.,0.},3.62,.95,S<0. ? Port:Starboard,7);
        Yaw(M,LightStart,{-166.,Y-3.31*S,109.},90.*S);
        // Утопленная крышка топливной горловины и шильда на задней стойке.
        const auto Access=M.Vertices.size();
        Disk(M,{0.,0.,0.},8.3,3.8,Frame,8);
        Disk(M,{.41,0.,0.},6.42,1.,Inox,7);
        Disk(M,{.59,0.,0.},5.6,.8,Carbon,7);
        Tube(M,Inox,.56,9,1.76,{{.36,-2.7,0.},{2.8,-2.7,0.},{2.8,2.7,0.},{.36,2.7,0.}});
        for (int K=0;K<6;++K)
            Disk(M,{.31,7.19*std::sin(Pi*K/3.),7.19*std::cos(Pi*K/3.)},.39,.49,Inox,3);
        Yaw(M,Access,{-161.,Y-1.39*S,78.},S*103.);

        const auto Side=M.Vertices.size();
        Shell(M,{-4.34,0.,35.},Axis::Back,205.,58.,4.47,6.98,Frame,5,1.29);
        Yaw(M,Side,{-40.,Y,0.},S*90.);
        // Неподвижная стойка на стыке передней и задней дверей.
        for (double X:{-142.,-36.,62.})
        {
            const double Shift=X>0. ? -19.:0.;
            Tube(M,Pearl,X>0. ? 3.84:4.33,16,0.,{{X,Y,56.},{X+Shift,Y-4.*S,155.}});
            Tube(M,Seal,2.74,14,0.,{{X,Y-3.12*S,63.},{X+Shift,Y-7.21*S,151.}});
        }
        for (double X:{-89.,13.})
        {
            const auto Door=M.Vertices.size();
            const double Width=X<0. ? 102.3:94.5;
            Shell(M,{0.,0.,36.3},Axis::Back,Width,53.7,1.64,5.61,Pearl,6,.72);
            Shell(M,{1.6,0.,21.2},Axis::Back,Width-.67,22.,.51,4.,Ocean,5,.23);
            Shell(M,{1.68,0.,33.5},Axis::Back,Width-.48,9.14,.71,.74,Orange,5,.29);
            Shell(M,{1.76,0.,39.},Axis::Back,Width-.68,1.96,.66,.64,Signal,4,.28);
            Tube(M,Seal,.71,10,4.,{{2.,-Width*.5,58.},{2.,-Width*.5,8.},
                                      {2.,Width*.5,8.},{2.,Width*.5,58.}});
            for (double Z:{14.,52.})
            {
                Shell(M,{1.6,S*Width*.45,Z},Axis::Back,8.,4.3,1.35,.84,Frame);
                Tube(M,Inox,1.02,12,0.,{{3.,S*Width*.477,Z-3.},{3.,S*Width*.477,Z+3.}});
            }
            Shell(M,{1.55,-S*Width*.32,51.},Axis::Back,21.,6.73,1.42,3.,Frame,5,.63);
            Tube(M,Inox,1.02,12,2.63,{{2.,-S*Width*.32-6.,51.},{6.,-S*Width*.32-6.,51.},
                                      {6.,-S*Width*.32+6.,51.},{2.,-S*Width*.32+6.,51.}});
            for (int K=-3;K<=3;++K) Disk(M,{2.42,K*11.,12.1},.47,.41,Inox,3);
            // Надпись на борту обращена наружу и читается с обеих сторон.
            const auto Label=M.Vertices.size();
            Type(M,{0.,0.,0.},X<0. ? U"35":U"СЕВЕР",X<0. ? 13.:7.66,Ocean,false);
            Yaw(M,Label,{1.94,0.,51.},180.);
            Yaw(M,Door,{X,Y,0.},S*90.);
        }
        const auto Corner=[=](double X,double H)
        {
            const double U=(H-64.)/87.;
            return Point{X-(X>0. ? 19.*U:0.),Y-S*4.*U,H};
        };
        for (double X:{-139.,-33.})
        {
            const double R=X< -80. ? -39.:59.;
            Tube(M,Seal,2.74,12,7.9,{Corner(X,61.),Corner(X,151.),Corner(R,151.),
                                    Corner(R,64.),Corner(X,64.),Corner(X,78.)});
            Tube(M,SkyTint,.84,10,6.2,{Corner(X+2.,67.),Corner(X+2.,148.),
                                      Corner(R-2.,148.),Corner(R-2.,67.),Corner(X+2.,67.)});
        }
        // Сдвижная форточка и направляющие на передней двери.
        Tube(M,Frame,1.17,12,0.,{{-9.,Y,65.},{-9.,Y-4.*S,151.}});
        Tube(M,Inox,.42,8,0.,{{-7.8,Y,65.},{-7.8,Y-4.*S,151.}});
        Tube(M,Inox,1.04,12,3.8,{{-152.,Y,57.},{-152.,Y+4.*S,57.},{-31.,Y+4.*S,57.},{-31.,Y,57.}});
    }

    for (double S:{-1.,1.})
    {
        // Переплёт наклонного лобового окна, отбойник, поводок и резина щётки.
        const auto Arc=[=](double A,bool High)
        {
            return Point{High ? 43.+35.*std::cos(A):62.+97.*std::cos(A),
                         31.+S*(High ? 81.:84.7)*std::sin(A),High ? 151.:64.};
        };
        const auto PointOnGlass=[&](double A,double T)
        {
            return Plus(Scale(Arc(A,false),1.-T),Scale(Arc(A,true),T));
        };
        for (double A:{.91,1.51})
        {
            Tube(M,Pearl,3.39,16,0.,{Arc(A,false),Arc(A,true)});
            Tube(M,Seal,2.56,12,0.,{PointOnGlass(A-.041,.0),PointOnGlass(A-.041,1.)});
            Tube(M,SkyTint,.78,9,0.,{PointOnGlass(A-.083,.01),PointOnGlass(A-.083,.99)});
        }
        for (bool Top:{false,true})
            for (int J=0;J<12;++J)
            {
                const double A=Pi*J/24.,B=Pi*(J+1)/24.;
                Tube(M,Seal,2.11,12,0.,{Arc(A,Top),Arc(B,Top)});
            }
        const auto Aq=PointOnGlass(.38,.046),Bq=PointOnGlass(.17,.132);
        Tube(M,Frame,1.12,12,3.2,{Arc(.36,false),Aq,Bq});
        Tube(M,Frame,.81,10,0.,{Bq,PointOnGlass(.42,.155)});
        Tube(M,Inox,1.45,12,0.,{Plus(Bq,{0.,0.,-.8}),Plus(Bq,{0.,0.,.8})});
        Tube(M,Inox,.36,8,0.,{Aq,Bq});
        Tube(M,Seal,1.14,10,2.85,{PointOnGlass(.13,.13),PointOnGlass(.4,.15),PointOnGlass(.72,.15)});
    }
    // Посадочные фары с ободками и защитной решёткой.
    for (double S:{-1.,1.})
    {
        const auto A=M.Vertices.size();
        Disk(M,{0.,0.,0.},9.5,7.4,Frame,8);
        Disk(M,{.42,0.,0.},8.04,1.08,Inox,8);
        Disk(M,{.55,0.,0.},7.4,.75,Lamp,8);
        for (int K=-2;K<=2;++K)
        {
            const double D=std::sqrt(7.9*7.9-K*K*8.);
            Tube(M,Inox,.24,8,0.,{{.82,K*2.74,-D},{.82,K*2.74,D}});
        }
        Yaw(M,A,{155.,31.+S*26.,29.},S*16.);
    }
}

inline void Skids(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=31.+103.*S;
        Tube(M,Frame,4.,24,7.1,{{-202.,Y,-62.},{99.1,Y,-62.},{117.,Y,-57.},{134.,Y,-43.}});
        Tube(M,Seal,4.01,18,0.,{{133.4,Y,-43.4},{134.17,Y,-42.78}});
        for (double X:{-201.,-129.,-74.,14.,73.})
            Tube(M,Inox,4.14,20,0.,{{X-1.,Y,-61.85},{X+1.,Y,-61.85}});
        for (double X:{-152.,53.})
        {
            const double Offset=X<0. ? 17.:-10.;
            Tube(M,Ocean,4.72,20,18.,{{X,Y,-58.7},{X,Y-9.*S,-35.},
                        {X+Offset,31.+53.*S,-19.},{X+Offset,31.+28.*S,-9.}});
            Shell(M,{X,Y,-62.7},Axis::Top,12.74,18.3,7.57,3.7,Carbon,5,1.28);
            for (double K:{-1.,1.})
                Tube(M,Inox,1.08,10,0.,{{X+K*6.,Y,-61.},{X+K*6.,Y,-54.3}});
            Tube(M,Inox,5.,16,0.,{{X,Y-1.4*S,-55.3},{X,Y-2.41*S,-52.8}});
        }
        // Складная подножка с накаткой.
        for (double X:{-86.,18.})
            Tube(M,Titanium,2.21,14,6.,{{X,Y-35.*S,-2.},{X,Y-12.*S,-28.},{X,Y+7.*S,-28.}});
        Shell(M,{-34.,Y+4.*S,-30.},Axis::Top,14.,129.,4.,3.4,Frame,5,1.);
        for (int K=-12;K<=12;++K)
            Stroke(M,{-34.+K*4.9,Y+4.*S,-27.94},1.27,11.,.27,Inox);
    }
}
}
}
