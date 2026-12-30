// №36. Ночной показ у ДК. Постановочная площадка в локальных сантиметрах UE.
// Фасад обращён к −X, продольная ось машин вдоль Y, уровень покрытия Z=0.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaSpot::Set
{
using PosadkaStory::Handset::Mesh;
inline constexpr double Lift=136.;
inline constexpr PosadkaStory::Handset::Point Rest(bool Guest)
{
    return {90.,Guest ? 641.:-641.,104.};
}

namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
constexpr Finish
    Sand{0x957655,.87f,0.f},Lime{0xc5b28e,.85f,0.f},Chalk{0xd7c8b0,.77f,.01f},
    WetRock{0x08090a,.24f,.005f},Dust{0x755e45,.93f,0.f},Slate{0x343b3f,.76f,0.f},Gravel{0x4a5055,.85f,.01f},
    Pewter{0x77868b,.33f,.84f},Cobalt{0x092333,.38f,.07f},SteelBlue{0x19343e,.37f,.04f},
    Evening{0x07151c,.14f,.12f},Sky{0x263a42,.16f,.13f},
    Aqua{0x0aafa6,.62f,.01f},Sun{0xf26d13,.61f,.02f},
    Ice{0xbde9fe,.18f,.14f},Warm{0xffcc76,.24f,.12f},Web{0x020508,.79f,0.f};

inline Finish Tint(Finish Base,double K)
{
    auto Channel=[&](int Shift)
    {
        return unsigned(std::clamp(((Base.RGB>>Shift)&255u)*K,0.,255.))<<Shift;
    };
    return {Channel(16)|Channel(8)|Channel(0),Base.Rough,Base.Metal};
}

inline void Quad(Mesh& M,Point A,Point B,Point C,Point D,Finish F)
{
    const auto I=Mesh::Index(M.Vertices.size());
    const Point N=Unit(Cross(Minus(C,A),Minus(D,B)));
    for (auto P:{A,B,C,D}) M.Add(P,N,F);
    M.Indices.insert(M.Indices.end(),{I,I+2,I+1,I,I+3,I+2});
}

// Композиция букв в долях высоты. Вывеска ДК и нанесённый по трафарету
// знак клуба имеют общий наклон, дополнительный вынос у нижнего края «Д».
inline void Sign(Mesh& M,Point At,std::u32string_view Caption,double H,Finish F,double Lean=0.)
{
    const double K=H*.1;
    for (std::size_t I=0;I<Caption.size();++I)
    {
        const auto Begin=M.Vertices.size();
        const Pen P{M,{}};
        switch (Caption[I])
        {
        case U'Б':
            P.Line(1.41,F,{{6.35,5.},{.1,5.},{.1,-5.},{4.71,-5.},{5.94,-3.71},{5.94,-1.1},{4.64,.12},{.1,.12}});
            break;
        case U'П': P.Line(1.41,F,{{0.,-5.68},{0.,5.},{6.,5.},{6.,-5.68}});break;
        case U'Н':
            P.Line(1.41,F,{{0.,5.67},{0.,-5.67}});
            P.Line(1.41,F,{{6.,5.67},{6.,-5.67}});
            P.Line(1.29,F,{{0.,.06},{6.,.06}});
            break;
        case U'Д':
            P.Line(1.24,F,{{-.24,-4.36},{.91,-1.81},{1.61,5.},{5.5,5.},{5.5,-4.36}});
            P.Line(1.24,F,{{-1.,-6.19},{-1.,-4.27},{6.65,-4.27},{6.65,-6.19}});
            break;
        case U'У':
            P.Line(1.29,F,{{-.17,5.51},{2.98,-.67}});
            P.Line(1.29,F,{{6.21,5.46},{1.63,-4.09},{.65,-5.},{-.39,-5.}});
            break;
        case U'Ы':
            P.Line(1.22,F,{{-.49,5.65},{-.49,-5.},{2.57,-5.},{3.39,-3.91},{3.39,-1.25},{2.64,-.29},{-.49,-.29}});
            P.Line(1.22,F,{{6.,5.65},{6.,-5.65}});break;
        case U'Э':
            P.Line(1.25,F,{{-.08,2.92},{1.11,4.6},{2.17,5.},{4.35,5.},{5.8,3.31},{5.9,-2.96},
                {4.42,-4.87},{1.7,-5.},{.14,-3.37}});
            P.Line(1.21,F,{{1.48,.12},{5.9,.12}});break;
        default: P.Text(Caption.substr(I,1),10.,F);break;
        }
        const bool Own=std::u32string_view(U"БПНДУЫЭ").find(Caption[I])!=std::u32string_view::npos;
        for (auto J=Begin;J<M.Vertices.size();++J)
        {
            auto* V=M.Vertices[J].Position;
            V[0]=float(At.X);
            V[1]=float(At.Y+K*(V[1]-(Own ? 3.:0.)+10.1*(double(I)-.5*(Caption.size()-1))+Lean*V[2]));
            V[2]=float(At.Z+K*V[2]);
        }
    }
}

// Тёмный асфальт. Пятна просохших участков, матовый накат в двух колеях,
// остатки краски и латки входят в единую плоскость. В зоне колёс нет декалей
// поверх основной сетки и нет выступов. Влага меняет и цвет, и шероховатость.
inline void Asphalt(Mesh& M)
{
    Noise Seed{0x315f21u};
    std::vector<double> Rows{-1100.};
    for (double X=-1080.;X<=420.;X+=20.)
    {
        if (X==-240. || X==60.) Rows.push_back(X-8.5);
        Rows.push_back(X);
    }
    Rows.push_back(450.);
    const auto Col=[](int I){return I*20.-960.;};
    using Index=Mesh::Index;
    constexpr Index Width=97;
    const auto Start=Index(M.Vertices.size());
    for (double A:Rows) for (Index J=0;J<Width;++J)
    {
        // Общая сетка без швов. Кромка разметки и край стоянки не дрожат.
        const double L=Col(J);
        const bool Limit=A==-1100. || A==450. || std::abs(A+244.)<19. || std::abs(A-56.)<19.;
        const double X=A+(Limit ? 0.:9.*(Seed.Next()-.5));
        const double Y=L+(std::abs(L)==960. || std::abs(std::abs(L)-550.)<12. ? 0.:9.*(Seed.Next()-.5));
        const double Waves=std::sin(.015*X+.013*Y)+.62*std::sin(.037*X-.022*Y)+
            .51*std::sin(.061*Y+.088*X)+.28*std::cos(.15*Y-.119*X);
        const double Wet=std::clamp(.4*Waves-.10,0.,1.);
        const double Track=std::abs(std::abs(X+78.-.00029*Y*Y)-70.);
        const double K=(1.-.51*Wet)*(1.-.39*std::exp(-.0023*Track*Track));
        Finish Base{0x12161a,float(.78-.58*Wet),.005f};
        if (X<-480. && X>-700. && Y<-127. && Y>-540.) Base={0x0e1112,.64f,0.f};
        const double U=Seed.Next()-.5,V=Seed.Next()-.5;
        M.Add({X,Y,0.},Unit({.064*U,.064*V,1.}),Tint(Base,K*(.91+.31*U+.13*V)));
    }
    const auto Paint=[&](Index J)
    {
        if (Seed.Next()<.21) return J;
        const auto [X,Y,Z]=M.Vertices[J].Position;
        M.Add({X,Y,Z},{0.,0.,1.},Tint({0x6c6b5c,.68f,.01f},.52+.51*Seed.Next()));
        return Index(M.Vertices.size()-1);
    };
    // Вырезаем щебень в тех же гранях. Даже в низком проезде камеры
    // белый скол не сливается с фоном из-за совпадающей глубины.
    const auto Facet=[&](Index A,Index B,Index C)
    {
        if (Seed.Next()>.203)
        {
            M.Indices.insert(M.Indices.end(),{A,B,C});
            return;
        }
        const auto Get=[&](Index I)
        {
            const auto [X,Y,Z]=M.Vertices[I].Position;
            return Point{X,Y,Z};
        };
        const double U=.13+.55*Seed.Next(),V=.08+(.81-U)*Seed.Next();
        const Point Centre=Plus(Scale(Get(A),U),Plus(Scale(Get(B),V),Scale(Get(C),1.-U-V)));
        const auto GrainStart=Index(M.Vertices.size());
        const double Size=.024+.092*Seed.Next();
        const auto Stone=Seed.Next()>.5 ? Tint(Gravel,.35+.55*Seed.Next()):WetRock;
        for (auto I:{A,B,C})
        {
            const double R=Size*(.58+.74*Seed.Next());
            const auto Chip=Plus(Centre,Scale(Minus(Get(I),Centre),R));
            auto Edge=M.Vertices[I];
            Edge.Position[0]=float(Chip.X);
            Edge.Position[1]=float(Chip.Y);
            M.Vertices.push_back(Edge);
            M.Add(Chip,{0.,0.,1.},Stone);
        }
        const auto D=GrainStart,E=D+2,F=D+4;
        M.Indices.insert(M.Indices.end(),{A,B,E,A,E,D,B,C,F,B,F,E,C,A,D,C,D,F,D+1,E+1,F+1});
    };
    for (Index I=1;I<Rows.size();++I)
    {
        const double A=Rows[I-1],B=Rows[I];
        for (Index J=0;J+1<Width;++J)
        {
            const double L=Col(J),R=Col(J+1);
            const bool Stripe=(B-A<9. && L>=-560. && R<=560. && std::abs(L)>60.) ||
                ((L==-560. || R==560.) && A>=-240. && B<=60.);
            const auto K=Start+(I-1)*Width+J;
            const auto P=Stripe ? Paint(K):K,Q=Stripe ? Paint(K+Width):K+Width;
            const auto U=Stripe ? Paint(K+Width+1):K+Width+1,V=Stripe ? Paint(K+1):K+1;
            if (Seed.Next()>.5) {Facet(P,U,Q);Facet(P,V,U);}
            else {Facet(P,V,Q);Facet(Q,V,U);}
        }
    }
}

// Латунные дуги на дверях и пара раздельных бликов в каждой фрамуге.
inline void Door(Mesh& M,double Y)
{
    Stroke(M,{427.,Y,191.},11.,178.,298.,Dust);
    Stroke(M,{420.5,Y,191.},9.,170.,290.,Cobalt);
    for (double S:{-1.,1.})
    {
        const double V=Y+39.5*S;
        Stroke(M,{414.,V,150.},5.,77.8,209.,SteelBlue);
        Stroke(M,{411.,V,150.},2.,74.6,204.,Cobalt);
        Stroke(M,{409.,V,78.},3.,61.,51.,SteelBlue);
        Stroke(M,{407.6,V,78.},1.,56.,46.,Cobalt);
        Stroke(M,{410.,V,177.},2.,61.,129.,Evening);
        const Pen LightLine{M,{408.87,V,177.}};
        LightLine.Line(2.1,Sky,{{-30.,-11.},{-2.,-4.},{30.,-2.}});
        LightLine.Line(.84,Trim,{{-30.,-6.},{-3.,.4},{12.,1.34}});
        for (double Z:{115.,181.,241.,294.})
            Stroke(M,{408.6,V,Z},2.,62.,3.,SteelBlue);
        for (double U:{-32.,32.})
        {
            Stroke(M,{408.79,V+U,177.},3.1,3.5,139.,SteelBlue);
            Stroke(M,{410.,V+U,292.},3.,4.,67.,SteelBlue);
        }
        Stroke(M,{409.,V,56.},2.,74.,15.,Trim);
        const double Handle=Y+6.15*S;
        for (double Z:{123.,165.})
            Disk(M,{408.,Handle,Z},3.8,2.,Brass,3);
        Tube(M,Gilt,1.26,10,4.1,{{406.4,Handle,123.},{396.,Handle,123.},
                                  {396.,Handle,165.},{406.4,Handle,165.}});
        Stroke(M,{413.14,V,292.},4.,63.,64.,Evening);
        const Pen Upper{M,{410.89,V,293.}};
        Upper.Line(3.7,Sky,{{-30.,6.},{30.,21.}});
        Upper.Line(1.31,SteelBlue,{{-30.,-12.},{30.,3.}});
    }
    Stroke(M,{410.,Y,255.},11.,167.,6.,SteelBlue);
    Stroke(M,{409.,Y,330.},13.,190.,12.,Lime);
    for (double S:{-1.,1.}) Stroke(M,{412.,Y+85.*S,186.},8.4,5.,285.,SteelBlue);
}

// Ствол из желобков с утолщением к низу. Соседние грани получают
// нормали по производной сечения, русты у основания отдельной точкой.
inline void Column(Mesh& M,double Y)
{
    const Point At{345.,Y,45.};
    Shell(M,At,Axis::Top,94.,94.,23.,3.,Gravel,2,1.6);
    M.Part(At,Axis::Top,0.,0.,10,{{22.,44.,-61.,Lime},{27.,44.,15.,Chalk},{29.,42.,42.,Lime},
        {31.,35.,65.,Lime},{34.,35.,35.,Dust},{37.,37.,-32.,Lime},{40.,37.,32.,Chalk},
        {42.,32.,71.,Lime},{45.,32.,0.,Sand}});
    constexpr int Count=96;
    const auto Sample=[](double A,double Z)
    {
        const double R=31.-.009*Z-.76*(1.-std::cos(16.*A));
        return Point{345.+R*std::cos(A),R*std::sin(A),Z};
    };
    for (double Z:{89.,206.,427.,514.})
    {
        const auto Base=Mesh::Index(M.Vertices.size());
        for (int J=0;J<Count;++J)
        {
            const double A=2.*Pi*J/Count;
            auto V=Sample(A,Z);
            const auto U=Minus(Sample(A+.001,Z),Sample(A-.001,Z));
            const auto N=Unit(Cross(U,Minus(Sample(A,Z+1.),V)));
            V.Y+=Y;
            const double K=(.948+.052*std::cos(16.*A))*(Z<90. ? .77:Z>510. ? .68:1.);
            M.Add(V,N,Tint(Chalk,K));
        }
        if (Z<90.) continue;
        for (int J=0;J<Count;++J)
        {
            const auto A=Base+J,B=Base+(J+1)%Count;
            M.Indices.insert(M.Indices.end(),{A-Count,B,B-Count,A-Count,A,B});
        }
    }
    M.Part(At,Axis::Top,0.,0.,10,{{466.,28.,-67.,Lime},{470.,28.,13.,Lime},{471.,31.,-40.,Sand},
        {474.,32.,12.,Lime},{475.,31.,41.,Lime},{481.,33.,-23.,Chalk},{485.,38.,-54.,Chalk},
        {486.,41.,-38.,Chalk},{490.,41.,19.,Chalk}});
    Shell(M,{345.,Y,534.},Axis::Top,88.,88.,12.,1.71,Lime,2,.79);
}

inline void Poster(Mesh& M,double S)
{
    const double Y=S*438.;
    const auto Accent=S<0. ? Aqua:Sun;
    Shell(M,{430.,Y,189.},Axis::Face,149.,204.,10.,4.,Trim,3,.54);
    Stroke(M,{419.3,Y,189.},2.,141.,196.,Felt);
    Stroke(M,{417.9,Y,189.},1.,132.,187.,S<0. ? Cobalt:Maroon);
    const Pen D{M,{417.22,Y,189.}};
    D.Line(9.,Accent,{{-66.,-67.},{66.,-42.}});
    D.Line(3.,Accent,{{-66.,-77.},{66.,-52.}});
    Sign(M,{416.9,Y,244.},S<0. ? U"РЭП":U"БПАН",24.,Chalk,.16);
    Sign(M,{416.86,Y,105.},U"ХАРОВСК",10.,Lime,.11);
    if (S<0.)
    {
        // Виниловая пластинка и дорожка с обрывом на блике.
        Disk(M,{417.32,Y,186.},36.,1.,Web,12);
        Disk(M,{416.35,Y,186.},13.46,1.,Aqua);
        Disk(M,{415.38,Y,186.},2.49,.34,Felt);
        const Pen Cut{M,{416.12,Y,186.}};
        for (int I=0;I<15;++I)
        {
            const double A=.41+I*.036;
            Cut.Line(.89,I%4 ? Lip:Trim,{{14.*std::cos(A),14.*std::sin(A)},{35.*std::cos(A),35.*std::sin(A)}});
            Cut.Line(.89,I%4 ? Lip:Trim,{{-14.*std::cos(A),-14.*std::sin(A)},{-35.*std::cos(A),-35.*std::sin(A)}});
        }
        for (int I=0;I<26;++I)
        {
            const double H=6.+19.*std::abs(std::sin(.61*I+.43)*std::cos(.32*I));
            D.Line(3.1,Lime,{{I*4.8-60.,85.-H*.5},{I*4.8-60.,85.+H*.5}});
        }
    }
    else
    {
        // Оригинальный силуэт на афише БПАН.
        D.Line(4.1,Sun,{{-57.,-17.},{-56.,6.},{-26.,12.},{-9.,26.},{25.,26.},{47.,11.},{57.,9.},{57.,-16.}});
        D.Line(2.7,Sun,{{-55.,-15.},{56.,-15.}});
        D.Line(1.12,Paper,{{-57.,6.},{56.,6.}});
        for (double U:{-32.,33.})
        {
            Disk(M,{416.94,Y+U,174.},14.91,.76,Web,6);
            Disk(M,{416.26,Y+U,174.},10.4,.6,Chalk,6);
            Disk(M,{415.71,Y+U,174.},7.08,.56,Gravel,6);
        }
        Sign(M,{416.94,Y,157.},U"35",13.,Lime,.14);
    }
    for (double U:{-69.,69.}) for (double V:{-96.,96.}) Disk(M,{418.51,Y+U,189.+V},1.2,1.,Nickel,3);
}

inline void Facade(Mesh& M)
{
    Stroke(M,{448.,0.,342.},36.,1880.,684.,Sand);
    Stroke(M,{424.,0.,21.},15.,1878.,42.,Slate);
    for (int I=0;I<3;++I)
    {
        const double X=266.+I*32.,Z=15.*I;
        Stroke(M,{(X+430.)*.5,0.,Z+7.5},430.-X,1772.-12.*I,15.,Slate);
        for (int J=-9;J<=9;++J)
        {
            const double W=(1771.-12.*I)/19.;
            Stroke(M,{X+15.,W*J,Z+13.7},33.7,W-.39,2.82,(J*7+I*2)%3 ? Gravel:Slate);
        }
    }
    for (double Y:{-180.,0.,180.}) Door(M,Y);
    for (double S:{-1.,1.})
    {
        Poster(M,S);
        for (double Outer:{309.,565.,808.}) Column(M,S*Outer);
        // Боковые оконные переплёты и крепёж воздухоотводов.
        const double Y=688.*S;
        Stroke(M,{426.,Y,258.},13.,165.,369.,Dust);
        Stroke(M,{418.,Y,258.},13.,153.,356.,Lime);
        Stroke(M,{410.,Y,257.},5.,137.,341.,Evening);
        for (int I=-3;I<=3;++I)
            Stroke(M,{406.,Y,257.+I*47.},6.,143.,4.,SteelBlue);
        for (int I=-1;I<=1;++I)
            Stroke(M,{405.2,Y+I*36.,257.},7.,5.,344.,SteelBlue);
        Stroke(M,{404.,Y,85.},25.,167.,9.,Chalk);
        for (double U:{381.,504.})
        {
            const double V=U*S;
            Tube(M,Brass,2.4,8,9.,{{431.,V,350.},{397.,V,350.},{397.,V,337.}});
            M.Part({397.,V,337.},Axis::Bottom,0.,0.,6,{
                {0.,6.,-12.,Dust},{4.,15.,-45.,Brass},{6.,15.,12.,Brass},
                {7.,9.4,77.,Warm},{31.,7.,5.,Light},{33.,9.,-26.,Brass},{35.,8.,35.,Brass}});
        }
        // Водосток со стаканом у отмостки и кольцами.
        Tube(M,Pewter,7.,12,16.,{{417.,905.*S,665.},{417.,905.*S,36.},{389.,905.*S,10.}});
        for (double H:{66.,255.,461.,627.})
            Tube(M,Trim,7.89,12,0.,{{417.,905.*S,H-3.},{417.,905.*S,H+3.}});
    }
    Stroke(M,{371.,0.,576.},130.,1742.,62.,Lime);
    Stroke(M,{369.,0.,551.},143.,1751.,9.,Chalk);
    Stroke(M,{372.,0.,609.},158.,1783.,13.,Chalk);
    Stroke(M,{369.,0.,620.},174.,1802.,11.,Lime);
    Stroke(M,{369.,0.,628.},179.,1809.,6.,Slate);
    for (int I=-18;I<=18;++I) Stroke(M,{310.,I*46.,600.},17.,18.,9.,Chalk);
    // Объёмный бордюр и утопленная тень букв.
    Sign(M,{305.78,1.4,574.},U"ДОМ КУЛЬТУРЫ",29.,Dust);
    Sign(M,{305.37,0.,576.},U"ДОМ КУЛЬТУРЫ",29.,Cobalt);
    Sign(M,{429.81,0.,358.},U"ХАРОВСК",22.,Grain);
    // Натяжной баннер с люверсами, стропами и финишной клеткой.
    Stroke(M,{342.,0.,444.},1.35,516.,104.,Web);
    for (double S:{-1.,1.})
    {
        for (double Z:{399.,489.})
        {
            Tube(M,Felt,.97,8,0.,{{342.,250.*S,Z},{344.,306.*S,Z+3.}});
            Disk(M,{341.28,250.*S,Z},3.2,1.,Pewter,3);
            Disk(M,{340.32,250.*S,Z},1.63,.61,Web,3);
        }
        for (int J=0;J<3;++J) for (int I=0;I<5;++I)
            if ((I+J)%2==0) Stroke(M,{341.,(186.+J*18.)*S,408.+I*18.},.87,18.,18.,I ? Ivory:Steel);
    }
    Stroke(M,{341.,0.,398.},.96,468.,2.1,Sun);
    Stroke(M,{341.,0.,490.},.96,468.,2.1,Aqua);
    Sign(M,{340.37,-54.,444.},U"БПАН",49.,Chalk,.22);
    Sign(M,{340.37,99.,444.},U"35",53.,Sun,.22);
}

inline void Speaker(Mesh& M,double S)
{
    const auto Begin=M.Vertices.size();
    // Деревянные басовые кабинеты с отдельным гофром диффузора,
    // угловыми защитами и фазоинверторами. Сверху пара СЧ и рупор.
    for (int I=0;I<2;++I)
    {
        const double Z=5.+72.*I;
        Shell(M,{0.,0.,Z},Axis::Top,91.,76.,71.,4.21,Ebony,4,1.19);
        Stroke(M,{-37.,0.,Z+35.5},3.,84.,65.,Panel);
        for (double U:{-40.,40.}) for (double V:{4.,66.})
            Stroke(M,{-36.78,U,Z+V},4.21,9.,6.,Trim);
        M.Part({-38.,0.,Z+40.},Axis::Face,0.,0.,12,{
            {0.,24.,-61.,Lip},{1.73,25.,11.,Wire},{2.4,24.,65.,Bakelite},{2.5,21.,90.,Web},
            {3.18,20.,43.,Rubber},{3.35,18.61,94.,Rubber},{2.55,17.1,123.,Foam},
            {1.51,9.52,100.,Bakelite},{2.11,8.4,52.,Lip},{3.21,6.,77.,Foam},{3.66,3.,85.,Foam}});
        for (double U:{-25.,25.})
        {
            Disk(M,{-38.5,U,Z+11.},6.,1.36,Wire,4);
            Disk(M,{-39.79,U,Z+11.},5.1,.82,Felt,4);
        }
        for (int J=0;J<12;++J)
        {
            const double A=J*Pi/6.;
            Disk(M,{-40.32,23.*std::cos(A),Z+40.+23.*std::sin(A)},.7,.54,Steel,2);
        }
    }
    for (double U:{-35.,35.}) for (double V:{-29.,29.})
        Tube(M,Rubber,4.5,10,0.,{{V,U,0.},{V,U,5.6}});
    Shell(M,{0.,0.,149.},Axis::Top,61.,58.,77.,3.88,Panel,4,.81);
    Stroke(M,{-29.,0.,188.},2.,55.,69.,Ebony);
    Disk(M,{-29.81,0.,177.},18.,1.41,Wire);
    Disk(M,{-31.12,0.,177.},16.96,.77,Foam);
    Disk(M,{-31.81,0.,177.},6.,1.,Lip);
    for (int J=0;J<4;++J) Stroke(M,{-30.-.51*J,0.,209.},1.16,47.-J*10.,19.-J*5.,J==3 ? Felt:Tint(Lip,1.-.22*J));
    Yaw(M,Begin,{198.,701.*S,0.},S*13.);
}

inline void Projector(Mesh& M,Point At,double YawDeg,double PitchDeg,Finish Lens)
{
    const auto Start=M.Vertices.size();
    M.Part({},Axis::Face,0.,0.,8,{{-18.,9.,-71.,Lip},{-16.,11.,-35.,Panel},{-7.,11.,0.,Panel},
        {-6.,13.,-67.,Trim},{10.,13.,0.,Bakelite},{12.,14.,-38.,Trim},{14.,14.,32.,Wire},
        {15.,13.,51.,Wire},{15.,11.91,94.,Panel},{12.,11.5,151.,Pewter},{11.91,10.48,102.,Web}});
    for (double D:{-13.,-10.,-7.}) Disk(M,{D,0.,0.},11.6,1.28,Lip,6);
    for (int I=0;I<7;++I)
    {
        const double A=I*Pi/3.,R=I ? 6.72:0.;
        M.Part({-12.,R*std::cos(A),R*std::sin(A)},Axis::Face,0.,0.,4,{
            {0.,3.16,-76.,Nickel},{.74,3.,29.,Steel},{.91,2.62,63.,Lens},{1.31,1.61,78.,Lens}});
    }
    for (double S:{-1.,1.}) Tube(M,Pewter,2.2,10,0.,{{0.,12.*S,0.},{0.,18.*S,0.}});
    const double C=std::cos(PitchDeg*Pi/180.),S=std::sin(PitchDeg*Pi/180.);
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        for (auto* P:{V.Position,V.Normal})
        {
            const double X=P[0],Z=P[2];
            P[0]=float(C*X-S*Z);P[2]=float(S*X+C*Z);
        }
    }
    Tube(M,Wire,1.32,9,4.,{{0.,-16.,0.},{0.,-16.,24.},{0.,16.,24.},{0.,16.,0.}});
    Yaw(M,Start,At,YawDeg);
}

