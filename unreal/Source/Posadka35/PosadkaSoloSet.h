// №63 «Сольный выход». Зал ДК из №41, выездной комплект звука из №48.
// Печатные слои, оправа телефона, ткань и крепёж в сетке MI_1.
#pragma once
#include "PosadkaSoloProps.h"
#include "PosadkaOpenAirSet.h"
#include "PosadkaContractSet.h"

namespace PosadkaSolo::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaContract::Set::Detail::Type;
namespace Club=PosadkaDuet::Set::Detail;
namespace Air=PosadkaOpenAir::Set::Detail;
constexpr Finish Warm{0xffcc71,.26f,.07f},Frost{0x9bfcf5,.29f,.013f},Indigo{0x061321,.37f,.09f},
    Red{0xd72108,.41f,.037f},Pearl{0xede1c5,.68f,.005f},Petrol{0x054747,.53f,.01f},
    Charcoal{0x111118,.94f,.003f},Denim{0x162639,.88f,.002f},Skin{0x995138,.54f,.008f};

inline Mesh Auditorium()
{
    Mesh M;
    Club::Box(M,false);
    Club::Exit(M,false);
    Club::Audience(M);
    Club::Theatre(M);
    Club::Boards(M);
    Yaw(M,0,{},180.);
    return M;
}

inline Mesh Show()
{
    Mesh M;
    // Эмалевое табло висит перед бархатом. Патроны с ободками
    // закрывают головки винтов. Буквы отстоят от фона на проставках.
    for (double S:{-1.,1.})
    {
        Tube(M,Steel,.75,8,0.,{{204.,S*118.,226.},{204.,S*118.,536.}});
        Tube(M,Nickel,1.64,10,0.,{{204.,S*118.,339.},{204.,S*118.,357.}});
    }
    Shell(M,{210.,0.,256.},Axis::Face,311.,109.,9.3,17.1,Brass,9,1.27);
    Plaque(M,{200.7,0.,256.},309.,106.,2.17,16.1,Indigo,9);
    Plaque(M,{198.53,0.,256.},288.,86.,1.14,12.1,Gilt,9);
    Plaque(M,{197.39,0.,256.},284.,82.,1.11,11.2,Petrol,9);
    for (int J=0;J<3;++J)
    {
        const auto F=J==2 ? Pearl:J==1 ? Gilt:Indigo;
        Type(M,{196.21-J*.64,0.,266.+J*1.38},U"ЦАРЁВ",37.,F,false);
        Type(M,{196.2-J*.41,0.,230.+J*.54},U"ХАРОВСК",15.,F,false);
    }
    for (double S:{-1.,1.})
    {
        const Pen Draw{M,{196.1,111.*S,261.}};
        Draw.Star(19.1,Gilt);
        Pen{M,{195.51,111.*S,261.}}.Star(15.94,Red);
        Pen{M,{195.9,0.,230.}}.Line(1.44,Gilt,{{68.*S,0.},{116.*S,0.}});
        const auto Socket=[&](double Y,double Z,bool Burnt)
        {
            M.Part({198.55,Y,Z},Axis::Face,0.,0.,6,
                {{0.,2.9,-67.,Trim},{.41,3.,0.,Gilt},{1.3,2.3,45.,Brass},
                 {2.7,2.44,-9.,Burnt ? Grain:Warm},{3.57,2.02,28.,Burnt ? Grain:Light},
                 {4.1,1.26,67.,Burnt ? Grain:Pearl}});
        };
        for (int J=-10;J<=10;++J) Socket(J*13.,256.+47.5*S,J==-6 && S<0.);
        for (int J=-3;J<=3;++J) Socket(149.5*S,256.+12.*J,false);
    }
    Yaw(M,0,{},180.);
    Air::Lighting(M);
    Air::Backline(M);
    for (double S:{-1.,1.})
    {
        // Подвесы обеих штанг к колосникам ДК.
        for (double X:{-145.,145.})
            Tube(M,Wire,1.81,9,0.,{{X,296.*S,357.},{X,296.*S,534.}});
        // Уложенные края кабелей у рампы прихвачены матовой лентой.
        for (double Y:{179.,196.,213.})
            Shell(M,{127.+.033*(Y-163.),Y*S,1.29},Axis::Top,3.18,8.7,.19,.24,Charcoal,3,.08);
    }
    return M;
}

