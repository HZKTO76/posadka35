// №28. Один комплект на столе «Старлета». Локальные см UE, зритель с −X.
// Верх записки к +X. Печатные штрихи, бумага и тара используют MI_1.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaDawn::Parcel
{
using PosadkaStory::Handset::Mesh;
namespace Bench
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Finish Kraft{0x80512b,.79f,.003f},Fibre{0x45230f,.91f,.006f},
    Flax{0xab7a47,.74f,.004f},TapeTan{0x995418,.24f,.009f},TapeGrey{0x3a4b56,.42f,.13f},
    Lid{0xc5c3ab,.34f,.01f},White{0xd8d2b9,.83f,.001f},Ruled{0xb4bda8,.89f,.003f},
    Biro{0x021542,.71f,.007f},LineBlue{0x789387,.64f,.006f},Sage{0x25544d,.56f,.019f},
    Sea{0x062725,.32f,.01f},Cherry{0x770c0e,.42f,.025f},AmberGlass{0x380e01,.125f,.09f},
    Brown{0x160501,.147f,.032f},Iron{0x293337,.39f,.54f},GreenBox{0x1e342d,.36f,.22f},
    GrayBag{0x485265,.54f,.01f},BlueBag{0x152741,.32f,.016f},RedPen{0x630705,.76f,.002f},
    Lead{0x0b0c0b,.7f,.001f},Dark{0x131921,.39f,.017f};

inline void Print(Mesh& M,Point At,std::u32string_view Word,double H,Finish F,bool Flat=true,int Script=0)
{
    for (std::size_t I=0;I<Word.size();++I)
    {
        const auto K=M.Vertices.size();
        const Pen P{M,{},Flat};
        const double Weight=Script ? .095+.012*std::sin(2.*I):.136;
        const auto L=[&](std::initializer_list<std::array<double,2>> Points){P.Line(Weight,F,Points);};
        switch (Word[I])
        {
        case U'Ы':L({{-.35,.54},{-.35,-.49},{-.008,-.49},{.108,-.395},{.108,-.092},{-.02,.02},{-.35,.02}});
            L({{.34,.54},{.34,-.54}});break;
        case U'Ю':L({{-.367,-.54},{-.367,.54}});L({{-.367,0.},{-.174,0.}});
            L({{.11,.494},{.266,.494},{.39,.333},{.39,-.313},{.266,-.49},{-.033,-.49},
               {-.158,-.313},{-.158,.327},{-.033,.494},{.12,.494}});break;
        case U'Б':L({{.31,.495},{-.296,.495},{-.296,-.496},{.191,-.496},{.305,-.349},
                     {.305,-.128},{.179,.024},{-.297,.024}});break;
        case U'П':L({{-.3,-.521},{-.3,.497},{.3,.497},{.3,-.521}});break;
        case U'Н':L({{-.303,-.54},{-.303,.54}});L({{.303,-.54},{.303,.54}});
            L({{-.304,.02},{.304,.02}});break;
        case U'Д':L({{-.36,-.67},{-.36,-.438},{.368,-.438},{.368,-.67}});
            L({{-.29,-.44},{-.2,-.16},{-.164,.495},{.244,.495},{.244,-.438}});break;
        case U'У':L({{-.325,.53},{-.016,-.14}});L({{.31,.53},{-.195,-.477},{-.334,-.48}});break;
        case U'Г':L({{-.29,-.54},{-.29,.5},{.33,.5}});break;
        case U'Ё':P.Text(U"Е",1.,F,0.,Weight);
            for (double D:{-.19,.19}) L({{D,.609},{D,.748}});
            break;
        case U'Й':L({{-.189,.727},{0.,.63},{.189,.727}});[[fallthrough]];
        case U'И':L({{-.31,.536},{-.31,-.48},{.31,.48},{.31,-.536}});break;
        case U'Я':L({{.31,-.534},{.31,.495},{-.17,.495},{-.298,.39},{-.298,.15},{-.151,.02},{.31,.02}});
            L({{-.326,-.526},{.026,.033}});break;
        case U'Ч':L({{-.31,.53},{-.31,.117},{-.17,-.023},{.31,-.023}});L({{.31,.53},{.31,-.53}});break;
        case U'З':L({{-.31,.36},{-.168,.481},{.175,.481},{.305,.33},{.303,.136},{.123,.019},{-.099,.019}});
            L({{.123,.019},{.301,-.093},{.301,-.349},{.161,-.49},{-.208,-.49},{-.31,-.37}});break;
        default:P.Text(Word.substr(I,1),1.,F,0.,Weight);break;
        }
        for (auto J=K;J<M.Vertices.size();++J)
        {
            auto* A=M.Vertices[J].Position;
            const double V=A[Flat ? 0:2],Lean=Script*(.107+.05*std::sin(1.79*I));
            const double Ly=V+Script*.04*std::cos(2.4*I+At.X);
            const double U=A[1]+Lean*V+(double(I)-.5*(Word.size()-1))*.959;
            A[0]=float(At.X+(Flat ? H*Ly:0.));
            A[1]=float(At.Y+H*U);
            A[2]=float(At.Z+(Flat ? 0.:H*Ly));
        }
    }
}

// Концы бумаги приподняты. Угол дальнего правого края сворачивается
// сильнее, надпись и штрихи остаются на плоском поле в центре.
inline void Note(Mesh& M,int Route,double Z)
{
    const auto Start=M.Vertices.size();
    const auto Stock=Route==3 ? Ruled:Route==1 ? White:Paper;
    constexpr double X[]{-5.5,-5.26,-5.,-4.74,-4.43,0.,4.43,4.74,5.,5.26,5.5};
    constexpr int H=10,W=22;
    const auto Place=[&](int I,int J)
    {
        const double Y=J*18./W-9.,B=std::max(0.,std::abs(X[I])-4.43);
        const double K=.169+.091*std::cos(Y*.22+Route)+.067*std::sin(1.72*I/H);
        return Point{X[I],Y,B*B*K};
    };
    for (int I=0;I<=H;++I) for (int J=0;J<=W;++J)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        const auto A=Minus(Place(std::min(I+1,H),J),Place(std::max(0,I-1),J));
        const auto B=Minus(Place(I,std::min(J+1,W)),Place(I,std::max(0,J-1)));
        const auto N=Unit(Cross(A,B)),Q=Place(I,J);
        M.Add(Q,Scale(N,-1.),Fibre);
        M.Add(Plus(Q,{0.,0.,.045}),N,Stock);
        if (I && J)
        {
            const auto L=K-2*(W+1);
            M.Indices.insert(M.Indices.end(),{L-2,K-2,L,L,K-2,K,L-1,L+1,K-1,L+1,K+1,K-1});
        }
    }
    const auto Edge=[&](Point A,Point B)
    {
        const auto N=Unit(Cross(Minus(B,A),{0.,0.,1.}));
        const auto K=Mesh::Index(M.Vertices.size());
        for (auto Q:{A,B}) {M.Add(Q,N,Paper);M.Add(Plus(Q,{0.,0.,.045}),N,Paper);}
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K+2,K+1,K+3});
    };
    for (int I=0;I<H;++I)
    {
        Edge(Place(I,0),Place(I+1,0));
        Edge(Place(I+1,W),Place(I,W));
    }
    for (int J=0;J<W;++J)
    {
        Edge(Place(H,J),Place(H,J+1));
        Edge(Place(0,J+1),Place(0,J));
    }
    constexpr std::u32string_view Lines[][3]{
        {U"АПТЕКА",U"САМОВЫВОЗ",U"ОПЛАЧЕНО"},
        {U"УТЮГ",U"ВСЁ ОПЛАЧЕНО",U"ДАНК"},
        {U"ВТОРОЙ",U"КУПЛЕТ",U"ЗА ТОБОЙ"},
        {U"ПОПУТКА",U"ИЗ ХАРОВСКА",U"БПАН"}};
    const Pen P{M,{0.,0.,.055},true};
    if (Route==3)
    {
        for (int I=-6;I<=6;++I) P.Line(.028,LineBlue,{{-8.92,I*.67},{8.92,I*.67}});
        P.Line(.048,RedPen,{{-8.24,-4.28},{-8.24,4.28}});
    }
    else if (Route==1)
        for (int I=-11;I<12;++I) P.Line(.045,Sage,{{I*.681-.19,1.25},{I*.681+.19,1.25}});
    for (int I=0;I<3;++I)
    {
        const auto Word=Lines[Route-1][I];
        const double Size=std::min(1.77,15.43/Word.size());
        Print(M,{2.59-2.59*I,0.,.074},Word,Size,Route==1 ? Sea:Route==2 ? RedPen:Biro,true,Route>1);
    }
    if (Route!=1) P.Line(.093,Route==2 ? RedPen:Biro,{{-5.4,-3.93},{-2.46,-3.74},{3.92,-3.7},{6.34,-3.83}});
    Yaw(M,Start,{-.25,0.,Z+.009},Route==1 ? 2.8:Route==2 ? -7.7:Route==3 ? 4.6:-4.);
}

