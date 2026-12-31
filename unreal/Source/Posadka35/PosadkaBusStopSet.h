// №54 «До звонка». Остановка у «Рубежа». Сантиметры UE, ось дороги +Y.
// Две оси, кузов и створки используют общую кинематику в игре и проверочном экспорте.
#pragma once
#include "PosadkaBusStopProps.h"
#include "PosadkaStranded.h"
#include "PosadkaContractSet.h"

namespace PosadkaBusStop::Set
{
using PosadkaStory::Handset::Mesh;
inline constexpr int Count=BusParts;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Vertex;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
namespace Coach=PosadkaStranded::Coach;
constexpr Finish Butter{0xe29a09,.33f,.06f},School{0xbb6a04,.41f,.05f},Brake{0xa40c04,.27f,.02f},
    Mask{0x0a0908,.6f,.02f},Lime{0xeccb15,.23f,.02f},Head{0x292926,.53f,.11f},
    Flag{0x103442,.38f,.16f},Teal{0x185960,.45f,.24f},Zinc{0x5c6361,.41f,.64f},
    Cold{0xc3e5fd,.27f,.11f},Asphalt{0x16171a,.89f,.009f},Kerb{0x595549,.8f,.01f},
    SeamSeal{0x181916,.88f,.01f},Tile{0x424238,.77f,.018f},Wet{0x1a201f,.19f,.013f};

// №15 строит неподвижные колёса и двери целыми блоками. Выбираем именно
// эти блоки по их исходной геометрии, не обрезая соседние арки или пороги.
inline bool Detach(const Mesh& Body,std::vector<Mesh::Index>& Keep,Mesh& Block,double Side)
{
    Coach::Rotate(Block,0,Side);
    const auto Same=[](const Vertex& A,const Vertex& B)
    {
        for (int I=0;I<3;++I) if (A.Position[I]!=B.Position[I]) return false;
        return true;
    };
    const auto& V=Body.Vertices;
    const auto& W=Block.Vertices;
    const auto First=std::search(V.begin(),V.end(),W.begin(),W.end(),Same);
    if (First==V.end()) return false;
    std::fill_n(Keep.begin()+(First-V.begin()),W.size(),0u);
    return true;
}

inline void Coat(Vertex& V)
{
    const unsigned C=(unsigned(V.Color[0])<<16)|(unsigned(V.Color[1])<<8)|V.Color[2];
    if (C!=Coach::Paint.RGB && C!=Coach::Lower.RGB && C!=Coach::Stripe.RGB && C!=0x0e252e) return;
    const Finish F=C==Coach::Stripe.RGB ? Mask:C==Coach::Paint.RGB ? Butter:School;
    V.Color[0]=std::uint8_t(F.RGB>>16);
    V.Color[1]=std::uint8_t(F.RGB>>8);
    V.Color[2]=std::uint8_t(F.RGB);
    V.UV[0]=-12.f-F.Rough;V.UV[1]=-12.f-F.Metal;
}

inline Mesh Axle()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        const auto K=M.Vertices.size();
        Coach::Wheel(M,0.);
        Coach::Rotate(M,K,S);
    }
    for (auto& V:M.Vertices) V.Position[2]-=float(Street::Hub);
    return M;
}

