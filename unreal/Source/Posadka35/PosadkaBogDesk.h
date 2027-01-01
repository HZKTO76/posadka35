// №93. Ночной гараж. Только подвижная система левого монитора вынесена
// в отдельную секцию, начало обеих сеток в координатах комнаты, см UE.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaBog
{
using PosadkaStory::Handset::Mesh;
namespace Hardware
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Axis;
using PosadkaStarlet::Room::Craft::Pen;
using PosadkaStarlet::Room::Craft::Plaque;
constexpr Finish Cabinet{0x111316,.63f,.015f},Baffle{0x1c2023,.46f,.03f},
    Cast{0x26292a,.39f,.45f},Surround{0x121212,.68f,.012f},
    Kraft{0xa84d17,.69f,.025f},Pulp{0xb55a1f,.72f,.02f},
    Glue{0x432210,.34f,.08f},Cap{0x171717,.62f,.03f},
    SilkDome{0x43474a,.4f,.22f},Bezel{0x1b2123,.39f,.16f},
    LCD{0x050d14,.24f,.01f},Pilot{0x60f7a9,.23f,.015f},
    Legend{0xb9b4a6,.66f,.01f},Key{0x242728,.55f,.013f};
constexpr int Sectors=128;

// Подвес, шейка с клеевым валиком и выпуклый пылезащитный колпачок.
// По внешнему радиусу край уходит под неподвижное прижимное кольцо.
inline void Woofer(Mesh& M,double Y)
{
    const auto Begin=M.Vertices.size();
    M.Part({8.,Y,104.},Axis::Face,0.,0.,Sectors/4,{
        {-4.46,10.8,-90.,Foam},{-.49,10.8,8.,Foam},{-.43,10.51,75.,Surround},
        {-.12,10.45,22.,Surround},{.29,10.34,23.,Surround},
        {.61,10.08,45.,Surround},{.75,9.81,74.,Surround},
        {.79,9.53,90.,Surround},{.74,9.29,111.,Surround},
        {.58,9.04,138.,Surround},{.26,8.87,159.,Surround},
        {-.12,8.76,150.,Surround},{-.23,8.57,103.,Surround},
        {-.26,8.42,104.,Glue},{-.34,8.19,112.,Kraft},
        // Три неглубоких кольцевых ребра прессованной бумажной массы.
        {-.50,7.84,114.,Kraft},{-.517,7.72,93.,Pulp},{-.57,7.6,128.,Pulp},
        {-.74,7.42,124.,Kraft},{-.86,7.19,111.,Kraft},
        {-.89,7.06,97.,Pulp},{-.95,6.94,128.,Pulp},{-1.12,6.76,124.,Kraft},
        {-1.24,6.53,111.,Kraft},{-1.27,6.4,97.,Pulp},{-1.33,6.28,128.,Pulp},
        {-1.5,6.1,124.,Kraft},
        {-2.15,5.06,124.,Kraft},{-3.07,3.83,127.,Kraft},
        {-3.15,3.67,92.,Glue},{-3.09,3.49,70.,Glue},
        {-3.1,3.37,75.,Cap},{-2.8,3.17,39.,Cap},
        {-2.49,2.86,52.,Cap},{-2.19,2.43,60.,Cap},
        {-1.91,1.87,69.,Cap},{-1.72,1.27,77.,Cap},
        {-1.61,.69,84.,Cap},{-1.57,.21,89.,Cap}});
    // Небольшая неоднородность волокна вдоль радиуса. Соседние грани
    // на стыке материалов получают одинаковый коэффициент яркости.
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        if (V.Color[0]<(Kraft.RGB>>16)) continue;
        const double U=V.Position[1]-Y,W=V.Position[2]-104.;
        const double A=std::atan2(W,U),K=1.+.034*std::sin(42.*A+U)+.024*std::sin(19.*A+W);
        for (int J=0;J<3;++J) V.Color[J]=std::uint8_t(K*V.Color[J]+.5);
    }
}

