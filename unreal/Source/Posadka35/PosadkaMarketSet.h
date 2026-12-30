// №38. Ряд лавок на Базарной. В локальных см UE знак на (174,Y,242),
// кнопка у двери на (208,74,143). Каспер срисовал именно средний рельеф.
#pragma once
#include "PosadkaDawnParcel.h"

namespace PosadkaMarket::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaDawn::Parcel::Bench::Print;
constexpr Finish Marine{0x031935,.45f,.06f},Teal{0x063c3a,.33f,.046f},Saffron{0xcb6313,.32f,.026f},
    Ice{0xa5d8d3,.24f,.05f},Blue{0x045378,.28f,.065f},Aqua{0x059990,.27f,.088f},
    Wine{0x580f09,.53f,.04f},Berry{0x98170b,.42f,.03f},Snow{0xe8ddc4,.67f,.015f},
    Brick{0x612f23,.88f,.01f},Mortar{0x514b40,.92f,0.f},Oxide{0x391809,.61f,.32f},
    Alloy{0x6c7777,.34f,.76f},Mirror{0x141d24,.18f,.07f},Lit{0xe9f6ef,.19f,.01f},
    Lamp{0xfec969,.27f,.01f},Blink{0x38d484,.12f,.018f};

inline Finish Shade(Finish F,double K)
{
    const auto C=[&](int S){return unsigned(std::clamp(((F.RGB>>S)&255u)*K,0.,255.))<<S;};
    return {C(16)|C(8)|C(0),F.Rough,F.Metal};
}

inline void Screw(Mesh& M,Point P,double R)
{
    M.Part(P,Axis::Face,0.,0.,3,{{0.,R,-34.,Steel},{R*.32,R,17.,Steel},{R*.49,R*.62,78.,Nickel}});
    Stroke(M,{P.X-R*.5,P.Y,P.Z},R*.11,R*1.07,R*.21,Wire);
    Stroke(M,{P.X-R*.51,P.Y,P.Z},R*.11,R*.21,R*1.07,Wire);
}

// Рельеф состоит из выпуклых полей цветной эмали. Координаты по Y/Z
// в масштабе шариковой ручки на чеке из №37, 1 см на бумаге = 8 см здесь.
struct Cameo
{
    Mesh& M;
    double Y;
    using UV=std::array<double,2>;
    Point Where(double X,UV P) const {return {X,Y+8.*P[0],245.+8.*P[1]};}
    void Field(double X,Finish F,std::initializer_list<UV> Outline) const
    {
        Point Centre{X,0.,0.};
        const auto N=Mesh::Index(Outline.size());
        for (auto P:Outline) {Centre.Y+=Where(X,P).Y/N;Centre.Z+=Where(X,P).Z/N;}
        const auto Face=Mesh::Index(M.Vertices.size());
        M.Add(Centre,{-1.,0.,0.},F);
        for (auto P:Outline) M.Add(Where(X,P),{-1.,0.,0.},F);
        for (Mesh::Index I=0;I<N;++I)
        {
            const auto J=(I+1)%N;
            auto A=Where(X,Outline.begin()[I]),B=Where(X,Outline.begin()[J]);
            auto L=Face+1+I,R=Face+1+J;
            if (Cross(Minus(A,Centre),Minus(B,Centre)).X<0.) {std::swap(A,B);std::swap(L,R);}
            M.Indices.insert(M.Indices.end(),{Face,L,R});
            const auto Out=Unit(Cross(Minus(B,A),{1.,0.,0.}));
            const auto K=Mesh::Index(M.Vertices.size());
            for (auto P:{A,B})
            {
                M.Add(P,Unit(Plus(Out,{-1.,0.,0.})),F);
                M.Add(Plus(P,Plus(Scale(Out,.27),{.32,0.,0.})),Out,F);
                M.Add(Plus(P,Plus(Scale(Out,.27),{178.-X,0.,0.})),Out,Brass);
            }
            M.Indices.insert(M.Indices.end(),{K,K+1,K+3,K+3,K+1,K+4,K+1,K+2,K+4,K+4,K+2,K+5});
        }
    }
    void Mark(double X,Finish F,double W,std::initializer_list<UV> P) const
    {
        const auto Start=M.Vertices.size();
        Pen{M,{}}.Line(W,F,P);
        for (auto I=Start;I<M.Vertices.size();++I)
        {
            auto* V=M.Vertices[I].Position;
            const auto A=Where(X,{V[1],V[2]});
            V[0]=float(X);V[1]=float(A.Y);V[2]=float(A.Z);
        }
    }
    void Bird() const
    {
        Field(175.7,Blue,{{-1.46,2.02},{-.98,2.75},{-.25,3.01},{.68,2.66},{1.13,1.93},
            {.97,1.53},{-.41,1.19},{-1.18,1.58}});
        Field(175.2,Saffron,{{-1.14,1.59},{.45,1.45},{1.42,-.76},{1.32,-1.23},{.52,-1.48},
            {-.53,-1.37},{-1.26,-.66},{-1.47,.54}});
        Field(174.9,Gilt,{{-3.43,1.51},{-1.46,2.02},{-.78,1.65}});
        Field(175.4,Aqua,{{.51,1.82},{.97,1.53},{1.54,.54},{1.74,-.45},{2.93,-2.14},
            {1.84,-1.82},{.87,-.68}});
        Field(174.,Blue,{{-.39,.46},{-.27,1.04},{.32,1.13},{1.15,.43},{1.77,-1.39},
            {1.26,-1.18},{.38,-.59}});
        Field(174.61,Snow,{{-1.14,1.59},{.51,1.82},{.25,1.24},{-.76,.98}});
        Mark(174.28,Marine,.085,{{-3.29,1.54},{-1.24,1.74}});
        Mark(175.24,Aqua,.15,{{-1.04,2.41},{-.37,2.74},{.4,2.57},{.79,2.22}});
        for (int I=0;I<3;++I) Mark(173.92,Ice,.092,{{.07+.27*I,.75},{1.25+.24*I,-.89}});
        for (double U:{-.35,.27})
            Mark(175.1,Lamp,.15,{{U,-1.4},{U-.15,-1.94},{U-.52,-2.23}});
        Field(175.58,Gilt,{{-2.71,-2.32},{-.55,-2.04},{2.38,-2.47},{-.55,-2.27}});
        Disk(M,Where(175.75,{-.63,2.25}),2.64,1.37,Snow);
        Disk(M,Where(174.4,{-.63,2.25}),1.88,.68,Felt);
        Disk(M,Where(173.76,{-.71,2.34}),.59,.31,Lit,3);
    }
    void Tail() const
    {
        for (double S:{-1.,1.})
        {
            Field(174.4,Ice,{{0.,.99},{.98*S,2.39},{2.81*S,2.87},{2.47*S,1.66},
                {1.28*S,.27},{.59*S,-.05},{0.,-.12}});
            for (int I=0;I<4;++I)
                Mark(174.2,Blue,.093,{{S*(.12+.16*I),.64},{S*(1.16+.38*I),2.33-.21*I}});
        }
        Field(174.,Aqua,{{-.79,.54},{.77,.54},{1.36,-1.12},{2.11,-2.47},{-.13,-2.36},{-.94,-1.38}});
        for (int I=0;I<3;++I) Mark(173.82,Ice,.16,{{-.66+.13*I,-I*.56},{-.1+.13*I,-.31-I*.56},
            {.61+.21*I,-.04-I*.56}});
    }
    void Anchor() const
    {
        const auto P=Where(177.,{0.,2.29});
        Disk(M,P,6.95,2.61,Gilt,9);
        Disk(M,{174.46,P.Y,P.Z},3.91,.49,Marine,8);
        Shell(M,{177.91,Y,243.},Axis::Face,5.44,36.,3.91,2.62,Alloy,5,.61);
        Shell(M,{177.91,Y,254.},Axis::Face,31.,4.36,4.1,2.,Gilt,5,.69);
        for (double S:{-1.,1.})
        {
            Tube(M,Alloy,2.48,13,5.,{{175.,Y,225.},{175.,Y+14.*S,229.},{175.,Y+20.*S,241.}});
            Field(173.81,Gilt,{{1.59*S,-.67},{2.88*S,.37},{2.99*S,-1.13}});
        }
    }
    void Wave() const
    {
        constexpr int Count=29;
        for (int I=0;I<Count;++I)
        {
            const double U=5.36*(double(I)/Count-.5),V=U+5.36/Count;
            const auto Height=[](double A){return -3.35+.18*std::sin(A*2.74+.51);};
            Tube(M,Aqua,1.12,9,0.,{Where(176.94,{U,Height(U)}),Where(176.94,{V,Height(V)})});
        }
    }
};