inline void Order(Mesh& M,double X,double Y,double Z,int Route)
{
    // Сменный талон. Разная последовательность штрихов у всех четырёх заказов.
    const char32_t Id[]{U'2',U'8',U'0',char32_t(U'0'+Route),0};
    Plaque(M,{X,Y,Z},8.1,3.1,.055,.137,White,2);
    Print(M,{X-.081,Y,Z+.55},Id,.842,Lead,false);
    const Pen P{M,{X-.084,Y,Z-.62}};
    Noise N{2114u+unsigned(Route)};
    for (int I=-16;I<=16;++I)
        P.Line(.04+.112*N.Next(),Lead,{{.208*I,-.381},{.208*I,.379}});
}

inline void Pharmacy(Mesh& M)
{
    Shell(M,{},Axis::Top,24.,19.,5.53,.36,White,4,.116);
    Shell(M,{0.,0.,5.53},Axis::Top,24.3,19.3,1.15,.313,Sage,3,.12);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-9.51,S*10.61,2.74},.046,1.74,5.12,Sage);
        Stroke(M,{0.,S*10.61,6.719},18.46,1.74,.078,Sea);
        for (double H:{1.43,1.7,1.97,2.24})
            Stroke(M,{-9.553,S*10.61,H},.042,1.12,.08,White);
    }
    Print(M,{-9.526,-4.65,3.36},U"АПТЕКА",1.18,Sea,false);
    Print(M,{-9.53,-4.65,1.71},U"24",.91,Sage,false);
    Order(M,-9.5,4.41,2.82,1);
    Note(M,1,6.68);
}