// Надпись на жёлтой панели и опознавательный знак на боковом окне.
inline void SchoolSigns(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    // Word читается при взгляде вдоль +X, снаружи правого борта.
    Shell(M,{-122.8,0.,127.6},Axis::Face,236.,20.8,1.4,1.1,Butter);
    Type(M,{-124.35,0.,127.6},U"ШКОЛЬНЫЙ АВТОБУС",12.6,Mask,false);
    Shell(M,{-123.11,106.,182.},Axis::Face,75.,26.,.91,1.5,Brake);
    Shell(M,{-123.93,106.,182.},Axis::Face,72.,23.2,.43,1.,Lime);
    Type(M,{-124.49,106.,182.},U"ДЕТИ",13.6,Mask,false);
    for (double S:{-1.,1.})
        Disk(M,{-124.26,106.+32.9*S,182.},1.14,.6,Zinc);
    Shell(M,{-123.11,212.,178.},Axis::Face,49.,34.,.91,1.4,Mask);
    Shell(M,{-123.93,212.,178.},Axis::Face,46.4,31.4,.43,.81,Ivory);
    Type(M,{-124.49,212.,178.},U"35",21.8,Mask,false);
    // Завальцовка рамки, крепёж и подложка между знаком и стеклом.
    for (double S:{-1.,1.})
    {
        const double Y=212.+S*21.48;
        for (double D:{-1.,1.})
        {
            const double Z=178.+D*13.9;
            Disk(M,{-124.32,Y,Z},.81,.22,Trim);
            Disk(M,{-124.48,Y,Z},.57,.17,Zinc);
            Stroke(M,{-124.67,Y,Z},.08,.74,.12,Mask);
        }
        Shell(M,{-124.37,212.,178.+S*15.18},Axis::Face,42.,.31,.15,.133,Steel,2);
    }
    const Pen Marks{M,{-124.42,212.,178.},false};
    for (int I=0;I<15;++I)
    {
        const double U=16.*std::sin(7.12*I),Z=13.+.94*std::sin(17.53*I);
        Marks.Line(.08+.016*(I%4),I%3 ? Paper:Zinc,{{U,Z},{U+.31,Z-.085},{U+1.4,Z+.11}});
    }
    // Верхняя подвижная форточка стоит на двух направляющих.
    for (double Y:{-212.,-106.,0.,106.,212.})
    {
        for (double S:{-1.,1.})
        {
            const double At=Y+S*47.6;
            Shell(M,{-123.01,At,199.},Axis::Face,.94,84.,.55,.34,Steel,2);
            for (double Z:{164.,212.,232.}) Disk(M,{-123.54,At,Z},.41,.19,Zinc,3);
        }
        Shell(M,{-123.77,Y,204.},Axis::Face,95.,.94,.34,.41,Trim);
        Shell(M,{-123.68,Y-5.8,225.6},Axis::Face,.75,31.,.42,.36,Steel);
        Shell(M,{-124.11,Y-5.8,212.1},Axis::Face,6.,2.2,1.12,.57,Mask);
        Shell(M,{-125.21,Y-5.8,212.7},Axis::Face,5.1,.57,.25,.26,Steel);
        for (double S:{-1.,1.}) Disk(M,{-123.83,Y+S*42.,205.1},.43,.27,Zinc,3);
    }
    Yaw(M,Begin,{},-90.);
    // Квадратный знак с каймой на заднем стекле. Две фигуры в движении.
    Shell(M,{-404.1,46.,183.},Axis::Face,43.,43.,.7,1.47,Brake);
    Shell(M,{-404.77,46.,183.},Axis::Face,36.4,36.4,.4,.8,Lime);
    for (int I=0;I<2;++I)
    {
        const double Y=I ? 39.1:52.6,Z=I ? 181.:183.;
        const double S=I ? .72:1.;
        Disk(M,{-405.12,Y-2.*S,Z+10.*S},2.6*S,.45,Mask);
        const Pen P{M,{-405.41,Y,Z},false};
        P.Line(4.*S,Mask,{{-1.36*S,6.*S},{1.5*S,-3.*S}});
        P.Line(2.03*S,Mask,{{-8.*S,5.*S},{-6.*S,1.*S},{-.54*S,4.*S},{6.*S,0.},{7.*S,-3.*S}});
        P.Line(2.6*S,Mask,{{-8.*S,-13.*S},{-4.*S,-5.*S},{1.*S,-2.*S},{4.*S,-9.*S},{9.*S,-14.*S}});
    }
}