inline void Rig(Mesh& M,double S)
{
    const double Y=842.*S;
    Shell(M,{158.,Y,0.},Axis::Top,94.,96.,7.21,4.,Wire,4,.79);
    for (double D:{-25.,25.}) for (double Side:{-25.,25.})
        Tube(M,Pewter,2.41,10,0.,{{158.+D,Y+Side,7.},{158.+D,Y+Side,428.}});
    for (int I=0;I<7;++I)
    {
        const double H=8.+I*60.,V=I%2 ? 25.:-25.;
        for (double K:{-25.,25.})
        {
            Tube(M,Steel,1.32,7,0.,{{158.+V,Y+K,H},{158.-V,Y+K,H+60.}});
            Tube(M,Steel,1.32,7,0.,{{158.+K,Y+V,H},{158.+K,Y-V,H+60.}});
        }
    }
    Stroke(M,{158.,Y,429.},58.,58.,3.,Trim);
    for (double H:{248.,385.})
    {
        Tube(M,Pewter,2.67,12,0.,{{133.,Y-25.,H+28.},{133.,Y+25.,H+28.}});
        Tube(M,Steel,2.4,12,0.,{{133.,Y,H+28.},{78.,Y,H+28.}});
        Tube(M,Trim,2.8,9,0.,{{78.,Y,H+24.},{78.,Y,H+28.}});
        Projector(M,{78.,Y,H},S*(H<300. ? 53.:69.),H<300. ? 13.:25.,S<0. ? Ice:Warm);
        Tube(M,Rubber,.86,8,7.,{{87.,Y,H+11.},{102.,Y+21.,H+17.},{133.,Y+21.,H+24.}});
    }
    // Питающая коса до колонки, затяжки и бирки каналов.
    Tube(M,Rubber,1.34,9,11.,{{133.,Y+21.,421.},{133.,Y+21.,16.},{196.,Y+21.,16.},
          {217.,Y,1.5},{246.,Y-S*56.,1.5},{243.,Y-S*121.,1.5},{226.,Y-S*123.,32.}});
    for (int J=0;J<8;++J)
        Tube(M,J%2 ? Bakelite:Panel,3.17,9,0.,{{133.,Y+23.,24.+52.*J},{133.,Y+23.,27.+52.*J}});
    Shell(M,{133.,Y,139.},Axis::Face,68.,73.,3.,4.,Web,3,.76);
    Sign(M,{129.8,Y,140.},U"35",33.,S<0. ? Aqua:Sun,.21);
    for (double H:{112.,166.}) Stroke(M,{129.6,Y,H},.84,65.,1.71,Lime);
}

