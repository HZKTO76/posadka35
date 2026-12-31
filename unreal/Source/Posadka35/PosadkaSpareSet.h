// №45 «Сдача мелочью». Двор и ключи из №42 и №44. Локальные см UE.
// Верх надписей по +X, предметы ставятся нижней точкой на плоскость Z=0.
#pragma once
#include "PosadkaLetterSet.h"
#include "PosadkaLetterProps.h"
#include "PosadkaLatchSet.h"

namespace PosadkaSpare::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaDawn::Parcel::Bench::Print;
using PosadkaMothersYard::Set::Detail::Tone;
constexpr Finish Cobalt{0x072695,.36f,.012f}, Denim{0x04143e,.56f,.011f},
    Stock{0xd8cdaf,.87f,0.f}, Pigment{0x091632,.66f,.004f},
    Chalk{0xe9e6c9,.56f,.006f}, Maple{0x52361f,.64f,.008f},
    Scuff{0x825e3b,.79f,.011f}, Rust{0x542510,.75f,.21f},
    CoinFace{0x858574,.39f,.81f}, Milling{0xb4b39f,.24f,.89f},
    Dash{0x151719,.68f,.008f}, LipGrey{0x222527,.56f,.022f};
inline void Attach(Mesh& M,Mesh Object,Point P)
{
    const auto Offset=Mesh::Index(M.Vertices.size());
    for (auto V:Object.Vertices)
    {
        V.Position[0]+=float(P.X); V.Position[1]+=float(P.Y); V.Position[2]+=float(P.Z);
        M.Vertices.push_back(V);
    }
    for (auto I:Object.Indices) M.Indices.push_back(I+Offset);
}

inline void Screw(Mesh& M,Point P,double Radius,Axis A)
{
    M.Part(P,A,0.,0.,6,{{-.032,Radius,-60.,Steel},{.01,Radius,0.,Steel},
                        {.051,Radius*.81,67.,Nickel},{.06,Radius*.6,89.,Trim}});
    Pen Mark{M,Plus(P,A==Axis::Top ? Point{0.,0.,.064}:Point{-.064,0.,0.}),A==Axis::Top};
    const double R=.62*Radius;
    Mark.Line(.22*Radius,Felt,{{-R,-.34*R},{R,.34*R}});
    Mark.Line(.22*Radius,Felt,{{-.34*R,R},{.34*R,-R}});
}
}

inline Mesh Yard()
{
    using namespace Detail;
    namespace Y=PosadkaMothersYard::Set::Detail;
    namespace Props=PosadkaMothersYard::Props;
    Mesh M;
    Y::Ground(M); Y::House(M);
    Y::Wheel(M,0.,.19); Y::Wheel(M,18.49,.83);
    Y::Sheds(M);
    // У длинного стола калитка дальше по забору. Не тянем столбы и петли.
    const auto Start=M.Vertices.size();
    Y::Uprights(M);
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        if (V.Position[1]>138.5f)
        {
            constexpr float ScaleY=261.5f/361.5f;
            V.Position[1]=138.5f+(V.Position[1]-138.5f)*ScaleY;
            const auto N=Unit({V.Normal[0],V.Normal[1]/ScaleY,V.Normal[2]});
            V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
        }
        V.Position[1]+=100.f;
    }
    Attach(M,Props::Gate(),{36.,134.,0.});
    Attach(M,Props::Pin(),{36.,134.,108.4});
    for (double H:{32.,111.})
    {
        Stroke(M,{38.,128.,H},1.3,6.4,17.,Props::Hinge);
        for (double D:{-8.14,2.58})
            M.Part({36.,134.,H+D},Axis::Top,0.,0.,11,{{-.85,1.25,-66.,Steel},{-.69,1.5,0.,Props::Hinge},
                {.51,1.5,0.,Props::Hinge},{.71,1.23,50.,Steel}});
        Tube(M,Props::Hinge,.72,9,.6,{{38.,127.,H+2.58},{36.,131.,H+2.58},{36.,133.,H+2.58}});
    }
    return M;
}

