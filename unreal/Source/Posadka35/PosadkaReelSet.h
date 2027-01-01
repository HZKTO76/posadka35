// №80 «Место номер два». Площадка ДК в см UE. Первый ряд смотрит
// по +X. В двух вариантах сцены совпадают плоскость проекции и портал.
#pragma once
#include "PosadkaReelPrint.h"
#include "PosadkaCinemaSet.h"

namespace PosadkaReel::Set
{
namespace Interior
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
constexpr Finish Main{0x490908,.94f,.002f},Wing{0x2c0305,.96f,.001f},Braid{0xbe7025,.46f,.37f},
    Plush{0x300407,.91f,.004f},Plum{0x170208,.91f,.006f},Ecru{0xb88a57,.77f,.001f},
    Copper{0x774424,.46f,.57f},Oak{0x2e140a,.52f,.013f},Wenge{0x130906,.66f,.011f},
    Parquet{0x471f10,.47f,.012f},Fibre{0x232027,.93f,.001f},Moulding{0x463129,.58f,.011f},
    Patched{0x182123,.91f,.005f},Lining{0x081014,.89f,.015f},Canvas{0x707878,.93f,.001f},
    Shroud{0x050508,.95f,.001f},Graphite{0x0b1214,.57f,.17f},CatEye{0xf38523,.29f,.046f},
    Opal{0xffd788,.39f,.002f},Sea{0x15383b,.61f,.039f},ExitGreen{0x196b4e,.39f,.006f};

inline void Valance(Mesh& M)
{
    // Полотнища собраны в подхваты. Складки расширяются к нижнему
    // краю, по шву проложены две полосы выцветшей золотой тесьмы.
    for (double S:{-1.,1.})
    {
        const auto Wave=[](double U,double V)
        {
            const double A=43.*U+.48*std::sin(17.*U+V*3.)+.39*std::cos(7.*V-4.*U);
            return std::sin(A)+.245*std::cos(2.*A+.87)+.16*std::sin(13.*U+V*4.);
        };
        Drapery(M,105,39,[&](double U,double V)
        {
            const double W=S*(U-.5)+.5,Roll=Wave(U,V);
            const double Cinch=std::exp(-55.*(V-.327)*(V-.327));
            const double Edge=289.+32.*Cinch+3.71*std::sin(4.63*V);
            return Point{403.+(9.62-3.8*Cinch)*Roll,S*(Edge+(432.-Edge)*W),
                45.6+405.*V+1.63*Roll};
        },[&](double U,double V)
        {
            const double D=.5+(U-.5)*S;
            const auto F=D<.016 || (D>.032 && D<.041) ? Braid:D>.79 ? Wing:Main;
            return Shade(F,.76+.27*Wave(U,V)+.06*std::sin(97.*V+U));
        });
        for (int K=0;K<3;++K)
            Tube(M,Braid,1.24,11,18.,{{402.,S*317.,180.+K*3.},{380.,S*323.,169.+K*3.},
                {380.,S*417.,187.+K*3.},{411.,S*435.,195.+K*3.}});
        Tube(M,Copper,1.78,12,5.,{{384.,S*337.,175.},{371.,S*341.,163.},{376.,S*340.,147.}});
        M.Part({376.,S*340.,148.},Axis::Bottom,0.,0.,8,{{0.,1.8,-49.,Brass},
            {2.,4.2,-34.,Brass},{6.,4.78,23.,Braid},{9.,2.4,47.,Copper},
            {10.,2.81,-27.,Braid},{28.,6.6,-11.,Braid},{28.63,6.57,56.,Copper}});
        for (int I=-4;I<=4;++I)
            Tube(M,I%2 ? Brass:Braid,.52,7,0.,{{371.,S*339.2+I,120.},{370.,S*339.+1.4*I,109.+std::sin(I+S)}});
    }
    // Провисание фестонов зависит от расстояния между креплениями.
    for (int K=-2;K<=2;++K)
    {
        Drapery(M,49,21,[&](double U,double V)
        {
            const double Arc=std::sin(U*Pi);
            const double Z=370.+V*91.-42.*Arc*(1.-.67*V);
            return Point{376.+4.47*std::cos(23.*V+3.34*Arc)+3.8*std::sin(48.*U),171.*K+(U-.5)*174.,Z};
        },[](double U,double V)
        {
            return Shade(V<.051 ? Braid:Wing,.93+.24*std::sin(23.*V+3.34*std::sin(U*Pi)));
        });
    }
}

inline void Apron(Mesh& M)
{
    Stroke(M,{510.,0.,223.},18.,950.,490.,Shroud);
    Stroke(M,{408.,0.,19.},191.,949.,38.,Wenge);
    for (int J=-14;J<=14;++J)
    {
        const double Y=J*32.;
        Shell(M,{314.,Y,19.},Axis::Face,31.46,35.,4.1,.69,J%2 ? Oak:Grain,2,.31);
    }
    Shell(M,{404.,0.,38.},Axis::Top,950.,194.,5.1,1.22,Parquet,4,.52);
    Shell(M,{308.,0.,36.7},Axis::Face,949.,2.61,1.71,.83,Brass,3,.44);
    for (int J=0;J<6;++J)
        Stroke(M,{323.+J*31.,0.,43.171},.43,943.,.11,Wenge);
    Noise Varnish{8092};
    for (int J=0;J<313;++J)
    {
        const double X=310.+181.*Varnish.Next(),Y=-392.+784.*Varnish.Next();
        const double L=3.1+62.*Varnish.Next();
        Pen{M,{X,Y,43.14+.00017*J},true}.Line(.082+.17*Varnish.Next(),J%4 ? Oak:Ash,
            {{-L,0.},{-.61*L,.25},{L*.24,.34},{L,-.03}});
    }
    for (double S:{-1.,1.})
    {
        for (int J=0;J<3;++J)
        {
            const double X=234.+30.*J,H=10.78*(J+1);
            Shell(M,{X,S*324.,0.},Axis::Top,122.,31.,H,1.23,Oak,3,.57);
            Shell(M,{X-.76,S*324.,H-.44},Axis::Top,124.,32.,1.11,1.43,Copper,4,.36);
            Stroke(M,{X-11.2,S*324.,H+.694},1.64,121.,.065,Rubber);
            for (double D:{-1.,1.}) Stroke(M,{X-16.6,S*324.+54.*D,H-4.},.52,6.5,1.33,CatEye);
        }
    }
    // За экраном висит глухой чёрный задник. Окантовка не перекрывает
    // изображение даже при съёмке с крайнего кресла первого ряда.
    Shell(M,{462.,0.,195.},Axis::Face,582.,254.,13.,4.1,Shroud,5,1.31);
    Shell(M,{450.,0.,195.},Axis::Face,567.,239.,4.57,2.47,Graphite,5,.61);
    Shell(M,{446.5,0.,195.},Axis::Face,551.,226.,1.5,.44,Canvas,3,.29);
    for (double S:{-1.,1.})
    {
        Stroke(M,{447.,S*289.,195.},4.8,3.1,252.,Copper);
        for (int K=-6;K<=6;++K)
            Tube(M,Trim,.61,8,0.,{{445.,S*278.,195.+17.*K},{445.,S*285.,199.+17.*K}});
        Shell(M,{447.,0.,195.+S*125.},Axis::Face,578.,3.76,2.54,1.08,Brass,4,.44);
    }
    for (int J=-2;J<=2;++J)
    {
        // Чёрная ткань на фронтальных мониторах, серебристый рант.
        const double Y=J*88.;
        Shell(M,{441.,Y,55.2},Axis::Face,63.,24.2,28.,2.43,Graphite,4,.92);
        Shell(M,{413.1,Y,55.2},Axis::Face,60.,21.,1.04,1.73,Trim,3,.35);
        Shell(M,{412.1,Y,55.2},Axis::Face,59.,20.,1.02,1.57,Shroud,4,.38);
        for (int K=-4;K<=4;++K)
            Stroke(M,{411.,Y,55.2+K*1.87},.22,56.7,.29,Lining);
        Stroke(M,{410.95,Y,50.},.41,3.27,1.12,Copper);
    }
    Valance(M);
}

inline void Sconce(Mesh& M,double Y)
{
    Shell(M,{-.24,Y,203.},Axis::Face,21.,61.,4.54,5.6,Wenge,5,1.13);
    Shell(M,{-4.73,Y,203.},Axis::Face,15.76,56.,1.38,3.4,Copper,4,.56);
    Tube(M,Brass,2.31,13,6.,{{-5.,Y,188.},{-17.,Y,188.},{-17.,Y,199.}});
    M.Part({-17.,Y,192.},Axis::Top,0.,0.,9,{{0.,3.,-58.,Copper},{4.,3.93,-13.,Brass},
        {6.,7.8,-57.,Braid},{7.7,8.1,6.,Copper},{8.2,7.7,38.,Opal},
        {32.,10.3,-6.,Opal},{32.4,10.73,-31.,Brass},{33.41,10.77,13.,Brass},{33.8,10.11,61.,Copper}});
    for (int I=-2;I<=2;++I)
    {
        const double A=I*.7;
        Tube(M,Brass,.32,7,0.,{{-17.-7.8*std::cos(A),Y+7.8*std::sin(A),200.},
            {-17.-10.51*std::cos(A),Y+10.51*std::sin(A),225.}});
    }
}

inline void SideWall(Mesh& M,double S,bool Upper)
{
    const auto Start=M.Vertices.size();
    const int Count=Upper ? 3:10;
    const double W=Count*117.,D=Upper ? 347.:-61.;
    Stroke(M,{7.,0.,224.},14.,W,460.,Wenge);
    Shell(M,{-5.,0.,13.},Axis::Back,W,26.,5.21,.94,Oak,3,.7);
    Shell(M,{-6.,0.,91.},Axis::Back,W,9.8,6.22,1.5,Moulding,3,.68);
    Stroke(M,{-6.27,0.,92.1},.73,W,1.52,Brass);
    for (int K=0;K<Count;++K)
    {
        const double Y=117.*(K-.5*(Count-1));
        Shell(M,{0.,Y,56.},Axis::Face,112.,55.,3.,1.44,Oak,3,.51);
        Shell(M,{-2.9,Y,56.},Axis::Face,105.,47.,1.3,1.17,Parquet,3,.43);
        for (int J=0;J<3;++J)
        {
            const double Z=146.+103.*J;
            Shell(M,{0.,Y,Z},Axis::Face,108.,98.,4.,2.16,Moulding,3,.71);
            Shell(M,{-3.97,Y,Z},Axis::Face,100.,89.7,3.,2.77,J==1 ? Plush:Wing,4,.92);
        }
        Stroke(M,{-6.,Y+56.,248.},2.3,1.28,303.,Copper);
        if (K%2==0)
        {
            const auto Begin=M.Vertices.size();
            Sconce(M,Y);
            Yaw(M,Begin,{-6.69,0.,0.},0.);
        }
    }
    Yaw(M,Start,{D,S*473.,0.},S*90.);
}

inline void Floorboards(Mesh& M)
{
    Stroke(M,{82.,0.,-7.},488.,950.,9.2,Wenge);
    Noise Wear{80025};
    for (int K=-12;K<=12;++K)
    {
        const double X=80.+19.21*K;
        Shell(M,{X,0.,-3.},Axis::Top,945.,19.05,3.,.48,Shade(Parquet,.67+.37*Wear.Next()),2,.26);
        for (int J=0;J<38;++J)
        {
            const double U=(2.*Wear.Next()-1.)*407.,V=(2.*Wear.Next()-1.)*8.77;
            const double R=1.17+41.*Wear.Next();
            Pen{M,{X+V,U,.009+.0006*J},true}.Line(.071+Wear.Next()*.24,J%6 ? Oak:Shade(Scratch,.79),
                {{-R,.16},{-.54*R,.09},{.21*R,.28},{R,-.08}});
        }
        for (double Y:{-262.,-92.,87.,306.})
            Stroke(M,{X,Y+17.*std::sin(K*.62),.012},18.2,.163,.019,Wenge);
    }
}

inline void Seat(Mesh& M,Point Origin,Finish Cloth)
{
    const auto First=M.Vertices.size();
    // Стойка, откидная подушка, гнутая фанера и слегка наклонённая спинка.
    Stroke(M,{0.,0.,16.5},8.,6.,33.,Graphite);
    Shell(M,{},Axis::Top,28.,31.,2.,2.6,Graphite,3,.71);
    M.Part({},Axis::Top,21.,16.,4,{{32.,3.8,-67.,Oak},{34.,5.,-15.,Oak},
        {35.,5.4,-18.,Plum},{38.,5.9,0.,Cloth},{40.1,5.58,19.,Cloth},
        {42.2,3.31,53.,Cloth},{43.,1.2,87.,Cloth}});
    const auto Rest=M.Vertices.size();
    M.Part({-23.,0.,65.},Axis::Back,21.,22.,4,{{-5.,3.1,-77.,Wenge},{-4.,5.67,-37.,Oak},
        {-1.,6.7,-6.,Oak},{0.,6.78,0.,Copper},{.72,6.81,4.,Plum},{2.61,7.08,0.,Cloth},
        {5.33,6.63,31.,Cloth},{6.81,4.17,67.,Cloth},{7.1,1.1,88.,Cloth}});
    // Прострочка обивки и утопленные обтяжные пуговицы на ватине.
    const auto Stitch=M.Vertices.size();
    Pen{M,{15.826,0.,65.}}.Line(.337,Shade(Cloth,.52),
        {{-17.,-21.},{17.,-21.},{20.,-18.},{20.,18.},{17.,21.},
         {-17.,21.},{-20.,18.},{-20.,-18.},{-16.94,-21.06}});
    Yaw(M,Stitch,{},180.);
    for (double Y:{-12.,12.})
        M.Part({-15.95,Y,71.},Axis::Back,0.,0.,4,
            {{0.,1.2,-32.,Plum},{.32,1.28,14.,Plum},{.53,.83,61.,Cloth}});
    for (auto I=Rest;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const auto Recline=[](float* A,float Pivot)
        {
            const double X=A[0]+23.*Pivot,Z=A[2]-65.*Pivot;
            A[0]=float(X*std::cos(.132)-Z*std::sin(.132)-23.*Pivot);
            A[2]=float(X*std::sin(.132)+Z*std::cos(.132)+65.*Pivot);
        };
        Recline(V.Position,1.f);Recline(V.Normal,0.f);
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{-4.,30.3*S,39.},7.,2.6,29.8,Graphite);
        Stroke(M,{0.,14.68*S,30.7},7.,30.,4.2,Graphite);
        Shell(M,{-1.7,30.3*S,53.},Axis::Top,5.28,46.,3.72,2.45,Oak,3,.94);
    }
    Yaw(M,First,Origin,0.);
}