// Мягкая курьерская термосумка, закрытая молния и нумерованная стяжка.
inline void Courier(Mesh& M)
{
    M.Part({},Axis::Top,11.21,8.94,5,{
        {0.,1.16,-89.,BlueBag},{.22,1.48,-28.,BlueBag},{.7,1.61,1.,BlueBag},
        {1.16,1.47,25.,GrayBag},{5.91,1.62,2.,GrayBag},{6.8,1.4,23.,BlueBag},
        {7.09,1.32,0.,Dark},{7.48,1.32,0.,Dark},{7.63,1.51,11.,BlueBag},
        {8.54,1.48,33.,GrayBag},{8.98,1.06,87.,GrayBag}});
    for (double S:{-1.,1.})
    {
        const double Y=10.62*S;
        Stroke(M,{-10.584,Y,3.56},.177,2.04,5.61,BlueBag);
        for (double D:{-1.,1.}) for (int I=0;I<13;++I)
            Stroke(M,{-10.69,Y+D*.772,1.+I*.425},.081,.046,.23,Seam);
    }
    for (int I=-35;I<=35;++I)
        Stroke(M,{-10.31,I*.315,7.274},.143,.147,.264,I%2 ? Trim:Steel);
    Tube(M,BlueBag,.323,9,1.87,{{-10.81,-10.47,5.14},{-12.21,-6.71,4.88},
                        {-12.71,-2.51,2.12},{-12.22,4.65,2.11},{-10.76,10.47,5.11}});
    Plaque(M,{-10.41,-6.,7.29},1.18,.86,.56,.37,Nickel,3);
    Tube(M,Cherry,.085,7,.48,{{-10.96,-6.23,7.26},{-11.72,-6.42,6.51},{-11.71,-5.55,5.9},{-10.86,-5.65,7.28}});
    Plaque(M,{-11.69,-5.45,5.36},1.56,1.34,.24,.16,Cherry);
    Print(M,{-11.963,-5.45,5.36},U"2",.67,White,false);
    Order(M,-10.58,3.84,4.06,2);
    Note(M,2,8.98);
}