inline Mesh Desk()
{
    using namespace Detail;
    Mesh M;
    Noise G{4531};
    for (double Y:{-86.,86.})
    {
        for (double X:{31.,70.})
        {
            Shell(M,{X,Y,0.},Axis::Top,5.8,5.8,1.56,.54,Rubber);
            Shell(M,{X,Y,1.53},Axis::Top,5.,5.,95.41,.48,Pine);
            Shell(M,{X,Y,1.51},Axis::Top,5.2,5.2,2.6,.51,Rust);
            Pen P{M,{X-2.52,Y,0.}};
            for (int I=0;I<26;++I)
            {
                const double U=3.6*G.Next()-1.8,Z=5.+G.Next()*78.;
                P.Line(.04+.15*G.Next(),I%4 ? Rust:Trim,{{U,Z},{U+.11,Z+.27},{U+.11,Z+.41+4.*G.Next()}});
            }
        }
        for (double Z:{19.,92.}) Shell(M,{50.5,Y,Z},Axis::Top,3.8,36.,4.94,.39,Pine);
    }
    for (double X:{31.,70.})
    {
        Shell(M,{X,0.,90.5},Axis::Top,168.,4.2,6.44,.48,Pine);
        for (double Y:{-82.,82.}) PosadkaLatch::Set::Metal::Bolt(M,{X-2.1,Y,93.},Axis::Face,Steel);
    }
    for (int I=0;I<5;++I)
    {
        const double X=30.9+9.8*I;
        Shell(M,{X,0.,96.94},Axis::Top,186.,9.77,3.1,.42,Tone(Maple,.83+.28*G.Next()),5,.16);
        Pen P{M,{X,0.,100.054},true};
        // В центральной полосе проходит ключ, в правом углу лежит тетрадь.
        for (int J=0;J<38;++J)
        {
            const double U=G.Next()*140.-70.,V=G.Next()*8.36-4.18,L=4.+G.Next()*16.;
            if ((X+V>34. && X+V<53.) || (U+L>57. && U-L<81. && X+V>39.)) continue;
            P.Line(.026+.079*G.Next(),J%5 ? Tone(Grain,.97+.73*G.Next()):Scuff,
                {{U-L,V},{U-.58*L,V+.13},{U+.24*L,V-.05},{U+L,V+.018}});
        }
        for (double Y:{-86.,86.})
        {
            Screw(M,{X,Y,100.04},.47,Axis::Top);
            for (int J=0;J<10;++J)
            {
                const double A=J*.637+G.Next()*.22,U=std::sin(A),V=std::cos(A);
                P.Line(.09+G.Next()*.09,J%3 ? Rust:Grain,{{Y+.46*U,.46*V},{Y+.7*U,.74*V},{Y+(1.+G.Next())*U,.82*V}});
            }
        }
    }
    for (int I=0;I<90;++I)
    {
        const double Y=G.Next()*179.-89.;
        Pen{M,{26.44,Y,100.057},true}.Line(.049+.15*G.Next(),Scuff,{{0.,0.},{.75,.042},{1.14+G.Next()*1.92,.026}});
    }
    // След от кружки из №42 у дальнего края доски.
    for (int J=0;J<72;++J)
    {
        const double A=J*Pi/36.,R=3.38+.15*G.Next();
        if (std::cos(A*3.7)+G.Next()>.91) continue;
        Pen{M,{70.,-53.,100.063},true}.Line(.04+.22*G.Next(),J%4 ? Grain:Elm,
            {{R*std::sin(A),R*std::cos(A)},{R*std::sin(A+.08),R*std::cos(A+.08)}});
    }
    Print(M,{25.984,-55.,98.42},U"БПАН 35",1.85,Paper,false);
    return M;
}

inline Mesh Ring()
{
    using namespace PosadkaLatch::Set::Metal;
    Mesh M;
    Coil(M);
    Key(M,0,-14.); Key(M,1,-93.); Key(M,2,164.);
    Tag(M);
    for (auto& V:M.Vertices) V.Position[2]-=.52f;
    return M;
}