// Лицевая плита с настоящим отверстием. Последний скруглённый контур
// соединяется с круглой выборкой, центр которой ниже центра корпуса.
inline void Front(Mesh& M,double Y)
{
    constexpr auto N=Mesh::Index(Sectors+4);
    Shell(M,{13.1,Y,110.8},Axis::Face,27.6,40.2,5.1,1.9,Baffle,Sectors/4,.59);
    M.Indices.resize(M.Indices.size()-3*N);
    M.Vertices.pop_back();
    const auto Edge=Mesh::Index(M.Vertices.size())-N;
    for (unsigned I=0;I<N;++I)
    {
        const auto J=(I+1)%N;
        const auto Offset=[&](unsigned K)
        {
            const auto* P=M.Vertices[Edge+K].Position;
            return Point{0.,P[1]-Y,P[2]-104.};
        };
        const auto A=Offset(I),B=Offset(J);
        const int Count=int(std::ceil(std::hypot(B.Y-A.Y,B.Z-A.Z)/.51));
        for (int K=0;K<=Count;++K)
        {
            const auto P=Plus(A,Scale(Minus(B,A),double(K)/Count));
            const auto H=Mesh::Index(M.Vertices.size());
            M.Add(Plus({8.,Y,104.},P),{-1.,0.,0.},Baffle);
            M.Add(Plus({8.,Y,104.},Scale(Unit(P),11.21)),{-1.,0.,0.},Baffle);
            if (K) M.Indices.insert(M.Indices.end(),{H-2,H+1,H,H-2,H-1,H+1});
        }
    }
    const auto Start=M.Indices.size();
    M.Part({8.,Y,104.},Axis::Face,0.,0.,Sectors/4,{
        {-.16,12.15,1.,Ebony},{.14,12.15,5.,Ebony},{.24,12.03,65.,Cast},
        {.28,11.91,87.,Cast},{.28,11.04,90.,Cast},{.33,10.93,64.,Trim},
        {.34,10.78,89.,Cast},{.22,10.61,139.,Cast},{.09,10.57,177.,Ebony},
        {-.17,10.57,241.,Ebony},{-.21,10.9,218.,Foam},{-4.66,10.94,177.,Felt}});
    M.Indices.erase(M.Indices.begin()+Start,M.Indices.begin()+Start+3*Sectors);
}

inline void Speaker(Mesh& M,double Y)
{
    for (double X:{11.,37.}) for (double S:{-10.5,10.5})
        Tube(M,Rubber,1.31,18,0.,{{X,Y+S,90.},{X,Y+S,90.92}});
    Shell(M,{40.,Y,110.8},Axis::Face,27.58,40.19,26.71,1.87,Cabinet,9,.26);
    Shell(M,{13.31,Y,110.8},Axis::Face,27.24,39.85,.27,1.75,Foam,8);
    Front(M,Y);
    for (int I=0;I<8;++I)
    {
        const double A=2.*Pi*(I+.5)/8.;
        const auto P=Point{7.73,Y+11.49*std::cos(A),104.+11.49*std::sin(A)};
        Disk(M,P,.37,.062,Ebony);
        Disk(M,Minus(P,{.054,0.,0.}),.294,.085,Trim);
        Tube(M,Felt,.158,6,0.,{Minus(P,{.121,0.,0.}),Minus(P,{.155,0.,0.})});
    }
    M.Part({8.04,Y,122.3},Axis::Face,0.,0.,20,{
        {0.,5.67,-15.,Ebony},{.77,5.6,12.,Cast},{1.03,5.45,54.,Cast},
        {1.17,5.11,88.,Cast},{1.18,4.77,96.,Cast},{1.15,4.66,124.,Trim},
        {1.02,4.43,117.,Ebony},{.72,3.67,109.,Baffle},{.53,2.81,96.,Baffle},
        {.41,2.22,111.,Baffle},{.19,1.7,129.,Ebony},{.2,1.39,88.,Foam},
        {.59,1.14,49.,SilkDome},{.83,.87,57.,SilkDome},{1.,.48,76.,SilkDome},
        {1.05,.18,88.,SilkDome}});
    Disk(M,{8.,Y+10.,126.},.38,.08,Cast);
    Disk(M,{7.93,Y+10.,126.},.195,.1,Pilot);
    Pen{M,{7.986,Y-9.,125.}}.Text(U"М 35",.94,Legend,.16);
    if (Y>0.) Woofer(M,Y);
}