inline void Pole(Mesh& M,bool Guest)
{
    const auto [X,Y,Z]=Rest(Guest);
    Shell(M,{X,Y,0.},Axis::Top,45.,48.,5.,7.,Web,5,.94);
    for (double DX:{-13.,13.}) for (double DY:{-13.,13.})
        M.Part({X+DX,Y+DY,5.},Axis::Top,0.,0.,2,{{0.,1.79,-46.,Steel},{1.83,1.79,7.,Steel},{2.21,1.3,66.,Nickel}});
    M.Part({X,Y,5.},Axis::Top,0.,0.,7,{
        {0.,15.,-74.,Wire},{3.,13.,35.,Trim},{5.,8.,74.,Wire},{27.,5.,8.,Wire},
        {29.,5.,0.,Guest ? Sun:Aqua},{31.,4.,46.,Lip},{32.,2.25,70.,Lip},
        {Z+Lift+77.,2.25,0.,Pewter},{Z+Lift+77.3,3.1,-63.,Trim},
        {Z+Lift+82.,3.1,25.,Trim},{Z+Lift+82.9,1.26,71.,Steel}});
}

// Две полые скользящие втулки. Внутренний просвет больше Ø45 мм
// направляющей, поэтому обе проходят от нижнего до верхнего упора.
inline void Sleeve(Mesh& M,double Z)
{
    for (int I=0;I<20;++I)
    {
        const auto End=[&](int J,double R,double H)
        {
            const double A=Pi*J*.1;
            return Point{R*std::cos(A),R*std::sin(A),Z+H};
        };
        const int J=I+1;
        for (double S:{-1.,1.})
        {
            const auto A=End(I,2.56,S*3.),B=End(J,2.56,S*3.);
            const auto C=End(J,3.62,S*3.),D=End(I,3.62,S*3.);
            if (S<0.) Quad(M,A,B,C,D,Trim);
            else Quad(M,A,D,C,B,Pewter);
        }
        Quad(M,End(I,3.62,-3.),End(J,3.62,-3.),End(J,3.62,3.),End(I,3.62,3.),Steel);
        Quad(M,End(J,2.56,-3.),End(I,2.56,-3.),End(I,2.56,3.),End(J,2.56,3.),Wire);
    }
}