inline Mesh Hull()
{
    auto M=PosadkaStranded::Bus();
    std::vector<Mesh::Index> Remap(M.Vertices.size(),1u);
    for (double Side:{-1.,1.}) for (double Offset:{-207.,207.})
    {
        Mesh Part;
        Coach::Wheel(Part,Offset);
        if (!Detach(M,Remap,Part,Side)) return {};
    }
    Mesh Doors;
    Coach::Doors(Doors,-320.);
    if (!Detach(M,Remap,Doors,1.)) return {};
    std::size_t Tail=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=M.Indices[I],B=M.Indices[I+1],C=M.Indices[I+2];
        if (Remap[A]!=Remap[B] || Remap[A]!=Remap[C]) return {};
        if (!Remap[A]) continue;
        M.Indices[Tail++]=A;M.Indices[Tail++]=B;M.Indices[Tail++]=C;
    }
    M.Indices.resize(Tail);
    Tail=0;
    for (std::size_t I=0;I<Remap.size();++I)
    {
        if (!Remap[I]) continue;
        Remap[I]=Mesh::Index(Tail);
        M.Vertices[Tail]=M.Vertices[I];
        Coat(M.Vertices[Tail++]);
    }
    M.Vertices.resize(Tail);
    for (auto& K:M.Indices) K=Remap[K];
    SchoolSigns(M);

    const auto Begin=M.Vertices.size();
    Coach::PanelAt(M,{120.44,-320.,139.},88.9,219.,3.8,2.8,Coach::Gasket);
    Coach::PanelAt(M,{124.06,-320.,139.},82.6,212.,.34,2.6,Felt);
    // Входной тамбур. Ниша под раздвижной форточкой, стекло перегородки,
    // две стойки с петлями и нескользкие ступени с жёлтой кромкой.
    Coach::PanelAt(M,{124.36,-320.,173.},65.,104.,.24,3.,Head);
    Coach::Glaze(M,{124.55,-320.,181.},58.,68.,.26,2.,Flag,3);
    Coach::PanelAt(M,{124.77,-327.,182.},3.,74.,.26,.63,Trim);
    Coach::PanelAt(M,{124.77,-320.,202.},61.,2.6,.26,.63,Zinc);
    Coach::PanelAt(M,{124.53,-320.,135.},56.,17.,.27,.63,Trim);
    for (double J:{-1.,1.})
    {
        const double At=-320.+J*21.;
        Coach::PanelAt(M,{124.67,At,146.},3.4,143.,.78,1.6,Butter,3);
        Coach::PanelAt(M,{124.41,-320.+J*33.,139.},2.2,149.,.73,.63,Steel);
        for (double H:{96.,137.,191.})
            Coach::PanelAt(M,{125.32,At,H},4.,4.1,.17,.61,Zinc);
        for (int K=0;K<4;++K)
            Coach::PanelAt(M,{124.36,-320.+J*(6.+3.*K),103.},1.72,26.,.4,.8,Head);
        Coach::PanelAt(M,{123.98,-320.+J*42.,139.},2.1,217.,1.12,.6,Trim);
        for (double Z:{53.,204.}) Coach::PanelAt(M,{124.49,-320.+J*42.,Z},2.56,9.,1.49,1.2,Zinc);
    }
    for (int I=0;I<3;++I)
    {
        const double Z=32.+21.*I;
        Coach::PanelAt(M,{124.39,-320.,Z+4.},74.,11.,.43,.8,Head);
        for (int J=0;J<4;++J)
            Coach::PanelAt(M,{124.79,-320.,Z+3.+1.57*J},73.,.52,.24,.25,Trim);
        Coach::PanelAt(M,{124.91,-320.,Z+1.15},72.,1.25,.38,.4,Lime);
    }
    Coach::Rotate(M,Begin,1.);
    // Блоки сигнальных фонарей и кронштейны над передним и задним стеклом.
    for (double S:{-1.,1.})
    {
        Shell(M,{320.*S,0.,275.},Axis::Top,101.,33.,5.,2.4,Mask);
        for (double J:{-1.,1.})
        {
            M.Part({320.*S,36.*J,279.},Axis::Top,0.,0.,7,{
                {0.,7.,0.,Mask},{2.,7.,0.,Head},{2.42,6.5,34.,Coach::Hot},
                {9.,6.1,14.,Coach::Hot},{10.8,4.1,67.,Butter},{11.2,1.6,84.,Butter}});
        }
    }
    return M;
}

