// «Первый ряд». Стулья и кассетник в сантиметрах UE, лицом к −X.
// Формат MI_1 и тела вращения общие с телефоном. Мебель и корпус
// создаются один раз, на такте обновляется только секция механизма.
#pragma once
#include "PosadkaHandset.h"
#include <algorithm>

namespace PosadkaStory::FirstDeck
{
using Handset::Mesh;
using Handset::Vertex;
using Handset::Point;
using Handset::Finish;
using Handset::Axis;
inline constexpr double ChairX=78.,ChairY=-46.;

inline double KeyZ(double Seconds)
{
    const double T=std::clamp((Seconds-5.4)/.2,0.,1.);
    return 75.-.6*T*T*T*(10.+T*(-15.+6.*T));
}

namespace Detail
{
constexpr double Pi=std::numbers::pi;
constexpr Finish Ebony{0x050607,.53f,.015f},Bakelite{0x0c0f11,.37f,.025f},
    Lip{0x23282b,.29f,.24f},Felt{0x010102,.89f,0.f},Foam{0x060608,.76f,0.f},
    Wire{0x111518,.41f,.59f},Steel{0x575854,.37f,.78f},Nickel{0x95938a,.25f,.88f},
    Trim{0x45484a,.31f,.71f},Ivory{0xc8bd98,.42f,.02f},Tape{0x21140f,.48f,.03f},
    Panel{0x181e1f,.52f,.18f},Rubber{0x050403,.71f,0.f},Glass{0x02070b,.15f,.06f},
    Amber{0xf58a1b,.39f,.01f},Record{0x9c0604,.28f,.01f},Scarlet{0xff0d01,.24f,.005f},
    Vinyl{0x36180d,.57f,.008f},Welt{0x210b06,.42f,.008f},
    Patina{0x4d2112,.49f,.008f},FramePaint{0x302f25,.45f,.42f};

inline Point Minus(Point A,Point B) {return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
inline Point Plus(Point A,Point B) {return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline Point Scale(Point A,double S) {return {A.X*S,A.Y*S,A.Z*S};}
inline Point Unit(Point A) {return Scale(A,1./std::hypot(A.X,A.Y,A.Z));}
inline Point Cross(Point A,Point B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}

// Округлённый прямоугольник с отдельной фаской у обеих плоскостей.
// Размеры полные, начало в центре задней плоскости, оси как у Handset.
inline void Shell(Mesh& M,Point P,Axis A,double Width,double Height,double D,
                  double R,Finish F,int N=3,double LipSize=.07)
{
    const double B=std::min({R*.74,LipSize,D*.42});
    M.Part(P,A,Width*.5-R,Height*.5-R,N,{
        {0.,R-B,-90,F},{.28*B,R-.28*B,-45,F},{B,R,0,F},
        {D-B,R,0,F},{D-.28*B,R-.28*B,45,F},{D,R-B,90,F}});
}

inline void Disk(Mesh& M,Point P,double R,double Depth,Finish F,int N=5)
{
    Shell(M,P,Axis::Face,R*2.,R*2.,Depth,R,F,N);
}

// Прямой штрих штампа или отметки шкалы. У каждого ребра свои нормали.
inline void Stroke(Mesh& M,Point P,double DX,double DY,double DZ,Finish F)
{
    const double H[3]={DX*.5,DY*.5,DZ*.5};
    for (int D=0;D<3;++D) for (double Side:{-1.,1.})
    {
        const auto Start=Mesh::Index(M.Vertices.size());
        double N[3]{};
        N[D]=Side;
        for (int K=0;K<4;++K)
        {
            double V[3]={P.X,P.Y,P.Z};
            V[D]+=H[D]*Side;
            V[(D+1)%3]+=H[(D+1)%3]*(K<2 ? 1:-1);
            V[(D+2)%3]+=H[(D+2)%3]*Side*(K==1 || K==2 ? 1:-1);
            M.Add({V[0],V[1],V[2]},{N[0],N[1],N[2]},F);
        }
        M.Indices.insert(M.Indices.end(),{Start,Start+2,Start+1,Start,Start+3,Start+2});
    }
}

// Холодногнутая труба по оси с круглыми сопряжениями. Локальный
// базис переносится вдоль оси без скачков при вертикальной касательной.
inline void Tube(Mesh& M,Finish F,double R,int N,double Bend,std::initializer_list<Point> Corners)
{
    std::vector<Point> Path{*Corners.begin()};
    for (const Point* P=Corners.begin()+1;P+1<Corners.end();++P)
    {
        const Point A=Minus(P[-1],*P),B=Minus(P[1],*P);
        const double D=std::min({Bend,.46*std::hypot(A.X,A.Y,A.Z),.46*std::hypot(B.X,B.Y,B.Z)});
        const Point Enter=Scale(Unit(A),D),Leave=Scale(Unit(B),D);
        for (int I=0;I<=7;++I)
        {
            const double S=I/7.;
            Path.push_back(Plus(*P,Plus(Scale(Enter,(1.-S)*(1.-S)),Scale(Leave,S*S))));
        }
    }
    Path.push_back(*(Corners.end()-1));
    const auto Count=Mesh::Index(N);
    Point U{};
    for (std::size_t K=0;K<Path.size();++K)
    {
        const bool First=K==0,Last=K+1==Path.size();
        const auto Tangent=Unit(Minus(Path[K+!Last],Path[K-!First]));
        if (First) U=std::abs(Tangent.Y)<.9 ? Point{0.,1.,0.}:Point{1.,0.,0.};
        const Point V=Unit(Cross(Tangent,U));
        U=Cross(V,Tangent);
        const auto Start=Mesh::Index(M.Vertices.size());
        for (int I=0;I<N;++I)
        {
            const double T=2.*Pi*I/N;
            const Point Normal=Plus(Scale(U,std::cos(T)),Scale(V,std::sin(T)));
            M.Add(Plus(Path[K],Scale(Normal,R)),Normal,F);
        }
        if (!First)
        {
            // Крышка начального торца имеет отдельные вершины.
            const Mesh::Index Prev=Start-Count-(K==1 ? Count+1:0);
            for (Mesh::Index I=0;I<Count;++I)
            {
                const auto J=(I+1)%Count;
                M.Indices.insert(M.Indices.end(),{Prev+I,Start+J,Prev+J,Prev+I,Start+I,Start+J});
            }
        }
        if (First || Last)
        {
            const auto C=Mesh::Index(M.Vertices.size());
            const Point Cap=Scale(Tangent,First ? -1.:1.);
            M.Add(Path[K],Cap,F);
            for (Mesh::Index I=0;I<Count;++I)
            {
                const auto A=C+1+I,B=C+1+(I+1)%Count;
                auto Vert=M.Vertices[Start+I];
                Vert.Normal[0]=float(Cap.X); Vert.Normal[1]=float(Cap.Y); Vert.Normal[2]=float(Cap.Z);
                M.Vertices.push_back(Vert);
                M.Indices.insert(M.Indices.end(),{C,First ? A:B,First ? B:A});
            }
        }
    }
}

inline void Chair(Mesh& M,double X,double Y,bool Occupied)
{
    const auto Initial=M.Vertices.size();
    // Фанера под обивкой, загиб, кант, мягкий валик и плоскость сиденья.
    const Finish Skin=Occupied ? Vinyl:Finish{0x301509,.62f,.013f};
    Shell(M,{0.,0.,40.2},Axis::Top,40.2,37.4,1.1,4.8,Welt,6,.22);
    M.Part({0.,0.,0.},Axis::Top,15.4,14.2,8,{
        {40.9,3.7,-90,Welt},{41.05,4.82,-51,Skin},{41.54,5.37,-22,Skin},
        {42.49,5.57,-5,Skin},{43.67,5.62,4,Skin},
        {43.89,5.74,0,Welt},{44.01,5.71,45,Patina},{44.10,5.57,35,Welt},
        {44.71,5.20,43,Skin},{45.21,4.4,64,Skin},{45.74,2.8,78,Skin},
        {45.96,1.04,86,Skin},{46.,.52,90,Skin}});
    // Наклон спинки 7°. Её передняя кромка остаётся за ручкой.
    const auto Begin=M.Vertices.size();
    M.Part({20.,0.,73.},Axis::Back,14.6,4.6,8,{
        {-2.7,1.74,-90,Skin},{-2.51,3.3,-72,Skin},{-2.,4.22,-48,Skin},
        {-1.1,4.63,-11,Skin},{-.2,4.68,0,Skin},{-.02,4.79,0,Welt},
        {.13,4.7,34,Patina},{.32,4.57,15,Welt},{1.04,4.31,34,Skin},
        {1.55,3.41,72,Skin},{1.79,2.8,90,Skin}});
    constexpr double Tilt=7.*Pi/180.;
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const auto Lean=[](float* P,double CX,double CZ)
        {
            const double U=P[0]-CX,T=P[2]-CZ;
            P[0]=float(CX+U*std::cos(Tilt)+T*std::sin(Tilt));
            P[2]=float(CZ+T*std::cos(Tilt)-U*std::sin(Tilt));
        };
        Lean(V.Position,20.,73.);
        Lean(V.Normal,0.,0.);
    }
    for (double Side:{-1.,1.})
    {
        const double S=16.55*Side;
        Tube(M,FramePaint,1.04,18,5.5,{
            {-19.27,S,1.55},{-15.62,S,39.29},{15.34,S,39.29},{19.62,S,1.55}});
        Tube(M,FramePaint,.98,18,4.6,{
            {7.8,S,37.61},{17.1,S,37.61},{22.75,S,78.11}});
        // Скобы крепления и окрашенные винты.
        for (double H:{68.,77.65})
        {
            const double B=22.75+(H-78.11)*.1395;
            Shell(M,{B-.94,S,H},Axis::Back,2.9,2.43,1.04,.68,FramePaint,4);
            Shell(M,{B+.84,S,H},Axis::Back,1.03,1.03,.33,.515,Nickel,4);
            Stroke(M,{B+1.18,S,H},.08,.67,.117,Ebony);
        }
        for (double Sign:{-1.,1.})
        {
            const double DX=Sign<0. ? -19.27:19.62;
            M.Part({DX,S,0.},Axis::Top,0.,0.,5,{
                {0.,1.08,-90,Rubber},{.11,1.24,-22,Rubber},{.39,1.235,6,Rubber},
                {1.89,1.17,6,Rubber},{2.21,1.21,4,Welt},{2.38,1.11,90,Rubber}});
            Shell(M,{Sign*10.75,S,38.62},Axis::Top,2.51,3.8,1.76,.58,FramePaint);
            Shell(M,{Sign*10.75,S,38.33},Axis::Top,1.04,1.04,.42,.52,Steel,4);
        }
        Tube(M,FramePaint,.88,14,0.,{{Side*11.75,-16.31,38.81},{Side*11.75,16.31,38.81}});
    }
    for (auto I=Initial;I<M.Vertices.size();++I)
    {
        auto& P=M.Vertices[I].Position;
        P[0]+=float(X); P[1]+=float(Y);
    }
}

// Сетку из двух рядов проволоки видно на просвет. Внутри — подвес,
// бумажный диффузор и выпуклый пылезащитный колпачок.
inline void Speaker(Mesh& M,double Y)
{
    constexpr double H=57.84;
    M.Part({-6.935,Y,H},Axis::Face,0.,0.,14,{
        {0.,6.47,-90,Ebony},{.17,6.67,-33,Nickel},{.42,6.74,0,Nickel},
        {.66,6.66,39,Steel},{.71,6.54,80,Steel},{.71,6.36,90,Nickel},
        {.63,6.29,139,Ebony},{.32,6.24,139,Ebony},{.29,6.11,90,Ebony},
        {.42,5.87,63,Foam},{.46,5.67,90,Foam},{.38,5.47,125,Foam},
        {.16,5.33,132,Felt},{.132,2.39,91,Foam},{.3,1.93,67,Ebony},
        {.4,1.5,79,Ebony},{.45,.81,87,Ebony}});
    for (int I=-21;I<=21;++I)
    {
        const double Pos=.29*I;
        const double Half=std::sqrt(6.373*6.373-Pos*Pos);
        Tube(M,Wire,.052,8,0.,{{-7.395,Y+Pos,H-Half},{-7.395,Y+Pos,H+Half}});
        Tube(M,Lip,.056,8,0.,{{-7.504,Y-Half,H+Pos},{-7.504,Y+Half,H+Pos}});
    }
    for (double S:{-1.,1.}) for (double T:{-1.,1.})
    {
        Disk(M,{-6.83,Y+S*5.6,H+T*5.83},.315,.24,Ebony,4);
        Disk(M,{-7.00,Y+S*5.6,H+T*5.83},.198,.093,Steel,4);
        Stroke(M,{-7.095,Y+S*5.6,H+T*5.83},.025,.239,.047,Felt);
    }
}

// Собственный штамп «ВОЛНА 35». Строка читается со стороны −X.
inline void Stamp(Mesh& M)
{
    constexpr unsigned Glyphs[][7]={
        {30,17,17,30,17,17,30},{14,17,17,17,17,17,14},{15,9,9,9,9,9,17},
        {17,17,17,31,17,17,17},{14,17,17,31,17,17,17},{30,1,1,14,1,1,30},
        {31,16,16,30,1,1,30}};
    for (int G=0;G<7;++G) for (int Row=0;Row<7;++Row)
    {
        const auto On=[&](int I){return I<5 && (Glyphs[G][Row]&(16u>>I));};
        for (int Start=0;Start<5;)
        {
            if (!On(Start)) {++Start; continue;}
            int End=Start+1;
            while (On(End)) ++End;
            const double Y=-3.23+G*.905+(Start+End)*.074+(G>4 ? .41:0.);
            Stroke(M,{-7.333,Y,65.546-Row*.149},.024,(End-Start)*.148,.147,G>4 ? Amber:Ivory);
            Start=End;
        }
    }
}

inline void Cassette(Mesh& M)
{
    Shell(M,{-6.86,0.,58.3},Axis::Face,14.04,11.67,.345,.53,Ebony,5);
    Shell(M,{-7.175,0.,58.43},Axis::Face,13.62,11.1,.35,.43,Lip,5);
    Shell(M,{-7.44,0.,58.8},Axis::Face,12.53,7.72,.123,.48,Glass,4);
    Shell(M,{-7.53,0.,58.84},Axis::Face,10.78,6.69,.091,.29,Bakelite);
    Shell(M,{-7.599,0.,58.84},Axis::Face,10.27,5.29,.078,.23,Ivory);
    Shell(M,{-7.649,0.,58.91},Axis::Face,9.97,3.84,.087,.23,Tape,4);
    Stroke(M,{-7.685,0.,56.61},.041,9.76,.28,Record);
    Stroke(M,{-7.697,-3.3,61.077},.051,2.11,.18,Ebony);
    Stroke(M,{-7.699,2.25,61.077},.043,4.34,.106,Record);
    for (double Y:{-4.98,4.98}) for (double Z:{55.99,61.68})
        Disk(M,{-7.583,Y,Z},.12,.073,Nickel,3);
    // Сердечники и тёмная лента под ободком окна.
    for (double Y:{-2.13,2.13})
    {
        Disk(M,{-7.721,Y,58.91},1.764,.052,Felt,9);
        Disk(M,{-7.762,Y,58.91},1.424,.041,Ebony,8);
        Disk(M,{-7.789,Y,58.91},1.174,.041,Ivory,8);
        Disk(M,{-7.817,Y,58.91},.515,.056,Trim,6);
    }
    Shell(M,{-7.468,0.,53.892},Axis::Face,9.84,.75,.335,.22,Ebony);
    for (int I=0;I<3;++I) Stroke(M,{-7.8,0.,53.762+.127*I},.044,8.82,.065,Lip);
    for (double Y:{-5.81,5.81}) Shell(M,{-7.373,Y,53.36},Axis::Face,1.13,.78,.34,.23,Steel);
    Shell(M,{-6.84,0.,65.055},Axis::Face,10.8,1.79,.49,.185,Bakelite);
    Stamp(M);
}

inline void Dial(Mesh& M)
{
    Shell(M,{-6.83,0.,69.435},Axis::Face,41.77,5.24,.36,.64,Steel,5);
    Shell(M,{-7.134,0.,69.49},Axis::Face,40.88,4.75,.162,.49,Glass,5);
    // Двухдиапазонная шкала приёмника, риска настройки, два верньера.
    for (double Z:{68.72,70.08})
    {
        Stroke(M,{-7.305,-2.96,Z},.043,22.54,.049,Steel);
        for (int I=-36;I<=36;++I)
        {
            const double H=I%6==0 ? .66:(I%2==0 ? .36:.20);
            Stroke(M,{-7.324,I*.31-2.96,Z+.03+.5*H},.035,.045,H,
                   Z<69. ? Steel:(I%6 ? Ivory:Amber));
        }
    }
    Stroke(M,{-7.39,-6.61,69.39},.036,.122,3.47,Scarlet);
    for (double Y:{-17.48,17.48})
    {
        M.Part({-7.211,Y,69.49},Axis::Face,0.,0.,10,{
            {0.,1.98,-90,Ebony},{.091,2.,0,Ebony},{.24,1.97,62,Nickel},
            {.26,1.742,90,Nickel},{.32,1.648,28,Ebony},{.952,1.648,0,Trim},
            {1.06,1.586,52,Steel},{1.11,1.521,90,Nickel},{1.12,1.42,90,Lip},
            {1.136,1.36,90,Panel}});
        for (int I=0;I<36;++I)
        {
            const double A=2.*Pi*I/36.;
            const double U=Y+1.64*std::cos(A),V=69.49+1.64*std::sin(A);
            Tube(M,Steel,.043,6,0.,{{-7.583,U,V},{-8.157,U,V}});
        }
        Stroke(M,{-8.365,Y,70.43},.048,.137,.685,Ivory);
    }
    Shell(M,{-7.276,11.41,69.41},Axis::Face,4.799,2.72,.19,.26,Felt);
    for (double Z:{68.72,70.07})
        Stroke(M,{-7.456,11.411,Z},.058,3.85,.057,Lip);
}

// Шелкография на верхней панели. Направления треугольников соответствуют
// ходу ленты, подпись записи остаётся видимой при нажатии.
inline void Functions(Mesh& M)
{
    constexpr unsigned Letters[][7]={
        {30,1,1,14,1,1,30},{14,17,17,31,17,17,17},{31,17,17,17,17,17,17},
        {17,17,19,21,25,17,17},{15,16,16,16,16,16,15},{16,16,16,30,17,17,30}};
    for (int G=0;G<6;++G) for (int Row=0;Row<7;++Row)
    {
        const auto On=[&](int I){return I<5 && (Letters[G][Row]&(16u>>I));};
        for (int Start=0;Start<5;)
        {
            if (!On(Start)) {++Start;continue;}
            int End=Start+1;
            while (On(End)) ++End;
            const double Y=14.95+G*.796+(Start+End)*.062;
            Stroke(M,{-3.64-Row*.13,Y,73.807},.127,(End-Start)*.124,.031,Ivory);
            Start=End;
        }
    }
    const auto Arrow=[&](double Y,int Sign)
    {
        for (int I=0;I<6;++I)
            Stroke(M,{-1.431,Y+(I-2.5)*Sign*.083,73.807},.55-I*.088,.079,.033,Ivory);
    };
    Stroke(M,{-1.431,12.-5*2.49,73.807},.56,.56,.033,Ivory);
    for (double S:{-1.,1.})
        Stroke(M,{-1.431,12.-4*2.49+S*.147,73.807},.56,.142,.033,Ivory);
    for (double S:{-.271,.271})
    {
        Arrow(12.-3*2.49+S,-1);
        Arrow(12.-2*2.49+S,1);
    }
    Arrow(12.-2.49,1);
    Shell(M,{-1.431,12.,73.784},Axis::Top,.59,.59,.04,.295,Record,4);
}

inline void Cabinet(Mesh& M)
{
    for (double X:{-4.45,4.45}) for (double Y:{-14.12,14.12})
        Shell(M,{X,Y,46.},Axis::Top,2.22,2.03,1.34,.57,Rubber,4,.17);
    // Винтажный двухчастный корпус из литьевого пластика с замком по периметру.
    Shell(M,{-.02,0.,60.47},Axis::Back,44.7,26.45,6.96,1.8,Bakelite,7,.61);
    Shell(M,{.15,0.,60.47},Axis::Face,44.81,26.51,.78,1.78,Ebony,7,.21);
    Shell(M,{-.44,0.,60.47},Axis::Face,45.,26.66,6.57,1.84,Panel,7,.45);
    Shell(M,{-6.95,0.,60.47},Axis::Face,43.93,25.55,.092,1.59,Bakelite,6,.039);
    for (int I=0;I<4;++I)
        Stroke(M,{-7.085,0.,48.661+I*.33},.114,39.96,.135,Lip);
    // Панель питания и задние щели под пружинную крышку.
    Shell(M,{6.86,0.,53.6},Axis::Back,28.5,7.33,.19,.48,Ebony,4);
    Shell(M,{6.991,0.,53.6},Axis::Back,27.96,6.93,.15,.41,Panel,4);
    for (double Y:{-12.,12.})
    {
        for (int I=0;I<21;++I) Stroke(M,{6.938,Y-6.15+.615*I,62.4},.079,.291,6.62,Ebony);
        Shell(M,{6.91,Y,55.74},Axis::Back,2.84,1.07,.34,.28,Bakelite);
    }
    // Откинутая к спинке ручка с ребристой накладкой и осевыми шайбами.
    Tube(M,Steel,.61,20,2.9,{{1.3,-19.,68.88},{1.3,-23.14,68.88},
        {4.84,-23.14,74.49},{4.84,23.14,74.49},{1.3,23.14,68.88},{1.3,19.,68.88}});
    Shell(M,{4.84,0.,73.54},Axis::Top,27.65,2.2,1.95,1.,Ebony,5,.57);
    for (int I=-14;I<=14;++I) Stroke(M,{4.84,I*.74,75.473},1.26,.21,.084,Lip);
    for (double Sign:{-1.,1.})
    {
        Tube(M,Trim,1.28,22,0.,{{1.3,21.95*Sign,68.88},{1.3,23.62*Sign,68.88}});
        Tube(M,Nickel,.66,18,0.,{{1.3,23.5*Sign,68.88},{1.3,23.88*Sign,68.88}});
        Stroke(M,{1.3,23.886*Sign,68.88},.11,.054,.874,Ebony);
        for (int I=0;I<9;++I) Stroke(M,{1.91,22.34*Sign,54.62+I*.68},5.41,.112,.304,Felt);
        Speaker(M,14.54*Sign);
    }
    Cassette(M);
    Dial(M);
    Functions(M);
    // Гребёнка клавиш. Над кнопкой записи свободен доступ справа.
    Shell(M,{-4.,5.78,73.705},Axis::Top,16.64,4.365,.215,.29,Felt,3);
    for (int I=1;I<=5;++I)
    {
        const double Y=12.-2.49*I;
        Shell(M,{-4.,Y,73.85},Axis::Top,2.239,3.67,.71,.172,I==5 ? Ebony:Trim,3,.114);
        for (int K=-2;K<=2;++K)
            Stroke(M,{-4.+.39*K,Y,74.565},.061,1.52,.031,I==5 ? Lip:Steel);
    }
    for (int I=0;I<19;++I) Stroke(M,{-3.11,-18.41+.691*I,73.792},3.72,.332,.051,Felt);
}
}

inline Mesh BuildStatic(double SecondX=ChairX,double SecondY=ChairY)
{
    Mesh M;
    M.Vertices.reserve(54000);
    M.Indices.reserve(168000);
    Detail::Chair(M,0.,0.,true);
    Detail::Chair(M,SecondX,SecondY,false);
    Detail::Cabinet(M);
    return M;
}

inline Mesh Transport(double Seconds,double Delay,double Running)
{
    using namespace Detail;
    Mesh M;
    M.Vertices.reserve(2100);
    M.Indices.reserve(9000);
    const double Height=KeyZ(Seconds);
    Shell(M,{-4.,12.,Height-1.22},Axis::Top,2.239,3.67,1.208,.219,Record,4,.145);
    // Метка записи на клавише. На верхней грани остаётся точка прижатия.
    Shell(M,{-4.,12.,Height-.024},Axis::Top,.76,.76,.024,.38,Ivory,5);
    const bool On=Seconds>=5.6+Delay;
    // Скорость протяжки 4,76 см/с. Валы связаны лентой, их радиусы различаются.
    for (double Side:{-1.,1.})
    {
        const double Angle=Side*.83+Running*4.76/(Side<0. ? 1.47:1.15);
        for (int I=0;I<5;++I)
        {
            const double A=Angle+2.*Pi*I/5.;
            Disk(M,{-7.81,Side*2.13+.835*std::cos(A),58.91+.835*std::sin(A)},.202,.057,Felt,3);
        }
    }
    // Электронная шкала уровня и контрольная лампа. Меняются только
    // цвета световодов, расположение и число индексов постоянны.
    Disk(M,{-7.297,4.36,65.06},.284,.16,On ? Scarlet:Record,5);
    for (int Row=0;Row<2;++Row)
    {
        const int Count=On ? int(5.1+2.31*std::sin(11.*Running+.49*Row)+
                        1.35*std::sin(7.3*Running+Row)):0;
        for (int I=0;I<9;++I)
            Stroke(M,{-7.474,9.717+I*.425,69.04+.681*Row},.046,.294,.36,
                  I>=Count ? Panel:(I>=7 ? Scarlet:(I>=5 ? Amber:Finish{0x4dea58,.3f,.02f})));
    }
    return M;
}

inline Mesh BuildMoving(double Seconds,double Delay=0.)
{
    return Transport(Seconds,Delay,std::clamp(Seconds-5.6,0.,7.6));
}

// Вечером перед сходкой лента уже идёт и не останавливается до склейки.
inline Mesh BuildEncore(double Seconds)
{
    return Transport(Seconds+6.,0.,Seconds+.4);
}
}
