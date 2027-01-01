// №93. Ночной автодорожный мост в финале. Локальная постановка, см UE.
// Ноль на тротуаре между героями. Патруль по +X, поручень справа по +Y.
// Настил и дальний план неподвижны, формат материалов тот же, что у Handset.
#pragma once
#include "PosadkaDuetSet.h"

namespace PosadkaCross::Bridge
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStarlet::Room::Craft::Noise;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;

constexpr Finish Cement{0x67665f,.71f,.01f},Joint{0x201f1e,.66f,.01f},Tar{0x292b2d,.49f,.01f},
    Stripe{0xb9b399,.57f,.013f},Paint{0x245055,.45f,.27f},Iron{0x222b31,.53f,.54f},
    Zinc{0x808986,.34f,.73f},Rust{0x72331a,.78f,.15f},Lamp{0xffd694,.18f,.04f},
    Shale{0x26343d,.76f,.02f},Pine{0x111f21,.92f,.004f},Stone{0x403d36,.85f,.005f},
    Water{0x0b2737,.126f,.025f},Sky{0x456887,.96f,.001f},Blue{0x91cef6,.23f,.02f};
constexpr double Level=-635.;

// У стоек вода дольше держится в бетоне. На проезжей части блестят
// две пары накатанных колей. Шероховатость меняется и внутри плит.
inline void Surface(Mesh& M)
{
    Noise G{930515};
    for (bool Road:{false,true})
    {
        const int Nx=Road ? 112:152,Ny=Road ? 36:24;
        for (int J=0;J<=Ny;++J) for (int I=0;I<=Nx;++I)
        {
            const double X=7200.*I/Nx-3600.;
            const double Y=Road ? -890.+720.*J/Ny:-170.+380.*J/Ny;
            const double Track=std::abs(std::abs(Y+530.)-180.)-74.;
            const double Edge=Road ? std::abs(Y+530.)-344.:std::abs(Y-13.)-160.;
            const double Wet=std::clamp(.27+G.Next()*.22+.2*std::sin(.016*X+.038*Y)
                +.44*std::exp(-.0012*Edge*Edge)+(Road ? .43*std::exp(-.0016*Track*Track):0.),0.,1.);
            auto F=Shade(Road ? Tar:Cement,1.06-.47*Wet+.18*(G.Next()-.5));
            F.Rough=float(.76-.58*Wet);
            const auto K=Mesh::Index(M.Vertices.size());
            M.Add({X,Y,0.},Unit({.037*(G.Next()-.5),.037*(G.Next()-.5),1.}),F);
            if (I && J)
            {
                const auto A=K-Nx-2;
                M.Indices.insert(M.Indices.end(),{A,K-1,K,A,K,A+1});
            }
        }
    }
    for (int I=-15;I<15;++I)
    {
        const double X=240.*I+120.;
        Stroke(M,{X,14.,.012},1.06,364.,.034,Joint);
        Stroke(M,{X+.81,14.,.011},.42,364.,.031,Shade(Cement,1.13));
        for (double Y:{-159.,195.,-904.})
        {
            const auto F=Shade(Cement,.68+.29*G.Next());
            if (Y>-890. && std::abs(I)<=5)
                Shell(M,{X-120.,Y,0.},Axis::Top,22.,239.15,10.,2.13,F,2,1.17);
            else Stroke(M,{X-120.,Y,5.},239.15,22.,10.,F);
        }
        // При износе разметки просвечивает заполнитель асфальта.
        for (double Y:{-530.,-192.,-868.}) for (int K=0;K<6;++K)
        {
            const double T=X-120.+40.*K,W=6.-1.7*G.Next(),D=39.86-G.Next();
            const auto F=Shade(Stripe,.48+.42*G.Next());
            const auto A=Mesh::Index(M.Vertices.size());
            M.Add({T,Y-W,.09},{0.,0.,1.},F);
            M.Add({T,Y+W,.09},{0.,0.,1.},F);
            M.Add({T+D,Y+5.33,.09},{0.,0.,1.},F);
            M.Add({T+D,Y-5.77,.09},{0.,0.,1.},F);
            M.Indices.insert(M.Indices.end(),{A,A+1,A+2,A,A+2,A+3});
        }
    }
    for (double Y:{-159.,195.,-904.})
        Stroke(M,{3540.,Y,5.},119.15,22.,10.,Cement);
    for (double Y:{-113.,142.}) Stroke(M,{0.,Y,.01},7200.,.86,.032,Joint);
    // Гнёзда водоприёмников с чугунными рёбрами, песок в желобе.
    for (int I=-3;I<3;++I)
    {
        const double X=495.+1200.*I;
        Stroke(M,{X,-183.,.06},62.,21.,.11,Iron);
        for (int K=-6;K<=6;++K)
            Stroke(M,{X+4.45*K,-183.,.13},2.31,15.,.087,Ebony);
    }
    for (int I=0;I<238;++I)
    {
        const double X=-659.+1740.*G.Next(),Y=(I%2 ? 175.:-141.)+11.*(G.Next()-.5);
        const double R=.38+1.06*G.Next();
        Stroke(M,{X,Y,.04},R*(1.1+4.*G.Next()),R,.13,Shade(Stone,.51+1.12*G.Next()));
    }
}