inline Mesh Leaf(double Sign)
{
    Mesh M;
    const double Y=21.*Sign;
    // Местный X направлен наружу от дверей. Ось вращения проходит через петлю.
    Shell(M,{-.48,Y,139.},Axis::Back,41.,213.,2.13,.93,Mask);
    Coach::PanelAt(M,{1.49,Y,139.},39.1,211.,.81,1.86,Butter);
    for (int I=0;I<2;++I)
    {
        const double Z=I ? 188.:86.,H=I ? 101.:76.;
        Coach::PanelAt(M,{2.17,Y,Z},35.1,H,.83,3.9,Coach::Gasket,4);
        Coach::Glaze(M,{2.94,Y,Z},32.2,H-3.,.4,2.91,Coach::Pane,4);
        Shell(M,{-.45,Y,Z},Axis::Face,34.,H-1.,.7,3.,Coach::Pane,4);
    }
    Coach::PanelAt(M,{1.61,40.8*Sign,139.},1.54,211.,1.,.42,Coach::Gasket);
    Coach::PanelAt(M,{2.18,Y,132.},28.,2.3,.61,.59,Lime);
    for (double J:{-1.,1.})
    {
        Coach::PanelAt(M,{2.24,Y+J*18.,136.},.93,178.,.62,.43,School);
        for (double Z:{76.,132.,191.}) Coach::PanelAt(M,{2.78,Y+J*18.,Z},1.4,1.4,.49,.7,Steel);
    }
    for (double Z:{78.,170.})
    {
        Coach::PanelAt(M,{3.26,Y,Z},7.7,4.7,.91,1.,Mask);
        for (double D:{-2.7,2.7}) Coach::PanelAt(M,{4.12,Y+D,Z},.82,.82,.3,.41,Steel);
    }
    Coach::Chips(M,2.33,Y,38.,22.,3.,24,Sign>0. ? 5:7);
    Tube(M,Butter,.93,10,1.4,{{2.,Y,79.},{5.1,Y,79.},{5.1,Y,171.},{2.,Y,171.}});
    Coach::Rotate(M,0,1.);
    return M;
}

// Жёсткие элементы павильона. Отдельные трубы каркаса, стыки обшивки,
// метизы и кассеты рассеивателей служат фоном в крупных планах.
inline void Shelter(Mesh& M)
{
    Shell(M,{-154.,0.,125.},Axis::Back,411.,244.,5.,1.4,Flag);
    for (int I=-2;I<=2;++I)
    {
        const double Y=I*80.;
        Shell(M,{-149.2,Y,128.},Axis::Back,78.6,227.,1.2,.46,I%2 ? Flag:Teal,2);
        for (int J=-2;J<=2;++J)
            Shell(M,{-148.1,Y+J*14.,55.},Axis::Back,6.,72.,1.9,1.8,Flag,2,.64);
        for (double S:{-1.,1.}) for (double Z:{26.,173.,228.})
            Shell(M,{-148.1,Y+34.*S,Z},Axis::Back,1.7,1.7,.53,.85,Zinc,3);
    }
    for (double S:{-1.,1.})
    {
        const double Y=S*201.;
        for (double X:{-145.,49.})
        {
            Shell(M,{X,Y,0.},Axis::Top,17.,17.,1.4,1.32,Zinc);
            Shell(M,{X,Y,1.22},Axis::Top,8.1,8.1,246.,1.33,Teal);
            for (double D:{-6.,6.}) for (double B:{-6.,6.})
                Shell(M,{X+D,Y+B,1.4},Axis::Top,1.84,1.84,.91,.92,Trim,2);
            for (double Z:{15.,154.,225.})
                Shell(M,{X,Y,Z},Axis::Top,9.1,9.1,2.2,1.6,Zinc);
        }
        Tube(M,Teal,3.7,12,16.,{{-146.,Y,193.},{-123.,Y,245.},{20.,Y,245.},{50.,Y,202.}});
        Tube(M,Zinc,1.96,12,16.,{{-143.,Y,109.},{48.,Y,109.}});
    }
    Shell(M,{-29.,0.,244.},Axis::Top,452.,249.,8.4,2.1,Flag);
    for (int I=-11;I<=11;++I)
        Shell(M,{-29.,I*19.6,251.9},Axis::Top,4.3,247.,3.71,1.32,Zinc,2);
    for (double X:{-141.,-30.,53.})
        Shell(M,{X,0.,237.},Axis::Top,410.,7.4,7.11,1.,Teal);
    for (int I=0;I<2;++I)
    {
        const double X=I ? -100.:47.,Y=I ? 70.:0.;
        Shell(M,{X,Y,239.},Axis::Top,121.,18.,5.5,1.74,Zinc);
        Shell(M,{X,Y,236.1},Axis::Top,116.,13.,3.9,2.3,I ? Light:Cold);
        for (int J=-3;J<=3;++J) Shell(M,{X,Y+J*18.,235.7},Axis::Top,.66,14.,3.8,.23,Trim,2);
        Tube(M,Mask,.76,8,5.,{{X,Y-59.,241.},{X,Y-71.,241.},{-144.,Y-71.,241.},{-144.,Y-71.,228.}});
    }

    // Табличка остановки, короб расписания и пассажирские объявления.
    Shell(M,{-148.5,0.,205.},Axis::Back,224.,34.,3.3,2.6,Zinc);
    Shell(M,{-145.3,0.,205.},Axis::Back,220.4,30.7,.7,1.4,Flag);
    const auto Text=M.Vertices.size();
    Type(M,{},U"ХАРОВСК",17.6,Cold,false);
    Yaw(M,Text,{-144.48,0.,205.},180.);
    for (int I:{-1,1})
    {
        const double Y=I*137.;
        Shell(M,{-148.6,Y,145.},Axis::Back,62.,76.,3.,1.2,Trim);
        Shell(M,{-145.9,Y,145.},Axis::Back,58.3,72.,.7,.91,I>0 ? Paper:Ivory);
        const auto Label=M.Vertices.size();
        Type(M,{},I>0 ? U"АВТОБУС":U"РЕЙС 35",6.,Flag,false);
        Yaw(M,Label,{-145.08,Y,171.},180.);
        for (int J=0;J<10;++J)
        {
            const double Z=162.-5.*J;
            Stroke(M,{-145.13,Y,Z},.12,47.,.24,J%4 ? Trim:Teal);
            for (int K=0;K<4;++K)
                Stroke(M,{-145.10,Y-20.+K*12.,Z-1.51},.16,4.+(J+K+I+7)%6,1.1,K ? Trim:Brake);
        }
    }
    // Скамья. Продавленные в древесину головки, ссадины только на кромках.
    for (double Y:{-99.,0.,99.})
    {
        Tube(M,Teal,2.35,12,4.,{{-97.,Y,0.},{-97.,Y,39.},{-134.,Y,39.},{-134.,Y,0.}});
        Tube(M,Zinc,1.86,12,3.,{{-134.,Y,33.},{-134.,Y,82.}});
    }
    for (int I=0;I<4;++I)
    {
        const double X=-130.+I*11.9;
        Shell(M,{X,0.,41.},Axis::Top,233.,11.,4.2,1.4,Shade(Ash,.8+.09*I),3,.69);
        for (double Y:{-99.,0.,99.}) Shell(M,{X,Y,45.08},Axis::Top,1.53,1.53,.38,.765,Steel);
        for (int J=0;J<11;++J)
        {
            const double Y=102.*std::sin(1.71*J+.61*I);
            const Pen P{M,{X+4.*std::sin(1.3*J+I),Y,45.24},true};
            P.Line(.091,J%4 ? Grain:Scratch,{{-6.,0.},{-1.,.11},{4.+.42*J,.02}});
        }
    }
    for (double Z:{62.,75.})
        Shell(M,{-133.,0.,Z},Axis::Back,233.,11.,4.,1.3,Elm,3,.7);
}

