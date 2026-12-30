// Выдача «У Кубены». Сантиметры UE, фасад смотрит в +Y.
// Один статический компонент MI_1, без отдельного материала для надписи.
#pragma once
#include "PosadkaFirstDeck.h"
#include "PosadkaCafeStreet.h"

namespace PosadkaCafe
{
namespace CounterDetail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;
using Id=Mesh::Index;

constexpr Finish Pine{0x382014,.63f,.01f},BottleGreen{0x092320,.46f,.07f},
    Flake{0x193932,.52f,.03f},Cream{0xd9b987,.29f,.08f},Zinc{0x565751,.39f,.75f},
    WarmWhite{0xffe8be,.27f,.01f},Paper{0xbdae90,.72f,0},Kraft{0x9e5c28,.79f,0},
    Flute{0x75441e,.82f,0},Cap{0x070606,.37f,0},Roast{0x291009,.17f,.04f};

// Шпон вдоль X. Потёртость у передней кромки и разорванный след
// мокрого дна запечены в поверхность. Под ключом нет смещённых декалей.
inline Finish Grain(double X,double Y)
{
    const double V=Y+.17*std::sin(X*.14+Y*.93)+.32*std::cos(.073*X+Y*.55);
    const double Fibre=.089*std::cos(2.2*V+.17*X)+.13*std::sin(3.43*V)
        +.052*std::cos(1.21*X+31.4*Y);
    const double Grip=std::max(0.,1.-std::abs(Y+15.6)*.33)*
        std::max(0.,1.-std::abs(X+8.)*.014);
    const double D=std::hypot(X-33.5,Y+29.)-2.98;
    const double Stain=std::exp(-13.*D*D)*std::clamp(.79+std::cos(X*.89+Y*1.32),.0,1.);
    const double K=1.+Fibre+.33*Grip-.64*Stain;
    return {unsigned(102*K)*65536u+unsigned(52*K)*256u+unsigned(22*K),
        float(.49+.07*Fibre-.14*Grip+.17*Stain),.01f};
}

// Одна замкнутая столешница со скруглением 6 мм и стальной окантовкой.
// Дополнительные поперечные сечения нужны только в месте следа от кофе.
inline void Worktop(Mesh& M)
{
    struct Row {double Y,Z,NY,NZ;};
    std::vector<Row> Profile;
    for (int J=0;J<4;++J)
    {
        const double Y=J==0 || J==3 ? -15.6:-53.4,Z=J<2 ? 102.4:99.6;
        for (int I=0;I<=4;++I)
        {
            const double A=Pi*(.5*J+.125*I);
            Profile.push_back({Y,Z,std::cos(A),std::sin(A)});
        }
        if (!J)
        {
            for (int I=1;I<=10;++I) Profile.push_back({Y-.84*I,Z,0.,1.});
            for (int I=1;I<=24;++I) Profile.push_back({-24.-.42*I,Z,0.,1.});
            for (int I=1;I<23;++I) Profile.push_back({-34.08-.84*I,Z,0.,1.});
        }
    }
    const Id Count=Id(Profile.size());
    Id Prev=0;
    const auto Slice=[&](double X,double Tilt)
    {
        const Id Start=Id(M.Vertices.size());
        const double C=std::cos(Tilt),S=std::sin(Tilt);
        for (const auto& [Y,Z,NY,NZ]:Profile)
        {
            const auto F=NZ>.99 ? Grain(X,Y):NZ>.35 ? Pine:Zinc;
            M.Add({X,Y+(.13+.47*C)*NY,Z+(.13+.47*C)*NZ},{S,C*NY,C*NZ},F);
        }
        if (X>-114.) for (Id I=0;I<Count;++I)
        {
            const Id J=(I+1)%Count;
            M.Indices.insert(M.Indices.end(),{Prev+I,Start+J,Prev+J,Prev+I,Start+I,Start+J});
        }
        if (std::abs(X)==114.)
        {
            const Id Centre=Id(M.Vertices.size());
            M.Add({X,-34.5,101.},{S,0.,0.},Zinc);
            for (Id I=0;I<Count;++I)
            {
                const Id A=Start+I,B=Start+(I+1)%Count;
                M.Indices.insert(M.Indices.end(),{Centre,X>0. ? B:A,X>0. ? A:B});
            }
        }
        Prev=Start;
    };
    for (int I=4;I>=0;--I)
        Slice(-113.53-.47*std::sin(I*Pi/8.),-I*Pi/8.);
    for (int I=1;I<=41;++I) Slice(-113.4+3.4*I,0.);
    for (int I=0;I<=24;++I) Slice(28.7+.4*I,0.);
    for (int I=0;I<=20;++I) Slice(41.+3.4*I,0.);
    for (int I=0;I<=4;++I)
        Slice(113.53+.47*std::sin(I*Pi/8.),I*Pi/8.);
}

// Бумажный стакан. Единый профиль от подогнутого дна через гофру
// и закатанный обод к посадочному поясу крышки и углублению сверху.
inline void Takeaway(Mesh& M)
{
    constexpr Point At{49.,-25.,103.};
    const auto Begin=M.Vertices.size();
    M.Part(At,Axis::Top,0,0,32,{
        {.12,2.49,-90,Paper},{.018,2.61,-114,Paper},{0.,2.69,-90,Paper},
        {.043,2.79,-30,Paper},{.17,2.81,-4,Paper},{1.90,3.014,-6,Paper},
        {1.95,3.18,-55,Kraft},{2.09,3.21,-6,Kraft},{2.28,3.23,-6,Flute},
        {8.27,3.95,-6,Flute},{8.46,3.97,-6,Kraft},{8.56,3.93,35,Kraft},
        {8.61,3.80,55,Kraft},{10.18,3.99,-6,Paper},{10.24,4.08,-36,Paper},
        {10.33,4.20,-15,Paper},{10.47,4.22,0,Paper},{10.51,4.34,-49,Cap},
        {10.58,4.40,-4,Cap},{10.94,4.38,8,Cap},{11.06,4.30,51,Cap},
        {11.09,4.07,70,Cap},{11.77,3.86,17,Cap},{11.91,3.72,65,Cap},
        {11.94,3.48,90,Cap},{11.88,3.35,138,Cap},{11.52,3.18,140,Cap},
        {11.47,2.98,90,Cap},{11.47,.52,90,Cap}});
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double Z=V.Position[2]-At.Z;
        if (Z<2.26 || Z>8.29) continue;
        const double X=V.Position[0]-At.X,Y=V.Position[1]-At.Y;
        const double A=std::atan2(Y,X),C=std::cos(A),S=std::sin(A);
        const double Wave=std::cos(32.*A),Slope=1.504*std::sin(32.*A)/std::hypot(X,Y);
        V.Position[0]+=float(.047*Wave*C);
        V.Position[1]+=float(.047*Wave*S);
        const auto N=Unit({C-S*Slope,S+C*Slope,-.12});
        V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
        V.Color[0]=std::uint8_t(126+17*Wave);
        V.Color[1]=std::uint8_t(69+9*Wave);
        V.Color[2]=std::uint8_t(32+4*Wave);
    }
    Shell(M,{49.,-25.,114.47},Axis::Top,1.45,1.45,.052,.725,Trim,7,.027);
    Shell(M,{49.,-25.,114.522},Axis::Top,.14,.14,.018,.07,Felt,4,.006);
    Shell(M,{49.,-21.42,114.94},Axis::Top,.18,1.10,.025,.09,Felt,5,.01);
}