// На штатной полке стойки закреплена расширительная площадка. Слева
// за пружиной корешок №62, справа клавиша подтверждения на экране.
inline Mesh Mount()
{
    Mesh M;
    Shell(M,{4.,4.,-2.2},Axis::Top,11.,10.,1.8,1.27,Wire,5,.32);
    Shell(M,{1.8,0.,-.41},Axis::Top,22.,13.7,.41,1.6,Panel,7,.12);
    for (double S:{-1.,1.})
    {
        Tube(M,Nickel,.21,8,.58,{{.11,8.*S,-.22},{.11,8.93*S,-.22},
             {.11,8.93*S,1.31},{.11,8.1*S,1.31}});
        Shell(M,{.11,S*8.29,1.04},Axis::Top,1.31,2.4,.49,.47,Rubber,5,.12);
        Tube(M,Steel,.085,8,.62,{{7.85,7.54*S,-.19},{8.85,7.54*S,-.19},{8.85,7.54*S,.52},
            {7.77,7.54*S,.52},{6.81,7.54*S,.161}});
    }
    Shell(M,{},Axis::Top,16.88,8.86,.79,1.31,Nickel,9,.22);
    Plaque(M,{0.,0.,.79},16.72,8.75,.19,1.22,Glass,8,Axis::Top);
    Plaque(M,{0.,0.,.98},15.78,8.21,.036,1.08,Indigo,8,Axis::Top);
    for (int J=0;J<7;++J)
        Plaque(M,{(J-3)*.4,-8.14,.979},.19,.19,.016,.095,Wire,5,Axis::Top);
    return M;
}
inline Mesh Message(int Item)
{
    Mesh M;
    const Pen Draw{M,{0.,0.,1.034},true};
    const auto Accent=Item==Refund || Item==Ring ? Frost:Warm;
    Type(M,{2.81,0.,1.036},Item==Ring ? U"ВИКТОРИЯ":U"КАССА   ДК",1.08,Accent);
    Draw.Line(.062,Petrol,{{-7.22,1.85},{7.22,1.85}});
    if (Item==Ring)
    {
        for (int J=-19;J<=19;++J)
        {
            const double H=.08+1.32*std::abs(std::cos(.4*J)*std::cos(.73*J));
            Draw.Line(.19,Frost,{{.347*J,-.03-H},{.347*J,-.03+H}});
        }
        Type(M,{-2.68,0.,1.036},U"ЗАПИСЬ",1.07,Pearl);
    }
    else
    {
        Type(M,{.21,0.,1.036},Item==Paid ? U"100 000":Item==Free ? U"БЕСПЛАТНО":
            Item==Refund ? U"ВОЗВРАТ":U"БИЛЕТЫ",1.57,Pearl);
        Type(M,{-2.44,-1.34,1.036},U"17 МАЯ",1.,Accent);
        Draw.Line(.16,Frost,{{4.06,-2.44},{4.82,-3.01},{6.13,-1.58}});
    }
    return M;
}
inline Mesh Stub()
{
    Mesh M;
    Shell(M,{49.36,-101.,111.},Axis::Top,16.,3.57,.084,.16,Pearl,4,.024);
    Type(M,{49.36,-102.,111.091},U"17 МАЯ   01",1.18,Indigo);
    Type(M,{49.36,-94.84,111.091},U"ДК",.83,Red);
    for (int J=-2;J<=2;++J) Stroke(M,{49.36+.62*J,-96.11,111.089},.36,.08,.01,Grain);
    return M;
}
inline Mesh LiveRing()
{
    Mesh M;
    M.Part({},Axis::Back,0.,0.,9,{{-3.92,1.74,-47.,Petrol},{-3.78,1.81,-9.,Frost},
        {-3.12,1.81,1.,Frost},{-2.97,1.74,45.,Petrol}});
    Air::Align(M,0,{},{31.,73.,154.},Unit({-15.,-15.,5.}));
    return M;
}