inline Mesh Spare()
{
    using namespace Detail;
    // Та же синяя головка с двойкой и прежняя нарезка, добавлена бирка бокса.
    auto M=PosadkaMothersYard::Props::Second();
    for (auto& V:M.Vertices) V.Position[1]+=3.f;
    Shell(M,{0.,-6.02,0.},Axis::Top,4.98,2.61,.51,.55,Cobalt,6,.13);
    Plaque(M,{0.,-6.02,.504},4.61,2.17,.062,.33,Denim,4,Axis::Top);
    Plaque(M,{0.,-6.02,.566},4.19,1.76,.04,.23,Stock,4,Axis::Top);
    Print(M,{0.,-6.02,.618},U"БОКС",.956,Pigment,true,1);
    for (double Y:{-3.86,-1.9})
    {
        M.Part({0.,Y,.12},Axis::Top,0.,0.,8,{{0.,.34,-55.,Steel},{.91,.34,0.,Nickel},
            {.943,.279,81.,Nickel},{.943,.186,93.,Steel},{.917,.145,147.,Lip}});
    }
    Tube(M,Nickel,.094,10,.31,{{0.,-1.9,.61},{0.,-1.9,1.34},{0.,-3.86,1.34},{0.,-3.86,.61}});
    return M;
}

inline Mesh Coin()
{
    using namespace Detail;
    Mesh M;
    // Пятирублёвая заготовка Ø25 мм. Двенадцать рифлёных участков на гурте.
    M.Part({},Axis::Top,0.,0.,32,{{0.,1.219,-82.,CoinFace},{.028,1.248,-5.,Milling},
        {.153,1.248,0.,CoinFace},{.182,1.229,64.,Milling},{.182,1.177,90.,Milling},
        {.155,1.158,153.,CoinFace},{.148,1.14,96.,CoinFace}});
    for (int I=0;I<12;++I) for (int J=0;J<7;++J)
    {
        const auto K=M.Vertices.size();
        Stroke(M,{1.248,0.,.09},.013,.021,.118,Milling);
        Yaw(M,K,{},30.*I+2.87*J);
    }
    // Отчеканенная цифра с фаской на кромке, растительный завиток.
    const auto Five=[](double Z,double W)
    {
        Mesh Contour;
        Pen{Contour,{0.,0.,Z},true}.Line(W,Milling,{{.083,.784},{-.571,.784},{-.582,.222},{-.384,.293},
            {-.208,.305},{-.067,.267},{.034,.184},{.081,.052},{.072,-.098},{.006,-.221},
            {-.12,-.313},{-.26,-.342},{-.469,-.318},{-.626,-.22}});
        return Contour;
    };
    const auto Base=Five(.147,.215),Top=Five(.174,.178);
    const auto Bevel=[&](std::size_t I,std::size_t J)
    {
        const auto At=[](const Mesh& Part,std::size_t Id)
        {
            const auto [X,Y,Z]=Part.Vertices[Id].Position;
            return Point{X,Y,Z};
        };
        const auto A=At(Base,I),B=At(Base,J),C=At(Top,I),D=At(Top,J);
        const auto N=Unit(Cross(Minus(C,A),Minus(B,A)));
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(A,N,Steel); M.Add(B,N,Steel); M.Add(C,N,Milling); M.Add(D,N,Milling);
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K+2,K+1,K+3});
    };
    const auto Count=Top.Vertices.size();
    for (std::size_t I=2;I<Count;I+=2)
    {
        Bevel(I-2,I); Bevel(I+1,I-1);
    }
    Bevel(1,0); Bevel(Count-2,Count-1);
    Attach(M,Top,{});
    Print(M,{-.609,-.061,.161},U"РУБЛЕЙ",.244,Milling);
    const Pen P{M,{0.,0.,.163},true};
    P.Line(.058,Milling,{{.133,-.905},{.391,-.852},{.695,-.661},{.93,-.313},
        {1.,.036},{.963,.312},{.833,.548},{.634,.666},{.452,.621},{.39,.491},{.459,.371},{.585,.393}});
    P.Line(.104,Milling,{{.912,-.329},{.737,-.241},{.636,-.123},{.623,.053},{.734,.156}});
    P.Line(.06,Milling,{{.628,-.084},{.445,-.14},{.353,-.265}});
    return M;
}