inline void Railing(Mesh& M,double Y)
{
    Noise G{930601};
    for (int I=-15;I<=15;++I)
    {
        const double X=240.*I;
        const bool Near=Y>0. && std::abs(I)<=4;
        const auto F=Shade(Paint,.86+.25*G.Next());
        if (Near)
        {
            Shell(M,{X,Y,10.},Axis::Top,17.,21.,1.87,1.34,Iron,3,.39);
            Shell(M,{X,Y,11.87},Axis::Top,8.,8.,100.17,.52,F,2,.22);
            for (double A:{-7.1,7.1}) for (double B:{-5.8,5.8})
            {
                Tube(M,Rust,1.61,12,0.,{{X+A,Y+B,11.87},{X+A,Y+B,12.29}});
                Tube(M,Zinc,1.34,6,0.,{{X+A,Y+B,12.29},{X+A,Y+B,13.84}});
            }
            // Сварная манжета, обнажённый цинк на границе краски, потёки.
            Shell(M,{X,Y,11.87},Axis::Top,8.8,8.8,4.14,.72,Rust,2,.27);
            for (int K=0;K<7;++K)
                Stroke(M,{X+5.91*(G.Next()-.5),Y-4.,16.+G.Next()*3.},.1+.56*G.Next(),.14,2.+6.*G.Next(),Rust);
        }
        else Stroke(M,{X,Y,61.},8.,8.,102.,F);
        if (I==15) break;
        for (double Z:{24.,89.,106.})
            Stroke(M,{X+120.,Y,Z},232.,4.2,4.,Z==24. ? Iron:F);
        for (int K=1;K<16;++K)
        {
            const double T=X+15.*K;
            if (Near)
                M.Part({T,Y,26.},Axis::Top,.79,.79,1,{{0.,.42,0.,Iron},{4.,.42,0.,F},{61.,.42,0.,F}});
            else Stroke(M,{T,Y,56.5},2.42,2.42,61.,F);
        }
        // Приваренные ромбы в верхнем просвете. Под поручнем стальная полоса.
        for (int K=0;K<4;++K)
        {
            const double T=X+30.+60.*K;
            for (double S:{-1.,1.}) for (double H:{-1.,1.})
            {
                const auto Start=M.Vertices.size();
                Stroke(M,{T+S*8.5,Y,97.5+H*3.25},18.25,2.81,1.37,F);
                for (auto J=Start;J<M.Vertices.size();++J)
                {
                    auto& V=M.Vertices[J];
                    const auto Tilt=[&](float* P,double CX,double CZ)
                    {
                        const double C=8.5/std::hypot(8.5,3.25),B=-S*H*3.25/std::hypot(8.5,3.25);
                        const double DX=P[0]-CX,DZ=P[2]-CZ;
                        P[0]=float(CX+DX*C-DZ*B);
                        P[2]=float(CZ+DZ*C+DX*B);
                    };
                    Tilt(V.Position,T+S*8.5,97.5+H*3.25);
                    Tilt(V.Normal,0.,0.);
                }
            }
        }
        Stroke(M,{X+120.,Y,111.},232.,6.,2.,Iron);
        Tube(M,F,3.16,Near ? 24:12,0.,{{X,Y,115.},{X+240.,Y,115.}});
        if (!Near) continue;
        Tube(M,Iron,3.48,24,0.,{{X-2.7,Y,115.},{X+2.7,Y,115.}});
        for (int K=0;K<18;++K)
        {
            const double T=X+13.*K+6.,D=.17+.26*G.Next();
            Stroke(M,{T,Y-D,118.12},1.4+9.*G.Next(),D,.094,Shade(Zinc,.64+.35*G.Next()));
        }
    }
}