inline void Road(Mesh& M)
{
    Noise G{1984u};
    Shell(M,{575.,950.,Street::RoadZ-9.},Axis::Top,5900.,806.,9.,2.,Asphalt,2);
    Shell(M,{-253.,950.,-28.1},Axis::Top,5900.,856.,26.,2.,SeamSeal,2);
    for (int I=-13;I<=27;++I)
    {
        const double Y=143.*I;
        Shell(M,{165.,Y,-24.},Axis::Top,142.2,20.,24.,1.9,Shade(Kerb,.8+.31*G.Next()),2,1.4);
        // Полоса у канта зашлифована, водосток чуть темнее.
        Stroke(M,{180.2,Y,-12.96},10.,142.8,.064,Shade(Wet,.66+.27*G.Next()));
        if (I%3==0) Stroke(M,{571.,Y,-12.94},12.,243.,.102,Sheet);
    }
    for (int I=-6;I<=6;++I) for (int J=0;J<6;++J)
    {
        const double X=128.-54.*J,Y=13.5+I*76.+(J%2 ? 38.:0.);
        Shell(M,{X,Y,-2.4},Axis::Top,75.53,53.6,2.4,.8,Shade(Tile,.84+.32*G.Next()),2,.53);
    }
    for (int J=0;J<6;++J)
    {
        const double X=128.-54.*J,Y=13.5+(J%2 ? 38.:0.);
        Stroke(M,{X,Y+1859.,-1.29},53.6,2729.,2.58,Tile);
        Stroke(M,{X,Y-1190.,-1.29},53.6,1391.,2.58,Tile);
    }
    // Полоса шин вдоль места посадки, пара мокрых участков у решёток.
    for (double S:{-1.,1.}) for (int I=0;I<14;++I)
    {
        const double Y=-625.+I*112.,X=400.+106.*S+6.*std::sin(.52*I);
        const Pen P{M,{X,Y,-12.88},true};
        P.Line(7.4+4.*G.Next(),Shade(Asphalt,.55+.32*G.Next()),{{-52.,0.},{0.,1.3},{48.,1.1}});
    }
    for (double Y:{-198.,403.})
    {
        Shell(M,{203.,Y,-13.8},Axis::Top,64.,33.,1.03,1.6,Trim,2);
        Stroke(M,{203.,Y,-12.76},27.,57.,.08,Mask);
        for (int J=-5;J<=5;++J) Stroke(M,{203.,Y+5.3*J,-12.61},30.,2.,.36,Head);
        for (int I=0;I<7;++I)
        {
            const double R=1.7+3.2*G.Next(),K=G.Next()-.5;
            Shell(M,{191.+6.*K,Y+46.+10.*I,-13.2},Axis::Top,14.,2.*R,.25+.01*I,R,Wet,3);
        }
    }
}