// Рифлёный инструментальный кейс от литейки с защёлками, съёмным
// шильдом и схематичным профилем заниженной девятки на лицевой стенке.
inline void Foundry(Mesh& M)
{
    Shell(M,{},Axis::Top,24.93,21.64,7.65,.92,GreenBox,4,.61);
    Shell(M,{0.,0.,7.65},Axis::Top,25.,21.79,.36,.92,Rubber,4,.1);
    Shell(M,{0.,0.,8.01},Axis::Top,25.29,21.92,2.65,.94,GreenBox,4,.61);
    for (double S:{-1.,1.})
    {
        const double Y=10.41*S;
        Shell(M,{0.,S*10.81,10.65},Axis::Top,1.38,17.83,.29,.69,Iron,3,.109);
        Tube(M,Steel,.4,8,0.,{{11.02,Y-1.,7.15},{11.02,Y+1.,7.15}});
        for (double D:{-1.,1.})
        {
            Disk(M,{-11.174,Y+D*.69,4.72},.185,.14,Nickel,2);
        }
        Plaque(M,{-10.69,Y,6.71},2.41,5.68,.49,.32,Iron,3);
        Plaque(M,{-11.16,Y,8.86},2.15,1.19,.38,.26,Steel,3);
        Tube(M,Nickel,.134,7,.55,{{-11.47,Y-1.,5.91},{-11.55,Y-1.,9.31},
                                  {-11.55,Y+1.,9.31},{-11.46,Y+1.,5.91}});
        Shell(M,{-11.17,Y,6.04},Axis::Face,1.68,1.97,.68,.231,Trim,3);
        for (int J=0;J<5;++J) Stroke(M,{-11.86,Y,5.59+J*.216},.096,1.19,.073,Nickel);
    }
    const Pen Body{M,{-10.866,-4.67,3.83}};
    Body.Line(.149,Silk,{{-3.91,-.49},{-3.83,.61},{-2.22,.87},{-.95,1.57},{1.65,1.58},{3.58,.66},{3.66,-.39}});
    Body.Line(.138,Silk,{{-3.9,-.48},{-2.95,-.48},{-2.43,.12},{-1.92,.11},{-1.32,-.48},
                            {1.55,-.48},{2.07,.12},{2.61,.12},{3.11,-.48},{3.69,-.48}});
    Body.Line(.108,Silk,{{-2.38,.711},{3.35,.664}});
    Body.Line(.103,Silk,{{.14,.713},{.11,1.57}});
    for (double W:{-2.15,2.34})
    {
        Disk(M,{-10.81,-4.67+W,3.39},.487,.14,Silk,5);
        Disk(M,{-10.94,-4.67+W,3.39},.293,.14,Iron,4);
    }
    Print(M,{-10.862,-4.71,1.82},U"БПАН 35",.79,Silk,false);
    Order(M,-10.82,4.44,4.,3);
    Note(M,3,10.66);
}

// Повторное использование коробки от динамика. Гофра вдоль клапанов,
// пожелтевшие полосы клейкой ленты и чертёж корзины излучателя.
inline void Speaker(Mesh& M)
{
    Shell(M,{},Axis::Top,25.2,23.85,12.76,.31,Kraft,2,.115);
    for (double S:{-1.,1.})
    {
        const auto Y=10.92*S;
        Stroke(M,{0.,S*6.32,12.89},23.83,12.53,.26,Kraft);
        Stroke(M,{0.,Y,13.042},23.64,2.84,.044,TapeTan);
        Stroke(M,{-11.949,Y,6.48},.053,2.84,12.94,TapeTan);
        Stroke(M,{11.949,Y,6.48},.053,2.84,12.94,TapeTan);
        for (int I=1;I<=42;++I)
            Stroke(M,{-11.926,S*I*.218,12.9},.089,.059,.18,Fibre);
    }
    Disk(M,{-11.91,-4.51,6.73},4.18,.08,Fibre,9);
    Disk(M,{-11.982,-4.51,6.73},3.81,.041,Flax,9);
    Disk(M,{-12.011,-4.51,6.73},3.19,.061,Lead,9);
    Disk(M,{-12.059,-4.51,6.73},2.89,.062,Kraft,9);
    Disk(M,{-12.112,-4.51,6.73},1.41,.072,Lead,6);
    for (int I=0;I<8;++I)
    {
        const double A=.25*Pi*I;
        Disk(M,{-12.012,-4.51+3.57*std::cos(A),6.73+3.57*std::sin(A)},.123,.064,Fibre,2);
    }
    Plaque(M,{-11.925,4.34,9.41},8.2,3.05,.07,.21,Dark);
    Print(M,{-12.03,4.34,9.41},U"БПАН",1.48,White,false);
    Order(M,-11.925,4.34,3.51,4);
    for (int I=0;I<31;++I)
    {
        const double A=I*.311,W=.28+1.27*std::abs(std::sin(.33*A)*std::cos(2.65*A));
        Stroke(M,{-11.951,.487+.251*I,6.35},.063,.12,W,Fibre);
    }
    Note(M,4,13.02);
}