// Ось крепежа и наружных панелей проходит от тыла к покупателю по +Y.
inline void Facing(Mesh& M,Point P,double Width,double Height,double Depth,double R,Finish F,int Steps=3)
{
    const auto Begin=M.Vertices.size();
    Shell(M,{},Axis::Back,Width,Height,Depth,R,F,Steps,.17);
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const auto [X,Y,Z]=V.Position;
        V.Position[0]=float(P.X-Y);
        V.Position[1]=float(P.Y+X);
        V.Position[2]=float(P.Z+Z);
        const float NX=V.Normal[0];
        V.Normal[0]=-V.Normal[1];
        V.Normal[1]=NX;
    }
}

inline void Base(Mesh& M)
{
    Worktop(M);
    Facing(M,{0,-54.,49.5},222.,98.98,25.,.86,BottleGreen);
    Facing(M,{0,-28.99,6.6},220.,13.16,5.2,.55,Trim);
    Facing(M,{0,-28.99,93.7},220.,10.52,6.5,.68,Flake);
    for (int I=-8;I<=8;++I)
    {
        const double X=I*12.87;
        const auto Colour=unsigned(19.+4.*std::cos(2.6*I)+2.*std::sin(.53*I));
        const Finish Paint{Colour*65536u+(Colour+23)*256u+Colour+20,.54f,.035f};
        Facing(M,{X,-28.99,50.81},12.69,75.,4.8,.48,Paint,3);
        Facing(M,{X,-24.18,50.81},1.03,74.65,.35,.515,Paint);
        for (double H:{17.5,83.5})
            Facing(M,{X+4.38,-24.18,H},.67,.67,.24,.335,Zinc);
    }
    for (double X:{-106.,-76.,-32.,32.,76.,106.})
    {
        Facing(M,{X,-22.48,93.7},1.86,1.86,.22,.93,Trim,5);
        Facing(M,{X,-22.25,93.7},1.18,1.18,.34,.59,Zinc,4);
        Facing(M,{X,-21.90,93.7},.74,.116,.02,.058,Ebony,2);
    }
}