inline void Display(Mesh& M)
{
    Shell(M,{31.,0.,90.},Axis::Top,27.,17.,.89,3.2,Bezel,7,.23);
    Shell(M,{33.,0.,90.82},Axis::Top,6.,4.2,19.,1.36,Bakelite,7,.21);
    Shell(M,{34.,0.,115.},Axis::Face,28.,24.,4.,2.2,Cabinet,8,.9);
    Shell(M,{30.1,0.,114.44},Axis::Face,56.2,33.92,3.82,.64,Bezel,6,.32);
    Stroke(M,{26.15,0.,115.},.30,53.3,30.,LCD);
    for (double S:{-1.,1.})
        Shell(M,{26.32,S*27.37,115.},Axis::Face,1.42,30.06,1.,.16,Bezel,4,.093);
    for (double Z:{98.77,130.69})
        Shell(M,{26.32,0.,Z},Axis::Face,56.17,Z<100. ? 2.44:1.34,1.,.26,Bezel,4,.097);
    Pen{M,{25.301,0.,98.7}}.Text(U"ВЕКТОР",.68,Trim,.12);
    for (int I=0;I<5;++I) Disk(M,{25.33,18.+1.57*I,98.56},.37,.11,Lip);
    Disk(M,{25.33,26.19,98.55},.172,.12,Pilot);
}

inline void Keys(Mesh& M)
{
    Shell(M,{-4.,0.,90.},Axis::Top,36.,14.,1.02,.63,Bezel,5,.21);
    Plaque(M,{-4.,0.,91.},35.35,13.38,.18,.36,Ebony,4,Axis::Top);
    constexpr std::u32string_view Rows[]{U" ",U" ЯЧСМИТЬБЮ",U" ФЫВАПРОЛДЖЭ",U" ЙЦУКЕНГШЩЗХЪ",
                                         U"Ё1234567890",U" 1234567890"};
    for (int I=0;I<6;++I) for (int J=0;J<18;++J)
    {
        if ((!I && J>=4 && J<=8) || (J==14 && I<5) || (I==2 && J>=15) ||
            (I==1 && J>=15 && J!=16)) continue;
        const bool Long=!I && J==3;
        const double X=-9.18+I*1.92+(I==5 ? .82:0.),Y=-16.26+1.91*J+(Long ? 4.775:0.);
        M.Part({X,Y,91.13},Axis::Top,Long ? 5.39:.615,.615,2,{
            {0.,.284,2.,Lip},{.67,.19,9.,Key},{.78,.156,38.,Key},{.81,.072,82.,Key}});
        if (Long) continue;
        const Pen P{M,{X+.18,Y-.19,91.955},true};
        const auto Ch=Rows[I].substr(std::min<std::size_t>(J,Rows[I].size()),1);
        const auto Line=[&](std::initializer_list<std::array<double,2>> Path)
        {
            P.Line(.065,Legend,Path);
        };
        if (Ch==U"9")
        {
            Line({{-.14,-.21},{.04,-.21},{.14,-.11},{.14,.15},{.06,.22},
                  {-.07,.22},{-.14,.14},{-.14,.04},{-.06,-.02},{.14,-.02}});
        }
        else if (Ch==U"Щ")
        {
            Line({{-.14,.22},{-.14,-.19},{.2,-.19},{.2,-.31}});
            for (double U:{0.,.14}) Line({{U,-.19},{U,.22}});
        }
        else if (Ch==U"Ъ")
        {
            P.Text(U"Ь",.43,Legend);
            Line({{-.24,.2},{-.14,.2}});
        }
        else if (Ch==U"Э")
        {
            Line({{-.14,.14},{-.08,.22},{.07,.22},{.14,.11},
                  {.14,-.11},{.07,-.22},{-.08,-.22},{-.14,-.14}});
            Line({{0.,0.},{.14,0.}});
        }
        else if (!Ch.empty() && Ch!=U" ")
            PosadkaContract::Set::Detail::Type(M,P.Centre,Ch,.43,Legend);
        else if (J>=15 && I<2)
        {
            const double U=(J-16)*.24,V=J==16 ? (I ? .26:-.26):0.;
            Line({{-U,-V},{U,V}});
            Line({{.42*U+.61*V,.42*V-.61*U},{U,V},{.42*U-.61*V,.42*V+.61*U}});
        }
        else
        {
            Line({{-.24,.1},{.28,.1}});
            if (I!=4) Line({{-.24,-.12},{.14,-.12}});
        }
    }
    M.Part({-3.,28.,90.},Axis::Top,0.,2.46,10,{
        {0.,2.82,-74.,Rubber},{.27,3.18,-25.,Rubber},{1.,3.31,4.,Bakelite},
        {1.18,3.34,0.,Trim},{1.5,3.33,11.,Lip},{2.39,3.03,27.,Key},
        {3.11,2.31,58.,Key},{3.54,1.43,72.,Key},{3.78,.55,88.,Key}});
    Stroke(M,{-1.31,28.,93.783},3.38,.081,.038,Ebony);
    Tube(M,Rubber,.84,24,0.,{{-1.21,27.58,93.3},{-1.21,28.42,93.3}});
    for (int J=-3;J<=3;++J)
    {
        const double X=-1.21+.83*std::sin(.29*J),Z=93.3+.83*std::cos(.29*J);
        Tube(M,Cast,.038,6,0.,{{X,27.6,Z},{X,28.4,Z}});
    }
}