inline void StreetLight(Mesh& M,double X,double Y)
{
    const Point O{X,Y,0.};
    M.Part(O,Axis::Top,0.,0.,5,{
        {-12.,11.2,0.,Trim},{14.,11.2,0.,Head},{18.,8.3,31.,Zinc},
        {88.,8.3,0.,Zinc},{94.,6.1,31.,Trim},{477.,4.1,0.,Trim},{480.,3.7,26.,Trim}});
    Tube(M,Zinc,3.54,12,28.,{{X,Y,466.},{X,Y,521.},{X+142.,Y,521.}});
    Shell(M,{X+144.,Y,513.},Axis::Top,37.,69.,12.,5.,Trim,4,2.);
    Shell(M,{X+144.,Y,509.},Axis::Top,33.,64.,5.,5.,Cold);
    Tube(M,Trim,1.49,11,8.,{{X,Y,443.},{X+87.,Y,521.}});
    for (double Z:{198.,246.}) Shell(M,{X,Y,Z},Axis::Top,15.,15.,2.1,7.5,Trim);
    Shell(M,{X+4.6,Y,221.},Axis::Back,43.,62.,2.,3.,Flag);
    Shell(M,{X+6.4,Y,221.},Axis::Back,36.,55.,.75,1.,Cold);
    Shell(M,{X+6.91,Y,220.},Axis::Back,27.,17.,.41,2.,Head);
    for (int I=-1;I<=1;++I) Stroke(M,{X+7.36,Y+8.*I,222.},.19,6.5,6.,Cold);
    for (double D:{-1.,1.}) Shell(M,{X+7.,Y+D*8.,211.},Axis::Back,6.,6.,.88,3.,Mask);
}