// Гнутые буквы на металлическом коробе. Отдельные пробелы у стыков
// штрихов оставляют место под концевые наконечники трубок.
inline void Sign(Mesh& M)
{
    Facing(M,{0,-54,224.},228.,35.,7.,1.2,BottleGreen,4);
    Facing(M,{0,-46.98,224.},225.,32.6,1.98,.9,Zinc,4);
    Facing(M,{0,-44.98,224.},223.,30.5,1.75,.85,Flake,4);
    for (double X:{-107.,107.}) for (double Z:{213.,235.})
        Facing(M,{X,-43.21,Z},1.66,1.66,.44,.83,Zinc,5);
    const auto TubeAt=[&](double X,std::initializer_list<Point> Corners)
    {
        const auto Start=M.Vertices.size();
        Tube(M,Cream,1.05,16,4.5,Corners);
        for (auto I=Start;I<M.Vertices.size();++I)
        {
            auto& P=M.Vertices[I].Position;
            P[0]+=float(X);
            P[1]-=42.17f;
            P[2]+=224.f;
        }
    };
    // К У Б Е Н А. При взгляде из +Y ось X на экране идёт вправо.
    TubeAt(-55,{{-6,0,-9},{-6,0,9}});
    TubeAt(-55,{{6,0,9},{-4,0,0},{6,0,-9}});
    TubeAt(-33,{{7,0,9},{-2,0,-9},{-6,0,-9}});
    TubeAt(-33,{{-7,0,9},{-.6,0,-.5}});
    TubeAt(-11,{{6,0,9},{-6,0,9},{-6,0,-9},{1,0,-9},{6,0,-8.6},{6,0,-.8},{1,0,0},{-3.55,0,0}});
    TubeAt(11,{{6,0,9},{-6,0,9},{-6,0,-9},{6,0,-9}});
    TubeAt(11,{{-3.55,0,0},{4.7,0,0}});
    for (double X:{27.,39.}) TubeAt(X,{{0,0,-9},{0,0,9}});
    TubeAt(33,{{-3.55,0,0},{3.55,0,0}});
    TubeAt(55,{{-7,0,-9},{-2.4,0,9},{2.4,0,9},{7,0,-9}});
    TubeAt(55,{{-2.49,0,-3.4},{2.49,0,-3.4}});
    for (double X:{-86.,86.})
    {
        Facing(M,{X,-43.21,224.},28.,.72,.54,.36,Cream,4);
        Facing(M,{X,-43.21,221.},16.,.38,.39,.19,Cream,3);
    }
}