inline void Sign(Mesh& M,int Shop)
{
    const double Y=330.*Shop;
    const auto Paint=Shop<0 ? Blue:Shop>0 ? Wine:Teal;
    for (double S:{-1.,1.})
    {
        Stroke(M,{207.,Y+107.*S,243.},46.,6.,31.,Wire);
        Tube(M,Steel,1.7,10,0.,{{185.,Y+107.*S,255.},{229.,Y+107.*S,285.}});
    }
    Shell(M,{188.,Y,242.},Axis::Face,304.,55.,6.,5.1,Dull,4,.9);
    Plaque(M,{182.,Y,242.},300.,51.,2.5,4.17,Paint);
    for (double S:{-1.,1.})
    {
        for (double H:{222.,262.}) Stroke(M,{179.,Y+93.*S,H},1.61,104.,1.34,Brass);
        const auto Text=Shop<0 ? (S<0. ? U"РЫБНЫЙ":U"ДВОР"):
            Shop>0 ? (S<0. ? U"МИР":U"СНАСТЕЙ"):(S<0. ? U"РЕЧНОЙ":U"ДОМ");
        Print(M,{179.28,Y+94.*S,242.},Text,14.1,Snow,false);
        for (double D:{-1.,1.}) Screw(M,{179.52,Y+144.*S,242.+14.*D},1.3);
    }
    M.Part({191.,Y,242.},Axis::Face,0.,0.,22,{{0.,39.6,-75.,Wire},{1.,42.,-25.,Brass},
        {12.,42.,0.,Brass},{15.81,41.34,37.,Gilt},{16.12,39.94,84.,Gilt},
        {16.,39.18,114.,Dull},{13.2,38.4,129.,Brass},{13.2,37.,90.,Marine}});
    for (int I=0;I<12;++I)
    {
        const double A=(I+.5)*Pi/6.;
        Screw(M,{175.42,Y+40.56*std::cos(A),242.+40.56*std::sin(A)},.98);
    }
    const Cameo C{M,Y};
    if (Shop<0) C.Tail(); else if (Shop>0) C.Anchor(); else C.Bird();
    C.Wave();
}