inline void Rows(Mesh& M)
{
    for (int J=0;J<4;++J)
    {
        const double X=-206.-J*121.,Z=13.*(J+1);
        Stroke(M,{X,0.,Z*.5-1.9},121.,945.,Z+.34,Wenge);
        Stroke(M,{X,0.,Z-.88},120.8,940.,1.76,Plum);
        for (int I=-4;I<=4;++I)
            Seat(M,{X,I*66.,Z},(I*I+3*J)%5 ? Plush:Main);
        for (double S:{-1.,1.})
        {
            const double Y=S*371.;
            Stroke(M,{X+57.,Y,Z+.32},5.6,111.,.73,Copper);
            Stroke(M,{X+57.,Y,Z+.76},1.12,103.,.26,Braid);
            for (double D:{-42.,42.})
            {
                Shell(M,{X+60.31,Y+D,Z-6.},Axis::Back,13.,6.1,1.,1.41,Lip,3,.28);
                Stroke(M,{X+61.38,Y+D,Z-6.},.21,9.,1.32,CatEye);
            }
        }
    }
    Stroke(M,{-647.,0.,226.},14.,950.,460.,Fibre);
    // Стены вокруг аппаратной обшиты звукопоглотителем. Кассеты
    // продолжают шаг раскладки зала и обрамляют обе проекционные щели.
    for (int J=-5;J<=5;++J)
    {
        const double Y=J*49.;
        Shell(M,{-640.,Y,113.},Axis::Back,47.,212.,4.7,1.77,J%2 ? Patched:Lining,3,.51);
        Shell(M,{-640.,Y,367.},Axis::Back,47.,116.,4.7,1.77,J%2 ? Lining:Patched,3,.51);
        if (std::abs(J)>2)
            Shell(M,{-640.,Y,264.},Axis::Back,47.,86.,4.7,1.77,Patched,3,.51);
    }
    for (double Z:{223.,306.}) Stroke(M,{-635.,0.,Z},2.29,542.,2.14,Copper);
    for (double S:{-1.,1.})
    {
        const double Y=368.*S;
        Shell(M,{-640.,Y,159.},Axis::Back,129.,216.,9.,2.26,Oak,3,.57);
        for (double D:{-1.,1.})
        {
            Shell(M,{-631.1,Y+D*28.5,157.},Axis::Back,56.,207.,3.,1.23,Wenge,3,.37);
            Stroke(M,{-627.,Y+D*28.,156.},2.43,51.,7.,Copper);
            Shell(M,{-628.2,Y+D*28.5,215.},Axis::Back,43.,65.,1.8,1.3,Oak,3,.44);
            Shell(M,{-626.5,Y+D*28.5,215.},Axis::Back,38.,60.,.68,.94,Fibre,3,.17);
            Tube(M,Brass,1.42,12,4.44,{{-628.,Y+8.*D,132.},{-619.,Y+8.*D,132.},
                {-619.,Y+8.*D,178.},{-628.,Y+8.*D,178.}});
        }
        Shell(M,{-639.,Y,289.},Axis::Back,84.,25.,5.,1.6,ExitGreen,4,.47);
        const auto Sign=M.Vertices.size();
        Type(M,{},U"ВЫХОД",12.,Opal,false);
        Yaw(M,Sign,{-633.93,Y,289.},180.);
        Shell(M,{-640.,S*58.,261.},Axis::Back,98.,62.,7.,2.,Moulding,3,.47);
        Stroke(M,{-632.,S*58.,261.},3.1,87.,51.,Glass);
    }
    M.Part({-630.53,-58.,261.},Axis::Back,0.,0.,10,{{0.,11.,-45.,Bakelite},
        {2.,10.14,21.,Trim},{2.4,7.,59.,Sea},{3.31,4.3,71.,Opal}});
}