constexpr Finish China{0xc5bea2,.21f,.01f},SeaGreen{0x09545a,.32f,.02f},
    Rim{0xe0d7bc,.19f,.03f},Stain{0x825232,.65f,.005f},Leaf{0x3a1b0a,.95f,.003f},
    Paper{0xdebc72,.86f,.001f},Cord{0x121316,.56f,.015f},
    Hide{0x211c18,.54f,.005f},Thread{0x7d6150,.84f,.003f},
    Underlay{0x584634,.79f,.008f},Burgundy{0x6c160d,.48f,.45f};

inline void Tea(Mesh& M)
{
    // Внутренняя стенка и заварочный след видны через открытую горловину.
    M.Part({-5.,-35.,90.},Axis::Top,0.,0.,19,{
        {0.,2.69,-83.,China},{.14,2.89,-17.,China},{.34,2.94,-24.,China},
        {.44,3.34,-59.,SeaGreen},{.59,3.61,-43.,SeaGreen},{.9,3.78,-7.,SeaGreen},
        {7.73,4.1,-2.,SeaGreen},{7.86,4.11,0.,China},{8.07,4.12,0.,SeaGreen},
        {8.84,4.14,0.,China},{8.97,4.06,50.,Rim},{9.,3.94,87.,Rim},
        {8.94,3.81,135.,Rim},{8.84,3.78,177.,China},
        {3.61,3.49,178.,China},{3.54,3.48,177.,Stain},{1.37,3.35,175.,China},
        {1.04,3.23,144.,China},{.89,3.02,113.,Stain},{.8,2.67,91.,China}});
    Tube(M,SeaGreen,.619,19,1.87,{{-5.,-31.15,97.2},{-5.,-28.,97.41},
        {-5.,-27.61,95.13},{-5.,-28.44,92.9},{-5.,-31.43,92.05}});
    // Смятый пакет, мокрый шов и нить, перекинутая через край.
    Shell(M,{-5.,-35.,90.81},Axis::Top,3.14,3.68,.49,.43,Stain,4);
    Shell(M,{-5.,-35.,91.24},Axis::Top,2.51,2.96,.45,.45,Leaf,5,.17);
    Tube(M,China,.037,8,.26,{{-6.28,-35.,91.55},{-8.05,-35.45,92.21},
        {-8.61,-35.,98.58},{-8.76,-35.,99.07},{-9.16,-35.,99.03},
        {-9.27,-35.,98.56},{-9.22,-35.4,95.22}});
    Plaque(M,{-9.19,-35.4,94.17},2.07,2.46,.061,.14,Paper,3);
    Pen{M,{-9.264,-35.4,94.19}}.Star(.71,SeaGreen);
    Stroke(M,{-9.27,-35.4,95.16},.049,.44,.073,Trim);
}