inline Mesh Book()
{
    using namespace Detail;
    Mesh M;
    Shell(M,{},Axis::Top,21.,30.,.13,.32,Pine);
    for (int J=0;J<12;++J)
        Shell(M,{.024*std::cos(J*1.14),.05,.13+J*.0775},Axis::Top,
            20.34+.094*std::cos(3.8*J),29.36,.0775,.095,J%3 ? Stock:Paper,2,.019);
    Shell(M,{0.,0.,1.06},Axis::Top,21.,30.,.14,.32,Jade);
    Shell(M,{0.,-10.12,.002},Axis::Top,.808,29.63,1.247,.39,Pine,5,.21);
    for (int I=-22;I<=22;++I)
        Pen{M,{I*.63,-9.84,1.253},true}.Line(.038,Silk,{{-.06,-.23},{.006,-.111},{0.,.22}});
    // Свободное поле для запасного ключа в X=-4, Y=0.
    Plaque(M,{8.26,.42,1.2},16.71,9.96,.04,.21,Stock,4,Axis::Top);
    Print(M,{10.85,.42,1.252},U"БПАН",2.92,Pigment);
    Print(M,{7.3,.42,1.252},U"ДЕ УРНЫЙ",1.49,Pigment);
    // Ж отсутствует в шрифте накладных.
    const Pen Zh{M,{7.3,.42-1.5*.959*1.49,1.252},true};
    Zh.Line(.19,Pigment,{{0.,-.793},{0.,.793}});
    for (double S:{-1.,1.}) Zh.Line(.19,Pigment,{{.534*S,.772},{.072*S,0.},{.534*S,-.772}});
    Print(M,{4.67,.42,1.252},U"ХАРОВСК",1.06,Denim,true,1);
    const Pen P{M,{8.26,.42,1.253},true};
    P.Line(.056,Maroon,{{-8.,-4.64},{-8.,4.64},{8.,4.64},{8.,-4.64},{-8.,-4.64}});
    P.Line(.068,Pigment,{{-7.38,.53},{7.38,.53}});
    P.Line(.044,Pigment,{{-7.38,-2.54},{7.38,-2.54}});
    Noise G{441};
    for (int I=0;I<42;++I)
    {
        const double Y=G.Next()*18.-9.,X=-14.22+G.Next()*1.86;
        Pen{M,{X,Y,1.216},true}.Line(.042+.101*G.Next(),I%3 ? Pine:Seam,{{0.,0.},{.17,.13},{.27,.091+G.Next()}});
    }
    return M;
}