inline void Roof(Mesh& M,bool Upper)
{
    const double X=Upper ? 340.:-71.,L=Upper ? 350.:1170.;
    Stroke(M,{X,0.,461.},L,956.,21.,Moulding);
    for (int K=0;K<(Upper ? 3:9);++K)
    {
        const double U=440.-K*122.;
        Shell(M,{U,0.,426.},Axis::Top,943.,13.7,28.,1.23,Wenge,3,.47);
        Stroke(M,{U,0.,426.},8.6,941.,1.67,Copper);
    }
}

inline void Portal(Mesh& M)
{
    // Двухслойный оконный переплёт с направляющей шторки и
    // войлочным уплотнителем. Проём 406 × 196 см не имеет средней стойки.
    for (double S:{-1.,1.})
    {
        Stroke(M,{167.,S*341.,159.},14.,264.,318.,Sea);
        Shell(M,{161.,S*208.,166.},Axis::Face,11.,227.,5.,1.48,Steel,4,.37);
        Stroke(M,{155.1,S*204.,166.},2.4,3.8,209.,Graphite);
        Stroke(M,{158.,S*200.,166.},1.2,4.3,204.,Rubber);
        for (int J=-4;J<=4;++J)
            M.Part({156.,S*208.,166.+J*22.},Axis::Face,0.,0.,4,
                {{0.,.68,-25.,Brass},{.52,.75,17.,Trim},{.87,.51,68.,Nickel}});
    }
    for (double Z:{31.,295.})
    {
        Stroke(M,{167.,0.,Z},14.,423.,Z<150. ? 62.:50.,Sea);
        const double H=Z<150. ? 64.:269.;
        Shell(M,{161.,0.,H},Axis::Face,431.,9.,6.,1.38,Steel,3,.5);
        Stroke(M,{154.82,0.,H},2.11,428.,3.17,Rubber);
    }
    Shell(M,{160.,0.,60.},Axis::Top,452.,32.,8.,1.56,Oak,4,.59);
    Stroke(M,{144.,0.,64.},1.2,446.,1.71,Brass);
    for (int K=0;K<6;++K)
        Shell(M,{151.,0.,275.+K*6.39},Axis::Face,421.,6.2,4.11,1.,K%2 ? Graphite:Lip,3,.32);
    for (double S:{-1.,1.})
    {
        Tube(M,Wire,.93,8,8.,{{155.,223.*S,68.},{155.,223.*S,286.},{155.,210.*S,286.}});
        Shell(M,{158.,S*223.,92.},Axis::Face,12.,19.,5.,1.1,Lip,4,.31);
        for (double Z:{88.,96.}) Disk(M,{153.,223.*S,Z},2.81,1.16,Z<90. ? PosadkaStory::FirstDeck::Detail::Record:ExitGreen,5);
    }
}