inline void Headband(Mesh& M)
{
    // Эллиптическое сечение кожаной подушки. В середине дуга лежит на столе.
    constexpr unsigned N=20;
    for (unsigned J=0;J<=44;++J)
    {
        const double T=(double(J)/44.-.5)*Pi,C=std::cos(T),S=std::sin(T);
        const auto Start=Mesh::Index(M.Vertices.size());
        for (unsigned I=0;I<N;++I)
        {
            const double A=2.*Pi*I/N,U=std::cos(A),V=std::sin(A),R=9.58+.97*U;
            const auto P=Point{-14.-R*C,55.+R*S,93.82-2.19*C+1.63*V};
            const auto D=Unit({-C*U,S*U,.595*V});
            M.Add(P,D,I==9 || I==11 ? Underlay:I==0 ? Cord:Hide);
            if (!J) continue;
            const auto K=Start+I,L=Start+(I+1)%N;
            M.Indices.insert(M.Indices.end(),{K-N,K,L,L-N,K-N,L});
        }
    }
}

inline void Headset(Mesh& M)
{
    Headband(M);
    for (double S:{-1.,1.})
    {
        const double Y=55.+6.2*S;
        // Амбушюры вниз. Шов обивки, следы протёртого кожзама на кромке,
        // лакированная задняя чашка и поворотная скоба.
        M.Part({-6.,Y,90.},Axis::Top,0.,.81,12,{
            {0.,3.86,-86.,Hide},{.17,4.31,-43.,Hide},{.71,4.61,-16.,Hide},
            {.9,4.64,0.,Hide},{1.,4.71,-16.,Underlay},{1.14,4.7,8.,Hide},
            {1.75,4.56,22.,Hide},{2.2,4.21,54.,Hide},{2.39,4.05,17.,Foam},
            {2.47,4.56,-61.,Cast},{2.79,4.66,1.,Cast},{2.94,4.65,14.,Steel},
            {3.33,4.63,8.,Cabinet},{4.59,4.19,33.,Cabinet},{5.34,3.46,51.,Bakelite},
            {5.58,2.86,84.,Bakelite},{5.63,2.7,80.,Trim},{5.64,2.52,85.,Cabinet}});
        const Pen Badge{M,{-6.,Y,95.653},true};
        Badge.Text(U"35",1.37,Legend,.13);
        for (double K:{-1.,1.})
        {
            Tube(M,Trim,.224,11,1.7,{{-5.9,Y+K*4.48,93.29},{-6.,Y+K*5.09,94.1},
                {-10.83,Y+K*4.68,94.47},{-11.94,Y+K*.23,94.33}});
            Tube(M,Steel,.59,14,0.,{{-6.,Y+K*4.21,93.33},{-6.,Y+K*5.03,93.33}});
        }
        for (int J=0;J<16;++J)
        {
            const double A=.55+.073*J+.051*std::sin(43.*J+S);
            const double X=-6.-5.46*std::sin(A),B=Y+S*4.68*std::cos(A);
            Stroke(M,{X,B,90.98+.065*std::sin(J*13.)},.104,.13,.16,J%4 ? Underlay:Thread);
        }
        Tube(M,Steel,.46,16,0.,{{-11.73,Y,94.19},{-13.64,Y+S*3.1,93.81}});
        Shell(M,{-13.88,55.+S*9.58,92.1},Axis::Top,2.44,2.46,3.51,.77,Bakelite,4,.25);
        Plaque(M,{-13.88,55.+S*9.58,95.6},1.99,1.16,.15,.19,Cast,3,Axis::Top);
    }
}

