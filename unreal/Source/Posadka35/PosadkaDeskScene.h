// №91. Кабинет прокуратуры, решётка соседней камеры и общая труба.
// Геометрия в сантиметрах. Все реквизиты используют тот же MI_1, что и в №90.
#pragma once
#include "PosadkaDeskStage.h"
#include "PosadkaDeskCraft.h"
#include "PosadkaSuiteSet.h"

namespace PosadkaDesk
{
namespace Craft
{
constexpr Finish Upper{0x675b48,.89f,.01f},Wash{0x214445,.71f,.018f},
    Skirt{0x0d1d22,.56f,.16f},Varnish{0x432013,.36f,.015f},Wet{0x29180d,.26f,.006f},
    Green{0x0c5a3b,.18f,.24f},Pale{0xffc573,.19f,.014f},Red{0xad300e,.41f,.01f},
    Gasket{0x14171a,.69f,.031f},Enamel{0x485550,.46f,.09f},Ochre{0x813913,.76f,.23f},
    Carbon{0x101722,.86f,.02f},Bone{0xdfc898,.78f,.01f},MarkBlue{0x0e2b66,.71f,.014f},
    Cyan{0x73ced1,.19f,.017f},MarkGreen{0x39e298,.29f,.017f};

inline void Moulding(Mesh& M,Point Q,double D)
{
    for (double Z:{4.,101.,104.,263.})
    {
        Stroke(M,{Q.X,Q.Y,Z},D,3.4,Z<10. ? 8.:3.2,Z<10. ? Skirt:Varnish);
        Stroke(M,{Q.X,Q.Y,Z+.62},D,3.65,.51,Button);
    }
}
inline void Walls(Mesh& M,bool Neighbour)
{
    const double Wall=Neighbour ? 94.:82.,S=Neighbour ? 1.:-1.;
    const double Y=Wall+S*146.;
    Stroke(M,{45.,Y,-5.5},399.,299.,10.,Skirt);
    Stroke(M,{45.,Y,281.},399.,299.,7.,Upper);
    Noise Age{9123};
    for (int J=0;J<17;++J) for (int K=0;K<13;++K)
    {
        const auto F=Shade((J+K)%2 ? Wash:Upper,.51+.22*Age.Next());
        Shell(M,{-139.+23.5*J,Y+23.44*(K-6),-.84},Axis::Top,23.31,23.31,.84,.4,F,2,.19);
    }
    Stroke(M,{45.,Wall-S*3.,139.},397.,6.,278.,Upper);
    Stroke(M,{45.,Wall-S*.22,51.},397.,2.,102.,Wash);
    Moulding(M,{45.,Wall,0.},397.);
    for (int K=0;K<312;++K)
    {
        const double X=-143.+368.*Age.Next(),Z=6.+247.*Age.Next();
        const auto F=Shade(Z<102. ? Wash:Upper,.54+.81*Age.Next());
        Stroke(M,{X,Wall+S*(Z<102. ? .81:.038),Z},.36+3.*Age.Next(),.13,.21+Age.Next()*1.17,F);
    }
    Stroke(M,{45.,Wall+295.*S,139.},397.,8.,278.,Wash);
    Stroke(M,{235.,Y,139.},9.,300.,278.,Skirt);
    // Латунная решётка вентиляции и накладная проводка над панелью.
    const double X=Neighbour ? 132.:85.,B=Wall+3.*S;
    Stroke(M,{X,B,221.},62.,5.,49.,Skirt);
    for (int K=0;K<10;++K) Stroke(M,{X,B+3.*S,201.+4.2*K},57.,4.,2.4,Enamel);
    Tube(M,Gasket,.96,9,14.,{{-105.,B,262.},{X+54.,B,262.},{X+54.,B,187.},{224.,B,187.}});
    if (Neighbour)
    {
        Stroke(M,{-154.,Y,136.},9.,300.,278.,Wash);
        for (int K=0;K<18;++K)
        {
            const double T=111.+K*14.;
            Tube(M,Enamel,1.87,12,0.,{{189.,T,1.},{189.,T,277.}});
            Stroke(M,{205.,T,149.},2.,10.,159.,Shade(Skirt,.72+.76*Age.Next()));
        }
        for (double Z:{9.,74.,182.,269.}) Stroke(M,{188.,Y,Z},6.,295.,4.41,Gasket);
        for (double Z:{51.,152.})
        {
            Shell(M,{22.,327.,Z},Axis::Top,78.,188.,6.,2.,Enamel,5,.63);
            Shell(M,{22.,327.,Z+6.},Axis::Top,74.,183.,13.,6.,Upper,6,3.);
            Shell(M,{82.,327.,Z+17.},Axis::Top,51.,36.,11.,4.,Cotton,7,3.);
            for (double D:{-76.,118.}) Tube(M,Enamel,2.8,15,0.,{{D,294.,0.},{D,294.,179.}});
        }
        Plaque(M,{189.,201.,186.},52.,32.,3.14,2.,Skirt);
        Type(M,{185.63,201.,186.},U"03",17.,Cotton,false);
        return;
    }
    Stroke(M,{-187.,Y,137.},8.,300.,280.,Skirt);
    for (double T:{-59.,-151.}) Stroke(M,{-149.,T,112.},18.,7.,224.,Varnish);
    Stroke(M,{-153.,-184.,139.},8.,65.,278.,Wash);
    Stroke(M,{-153.,12.,139.},8.,145.,278.,Wash);
    Stroke(M,{-153.,-102.,250.},8.,113.,57.,Upper);
    Stroke(M,{-149.,-103.,222.},17.,103.,8.,Varnish);
    for (double Z:{27.,91.,163.})
    {
        Shell(M,{-93.,73.,Z},Axis::Top,17.,74.,3.,1.1,Varnish,4,.42);
        for (int K=0;K<10;++K)
        {
            const double H=31.+2.*Age.Next(),X0=-123.+6.69*K;
            Shell(M,{X0,72.,Z+2.92},Axis::Top,15.,6.47,H,.92,Shade(Skirt,1.+Age.Next()),3,.24);
            Stroke(M,{X0,64.31,Z+22.},4.81,.4,9.,Bone);
            Stroke(M,{X0,64.04,Z+23.},3.62,.15,1.,Red);
        }
    }
}
inline Mesh GlassBlocks()
{
    Mesh M;
    // Разноцветные секции из литого стекла и металлический переплёт.
    Noise G{9137};
    constexpr Finish Sea{0x174041,.22f,.04f},Honey{0x925021,.23f,.04f},Sky{0x275879,.22f,.04f};
    for (int K=0;K<10;++K) for (int J=0;J<8;++J)
    {
        const double Y=-181.+K*26.5,Z=46.+25.*J;
        const auto F=Shade((K*3+J)%5==0 ? Honey:(J+K)%3 ? Sea:Sky,.68+.73*G.Next());
        Shell(M,{229.,Y,Z},Axis::Face,25.72,24.12,4.52,2.54,F,5,1.04);
        for (int I=0;I<7;++I)
        {
            const double H=12.52+8.*G.Next();
            Stroke(M,{224.33,Y+I*3.32-10.,Z},.36,.76,H,Shade(F,1.22));
        }
    }
    for (int J=-1;J<10;++J)
        Stroke(M,{222.,-167.75+J*26.5,133.5},8.,1.12,201.,Skirt);
    for (int K=0;K<9;++K)
        Stroke(M,{222.,-61.75,33.5+25.*K},8.,264.,1.14,Skirt);
    Shell(M,{214.,-62.,29.},Axis::Top,267.,31.,5.,1.36,Enamel,4,.81);
    return M;
}
inline Mesh Plumbing()
{
    Mesh M;
    Tube(M,Enamel,3.5,36,0.,{{31.,37.,87.5},{31.,136.,87.5}});
    // Отводы под полом вне края столешницы и розетки по обе стороны стены.
    for (double Y:{64.,111.})
    {
        Tube(M,Enamel,3.5,28,0.,{{31.,Y,-2.},{31.,Y,87.}});
        Tube(M,Skirt,5.43,28,0.,{{31.,Y,0.},{31.,Y,3.}});
        for (double Z:{15.,29.,73.,79.}) Tube(M,SteelRim,4.43,28,0.,{{31.,Y,Z},{31.,Y,Z+1.41}});
        Tube(M,SteelRim,4.57,24,0.,{{31.,Y-5.,87.5},{31.,Y+5.,87.5}});
    }
    for (double Y:{37.,79.,94.,133.})
    {
        const bool Base=Y>40. && Y<127.;
        Tube(M,SteelRim,Base ? 8.3:4.47,Base ? 32:12,0.,{{31.,Y,87.5},{31.,Y+3.,87.5}});
        Tube(M,Ochre,4.18,22,0.,{{31.,Y+.61,87.5},{31.,Y+1.4,87.5}});
        if (Base)
            for (int K=0;K<6;++K)
            {
                const double X=31.+6.27*std::cos(K*Pi/3.),Z=87.5+6.27*std::sin(K*Pi/3.);
                Tube(M,Steel,.73,6,0.,{{X,Y-.52,Z},{X,Y+3.52,Z}});
            }
    }
    Noise R{9122};
    for (int K=0;K<121;++K)
    {
        const double A=2.*Pi*R.Next(),Y=39.+95.*R.Next();
        const double X=31.+3.47*std::cos(A),Z=87.5+3.47*std::sin(A);
        Stroke(M,{X,Y,Z},.137,.17+.61*R.Next(),.13,Shade(Ochre,.44+.61*R.Next()));
    }
    return M;
}

inline Mesh TableModel()
{
    Mesh M;
    for (double X:{29.,96.}) for (double Y:{-64.,45.})
    {
        Shell(M,{X,Y,0.},Axis::Top,10.,8.,3.7,1.3,Gasket,4,.47);
        Shell(M,{X,Y,3.49},Axis::Top,9.34,7.53,67.,1.06,Varnish,4,.49);
        Shell(M,{X,Y,11.},Axis::Top,9.54,7.76,1.37,.73,Button);
    }
    Shell(M,{62.5,-9.,Level-6.51},Axis::Top,128.,79.,5.89,2.1,Varnish,5,.71);
    Shell(M,{62.5,-9.,Level-.69},Axis::Top,128.21,79.21,.62,2.11,Wet,5,.27);
    Drapery(M,87,61,[](double U,double V){return Point{24.5+76.*V,-71.+124.*U,74.};},
        [](double U,double V)
    {
        const double A=U*337.+2.2*std::sin(V*13.+2.6*std::cos(21.*U))+1.02*std::cos(V*14.+1.44*U);
        auto F=Shade(Varnish,.72+.17*std::sin(A)+.052*std::cos(1.73*A)+.1*std::sin(97.*U));
        F.Rough=float(.41+.072*std::cos(A));
        return F;
    });
    for (double Z:{68.2,72.8}) Stroke(M,{62.5,-73.11,Z},74.,.24,.23,Button);
    Shell(M,{65.073,39.622,Level+.008},Axis::Top,10.,11.6,.091,1.67,Skirt,6,.032);
    return M;
}
inline Mesh DeskLight()
{
    Mesh M;
    M.Part({86.,41.,74.},Axis::Top,0.,0.,19,{{0.,11.,-86.,Skirt},{.51,11.3,-24.,Gasket},
        {1.14,11.,8.,Brass},{2.,10.6,38.,Button},{2.34,7.,78.,Green},{3.42,6.,28.,Green},
        {4.12,3.1,52.,Gilt},{5.1,2.7,17.,SteelRim},{6.,1.6,24.,Brass},{25.71,1.57,0.,Steel},
        {27.41,2.46,-19.,Button},{29.81,2.13,21.,Gilt},{30.41,1.31,44.,Button}});
    for (double S:{-1.,1.})
    {
        Tube(M,Button,.96,13,5.,{{86.,41.,99.},{86.+15.54*S,41.,102.},{86.+15.54*S,41.,114.}});
        Tube(M,Button,2.03,15,0.,{{86.+13.*S,41.,114.},{86.+17.*S,41.,114.}});
        Form(M,{86.+13.11*S,41.,115.41},1.13,7.91,6.33,Green,.54,.4);
    }
    // Эмалированная шторка с молочной внутренней стороной и завальцованными краями.
    for (int I=0;I<2;++I)
        Drapery(M,38,12,[=](double U,double V)
        {
            const double A=(I ? U:1.-U)*4.16-.51;
            return Point{73.+26.*V,41.+(8.71-.57*I)*std::cos(A),113.64+(7.96-.57*I)*std::sin(A)};
        },[=](double U,double){return I ? Pale:Shade(Green,.66+.72*U);});
    for (double Y:{33.7,48.52}) Tube(M,SteelRim,.61,11,0.,{{72.,Y,109.72},{100.,Y,109.72}});
    Tube(M,Pale,2.4,20,0.,{{75.,41.,113.},{97.,41.,113.}});
    Tube(M,Button,.12,8,0.,{{74.,38.,113.},{74.,38.,97.}});
    for (int K=0;K<15;++K) Form(M,{74.,38.,97.+.89*K},.3,.3,.39,Button,0.,0.,0.,9);
    Tube(M,Gasket,.45,9,4.,{{86.,49.,74.8},{86.,55.,74.8},{87.,57.,68.},{92.,59.,.47}});
    return M;
}
inline Mesh Dossiers()
{
    Mesh M;
    Noise R{918};
    for (int K=0;K<4;++K)
    {
        const auto J=M.Vertices.size();
        const double Z=1.3+R.Next();
        Shell(M,{0.,0.,0.},Axis::Top,22.,30.8,Z,.47,K%2 ? Carbon:Wash);
        Shell(M,{0.,0.,.18},Axis::Top,22.05,30.87,Z*.77,.34,Bone);
        Stroke(M,{0.,0.,Z+.02},12.3,15.,.09,Bone);
        Type(M,{3.31,0.,Z+.09},U"ДЕЛО",1.87,Carbon);
        Type(M,{-.28,0.,Z+.09},U"ХАРОВСК",.94,Carbon);
        Stroke(M,{-2.02,0.,Z+.11},.1,9.7,.037,Carbon);
        Yaw(M,J,{80.,-51.,74.04+2.35*K},174.+9.*R.Next());
    }
    Tube(M,Piping,.64,12,0.,{{40.,-46.,74.67},{54.,-41.,74.67}});
    Tube(M,Gilt,.69,12,0.,{{52.,-41.71,74.67},{54.,-41.,74.67}});
    Tube(M,Button,.14,8,.69,{{40.42,-45.88,74.93},{40.93,-45.67,75.58},{43.83,-44.63,75.58}});
    return M;
}
inline Mesh PageModel(bool Blue)
{
    Mesh M;
    if (Blue)
    {
        for (double R:{1.67,2.03}) for (int I=0;I<48;++I)
        {
            if (I==25 || I==29 || (I==34 && R<2.)) continue;
            const auto At=[&](int J){return Point{11.26+R*std::cos(Pi*J/24.),6.45+R*std::sin(Pi*J/24.),.117};};
            Tube(M,MarkBlue,.045,6,0.,{At(I),At(I+1)});
        }
        Type(M,{11.26,6.45,.128},U"091",.89,MarkBlue);
        Type(M,{-4.6,0.,.13},U"ОБЕ ФАМИЛИИ",1.09,MarkBlue);
        Type(M,{-6.29,0.,.13},U"ЗВОНОК  091",.87,MarkBlue);
        return M;
    }
    Shell(M,{},Axis::Top,21.,29.7,.083,.11,Bone,3,.019);
    Type(M,{11.63,-1.76,.107},U"ПРОТОКОЛ",1.18,Carbon);
    Type(M,{9.72,-1.76,.107},U"ХАРОВСК",.78,Carbon);
    for (double X:{8.31,-10.31}) Stroke(M,{X,0.,.108},.077,18.41,.034,Carbon);
    Type(M,{3.55,0.,.113},U"ЗАШИТА",1.87,Carbon);
    // Выносной штрих Щ ниже шрифтовой линии.
    Pen{M,{3.55,-.959*1.87*.5,.115},true}.Line(.244,Carbon,{{.62,-.87},{.83,-.87},{.83,-1.19}});
    Type(M,{-.1,0.,.114},U"УТЮГ",2.08,MarkBlue);
    Stroke(M,{-1.61,0.,.107},.113,16.27,.032,Carbon);
    Type(M,{-12.2,0.,.107},U"ЛИСТ  01",.77,Carbon);
    return M;
}
inline Mesh SignalScreen()
{
    Mesh M;
    Type(M,{1.84,0.,.438},U"ЧЕРЕМНЫХ",.81,Cyan);
    for (int I=-18;I<=18;++I)
    {
        const double W=.19+1.51*std::abs(std::sin(I*.51+.68)*std::cos(I*1.56+.34));
        Stroke(M,{.1,.28*I,.431},W,.113,.031,I%5 ? MarkGreen:Cyan);
    }
    Stroke(M,{-1.62,0.,.438},.081,10.,.014,Cyan);
    return M;
}
inline void GalleryDoor(Mesh& M)
{
    Shell(M,{0.,45.,109.},Axis::Back,89.6,217.4,6.82,1.47,Varnish,5,.59);
    for (double Z:{56.,159.})
    {
        Shell(M,{6.72,45.,Z},Axis::Back,74.,89.,2.2,1.56,Wet,4,.54);
        Shell(M,{8.84,45.,Z},Axis::Back,70.,85.,1.43,1.31,Varnish,4,.49);
    }
    Tube(M,Brass,3.68,17,0.,{{5.,79.,104.},{11.,79.,104.}});
    Tube(M,SteelRim,1.47,13,4.27,{{10.,79.,104.},{20.,79.,104.},{20.,65.,104.}});
    for (double Z:{21.,114.,198.}) Tube(M,Button,1.84,14,0.,{{2.,1.,Z},{2.,1.,Z+13.}});
}
}
inline PosadkaStory::Handset::Mesh Part(int I)
{
    namespace D=Craft;
    PosadkaStory::Handset::Mesh M;
    switch (I)
    {
    case Office:case Cell:D::Walls(M,I==Cell);break;
    case GlassWall:return D::GlassBlocks();
    case Heat:return D::Plumbing();
    case Seats:
    {
        const auto Chair=[&](D::Point P,double A)
        {
            const auto K=M.Vertices.size();
            PosadkaSuite::Set::Detail::Chair(M,0.);
            D::Yaw(M,K,P,A);
            if (P.Z>0.) for (auto J=K;J<M.Vertices.size();++J)
            {
                auto& Z=M.Vertices[J].Position[2];
                if (Z<10.f) Z-=float(P.Z);
            }
        };
        Chair({},0.);Chair({123.,0.,0.},180.);Chair({11.,174.,1.14},-90.);
        break;
    }
    case OakDesk:return D::TableModel();
    case Lantern:return D::DeskLight();
    case Files:return D::Dossiers();
    case Door:D::GalleryDoor(M);break;
    case Document:case Record:return D::PageModel(I==Record);
    case Phone:return PosadkaStory::Handset::Build();
    case Playback:return D::SignalScreen();
    case Meter:D::Form(M,{-1.62,0.,.474},.29,.29,.071,D::MarkGreen,0.,0.,0.,14);break;
    case Suit:return D::Suit();
    case Head:return D::FaceModel();
    case Lips:return D::JawModel();
    case Lids:return D::LidsModel();
    case Arm:case Stamp:return D::Sleeve(I==Stamp);
    }
    return M;
}
}