inline Mesh Recorder()
{
    using namespace Detail;
    Mesh M;
    Shell(M,{-.78,0.,0.},Axis::Top,5.94,12.24,1.17,.78,Dash,6,.32);
    Shell(M,{-.78,0.,1.16},Axis::Top,5.81,12.14,.17,.78,Felt);
    Shell(M,{-.78,0.,1.32},Axis::Top,5.94,12.24,.92,.78,LipGrey,6,.33);
    // Стереокапсюли в решётке, соосные с корпусом.
    for (double Y:{-1.34,1.34})
    {
        M.Part({4.96,Y,1.17},Axis::Back,0.,0.,9,{{0.,.82,-67.,Steel},{.42,.93,4.,Steel},
            {1.68,.93,0.,Felt},{1.93,.78,54.,Wire},{1.99,.57,85.,Foam}});
        for (int I=0;I<5;++I)
            M.Part({5.53+.249*I,Y,1.17},Axis::Back,0.,0.,9,
                   {{0.,.936,-59.,Steel},{.03,.964,0.,Trim},{.074,.937,57.,Steel}});
        for (int I=0;I<16;++I)
        {
            const double A=I*Pi/8.,Z=1.17+.931*std::sin(A),B=Y+.931*std::cos(A);
            Tube(M,Trim,.024,6,0.,{{5.39,B,Z},{6.62,B,Z}});
        }
    }
    Plaque(M,{2.33,0.,2.232},5.36,4.22,.093,.32,Ebony,4,Axis::Top);
    Plaque(M,{2.33,0.,2.324},4.91,3.83,.067,.26,Glass,4,Axis::Top);
    Pen{M,{3.32,0.,2.405},true}.Text(U"002 45",.62,Light);
    for (int J=0;J<2;++J) for (int I=0;I<15;++I)
        Stroke(M,{1.45+J*.479,I*.28-1.96,2.408},.264,.209,.02,
            I>10+J ? Dash:I<8 ? Jade:I<10 ? Amber:Scarlet);
    // Насечка на регуляторе и риска уровня записи.
    M.Part({-2.06,1.46,2.24},Axis::Top,0.,0.,10,{{0.,.971,-57.,Wire},{.181,.946,4.,Steel},
        {.214,.832,49.,Nickel},{.786,.832,0.,Rubber},{.844,.77,69.,Trim},{.85,.68,89.,Dash}});
    for (int I=0;I<32;++I)
    {
        const auto K=M.Vertices.size();
        Stroke(M,{.833,0.,.506},.053,.052,.471,LipGrey);
        if (I<13 || I>19) Stroke(M,{1.093,0.,.015},I%4 ? .136:.231,.046,.027,Chalk);
        Yaw(M,K,{-2.06,1.46,2.24},I*11.25);
    }
    Pen{M,{-2.06,1.46,3.103},true}.Line(.099,Amber,{{.12,.18},{.416,.58}});
    Shell(M,{-2.06,-1.37,2.24},Axis::Top,1.94,1.94,.178,.97,Ebony,8);
    Shell(M,{-2.06,-1.37,2.418},Axis::Top,1.58,1.58,.215,.79,Record,8,.092);
    // Латинская R, остальные две буквы совпадают по начертанию.
    const Pen P{M,{-3.94,-1.37,2.255},true};
    P.Text(U"РЕС",.627,Chalk);
    P.Line(.078,Chalk,{{-.627,.00},{-.374,-.324}});
    for (double Y:{-1.54,0.,1.54})
    {
        Shell(M,{-5.39,Y,2.24},Axis::Top,1.33,1.03,.21,.28,Bakelite);
        const Pen Mark{M,{-5.39,Y,2.465},true};
        if (Y==0.) Mark.Line(.106,Chalk,{{-.19,-.24},{-.19,.24},{.239,0.},{-.198,-.24}});
        else for (double U:{-.16,.16})
            Mark.Line(.087,Chalk,{{U,.234},{U+std::copysign(.213,Y),0.},{U,-.234}});
    }
    return M;
}