inline void Supplies(Mesh& M)
{
    // Запечатанный флакон, обжимное кольцо, этикетка с загибом и крышка.
    const Point At{6.14,13.79,0.};
    M.Part(At,Axis::Top,0.,0.,9,{
        {0.,2.31,-88.,Brown},{.2,2.55,-31.,Brown},{.49,2.59,-6.,Brown},
        {1.67,2.61,0.,AmberGlass},{1.7,2.632,1.,Lid},{2.31,2.631,0.,Lid},
        {2.66,2.631,0.,Sage},{7.12,2.631,0.,Lid},{7.14,2.6,1.,AmberGlass},
        {7.56,2.61,1.,AmberGlass},{8.41,2.34,32.,AmberGlass},{9.12,1.48,63.,Brown},
        {9.31,1.37,19.,Brown},{9.74,1.39,0.,AmberGlass},{9.77,1.73,0.,Lid},
        {10.26,1.73,1.,Lid},{10.34,1.58,54.,Sage},{10.365,1.58,0.,Sage},{10.42,1.73,-42.,Lid},
        {11.68,1.73,1.,Lid},{11.79,1.64,74.,Lid}});
    for (int I=0;I<32;++I)
    {
        const double A=I*Pi/16.;
        Tube(M,Lid,.076,5,0.,{{At.X+1.73*std::cos(A),At.Y+1.73*std::sin(A),10.54},
                               {At.X+1.73*std::cos(A),At.Y+1.73*std::sin(A),11.58}});
    }
    const auto K=M.Vertices.size();
    Print(M,{0.,0.,5.57},U"35",1.32,Sea,false);
    for (int I=0;I<4;++I)
        Pen{M,{0.,0.,4.21-I*.251}}.Line(.061,Sage,{{-1.72,0.},{-1.21,0.},{-.66,0.},{0.,0.},{.61,0.},{1.06,0.},{1.58-.16*(I%2),0.}});
    for (auto I=K;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double A=V.Position[1]/2.65;
        V.Position[0]=float(At.X-2.693*std::cos(A));V.Position[1]=float(At.Y+2.693*std::sin(A));
        V.Normal[0]=float(-std::cos(A)); V.Normal[1]=float(std::sin(A));
    }
    // Стерильная упаковка с запаянной кромкой и отрывным концом.
    const auto Start=M.Vertices.size();
    Shell(M,{},Axis::Top,7.33,14.4,.151,.26,Sheet,3);
    Shell(M,{-.51,0.,.15},Axis::Top,6.55,12.,2.21,1.14,White,4,.86);
    for (int I=0;I<9;++I)
        Stroke(M,{6.19+.108*I,0.,.18},.061,6.87,.068,Seam);
    Print(M,{1.49,0.,2.388},U"01",1.31,Sage);
    for (int I=0;I<7;++I)
        Pen{M,{.15-I*.43,0.,2.39},true}.Line(.117,Sage,{{-1.91,0.},{2.-.31*(I%4),0.}});
    Yaw(M,Start,{-6.73,13.37,0.},-4.);
}
}

inline Mesh Pack(int Route)
{
    using namespace Bench;
    Mesh M;
    switch (Route)
    {
    case 1:Pharmacy(M);break;
    case 2:Courier(M);break;
    case 3:Foundry(M);break;
    case 4:Speaker(M);break;
    default:return M;
    }
    Yaw(M,0,{0.,-4.96,0.},0.);
    Supplies(M);
    return M;
}
}