// Кнопка утоплена в бронзовое кольцо. Блок на закладной между
// дверью и окном. Справа оставлено место для руки Утюга.
inline void CallBox(Mesh& M)
{
    Stroke(M,{224.,75.,119.},14.,29.,213.,Elm);
    for (double D:{-1.,1.}) Stroke(M,{216.,75.+12.*D,118.},3.7,3.9,215.,Ash);
    Tube(M,Oxide,.83,9,4.,{{216.,76.,159.},{216.,76.,174.},{216.,74.,178.},{216.,74.,196.}});
    Shell(M,{217.,74.,149.},Axis::Face,15.43,27.,4.7,1.19,Wire,4,.37);
    Shell(M,{212.7,74.,149.},Axis::Face,14.23,26.21,1.84,.91,Brass,4,.27);
    Stroke(M,{209.,74.,162.23},9.,16.74,.72,Alloy);
    for (double S:{-1.,1.})
    {
        for (double D:{-1.,1.}) Screw(M,{210.91,74.+5.91*S,149.+11.78*D},.46);
        Stroke(M,{209.95,74.+7.91*S,159.69},6.62,.81,4.9,Trim);
    }
    Disk(M,{210.92,74.,157.62},2.11,1.41,Wire,8);
    Disk(M,{209.61,74.,157.62},1.61,.41,Glass,6);
    Disk(M,{209.3,74.,157.62},.94,.32,Marine,6);
    Disk(M,{209.,74.26,158.07},.27,.07,Ice,4);
    for (int I=-2;I<=2;++I)
    {
        const double H=152.21+I*.84;
        Plaque(M,{210.96,74.,H},9.7-.71*std::abs(I),.55,.21,.243,Felt);
        Stroke(M,{210.78,74.,H-.22},.24,9.14-.74*std::abs(I),.146,Dull);
    }
    Plaque(M,{210.92,74.,148.17},10.73,2.68,.19,.23,Paper);
    Print(M,{210.68,74.,148.17},U"ВЫЗОВ",1.37,Wire,false);
    M.Part({210.98,74.,143.},Axis::Face,0.,0.,12,{{0.,3.18,-69.,Dull},{1.15,3.15,4.,Gilt},
        {2.1,2.89,38.,Gilt},{2.51,2.31,79.,Nickel},{2.18,2.01,151.,Blink},
        {2.26,1.78,101.,Wire},{2.91,1.52,52.,Alloy},{2.98,1.08,87.,Nickel}});
    for (int I=-2;I<=2;++I) Disk(M,{210.93,74.+I*.78,138.2},.19,.19,Felt,2);
    for (int I=0;I<25;++I)
    {
        const double U=2.*Pi*I/25.,R=3.41+.36*std::sin(I*4.21);
        const double Y=R*std::sin(U),Z=R*std::cos(U);
        Pen{M,{210.84,74.,143.}}.Line(.071,I%2 ? Dull:Scratch,{{Y,Z},{Y+.41,Z-.17}});
    }
    Tube(M,Brass,1.6,12,6.,{{216.,74.,207.},{204.,74.,207.},{204.,74.,201.}});
    M.Part({204.,74.,202.},Axis::Bottom,0.,0.,10,{{0.,3.,-73.,Oxide},{2.1,4.,-12.,Brass},
        {5.4,10.,-41.,Teal},{6.88,10.,0.,Brass},{7.,4.,77.,Light},{10.71,4.6,0.,Lamp},
        {12.6,3.78,49.,Lamp},{13.2,2.01,82.,Lamp}});
}

inline void Door(Mesh& M)
{
    Stroke(M,{226.,0.,104.},9.,118.,208.,Elm);
    for (double D:{-1.,1.})
    {
        Stroke(M,{222.,D*57.,103.},12.,9.,206.,Teal);
        Stroke(M,{217.,D*57.,105.},4.,2.28,205.,Gilt);
        Shell(M,{221.7,D*22.,38.},Axis::Face,38.,46.,4.4,3.7,Teal,3,1.18);
        Plaque(M,{217.4,D*22.,38.},32.,40.,1.16,2.54,Pine);
        for (double H:{18.,45.,69.}) Screw(M,{221.6,D*48.,H},1.01);
    }
    Stroke(M,{220.,0.,138.},4.71,91.,114.,Brass);
    Stroke(M,{217.,0.,138.},3.,86.,109.,Mirror);
    for (int I=-5;I<=5;++I)
    {
        const double Y=7.7*I;
        Stroke(M,{215.42,Y,138.},1.3,7.52,108.,I%3 ? Pine:Bottle);
        Stroke(M,{214.84,Y+2.1,138.},1.1,1.58,108.,Jade);
    }
    for (double H:{93.,169.}) Stroke(M,{213.,0.,H},4.,85.,3.5,Elm);
    for (double D:{-1.,1.})
        Tube(M,Brass,.32,8,0.,{{212.,26.*D,169.},{211.,8.*D,139.}});
    Shell(M,{213.,0.,132.},Axis::Face,51.,16.,3.,1.68,Porcelain,4,.41);
    Print(M,{209.89,0.,132.},U"ЗАКРЫТО",5.72,Wine,false);
    for (double H:{95.,128.}) Disk(M,{221.67,48.,H},3.36,4.76,Brass);
    Tube(M,Gilt,1.73,13,5.41,{{219.,48.,95.},{208.,48.,95.},{208.,48.,128.},{219.,48.,128.}});
    for (double Y:{-44.,44.})
        Tube(M,Brass,.91,8,0.,{{220.,Y,78.},{220.,Y,197.}});
    Stroke(M,{199.,0.,3.5},62.,124.,7.,Mortar);
    Stroke(M,{172.,0.,6.81},9.,122.,1.22,Alloy);
    for (int I=0;I<6;++I) Stroke(M,{179.+5.1*I,0.,7.03},3.26,113.,.97,Rubber);
    CallBox(M);
}