// Партер виден только сзади. Зрители стоят перед первым рядом,
// каждый в своём капюшоне. Ленточная окантовка идёт вдоль шва,
// шаг складок меняется между поясом и лопатками.
inline Finish Coat(double S){return S>0. ? Denim:Club::Bordeaux;}
inline Mesh Fans()
{
    Mesh M;
    for (double S:{-1.,1.}) for (int I=0;I<2;++I)
    {
        const double Y=S*(103.+I*56.),X=I ? 281.:288.,Z=59.+I*S*4.;
        const Finish Cloth=I ? (S<0. ? Charcoal:Petrol):Coat(S);
        for (double Side:{-1.,1.})
        {
            const double D=Y+10.*Side;
            Shell(M,{X-4.,D,-78.},Axis::Top,10.7,28.,3.1,5.25,Rubber,6,.94);
            Shell(M,{X-4.,D,-75.2},Axis::Top,10.2,26.7,6.1,5.,Wire,7,2.);
            M.Part({X,D,-72.},Axis::Top,0.,0.,6,
                {{0.,5.47,-63.,Denim},{4.,6.3,-6.,Denim},{5.,7.,-35.,Denim},
                 {9.,6.4,12.,Denim},{39.,7.84,-4.,Denim},{44.,7.55,9.,Denim},
                 {62.,9.14,-3.,Denim},{82.,9.56,-1.,Denim}});
            if (I || Side==S)
            {
                Tube(M,Cloth,6.91,18,9.,{{X,Y+Side*19.,Z},{X-2.,Y+Side*22.,Z-29.},
                    {X-17.,Y+Side*17.,Z-47.}});
                Tube(M,Skin,3.76,18,0.,{{X-17.,Y+Side*17.,Z-47.},{X-19.,Y+Side*16.,Z-56.}});
            }
        }
        Drapery(M,40,25,[&](double U,double V)
        {
            const double A=2.*Pi*U,R=.91+.086*V+.038*std::cos(A*7.+V*6.)+
                .064*std::sin(41.*V+A*2.1)*(1.-V);
            const double Shoulder=1.-.63*std::pow(V,15.);
            return Point{X+14.*std::cos(A)*R,Y+23.8*std::sin(A)*R*Shoulder,Z-56.+65.*V};
        },[&](double U,double V)
        {
            return Shade(V<.077 ? Charcoal:Cloth,.8+.18*std::cos(43.*U+7.*V)+.22*V);
        });
        const auto Hood=[&](double U,double V)
        {
            const double A=2.*Pi*U,R=13.45+1.1*std::sin(A*5.+3.*V)+.72*std::sin(27.*V+2.*A);
            const double T=R*std::sqrt(1.-.997*std::pow(V,4.));
            return Point{X-2.41+std::cos(A)*T+.79*V,Y+std::sin(A)*T*.9,Z+1.3+34.*V};
        };
        Drapery(M,40,21,Hood,[&](double U,double V)
        {
            return Shade(U<.019 || U>.981 ? Charcoal:Cloth,.86+.12*std::cos(U*38.+V*6.)+.25*V);
        });
        M.Part({X-1.61,Y,Z+35.02},Axis::Top,0.,0.,5,
            {{0.,2.4,-35.,Cloth},{.39,1.59,64.,Cloth}});
        Tube(M,Shade(Cloth,1.47),.27,7,1.21,{Hood(0.,.14),Hood(0.,.4),Hood(0.,.72),
             Hood(0.,.83),Hood(0.,.93),Hood(0.,.98),Hood(0.,1.)});
    }
    return M;
}