// Номер выткан в полотне. Две стороны используют одну выкройку.
// Свободный край опускается, складки меняют нормали по высоте.
inline void Weave(Mesh& M,bool Guest)
{
    const double S=Guest ? 1.:-1.;
    const Finish Band=Guest ? Sun:Aqua;
    const auto Cloth=[&](double I,double J)
    {
        const double U=I/48.,V=J/32.;
        const double Shift=4.6*std::sin(10.*U+.77*V)+1.68*std::sin(20.*U-2.87*V);
        return Point{U*Shift,S*(4.5+121.*U),78.*V-U*(3.4+2.17*std::sin(7.*U+V))};
    };
    constexpr unsigned Three[]={7,1,7,1,7},Five[]={7,4,7,1,7};
    for (int J=0;J<32;++J) for (int I=0;I<48;++I)
    {
        const int K=Guest ? I:47-I;
        Finish F=Band;
        if (J<4 || J>=28) F=((K/4+J/4)%2 ? Web:Chalk);
        else if (J<5 || J>=27) F=Web;
        else if (J>=6 && J<26)
        {
            const int U=(K-10)/4,V=(25-J)/4;
            if (K>=10 && K<38 && U!=3 && ((U<3 ? Three[V]:Five[V]) & (4u>>(U%4)))) F=Web;
        }
        if (I==0 || I==47) F=Tint(Band,.68);
        const auto A=Cloth(I,J),B=Cloth(I+1,J),C=Cloth(I+1,J+1),D=Cloth(I,J+1);
        Quad(M,A,B,C,D,F);
        Quad(M,A,D,C,B,F);
    }
    for (double Z:{4.,74.})
    {
        Sleeve(M,Z);
        Tube(M,Wire,.95,10,0.,{{0.,S*3.3,Z},{0.,S*8.2,Z}});
        Disk(M,{.41,S*7.61,Z},1.93,1.54,Nickel,4);
        Disk(M,{-1.07,S*7.61,Z},1.1,.63,Web,3);
    }
}
}

inline Mesh Stage()
{
    Mesh M;
    M.Vertices.reserve(105000);
    M.Indices.reserve(310000);
    Detail::Asphalt(M);
    Detail::Facade(M);
    for (bool Guest:{false,true})
    {
        const double S=Guest ? 1.:-1.;
        Detail::Pole(M,Guest);
        Detail::Rig(M,S);
        Detail::Speaker(M,S);
    }
    return M;
}

inline Mesh Flag(bool Guest)
{
    Mesh M;
    M.Vertices.reserve(13000);
    M.Indices.reserve(22200);
    Detail::Weave(M,Guest);
    return M;
}
}