// Трубчатая опора с ревизионным люком, косынкой и литым корпусом светильника.
inline void Lantern(Mesh& M,double X)
{
    M.Part({X,153.,0.},Axis::Top,0.,0.,7,{
        {0.,21.,-14.,Iron},{4.,21.,0.,Iron},{5.,18.,66.,Iron},{8.,14.,42.,Iron},
        {71.,13.,0.,Paint},{74.,11.,52.,Paint},{555.,6.1,0.,Zinc},{559.,5.,48.,Zinc}});
    for (int K=0;K<8;++K)
    {
        const double A=K*Pi/4.,B=153.+17.8*std::sin(A),T=X+17.8*std::cos(A);
        Tube(M,Zinc,1.72,6,0.,{{T,B,4.},{T,B,7.61}});
    }
    Shell(M,{X-12.,153.,42.},Axis::Face,12.,31.,2.1,2.8,Iron,3,.53);
    for (double Z:{31.,53.}) Disk(M,{X-14.,153.,Z},.94,.53,Zinc,3);
    Tube(M,Zinc,4.3,16,44.,{{X,153.,558.},{X,153.,608.},{X,-32.,608.}});
    Tube(M,Iron,2.67,12,0.,{{X,153.,515.},{X,51.,608.}});
    for (double Z:{510.,545.}) Tube(M,Iron,7.14,20,0.,{{X,153.,Z},{X,153.,Z+8.}});
    Shell(M,{X,-50.,590.},Axis::Top,86.,34.,21.,14.,Iron,5,7.);
    Shell(M,{X,-50.,588.},Axis::Top,81.,32.,3.4,12.,Zinc,4,1.);
    M.Part({X,-50.,588.},Axis::Bottom,17.,0.,6,{
        {0.,14.,0.,Lamp},{5.,13.,23.,Lamp},{9.,9.,57.,Lamp},{11.,4.,79.,Lamp}});
}

inline void Beams(Mesh& M)
{
    Stroke(M,{0.,-359.,-28.},7200.,1138.,53.,Cement);
    Stroke(M,{0.,-909.,-1.},7200.,38.,2.,Cement);
    for (int I=-1;I<=1;++I)
    {
        const double X=I*2400.;
        for (double Y:{-831.,-530.,-229.,72.})
        {
            Stroke(M,{X,Y,-100.},2399.,32.,91.,Stone);
            Stroke(M,{X,Y,-146.},2399.,76.,14.,Cement);
        }
        for (double Y:{219.,242.})
            Tube(M,Y<230. ? Rust:Iron,9.7,16,0.,{{X-1200.,Y,-32.},{X+1200.,Y,-32.}});
        for (int IClamp=-4;IClamp<=4;++IClamp)
        {
            const double T=X+255.*IClamp;
            Stroke(M,{T,229.,-46.},7.3,55.,7.3,Zinc);
            for (double Y:{219.,242.})
                Tube(M,Zinc,10.81,18,0.,{{T-2.8,Y,-32.},{T+2.8,Y,-32.}});
        }
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{S*1200.,-359.,-187.},127.,1084.,68.,Stone);
        for (double Y:{-720.,0.}) Tube(M,Cement,71.,24,0.,{{S*1200.,Y,-800.},{S*1200.,Y,-221.}});
    }
}