inline Mesh Salute(bool StubUp)
{
    Mesh M;
    const double S=StubUp ? -1.:1.;
    const auto Cloth=Coat(S);
    // Рукав согнут в локте. Вязанный манжет отдельным кольцом.
    Drapery(M,32,43,[&](double U,double V)
    {
        const double A=2.*Pi*U,R=7.31-2.43*V+.42*std::cos(V*62.+3.*A)
            +.29*std::sin(3.*A+6.*V)+.54*std::sin(33.*V+A);
        return Point{-17.*V+3.7*std::sin(V*Pi)+R*std::cos(A),
            S*(2.-6.*V)+R*std::sin(A),-4.+59.*V};
    },[&](double U,double V)
    {
        const bool Stripe=std::abs(U-.486)<.022 || std::abs(U-.58)<.022;
        return Shade(Stripe ? Pearl:Cloth,.89+.22*std::sin(U*17.+V*33.));
    });
    M.Part({0.,S*2.,0.},Axis::Top,0.,0.,9,
        {{-7.39,1.7,-79.,Cloth},{-6.,5.1,-48.,Cloth},{-3.,7.19,-22.,Cloth},{0.,7.41,0.,Cloth}});
    M.Part({-17.,-4.*S,53.},Axis::Top,0.,0.,9,
        {{0.,5.82,-63.,Cloth},{.86,5.7,12.,Charcoal},{2.36,4.69,19.,Cloth},
         {5.66,4.29,4.,Cloth},{6.1,3.64,61.,Charcoal}});
    M.Part({-17.,-4.*S,57.},Axis::Top,1.26,0.,8,
        {{0.,2.27,-61.,Skin},{3.,2.51,-5.,Skin},{6.1,3.03,-17.,Skin},
         {9.,3.12,-1.,Skin},{12.,2.32,24.,Skin},{12.8,1.51,56.,Skin}});
    // В левой руке виден оплаченный билет. Правая раскрывается веером.
    for (int I=0;I<4;++I)
    {
        const double L=I==0 ? 6.:I==2 ? 8.7:7.71,D=I-1.5,Y=-4.*S+S*D*1.91;
        const double Reach=StubUp ? .12:.93;
        Tube(M,Skin,I ? .93:.84,12,.98,{{-17.,Y,68.},
            {-17.04,Y+Reach*D*.51,68.+L*.47},{-17.51,Y+Reach*D,68.+L*.78},
            {-18.21,Y+Reach*D*1.12,68.+L}});
    }
    Tube(M,Skin,1.22,12,1.77,{{-17.,-1.1*S,63.},{-18.,2.*S,66.},
        {-19.15,2.67*S,69.},{-20.71,(StubUp ? .85:3.2)*S,71.}});
    if (StubUp)
    {
        Shell(M,{-19.44,4.,75.43},Axis::Back,13.,6.,.08,.27,Pearl,4,.029);
        for (int J=-4;J<=4;++J) Stroke(M,{-19.35,7.53,75.42+.62*J},.02,.12,.31,Red);
        Stroke(M,{-19.35,-1.7,75.43},.02,1.22,5.81,Petrol);
    }
    return M;
}
}
inline Mesh Piece(const Take&,int Item)
{
    switch (Item)
    {
    case Hall:return Detail::Auditorium();
    case Marquee:return Detail::Show();
    case Lead:case Guest:return PosadkaOpenAir::Set::Stand(Item==Guest);
    case Front:return Detail::Fans();
    case Phone:return Detail::Mount();
    case Counter:case Paid:case Free:case Refund:case Ring:return Detail::Message(Item);
    case Ticket:return Detail::Stub();
    case Channel:return Detail::LiveRing();
    case Left:case Right:return Detail::Salute(Item==Left);
    default:return {};
    }
}
}