inline void Service(Mesh& M)
{
    // Внутренние откосы, шины роллет и профили проёма.
    for (double S:{-1.,1.})
    {
        Facing(M,{S*112.,-141.96,154.75},4.,103.42,87.95,.31,Pine);
        Facing(M,{S*106.,-53.99,154.75},15.9,103.43,3.66,.39,Flake);
        Facing(M,{S*100.5,-50.32,154.75},2.95,103.11,3.69,.30,Zinc);
        Facing(M,{S*110.,-50.32,154.75},3.1,103.11,2.,.3,BottleGreen);
        for (double Z:{112.,155.,197.})
            Facing(M,{S*100.5,-46.62,Z},.95,.95,.33,.475,Steel,4);
    }
    // Лампа над выдачей. Две скобы крепят защитный рассеиватель.
    Shell(M,{0.,-50.,205.88},Axis::Top,7.2,138.,.60,1.08,Trim,4);
    Shell(M,{0.,-50.,205.01},Axis::Top,5.6,129.,.86,1.33,WarmWhite,5,.34);
    for (double X:{-66.4,66.4})
        Shell(M,{X,-50.,205.11},Axis::Top,6.2,2.7,.76,.53,Zinc);
    // Тёмная ниша за окном. В ней две полки, банки и сиропы.
    Facing(M,{0.,-145.,120.75},228.,241.5,3.,.53,Foam);
    for (double Z:{116.,162.})
    {
        Shell(M,{0.,-131.,Z},Axis::Top,21.9,217.,3.1,.7,Pine);
        for (double X:{-87.,0.,87.})
            Facing(M,{X,-141.92,Z-5.01},3.45,9.98,17.,.42,Trim);
        for (int I=-6;I<=6;++I)
        {
            if (I==2 || I==-5 || (I==3 && Z<120.)) continue;
            const double X=15.*I+1.1*std::sin(I+Z);
            const double Y=-131.+2.*std::cos(1.7*I+Z);
            const double H=Z+3.10;
            if (I%3 && Z<120.)
            {
                const auto F=I%2 ? Roast:BottleGreen;
                M.Part({X,Y,H},Axis::Top,0.,0.,5,{
                    {0.,3.12,-90,F},{.29,3.66,-38,F},{1.1,3.73,0,F},
                    {4.,3.73,0,F},{12.,3.73,0,Kraft},{14.,3.73,0,F},
                    {17.6,2.12,30,F},{18.75,1.44,6,F},{22.,1.44,0,F},
                    {22.16,1.58,-16,Cap},{24.,1.58,0,Cap},{24.17,1.32,90,Cap}});
            }
            else
            {
                const auto F=I%2 ? Pine:Trim;
                M.Part({X,Y,H},Axis::Top,0.,0.,5,{
                    {0.,4.78,-90,F},{.36,5.04,0,F},{4.1,5.04,0,F},
                    {11.,5.04,0,I%2 ? Paper:Kraft},{13.7,5.04,0,F},
                    {13.87,5.22,-20,Zinc},{14.81,5.22,0,Zinc},{15.,4.99,90,Zinc}});
            }
        }
    }
}