// Сгущаем сетку у места прыжка. За пределами площадки шаг растёт плавно,
// без стыка между крупным планом воды и общим видом с тротуара.
inline void River(Mesh& M)
{
    constexpr int NX=98,NY=105;
    const auto AxisAt=[](double I,int Cells,double A,double B,double Extent)
    {
        constexpr int Margin=16;
        const double Step=(B-A)/(Cells-2*Margin);
        const double U=std::max(0.,(Margin-I)/Margin);
        const double V=std::max(0.,(I-Cells+Margin)/Margin);
        return A+Step*(I-Margin)
            -(Extent+A-Step*Margin)*U*U*U*U+(Extent-B-Step*Margin)*V*V*V*V;
    };
    // Две системы волн и короткая рябь поперёк течения. Удаляем мелкие
    // частоты до того, как шаг сетки станет больше полуволны.
    const auto Height=[](double X,double Y)
    {
        const double DX=std::max(0.,std::abs(X)-310.),DY=std::max(0.,std::abs(Y-650.)-365.);
        const double D=DX*DX+DY*DY;
        const double Small=std::exp(-D/27000.),Near=std::exp(-D/148000.);
        const double Drift=.59*std::sin(.029*X+.037*Y)+.35*std::cos(.031*X-.021*Y);
        const double Swell=1.52*std::sin(.009*Y+.004*X)+.73*std::cos(.007*X-.006*Y);
        const double Crest=.35*std::sin(.042*Y+.021*X+Drift)+.27*std::cos(.077*Y-.038*X);
        const double Ripples=.16*std::cos(.097*Y+.113*X+Drift)+.11*std::sin(.146*Y-.067*X-Drift)
            +.057*std::sin(.184*X+.043*Y+2.*Drift);
        return Level+(1.-Near)*Swell+Near*Crest+Small*Ripples;
    };
    Noise G{930410};
    for (int J=0;J<=NY;++J) for (int I=0;I<=NX;++I)
    {
        // Сдвигаем узлы внутри ячеек, чтобы блики не шли рядами.
        const double U=I+(I && I<NX ? .32*(G.Next()-.5):0.);
        const double V=J+(J && J<NY ? .32*(G.Next()-.5):0.);
        const double X=AxisAt(U,NX,-330.,330.,3850.);
        const double Y=AxisAt(V,NY,275.,1025.,7250.);
        const double Z=Height(X,Y);
        const auto N=Unit({Height(X-.5,Y)-Height(X+.5,Y),Height(X,Y-.5)-Height(X,Y+.5),1.});
        const double Flow=.046*std::sin(.031*Y-.014*X)+.028*std::cos(.058*Y+.043*X);
        const auto F=Shade(Water,.93+Flow+.047*(Z-Level));
        // Отражённая дорожка дальних огней становится различима только
        // за зоной гребков. Вблизи читаются отражения на самих нормалях.
        const double Across=std::abs(Y)/7250.;
        const double D=std::min(std::abs(X+1771.*Across),std::abs(X-1078.*Across));
        const double Glow=std::clamp((Across-.18)*.32,0.,.24)*std::exp(-D*D/84000.);
        const auto Tint=X<0. ? Blue:Lamp;
        const auto C=[&](int K)
        {
            return unsigned(((F.RGB>>K)&255u)*(1.-Glow)+((Tint.RGB>>K)&255u)*Glow+.5)<<K;
        };
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({X,Y,Z},N,{C(16)|C(8)|C(0),float(.135+.16*Flow),Water.Metal});
        if (!I || !J) continue;
        const auto A=K-NX-2;
        if ((I+J)%2) M.Indices.insert(M.Indices.end(),{A,K-1,K,A,K,A+1});
        else M.Indices.insert(M.Indices.end(),{A,K-1,A+1,A+1,K-1,K});
    }
}

// Скатные крыши, трубы, переплёты окон и незажжённые секции.
inline void Hamlet(Mesh& M,double Angle,Noise& G)
{
    const auto Start=M.Vertices.size();
    const double H=267.+G.Next()*279.,W=534.+G.Next()*352.;
    Stroke(M,{0.,0.,H*.5},W,596.,H,Shade(Stone,.59+.68*G.Next()));
    for (double S:{-1.,1.})
    {
        const auto Begin=M.Vertices.size();
        Stroke(M,{0.,S*160.,H+76.},W+68.,322.,25.,Shale);
        for (auto J=Begin;J<M.Vertices.size();++J)
        {
            auto& P=M.Vertices[J].Position;
            P[2]-=float(S*.51*(P[1]-160.*S));
            auto& N=M.Vertices[J].Normal;
            if (N[2]!=0.f)
            {
                N[2]/=float(std::hypot(1.,.51));
                N[1]=float(.51*S*N[2]);
            }
        }
    }
    for (double S:{-1.,1.})
    {
        const double X=S*W*.5;
        const auto A=Mesh::Index(M.Vertices.size());
        for (auto P:{Point{X,S*298.,H},Point{X,-S*298.,H},Point{X,0.,H+156.}})
            M.Add(P,{S,0.,0.},Stone);
        M.Indices.insert(M.Indices.end(),{A,A+1,A+2});
    }
    Stroke(M,{W*.28,76.,H+121.},49.,63.,248.,Stone);
    for (int I=-1;I<=1;++I)
    {
        Stroke(M,{W*.312*I,-299.,H-136.},118.,8.,139.,G.Next()<.47 ? Shade(Lamp,.32+.64*G.Next()):Water);
        Stroke(M,{W*.312*I,-305.,H-136.},11.,5.,139.,Iron);
    }
    PosadkaStarlet::Room::Craft::Yaw(M,Start,{-8100.*std::sin(Angle),8100.*std::cos(Angle),-97.},
                                     Angle*180./Pi);
}