inline Mesh Glove()
{
    using namespace Detail;
    Mesh M;
    // Отдельная декорация пассажирской части Читырки. Центр крышки под ключом.
    Shell(M,{16.,0.,-12.8},Axis::Face,133.,22.,9.1,2.2,Dash,6,.78);
    Shell(M,{16.,0.,23.8},Axis::Face,133.,14.4,10.2,2.9,Dash,8,1.21);
    Shell(M,{22.,0.,31.62},Axis::Top,134.,39.,4.,2.5,LipGrey,6,.79);
    for (double S:{-1.,1.})
    {
        const double Y=S*45.;
        Shell(M,{16.,Y,7.48},Axis::Face,42.9,21.3,9.48,1.44,Dash,6,.67);
        Shell(M,{27.,S*22.51,7.46},Axis::Face,2.91,19.64,20.31,.82,LipGrey,5,.31);
        Shell(M,{7.17,S*21.72,7.47},Axis::Face,1.38,17.74,1.19,.5,Dash,4,.24);
        for (double Z:{1.35,14.17}) Screw(M,{5.976,S*21.72,Z},.362,Axis::Face);
    }
    // Внутри ниши загнутый задник, стопка документов и скоба защёлки.
    Shell(M,{27.,0.,7.4},Axis::Face,44.,17.8,1.4,1.17,Ebony,5,.47);
    Shell(M,{16.52,0.,-1.89},Axis::Top,44.,21.4,2.01,.91,Bakelite);
    Shell(M,{16.52,0.,15.64},Axis::Top,44.,21.4,1.58,.91,Bakelite);
    Tube(M,Steel,.201,10,.49,{{8.,-1.34,16.},{8.,-1.34,14.37},{8.,1.34,14.37},{8.,1.34,16.}});
    for (int J=0;J<6;++J)
    {
        const auto K=M.Vertices.size();
        Shell(M,{},Axis::Top,23.14,14.67,.17,.16,J%2 ? Stock:Paper,3,.045);
        Yaw(M,K,{16.42,-6.48,-.88+J*.17},3.4*std::sin(J*3.4));
    }
    Shell(M,{16.42,-6.48,.14},Axis::Top,21.,13.18,.56,.46,Denim);
    Print(M,{15.7,-6.48,.72},U"ЛАДА 2114",1.59,Silk);
    for (double Y:{-15.,2.})
        Pen{M,{16.,Y,.714},true}.Line(.061,Silk,{{0.,-4.63},{0.,1.28}});
    // Боковой дефлектор с ребром на каждой лопатке.
    Shell(M,{6.93,33.,11.74},Axis::Face,14.,10.22,1.38,1.21,LipGrey,5,.36);
    Plaque(M,{5.55,33.,11.74},12.81,9.16,.26,.86,Felt);
    for (int J=-3;J<=3;++J)
        Shell(M,{5.59,33.,11.74+J*1.18},Axis::Face,12.36,.44,1.05,.19,Dash,3,.12);
    Shell(M,{4.54,34.,11.74},Axis::Face,2.61,1.37,.58,.26,LipGrey);
    // Горизонтальная полка с петлями, бортиком и бархоткой.
    Shell(M,{0.,0.,-2.02},Axis::Top,42.2,17.2,1.79,1.29,Dash,6,.47);
    Shell(M,{0.,0.,-.23},Axis::Top,40.15,15.42,.23,1.08,Foam,6);
    for (double S:{-1.,1.})
    {
        Shell(M,{S*8.05,0.,-.29},Axis::Top,40.17,.92,.85,.39,LipGrey);
        Shell(M,{0.,S*20.46,-.29},Axis::Top,1.18,15.56,.85,.49,LipGrey);
        Tube(M,Trim,.54,13,0.,{{7.54,S*9.,-.84},{7.54,S*17.,-.84}});
        Tube(M,Dash,.366,12,.82,{{6.97,S*21.66,10.7},{2.,S*20.61,4.81},{-4.14,S*20.48,.03}});
        for (double X:{-5.8,5.8}) Screw(M,{X,S*20.49,.56},.314,Axis::Top);
    }
    Shell(M,{-8.59,0.,-.87},Axis::Face,9.42,1.52,.97,.57,Ebony);
    Shell(M,{-9.52,0.,-.69},Axis::Face,8.28,.97,.69,.46,LipGrey);
    for (int I=-8;I<=8;++I) Plaque(M,{-10.207,I*.42,-.69},.145,.69,.084,.067,Dash);
    Noise G{2114};
    for (int I=0;I<96;++I)
    {
        const double X=G.Next()*13.-6.5,Y=(I%2 ? 1.:-1.)*(10.+G.Next()*9.);
        Pen{M,{X,Y,.017},true}.Line(.028+.047*G.Next(),I%3 ? Dash:Trim,
                                     {{0.,0.},{.24,.04},{.31+G.Next()*.52,.096}});
    }
    return M;
}
}