// Сушёная рыба на крючках. Ось профиля повёрнута по вертикали,
// спинка тёмная, брюхо светлее, плавники и хвост отдельными пластинами.
inline void Fish(Mesh& M,double Y,int I)
{
    const auto Skin=I%3==0 ? Brass:Alloy;
    const auto K=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,4,{{0.,.37,-48.,Dull},{1.2,2.21,-32.,Skin},{5.,3.56,-14.,Skin},
        {6.2,3.68,13.,Nickel},{7.,4.21,-20.,Skin},{12.41,4.92,0.,Skin},{18.,3.97,12.,Skin},
        {25.,1.63,24.,Skin},{28.,1.,36.,Skin}});
    for (auto J=K;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        V.Position[0]*=.51f;
        const auto N=Unit({V.Normal[0]/.51,V.Normal[1],V.Normal[2]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
        const double T=.8+.11*V.Position[1];
        for (int L=0;L<3;++L) V.Color[L]=std::uint8_t(std::min(255.,V.Color[L]*T));
    }
    for (double D:{-1.,1.})
    {
        Tube(M,Dull,.92,7,2.,{{0.,D*.41,26.47},{0.,D*3.1,30.61},{0.,D*4.19,34.}});
        Tube(M,Brass,.75,7,2.,{{0.,D*.31,26.47},{0.,D*1.19,30.},{0.,D*2.71,32.}});
    }
    Disk(M,{-1.,-.68,3.94},1.03,.81,Brass,3);
    Disk(M,{-1.77,-.68,3.94},.73,.32,Glass,3);
    for (int J=0;J<6;++J)
    {
        const double H=9.+2.37*J;
        Pen{M,{-2.58,0.,H}}.Line(.25,Trim,{{-2.41,0.},{-1.02,.74},{1.,.12}});
    }
    const double H=134.+4.*std::cos(I*2.9);
    Yaw(M,K,{205.,Y,H},17.*std::sin(2.*I));
    Tube(M,Nickel,.39,7,2.,{{205.,Y,179.},{205.,Y,H+28.1},{201.,Y,H+28.1},{201.,Y,H+33.}});
}

inline void Shelf(Mesh& M,double Y,double W,Finish F)
{
    Stroke(M,{226.,Y,128.},9.,W,138.,Mirror);
    Stroke(M,{201.,Y,55.},55.,W,99.,F);
    for (int I=0;I<12;++I)
        Stroke(M,{173.,Y+(I-5.5)*W/12.,54.},3.,W/12.-.72,91.,I%3 ? F:Shade(F,.79));
    Stroke(M,{200.,Y,102.},68.,W+3.,6.,Alloy);
    Stroke(M,{169.,Y,101.69},8.,W+4.,1.47,Brass);
    for (double D:{-1.,1.}) Stroke(M,{Y==119. ? 218.:199.,Y+D*W*.5,152.},Y==119. ? 20.:58.,5.,96.,F);
    Stroke(M,{202.,Y,193.},62.,W+6.,12.,F);
    Stroke(M,{192.,Y,186.},23.,W-19.,2.41,Lit);
}

inline void Catch(Mesh& M)
{
    Shelf(M,-330.,244.,Blue);
    Tube(M,Alloy,1.36,12,0.,{{205.,-451.,179.},{205.,-209.,179.}});
    for (int I=0;I<12;++I) Fish(M,-440.+20.*I,I);
    for (int I=0;I<3;++I)
    {
        const double Y=-407.+77.*I;
        for (double S:{-1.,1.})
        {
            Stroke(M,{192.+S*17.,Y,110.},2.,69.,10.,Ash);
            Stroke(M,{192.,Y+S*34.,110.},35.,2.,10.,Elm);
        }
        // Невысокие жестяные банки с отблеском на закатанном шве.
        for (int J=0;J<5;++J)
        {
            M.Part({181.,Y+12.*(J-2),105.},Axis::Top,0.,0.,4,{{0.,5.37,-73.,Trim},
                {1.,5.41,21.,Nickel},{1.2,5.25,70.,Steel},{10.1,5.21,0.,I==0 ? Berry:I==1 ? Teal:Blue},
                {10.25,5.47,-51.,Nickel},{11.,5.47,21.,Nickel},{11.29,5.17,73.,Steel},{11.21,4.9,123.,Alloy}});
            Disk(M,{176.,Y+12.*(J-2),109.},2.41,.23,Paper,3);
        }
        Stroke(M,{172.,Y,110.},5.,38.,8.56,Paper);
        Print(M,{169.34,Y,110.},I==0 ? U"ИКРА":I==1 ? U"САЛАКА":U"КИЛЬКА",4.71,Wine,false);
    }
}

// За прилавком антикварная латуневая керосинка, лоции, судовой штурвал.
inline void Antiques(Mesh& M)
{
    Shelf(M,-106.,78.,Teal);
    Shelf(M,119.,52.,Pine);
    Stroke(M,{196.,-106.,137.},56.,78.,3.,Ash);
    Noise G{0x379fu};
    double Y=-140.;
    for (int I=0;I<14;++I)
    {
        const double H=16.+G.Next()*12.,W=2.31+G.Next()*2.52;
        const auto Cover=I%3 ? I%2 ? Elm:Bottle:Wine;
        const double X=184.+G.Next()*2.8;
        Shell(M,{X+23.,Y+W*.5,105.+.5*H},Axis::Face,W,H,23.,.77,Cover,2,.71);
        for (double T:{2.,4.,H-7.,H-4.})
            Stroke(M,{X,Y+W*.5,105.+T},.41,W-.36,.46,Brass);
        Y+=W+.16;
    }
    M.Part({193.,-106.,138.5},Axis::Top,0.,0.,9,{{0.,10.,-51.,Dull},{1.51,10.2,19.,Brass},
        {4.4,8.,42.,Brass},{5.1,5.7,72.,Dull},{7.3,6.4,7.,Brass},{9.7,4.27,36.,Brass},
        {10.1,6.,-41.,Lamp},{14.1,7.31,-12.,Lamp},{18.,7.26,21.,Amber},{23.5,5.74,13.,Lamp},
        {24.,8.11,-70.,Dull},{25.,8.23,0.,Brass},{29.,4.2,41.,Brass},{32.6,4.21,0.,Dull},
        {33.,5.,-66.,Brass},{35.,4.6,41.,Brass},{36.31,2.71,81.,Dull}});
    for (double D:{-1.,1.})
    {
        Tube(M,Dull,1.29,10,4.,{{193.,-106.+D*6.,142.},{193.,-106.+D*10.,147.},
            {193.,-106.+D*10.,163.},{193.,-106.+D*3.,168.}});
        Tube(M,Brass,.4,7,0.,{{187.,-106.+D*4.7,148.},{186.,-106.-D*4.7,162.}});
    }
    Tube(M,Brass,.39,8,5.,{{193.,-116.,161.},{193.,-118.,182.},{193.,-94.,182.},{193.,-96.,161.}});
    constexpr double Centre=147.;
    Disk(M,{220.,119.,Centre},5.36,26.,Brass,6);
    Disk(M,{194.2,119.,Centre},4.86,1.42,Gilt,6);
    Screw(M,{192.85,119.,Centre},2.67);
    const auto Hub=[](double A,double R){return Point{198.,119.+R*std::sin(A),147.+R*std::cos(A)};};
    for (int I=0;I<36;++I)
    {
        const double A=Pi*I/18.;
        Tube(M,Elm,2.31,10,0.,{Hub(A,15.47),Hub(A+Pi/18.,15.47)});
        if (I%6) continue;
        Tube(M,Scratch,1.19,10,0.,{Hub(A,4.),Hub(A,21.82)});
        Tube(M,Brass,1.66,10,0.,{Hub(A,17.),Hub(A,18.84)});
        Tube(M,Ash,1.61,10,0.,{Hub(A,19.),Hub(A,23.31)});
    }
    Shell(M,{213.,0.,180.},Axis::Face,51.,12.,2.,1.21,Paper,3,.31);
    Print(M,{210.89,0.,180.},U"КАССА 02",5.1,Marine,false);
}

inline void Tackle(Mesh& M)
{
    Shelf(M,330.,246.,Wine);
    // Наборы лески на стержнях и цветные поплавки.
    for (int I=0;I<5;++I)
    {
        for (int J=0;J<3;++J)
        {
            const double Y=222.+I*16.,H=126.+J*19.;
            const Finish Cord=(I+J)%3==0 ? Jade:(I+J)%3==1 ? Alloy:Lace;
            M.Part({224.,Y,H},Axis::Face,0.,0.,4,{{0.,6.9,-82.,Wire},{2.,6.91,11.,Trim},
                {2.48,5.81,76.,Trim},{11.,5.81,0.,Cord},{11.45,6.9,-45.,Dull},{13.,6.91,16.,Steel},
                {13.46,4.63,88.,Paper},{13.47,2.22,90.,Ebony},{14.,1.42,74.,Alloy}});
        }
    }
    for (int I=0;I<4;++I)
    {
        const double Y=227.+I*23.;
        M.Part({183.,Y,105.},Axis::Top,0.,0.,5,{{0.,7.71,-74.,Steel},{11.31,8.13,-4.,Trim},
            {11.81,8.57,0.,Alloy},{12.57,8.13,61.,Nickel},{12.41,7.84,108.,Wire}});
        for (int J=0;J<5;++J)
        {
            const double H=116.6+3.1*std::sin(I*5.3+J*2.1);
            const Finish Coat=J%3 ? Saffron:Berry;
            M.Part({181.+6.*(J%2),Y+5.51*(J/2-1),H},Axis::Top,0.,0.,3,{
                {-9.,.53,-67.,Wire},{3.5,.56,0.,Wire},{5.,1.73,-22.,Pine},{8.,1.98,0.,Pine},
                {10.,1.86,12.,Snow},{12.,1.42,26.,Coat},{13.22,.39,51.,Coat},
                {17.,.39,0.,Wire},{20.,.4,0.,Scarlet}});
        }
    }
    // Телескопы удерживаются в стойке. Удилища с обмоткой, обоймами
    // и верхними кольцами. Подсак с мелкой сеткой на задней стенке.
    for (int J=0;J<6;++J)
    {
        const double Y=346.+J*17.,H=179.-4.*std::cos(1.9*J);
        M.Part({194.,Y,105.},Axis::Top,0.,0.,5,{{0.,2.7,-38.,Trim},{2.,2.62,0.,Alloy},
            {16.,2.24,0.,Rubber},{18.,2.27,0.,Brass},{21.,2.11,0.,Wire},{24.,2.,0.,Alloy},
            {29.,2.,0.,Rubber},{38.,1.6,0.,J%2 ? Wine:Blue},{39.,1.68,0.,Alloy},
            {46.,1.48,0.,Bakelite},{53.,1.35,0.,J%2 ? Berry:Gilt},{H-105.,.89,12.,Wire}});
        Tube(M,Nickel,.39,8,1.93,{{193.,Y,H-2.5},{191.,Y+4.,H-1.},{197.,Y+4.,H-1.},{195.,Y,H-2.}});
        if (J%2) continue;
        Stroke(M,{190.,Y,126.},6.4,2.,6.,Alloy);
        Disk(M,{188.,Y,126.},5.2,6.,Wire,5);
        Disk(M,{182.,Y,126.},4.31,2.,Alloy,5);
        Tube(M,Brass,.67,8,1.4,{{180.,Y,126.},{178.,Y+6.,130.},{175.,Y+6.,130.}});
    }
    Stroke(M,{194.,389.,111.},19.,115.,12.,Ash);
    Stroke(M,{194.,389.,116.},20.,115.,2.3,Brass);
    for (int J=-6;J<=6;++J)
    {
        const double T=J*3.92,H=std::sqrt(25.*25.-T*T);
        Tube(M,Sheet,.21,5,0.,{{217.,327.+T,158.-H},{217.,327.+T,158.+H}});
        Tube(M,Seam,.21,5,0.,{{217.29,327.-H,158.+T},{217.29,327.+H,158.+T}});
    }
    for (int J=0;J<32;++J)
    {
        const double A=Pi*J/16.,B=Pi*(J+1)/16.;
        Tube(M,Alloy,1.32,7,0.,{{217.,327.+25.*std::cos(A),158.+25.*std::sin(A)},
            {217.,327.+25.*std::cos(B),158.+25.*std::sin(B)}});
    }
    Tube(M,Trim,1.97,9,0.,{{217.,327.,133.},{217.,327.,105.}});
}

inline void Flask(Mesh& M)
{
    // Вмятина проходит по сетке цилиндра. Нормаль взята с производных
    // смещённой поверхности, поэтому блик гнётся вместе с металлом.
    constexpr int Sides=48,Rows=25;
    const auto K=Mesh::Index(M.Vertices.size());
    const auto At=[](double A,double Z)
    {
        const double H=Z-19.-1.83*std::sin(A);
        const double R=5.42-1.09*std::exp(-.216*H*H-6.81*(1.-std::cos(A)));
        return Point{177.-R*std::cos(A),103.+R*std::sin(A),105.+Z};
    };
    for (int J=0;J<=Rows;++J)
        for (int I=0;I<Sides;++I)
        {
            const double A=2.*Pi*I/Sides,H=2.+22.*J/Rows;
            const Point V=Minus(At(A,H+.01),At(A,H-.01)),U=Minus(At(A+.001,H),At(A-.001,H));
            M.Add(At(A,H),Unit(Cross(V,U)),J%6==0 ? Shade(Alloy,1.02):Alloy);
            if (!J) continue;
            const auto L=K+J*Sides+I,R=K+J*Sides+(I+1)%Sides;
            M.Indices.insert(M.Indices.end(),{L-Sides,R-Sides,L,L,R-Sides,R});
        }
    M.Part({177.,103.,105.},Axis::Top,0.,0.,12,{{0.,5.1,-74.,Wire},{.64,5.51,0.,Pine},
        {2.,5.48,0.,Teal},{2.09,5.29,75.,Steel}});
    M.Part({177.,103.,105.},Axis::Top,0.,0.,12,{{24.,5.42,-20.,Alloy},{25.,5.13,29.,Nickel},
        {26.72,4.31,48.,Nickel},{27.11,4.96,-49.,Brass},{31.78,4.88,9.,Teal},
        {32.12,4.47,68.,Pine},{32.16,2.32,91.,Teal}});
    Tube(M,Bakelite,1.17,12,2.71,{{177.,108.,111.},{177.,113.91,111.},
        {177.,113.91,126.},{177.,108.,126.}});
    for (double Z:{111.,126.})
        Stroke(M,{177.,108.36,Z},3.94,2.28,2.93,Nickel);
}

inline void Row(Mesh& M)
{
    Stroke(M,{241.,0.,150.},22.,990.,300.,Mortar);
    for (int I=-1;I<=1;++I)
    {
        const double Y=330.*I;
        const auto Base=I<0 ? Marine:I>0 ? Wine:Teal;
        Stroke(M,{228.,Y,105.},6.,328.,210.,Base);
        for (int J=0;J<29;++J)
        {
            const double H=6.+J*10.34;
            for (double D:{-1.,1.})
                Stroke(M,{225.,Y+D*142.,H},6.,42.,9.94,Shade(Base,1.+.16*std::cos(H*.43)));
        }
        for (double D:{-1.,1.})
        {
            Stroke(M,{218.,Y+D*159.,149.},21.,9.,298.,Elm);
            Stroke(M,{206.,Y+D*159.,149.},4.52,5.7,295.,Ash);
            Tube(M,Steel,1.99,8,0.,{{213.,Y+D*157.,234.},{160.,Y+D*157.,298.}});
            for (double H:{16.,87.,184.,258.}) Screw(M,{203.88,Y+D*159.,H},1.14);
        }
        Stroke(M,{197.,Y,303.},88.,330.,6.,Base);
        Stroke(M,{156.,Y,304.},6.34,329.,11.47,Alloy);
        Stroke(M,{156.,Y,305.},6.61,319.,5.46,Base);
        for (int J=-15;J<=15;++J)
            Stroke(M,{200.,Y+10.41*J,307.},87.,4.6,2.94,Shade(Base,1.21));
        Shell(M,{163.,Y,300.},Axis::Bottom,97.,14.,3.7,2.1,Alloy,3,.61);
        Shell(M,{163.,Y,296.41},Axis::Bottom,91.,9.2,1.61,1.1,I==0 ? Lamp:Lit,3,.39);
        Tube(M,Wire,.85,7,8.,{{170.,Y,298.},{212.,Y,298.},{212.,Y+104.,298.},{229.,Y+104.,279.}});
        Sign(M,I);
    }
    for (double S:{-1.,1.})
    {
        Tube(M,Trim,3.51,12,14.,{{156.,489.*S,304.},{156.,489.*S,264.},{191.,489.*S,224.},
            {191.,489.*S,31.},{169.,489.*S,9.}});
        for (double Z:{52.,137.,197.}) Stroke(M,{209.,489.*S,Z},39.,5.,4.2,Steel);
    }
}

inline void Background(Mesh& M)
{
    Noise G{19784};
    Stroke(M,{337.,0.,275.},23.,2600.,550.,Brick);
    Stroke(M,{310.,0.,327.},37.,2600.,17.,Plaster);
    Stroke(M,{305.,0.,519.},51.,2600.,13.,Mortar);
    for (int I=-6;I<=6;++I)
    {
        const double Y=196.*I;
        const auto Pane=I==2 || I==-3 ? Dull:Mirror;
        Stroke(M,{321.,Y,422.},15.,141.,137.,Wire);
        for (double D:{-1.,1.})
        {
            Stroke(M,{313.,Y+D*33.,422.},9.,61.,126.,Pane);
            Stroke(M,{308.,Y+D*33.,447.},5.,62.,5.,Elm);
            Stroke(M,{312.,Y+D*69.,422.},11.,7.,140.,Mortar);
        }
        Stroke(M,{302.,Y,353.},48.,158.,8.,Alloy);
    }
    for (double S:{-1.,1.})
    {
        const auto Colour=S>0. ? Pine:Marine;
        Stroke(M,{301.,890.*S,150.},76.,820.,300.,Shade(Colour,.77));
        Stroke(M,{245.,890.*S,249.},109.,820.,8.,Colour);
        Stroke(M,{245.,890.*S,6.},114.,820.,12.,Mortar);
        Stroke(M,{191.,890.*S,249.},6.,820.,18.,Steel);
        for (int J=0;J<3;++J)
        {
            const double Y=S*(625.+266.*J);
            Stroke(M,{257.,Y,126.},13.,237.,213.,Elm);
            Stroke(M,{249.,Y,132.},6.,224.,193.,Mirror);
            for (int K=-5;K<=5;++K)
            {
                Stroke(M,{243.,Y+20.*K,132.},7.,2.54,193.,Trim);
                for (double H:{89.,162.})
                {
                    const double Tall=18.+37.*G.Next();
                    Stroke(M,{244.,Y+20.*K+8.,H+Tall*.5},6.,12.,Tall,K%3 ? Ash:Plaster);
                }
            }
            for (double Z:{87.,161.,221.}) Stroke(M,{235.,Y,Z},29.,228.,6.,Elm);
            Stroke(M,{204.,Y,242.},13.,92.,5.,J==0 ? Lit:Porcelain);
            for (double D:{-1.,1.})
                Stroke(M,{209.,Y+D*118.,124.},16.,13.,246.,Colour);
            // Склад зачехлённых ящиков и решетчатая тара у соседей.
            for (int K=0;K<(J==0 ? 2:4);++K)
            {
                const double X=202.+G.Next()*3.,Z=28.+K*32.;
                Stroke(M,{X,Y+44.,Z},47.,75.,31.36,K%2 ? Ash:Plaster);
                for (int N=-2;N<=2;++N) Stroke(M,{X-24.,Y+44.+14.51*N,Z},2.,4.,29.,Elm);
                for (double D:{-1.,1.}) Stroke(M,{X-25.,Y+44.,Z+D*11.7},3.,77.,6.,Silk);
            }
        }
    }
}

// Обратные планы на обоих друзей смотрят на другой край рыночного двора.
// Канавка, тара и прилавки находятся целиком за границей общей панорамы.
inline void ReturnRow(Mesh& M)
{
    const auto K=M.Vertices.size();
    Stroke(M,{1040.,-309.,280.},80.,1280.,560.,Mortar);
    Stroke(M,{983.,-348.,329.},42.,1205.,16.,Plaster);
    Stroke(M,{974.,-348.,509.},62.,1204.,22.,Elm);
    for (int I=0;I<6;++I)
    {
        const double Y=139.-I*193.;
        Stroke(M,{998.,Y,421.},18.,138.,141.,Wire);
        for (double S:{-1.,1.})
        {
            Stroke(M,{987.,Y+S*33.,421.},11.,59.,126.,(I==1 || I==3) ? Dull:Mirror);
            Stroke(M,{979.,Y+S*33.,449.},7.,62.,7.,Ash);
            Stroke(M,{989.,Y+S*69.,417.},24.,9.,150.,Plaster);
        }
        Stroke(M,{977.,Y,349.},52.,155.,9.,Alloy);
    }
    Stroke(M,{963.,-350.,258.},105.,1200.,12.,Teal);
    Stroke(M,{913.,-350.,259.},8.,1200.,17.,Steel);
    Stroke(M,{948.,-350.,4.},130.,1200.,8.,Mortar);
    Noise G{10265};
    for (int I=0;I<3;++I)
    {
        const double Y=-90.-375.*I;
        Stroke(M,{941.,Y,249.},21.,128.,9.,Alloy);
        Stroke(M,{941.,Y,244.},14.,119.,3.,I==0 ? Lamp:Lit);
        Stroke(M,{996.,Y+57.,133.},15.,307.,216.,I==1 ? Marine:Elm);
        Stroke(M,{984.,Y+57.,133.},12.,294.,201.,Mirror);
        for (int J=0;J<11;++J)
        {
            const double U=Y-76.+J*26.5;
            if (I==1)
                Stroke(M,{976.,U,133.},11.,25.,204.,J%3 ? Alloy:Steel);
            else
            {
                for (double H:{54.,112.,170.})
                {
                    const double Height=12.+G.Next()*34.;
                    Stroke(M,{970.,U,H+Height*.5},23.,20.,Height,J%3==0 ? Dull:J%3==1 ? Teal:Silk);
                }
                Stroke(M,{953.,U,133.},4.,3.,202.,Trim);
            }
        }
        for (double H:{52.,110.,168.,226.}) Stroke(M,{964.,Y+57.,H},38.,299.,5.,Ash);
        for (double D:{-1.,1.})
        {
            Stroke(M,{944.,Y+57.+D*156.,129.},18.,17.,247.,Teal);
            Stroke(M,{944.,Y+57.+D*156.,34.},21.,20.,51.,Trim);
        }
        Stroke(M,{967.,Y+57.,292.},67.,338.,48.,I==1 ? Wine:Pine);
        Print(M,{933.,Y+57.,292.},I==0 ? U"ТАРА":I==1 ? U"СКЛАД":U"КРУПЫ",21.,Ivory,false);
        for (int J=0;J<2;++J) for (int L=0;L<2+J+I%2;++L)
        {
            const double X=917.-G.Next()*4.,U=Y+26.+J*68.+G.Next()*3.,H=8.+31.*L;
            const Finish Plastic=J==0 ? Wine:Teal;
            Stroke(M,{X,U,H+1.5},48.,63.,3.,Pine);
            for (double S:{-1.,1.})
            {
                Stroke(M,{X,U+S*30.,H+15.},44.,3.,30.,Plastic);
                for (double Z:{7.,15.,26.})
                    Stroke(M,{X+S*23.,U,H+Z},3.,63.,Z==26. ? 9.:5.,Plastic);
                for (int R=-1;R<=1;++R)
                    Stroke(M,{X+S*23.,U+R*21.,H+15.},4.,3.,30.,Plastic);
            }
        }
    }
    Yaw(M,K,{},-90.);
    Stroke(M,{-963.,-670.,284.},46.,850.,568.,Brick);
    for (int I=0;I<12;++I) Stroke(M,{-938.,-444.-I*47.,148.},12.,43.,296.,Elm);
    for (double H:{54.,228.,304.}) Stroke(M,{-929.,-699.,H},14.,555.,14.,Dull);
}

inline void Yard(Mesh& M)
{
    Noise G{0x3801u};
    constexpr int NX=55,NY=106;
    const auto Start=Mesh::Index(M.Vertices.size());
    for (int I=0;I<=NX;++I) for (int J=0;J<=NY;++J)
    {
        const double X=-940.+I*1170./NX+(I && I<NX ? 9.*(G.Next()-.5):0.);
        const double Y=-1300.+J*2600./NY+(J && J<NY ? 12.*(G.Next()-.5):0.);
        const double A=std::sin(.021*X-.014*Y)*std::cos(.008*X+.031*Y);
        const double Track=std::abs(X+81.-57.*std::cos(.0041*Y));
        const double Wet=std::clamp(.23+.36*A+.24*G.Next()+.44*std::exp(-.00061*Track*Track),.0,1.);
        const double K=.78+.21*G.Next()+.16*std::cos(.13*X-.21*Y);
        const auto Stone=Finish{0x262525,float(.94-.64*Wet),.009f};
        M.Add({X,Y,0.},Unit({(G.Next()-.5)*.08,(G.Next()-.5)*.08,1.}),Shade(Stone,K*(1.-Wet*.66)));
        if (!I || !J) continue;
        const auto B=Start+I*(NY+1)+J,C=B-NY-1;
        M.Indices.insert(M.Indices.end(),{C-1,B,B-1,C-1,C,B});
    }
    // Водоотвод с вертикальными пазами перед лавками.
    for (int K=-9;K<=9;++K)
    {
        const double Y=50.*K;
        Stroke(M,{157.,Y,.31},12.,49.42,.62,Trim);
        for (int J=-5;J<=5;++J) Stroke(M,{157.,Y+J*4.31,.61},9.4,2.06,.14,Wire);
    }
}
}

inline Mesh Stage()
{
    Mesh M;
    M.Vertices.reserve(110000);
    M.Indices.reserve(384000);
    Detail::Yard(M);
    Detail::Background(M);
    Detail::ReturnRow(M);
    Detail::Row(M);
    Detail::Door(M);
    Detail::Catch(M);
    Detail::Antiques(M);
    Detail::Flask(M);
    Detail::Tackle(M);
    return M;
}
}