inline void Horizon(Mesh& M)
{
    Noise G{930611};
    // Азимут замкнут. Низкое облачное небо и две гряды тёмного леса.
    Drapery(M,114,20,[](double U,double V)
    {
        const double A=U*2.*Pi;
        return Point{14100.*std::cos(A),14100.*std::sin(A),-800.+18800.*V*V+200.*V};
    },[](double U,double V)
    {
        const double A=U*2.*Pi;
        const double H=.5*std::sin(9.*A+19.*V)+.36*std::sin(21.*A-41.*V)+.17*std::cos(34.*A+67.*V);
        return Shade(Sky,.26+.89*std::exp(-4.1*std::abs(V-.19))+.105*H);
    });
    for (int I=0;I<2;++I)
    {
        // Неравномерный полог. Обе вершины вертикального сечения
        // берут одну высоту, в шве повторяем нулевой отсчёт.
        constexpr int Samples=1480;
        std::array<double,Samples> Crown{};
        for (auto& H:Crown) H=164.*G.Next()+117.*G.Next();
        Drapery(M,Samples,1,[&](double U,double V)
        {
            const double A=U*2.*Pi,R=9650.+1110.*I;
            const double H=680.+344.*I+155.*std::sin(7.*A)+116.*std::cos(17.*A+I)
                +78.*std::cos(79.*A)+Crown[int(std::lround(Samples*U))%Samples]-128.;
            return Point{R*std::cos(A),R*std::sin(A),-835.+(835.+H)*V};
        },[=](double,double V){return Shade(I ? Shale:Pine,.67+.39*V);});
    }
    // Два устоя и уходящие за них подъезды. Вдоль берега меняется урез воды.
    for (double S:{-1.,1.})
    {
        Stroke(M,{S*6800.,-359.,-408.},6400.,19000.,802.,Stone);
        Stroke(M,{S*6800.,-530.,-3.5},6400.,720.,7.,Tar);
        Stroke(M,{S*3650.,-359.,-410.},101.,1139.,812.,Cement);
        Stroke(M,{0.,S*8425.,-445.},7250.,2850.,716.,Stone);
        Drapery(M,103,6,[=](double U,double V)
        {
            const double X=S*7600.*(U-.5);
            const double Ridge=std::sin(.0061*X+S)+.43*std::cos(.0129*X-.84*S);
            return Point{X,S*(7015.-V*(680.+154.*Ridge+83.*std::sin(X*.0031))),
                -102.-620.*V+37.*std::sin(Pi*V)*Ridge};
        },[&](double,double V){return Shade(Pine,.48+.61*G.Next()+.26*V);});
        for (double X:{-1771.,1078.})
        {
            Tube(M,Iron,10.,12,0.,{{X,S*7073.,-87.},{X,S*7073.,571.}});
            Stroke(M,{X,S*7073.,571.},41.,44.,74.,X<0. ? Blue:Lamp);
        }
    }
    for (int I=0;I<41;++I)
    {
        const double A=(I+.15*G.Next())*2.*Pi/41.;
        if (std::abs(std::cos(A))>.21 && I%7!=2) Hamlet(M,A,G);
    }
}
}

inline Mesh Deck()
{
    Mesh M;
    Detail::Surface(M);
    Detail::Beams(M);
    for (double Y:{195.,-904.}) Detail::Railing(M,Y);
    for (double X:{-2760.,-360.,2040.}) Detail::Lantern(M,X);
    return M;
}

inline Mesh Bank()
{
    Mesh M;
    Detail::River(M);
    Detail::Horizon(M);
    return M;
}
}