inline void CashTray(Mesh& M)
{
    // Лоток для сдачи, трапециевидная стенка, монеты разного диаметра.
    M.Part({-73.,-30.,103.},Axis::Top,4.7,8.65,5,{
        {0.,1.15,-90,Bakelite},{.18,1.84,-49,Bakelite},{1.32,2.29,-8,Bakelite},
        {1.47,2.18,63,Lip},{1.46,1.94,119,Lip},{.55,1.59,151,Bakelite},
        {.37,1.28,90,Bakelite}});
    int I=0;
    for (Point P: {Point{-77.,-30.4,103.37},{-74.2,-31.,103.37},{-75.8,-27.4,103.37}})
    {
        const double R=I==1 ? 1.09:1.25;
        const auto F=I==1 ? Finish{0x9c661f,.35f,.78f}:Nickel;
        ++I;
        M.Part(P,Axis::Top,0,0,7,{
            {0.,R-.032,-90,F},{.039,R,0,F},{.16,R,0,F},{.184,R-.027,78,F},
            {.184,R-.074,93,F},{.166,R-.102,110,F}});
    }
    // Пачка салфеток в держателе и две карамельные палочки сахара.
    Shell(M,{79.,-35.,103.},Axis::Top,13.,19.,2.1,.94,Trim,5,.32);
    for (int J=0;J<6;++J)
    {
        const double DX=.10*std::sin(J*1.9),DY=.14*std::cos(J*.91);
        Shell(M,{79.+DX,-35.+DY,105.10+J*.17},Axis::Top,11.54,17.4,.166,.4,
            J%2 ? Paper:Cream,3,.043);
    }
    for (double X:{74.,78.})
    {
        Shell(M,{X,-35.,106.12},Axis::Top,10.6,2.13,.41,.42,Kraft,4,.16);
        for (double Y:{-39.51,-30.49})
            Shell(M,{X,Y,106.531},Axis::Top,.27,1.98,.036,.13,Paper,3,.018);
        Shell(M,{X,-35.,106.531},Axis::Top,1.72,1.72,.036,.86,Roast,5,.018);
    }
}
}

inline PosadkaStory::Handset::Mesh Counter()
{
    PosadkaStory::Handset::Mesh M;
    M.Vertices.reserve(34000);
    M.Indices.reserve(190000);
    CounterDetail::Base(M);
    CounterDetail::Sign(M);
    CounterDetail::Service(M);
    CounterDetail::Takeaway(M);
    CounterDetail::CashTray(M);
    return M;
}
}

namespace PosadkaCafe
{
inline PosadkaStory::Handset::Mesh Backdrop()
{
    auto M=Counter();
    // Помост под ногами и закрытые соседние секции торгового ряда.
    using namespace CounterDetail;
    Stroke(M,{0,37,-1.4},229,113,2.8,Flute);
    for (double D:{-1.,1.})
    {
        Stroke(M,{231*D,-72,126},233,31,258,BottleGreen);
        for (int I=0;I<28;++I)
        {
            const double Z=8.5*I+4.4;
            const unsigned Hue=unsigned(27.+3.*std::cos(I*4.1));
            const Finish Steel{Hue*65536u+(Hue+6)*256u+Hue+10,.45f,.58f};
            Stroke(M,{232*D,-55.5,Z},227,2.,8.36,Steel);
            Stroke(M,{232*D,-53.94,Z+3.4},227,1.1,.92,Zinc);
        }
        Stroke(M,{116*D,-48.4,119},4.,15.9,241,Flake);
        Stroke(M,{235*D,-50,248},241,20,15,Flake);
        for (int I=0;I<10;++I)
            Facing(M,{116*D,-40.43,12.+22*I},.76,.76,.32,.38,Zinc);
    }
    Stroke(M,{0,-50,248},228,20,12.5,Flake);
    const auto Lane=Street();
    const auto Base=static_cast<uint32_t>(M.Vertices.size());
    M.Vertices.insert(M.Vertices.end(),Lane.Vertices.begin(),Lane.Vertices.end());
    M.Indices.reserve(M.Indices.size()+Lane.Indices.size());
    for (auto I:Lane.Indices) M.Indices.push_back(Base+I);
    return M;
}
}