inline void Interface(Mesh& M)
{
    Shell(M,{17.6,-28.5,92.2},Axis::Face,19.,4.4,12.5,.53,Burgundy,6,.15);
    Plaque(M,{5.19,-28.5,92.2},18.52,3.97,.23,.48,Cabinet,5);
    for (double Y:{-35.59,-32.42})
    {
        Disk(M,{5.,Y,92.2},1.32,.22,Trim,8);
        Disk(M,{4.79,Y,92.2},1.06,.08,Felt,8);
        for (int J=0;J<3;++J)
        {
            const double A=2.*Pi*J/3.;
            Disk(M,{4.73,Y+.48*std::sin(A),92.2+.48*std::cos(A)},.16,.07,Steel,3);
        }
    }
    for (double Y:{-29.75,-27.45,-23.99})
    {
        const double R=Y>-26. ? 1.36:.71;
        Disk(M,{5.,Y,92.2},R+.24,.155,Cast,8);
        Disk(M,{4.92,Y,92.2},R+.116,.24,Ebony,8);
        Disk(M,{4.71,Y,92.2},R,1.31,Bakelite,8);
        Disk(M,{3.42,Y,92.2},R-.18,.08,Trim,8);
        Stroke(M,{3.321,Y,92.2+.66*R},.043,.095,.54*R,Legend);
    }
    Disk(M,{5.,-20.77,92.11},.74,.28,Nickel,6);
    Disk(M,{4.75,-20.77,92.11},.58,2.19,Cast,6);
    Disk(M,{2.62,-20.77,92.11},.39,1.37,Surround,5);
    for (int I=0;I<5;++I) Disk(M,{5.,-26.12,91.42+I*.42},.12,.15,I<2 ? Pilot:Trim,3);
    Pen{M,{7.52,-34.,94.417},true}.Text(U"МОСТ 2",.91,Legend,.11);
}

inline void Cables(Mesh& M)
{
    // Разъём слева на наушниках, петля вдоль ближнего края клавиш.
    Tube(M,Cord,.43,12,0.,{{-6.,44.48,92.74},{-6.,42.11,92.38}});
    Tube(M,Cord,.181,10,3.7,{{-6.,42.24,92.4},{-6.6,40.,91.21},{-11.89,39.,90.19},
        {-12.89,29.,90.19},{-12.04,9.1,90.19},{-12.68,-7.27,90.19},
        {-11.71,-23.75,90.19},{-4.38,-20.01,90.19},{-.91,-20.77,92.11},{1.27,-20.77,92.11}});
    // Утопленная втулка для прохода проводов к системнику под столом.
    M.Part({42.,0.,90.},Axis::Top,0.,0.,9,{
        {0.,2.12,0.,Cast},{.45,2.12,3.,Cast},{.56,2.03,51.,Cast},
        {.6,1.73,91.,Cast},{.32,1.62,171.,Ebony},{.23,1.54,134.,Felt}});
    Tube(M,Cord,.21,10,4.,{{2.8,28.,91.22},{8.11,27.,90.22},{13.,34.,90.22},
        {37.31,32.,90.22},{45.,28.,90.22},{45.8,2.,90.22},{42.3,.94,91.72},{42.,.62,90.32}});
    Tube(M,Cord,.184,10,5.,{{2.9,5.,90.58},{8.,5.12,90.19},{12.,-6.,90.19},
        {18.,-16.,90.19},{37.,-18.,90.19},{42.85,-14.,90.19},{42.23,-1.32,91.31},{41.77,-.59,90.29}});
    for (double S:{-1.,1.})
    {
        const double Y=S*56.;
        Tube(M,Cord,.96,14,0.,{{39.82,Y,102.},{43.58,Y,102.}});
        Tube(M,Cord,.29,10,5.,{{43.45,Y,102.},{46.,Y,101.6},{46.55,Y,90.31},
            {46.,38.*S,90.31},{S<0. ? 43.21:46.95,-30.+S*4.,90.31},{17.42,-30.+S*4.,91.83}});
    }
}

} // namespace Hardware

inline Mesh Cone()
{
    Mesh M;
    Hardware::Woofer(M,-56.);
    return M;
}

// Общая обстановка во всех трёх эпилогах. В сцене грузим её один раз.
inline void Monitors(Mesh& M)
{
    Hardware::Speaker(M,-56.);
    Hardware::Speaker(M,56.);
    Hardware::Display(M);
    Hardware::Tea(M);
    Hardware::Headset(M);
}

inline Mesh Desk(bool Complete=true)
{
    Mesh M;
    if (Complete) Monitors(M);
    Hardware::Keys(M);
    Hardware::Interface(M);
    Hardware::Cables(M);
    return M;
}
}