inline void BoothShell(Mesh& M)
{
    Stroke(M,{-47.,0.,-5.},431.,561.,10.,Patched);
    Stroke(M,{-47.,0.,320.},441.,575.,20.,Graphite);
    Stroke(M,{-259.,0.,158.},13.,562.,322.,Lining);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-47.,S*276.,159.},429.,11.,320.,Lining);
        for (int J=0;J<6;++J)
        {
            const auto Start=M.Vertices.size();
            for (int I=0;I<3;++I)
                Shell(M,{0.,0.,60.+96.*I},Axis::Face,66.,90.,5.,2.93,
                    (I+J)%4 ? Patched:Fibre,3,.72);
            Yaw(M,Start,{-215.+67.*J,S*270.8,0.},S*90.);
        }
        Tube(M,Copper,1.21,10,15.,{{-247.,235.*S,4.},{-247.,235.*S,280.},{-247.,0.,280.}});
        M.Part({-252.5,224.*S,201.},Axis::Back,0.,0.,10,{{0.,12.41,-49.,Graphite},
            {2.,11.8,24.,Steel},{4.,10.75,63.,Sea},{8.23,9.14,31.,CatEye},{12.23,5.74,67.,Opal}});
        for (int K=-2;K<=2;++K)
            Tube(M,Trim,.51,8,4.,{{-249.,224.*S+K*4.,192.},{-237.,224.*S+K*4.,192.},
                {-237.,224.*S+K*4.,211.},{-249.,224.*S+K*4.,211.}});
    }
    for (int I=-3;I<=3;++I)
        Shell(M,{-252.73,I*51.,175.},Axis::Back,49.,229.,4.,2.1,Patched,3,.64);

    // Тот же проектор и кассеты с плёнкой, что в аппаратной №64.
    const auto Projector=M.Vertices.size();
    PosadkaCinema::Set::Detail::Projector(M);
    Yaw(M,Projector,{179.,-163.,0.},0.);
    for (double S:{-1.,1.})
    {
        const auto Shelf=M.Vertices.size();
        PosadkaCinema::Set::Detail::Shelves(M,S);
        Yaw(M,Shelf,{-20.,0.,0.},0.);
    }
    Tube(M,Rubber,1.12,10,17.,{{23.,-179.,123.},{-4.,-186.,123.},{-17.,-190.,1.21},
        {-97.,-210.,1.21},{-147.,-232.,1.21},{-147.,-263.,14.}});
    // Пульт за правым плечом. Отдельный ящик усилителя и укладка
    // сигнальных проводов с видимыми штекерами.
    for (double X:{-126.,95.}) for (double Y:{197.,249.})
        Tube(M,Steel,2.28,11,0.,{{X,Y,0.},{X,Y,82.}});
    Shell(M,{-16.,223.,82.},Axis::Top,72.,257.,5.28,2.22,Oak,4,.76);
    Shell(M,{-16.,223.,86.8},Axis::Top,72.,257.,.92,2.22,Sea,4,.31);
    Shell(M,{-75.,222.,87.72},Axis::Top,49.,97.,11.,1.96,Graphite,4,.61);
    for (int K=-5;K<=5;++K)
    {
        const double X=-78.+7.46*K;
        Stroke(M,{X,220.,98.77},1.63,23.6,.22,Ebony);
        Shell(M,{X,220.+8.*std::sin(K*6.8),98.8},Axis::Top,3.54,6.4,2.17,.82,K%3 ? Ivory:PosadkaStory::FirstDeck::Detail::Record,3,.44);
        M.Part({X,239.,98.72},Axis::Top,0.,0.,4,
            {{0.,2.42,-17.,Trim},{2.1,2.26,12.,Steel},{2.26,2.12,57.,Bakelite}});
    }
    Shell(M,{43.,228.,87.72},Axis::Top,46.,78.,29.,1.73,Graphite,4,.49);
    for (int I=0;I<3;++I)
    {
        const double Z=92.45+I*9.41;
        const auto A=M.Vertices.size();
        Shell(M,{},Axis::Face,74.,8.74,1.34,.73,Lip,3,.25);
        for (int J=0;J<15;++J) Stroke(M,{-1.48,-29.+2.13*J,0.},.36,.91,6.7,Ebony);
        for (double Y:{7.,22.}) Disk(M,{-1.29,Y,0.},2.62,2.1,Steel,6);
        Disk(M,{-1.29,31.,0.},.91,1.,I ? CatEye:ExitGreen,4);
        Yaw(M,A,{43.,205.2,Z},90.);
    }
    for (int K=0;K<5;++K)
        Tube(M,K%2 ? Rubber:Wire,.47,7,6.,{{-75.+8.*K,246.,93.},{-67.+8.*K,254.,93.},
            {-22.,249.+2.*K,88.3},{6.+4.*K,258.,88.3},{16.+4.*K,258.,93.+K*4.},{16.+4.*K,250.,93.+K*4.}});
}
}

inline Mesh Hall()
{
    using namespace Interior;
    Mesh M;
    Floorboards(M);
    Rows(M);
    Apron(M);
    for (double S:{-1.,1.}) SideWall(M,S,false);
    Roof(M,false);
    return M;
}

inline Mesh Booth()
{
    using namespace Interior;
    Mesh M;
    BoothShell(M);
    Portal(M);
    Stroke(M,{246.,0.,-5.},150.,946.,10.,Wenge);
    Apron(M);
    for (double S:{-1.,1.}) SideWall(M,S,true);
    Roof(M,true);
    return M;
}
}