// Планы через плечо захватывают обе стороны павильона. За оградой
// примыкающего двора видны окна над мастерской и старый кронштейн фонаря.
inline void Courtyard(Mesh& M)
{
    Noise G{5432};
    constexpr Finish Masonry{0x65311c,.92f,.02f},Moss{0x15241c,.47f,.19f},
        Sand{0x735f44,.97f,.01f},Warm{0xffc15c,.13f,0.f};
    Stroke(M,{-531.,0.,188.},145.,1960.,410.,Sand);
    for (double S:{-1.,1.})
    {
        const double Y=392.*S;
        Stroke(M,{-317.,Y,-1.},296.,535.,1.8,Kerb);
        Stroke(M,{-279.,Y,99.},11.,535.,205.,Moss);
        for (int I=-17;I<=17;++I)
        {
            const double U=Y+I*15.;
            Shell(M,{-275.,U,98.},Axis::Back,6.5,199.,3.42,.84,Shade(Teal,.42+.18*G.Next()),1,.62);
            Stroke(M,{-271.81,U-1.5,98.},.71,.8,198.,Head);
        }
        for (double Z:{21.,187.}) Stroke(M,{-271.,Y,Z},4.,533.,4.8,Trim);
        for (int I=-1;I<=1;++I)
        {
            const double U=(371.+I*217.+34.*S)*S;
            Stroke(M,{-272.,U,107.},37.,37.,218.,Kerb);
            for (int J=0;J<24;++J)
            {
                const auto Dye=Shade(Masonry,.61+.62*G.Next());
                const double Z=4.5+9.*J;
                if (J%2) Stroke(M,{-272.,U,Z},39.,39.,8.,Dye);
                else for (double D:{-1.,1.}) Stroke(M,{-272.,U+D*10.,Z},39.,19.,8.,Dye);
            }
            Shell(M,{-272.,U,216.},Axis::Top,47.,47.,6.2,1.74,Sand,2);
            if (I==0)
            {
                Tube(M,Wire,2.1,10,5.,{{-270.,U,221.},{-270.,U,247.},{-242.,U,247.},{-242.,U,228.}});
                Shell(M,{-242.,U,221.},Axis::Top,28.,28.,9.,14.,Trim,4);
                M.Part({-242.,U,208.},Axis::Top,0.,0.,5,{
                    {0.,3.,-71.,Warm},{2.,8.,-38.,Warm},{8.,10.,-19.,Warm},
                    {12.,10.,5.,Light},{14.,9.,14.,Gilt}});
            }
        }
        for (int J=0;J<3;++J)
        {
            const double U=Y+J*182.*S;
            Stroke(M,{-458.,U,267.},6.,138.,159.,Trim);
            Stroke(M,{-454.,U,269.},4.,127.,144.,J==1 ? Shade(Warm,.34):Flag);
            Stroke(M,{-450.,U,269.},5.,6.,145.,Kerb);
            Stroke(M,{-450.,U,302.},5.,134.,6.,Kerb);
            Stroke(M,{-450.,U,192.},19.,147.,4.,Steel);
        }
    }
}

inline void Facade(Mesh& M)
{
    // В дальнем плане вход «Рубежа», старые окна и кровельный свес.
    Shell(M,{1116.,970.,-18.},Axis::Top,5710.,314.,18.,1.2,Kerb);
    Shell(M,{1281.,522.,362.},Axis::Face,3910.,738.,150.,1.38,Shade(Head,1.41));
    for (double Z:{74.,363.,678.})
        Shell(M,{1132.,522.,Z},Axis::Face,3910.,16.,22.,1.85,Trim);
    for (int I=-7;I<=11;++I)
    {
        const double Y=184.*I;
        if (I!=0) Shell(M,{1131.,Y,196.},Axis::Face,22.,354.,17.,1.3,Kerb,2);
        for (double Z:{200.,523.})
        {
            const double B=Y+92.;
            Shell(M,{1132.,B,Z},Axis::Face,142.,213.,5.,1.,Trim,2);
            Shell(M,{1128.,B,Z},Axis::Face,132.,202.,4.,1.,(I+13)%4 ? Flag:Shade(Ivory,.47),2);
            Stroke(M,{1121.5,B,Z},7.,5.,206.,Zinc);
            Stroke(M,{1121.5,B,Z+54.},7.,136.,4.,Zinc);
            Stroke(M,{1119.,B,Z-105.},21.,147.,5.,Zinc);
        }
    }
    Shell(M,{1109.,0.,151.},Axis::Face,227.,291.,26.,2.,Head);
    for (double D:{-1.,1.})
    {
        Shell(M,{1085.,D*51.,139.},Axis::Face,99.,258.,6.,2.,Zinc);
        Shell(M,{1081.,D*51.,157.},Axis::Face,87.,208.,5.,2.,Flag);
        Tube(M,Brass,1.18,10,3.,{{1079.,12.*D,152.},{1066.,12.*D,152.},{1066.,12.*D,98.},{1079.,12.*D,98.}});
    }
    Shell(M,{1133.,0.,334.},Axis::Face,576.,59.,102.,3.,Flag);
    Type(M,{1030.7,0.,335.},U"БАНК  РУБЕЖ",34.,Light,false);
}
}

inline Mesh Piece(int Item)
{
    using namespace Street;
    Mesh M;
    switch (Item)
    {
    case Pavement:
        Detail::Road(M);Detail::Shelter(M);
        Detail::StreetLight(M,163.,-325.);Detail::StreetLight(M,163.,697.);
        Detail::Facade(M);Detail::Courtyard(M);return M;
    case Hull:return Detail::Hull();
    case BackAxle:case FrontAxle:return Detail::Axle();
    case BackLeaf:case FrontLeaf:return Detail::Leaf(Item==FrontLeaf ? 1.:-1.);
    default:return M;
    }
}
}
