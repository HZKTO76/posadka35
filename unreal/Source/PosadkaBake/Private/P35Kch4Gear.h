// Кч4-276. Размеры в мм от верхней плоскости постамента. Локальная U к тендеру,
// V поперёк, Z вверх. Колея 750 мм по УЖД завода, Ø600 по данным серии Кч4.
// Профили бандажей и спиц — реконструкция. База осей исходного памятника.
#pragma once

#include "P35Mesh.h"
#include <algorithm>
#include <initializer_list>
#include <numbers>

namespace PosadkaBake::KharovskLocomotive::Gear
{
struct Point
{
    double U,V,Z;
    Point operator+(Point P) const { return {U+P.U,V+P.V,Z+P.Z}; }
    Point operator-(Point P) const { return {U-P.U,V-P.V,Z-P.Z}; }
    Point operator*(double T) const { return {U*T,V*T,Z*T}; }
    double Dot(Point P) const { return U*P.U+V*P.V+Z*P.Z; }
    Point Cross(Point P) const { return {V*P.Z-Z*P.V,Z*P.U-U*P.Z,U*P.V-V*P.U}; }
    double Length() const { return std::sqrt(Dot(*this)); }
    Point Unit() const { return (*this)*(1./Length()); }
};
inline constexpr Point X{1,0,0},Y{0,1,0},Z{0,0,1};
inline constexpr uint32_t Paint=0x5a0504,Dark=0x290404,Steel=0x352e29,Tread=0x60554d,
                          Black=0x0e0d0c,Iron=0x1d1d1b,Rod=0x999999;
inline constexpr double Pi=std::numbers::pi;

struct Station
{
    double R,Lateral;
    uint32_t Color; // Покрытие на отрезке до следующей точки профиля.
};

struct Builder
{
    double Texels;
    std::vector<FVertex> V;
    std::vector<uint32_t> I;

    explicit Builder(bool Polished) : Texels(Polished ? .0014 : 1./3000.) {}

    uint32_t Add(Point P,Point N,double S,double T,uint32_t Color)
    {
        const double C=std::cos(3.131),D=std::sin(3.131);
        const uint32_t Index=uint32_t(V.size());
        V.push_back({{float(7630.+(-D*P.U+C*P.V)*.1),float(7240.+(-C*P.U-D*P.V)*.1),
                      float(180.132410+P.Z*.1)},
                     {float(-D*N.U+C*N.V),float(-C*N.U-D*N.V),float(N.Z)},
                     {float(S*Texels),float(1.-T*Texels)},
                     {uint8_t(Color>>16),uint8_t(Color>>8),uint8_t(Color),255}});
        return Index;
    }
    void Tri(uint32_t A,uint32_t B,uint32_t C,bool Flip)
    {
        if (Flip) std::swap(B,C);
        I.insert(I.end(),{A,B,C});
    }
    void Face(Point A,Point B,Point C,Point D,Point Out,uint32_t Color)
    {
        const Point E=(B-A).Unit(),F=(B-A).Cross(C-A).Unit();
        const bool Flip=F.Dot(Out)>0.;
        const Point N=Flip ? F : F*(-1.),H=F.Cross(E);
        const auto At=[&](Point P){ return Add(P,N,(P-A).Dot(E),(P-A).Dot(H),Color); };
        const auto A0=At(A),B0=At(B),C0=At(C),D0=At(D);
        Tri(A0,B0,C0,Flip);
        Tri(A0,C0,D0,Flip);
    }
    void Bar(Point A,Point B,Point Width,Point Depth,double Taper,uint32_t Color,bool Ends=false)
    {
        // Обе торцевые площадки прямоугольны. Скос к ободу учитываем в нормалях.
        const Point End=Width*Taper;
        for (double D:{-1.,1.})
        {
            const Point U=Width*D,W=End*D,H=Depth*D;
            Face(A+U-Depth,A+U+Depth,B+W+Depth,B+W-Depth,U,Color);
            Face(A+H-Width,A+H+Width,B+H+End,B+H-End,H,Color);
        }
        if (!Ends) return;
        Face(A-Width-Depth,A+Width-Depth,A+Width+Depth,A-Width+Depth,A-B,Color);
        Face(B-End-Depth,B+End-Depth,B+End+Depth,B-End+Depth,B-A,Color);
    }

    // Вращение профиля вокруг оси V. У соседних граней каждого пояса
    // общие вершины, на кромках меняется нормаль. Диск закрываем веером.
    void Turn(Point O,double Side,unsigned Steps,std::initializer_list<Station> Profile,double Phase=0.)
    {
        const Station* A=Profile.begin();
        for (auto B=A+1;B!=Profile.end();A=B,++B)
        {
            const double R=B->R-A->R,L=B->Lateral-A->Lateral,H=std::hypot(R,L);
            uint32_t P=0,Q=0;
            for (unsigned J=0;J<=Steps;++J)
            {
                const double Angle=Phase+(J==Steps ? 0. : 2.*Pi*J/Steps);
                const Point Dir{std::cos(Angle),0.,std::sin(Angle)};
                const Point N=(Dir*L-Y*(R*Side))*(1./H);
                const double U=Pi*J*(A->R+B->R)/Steps;
                const auto Vertex=[&](const Station& S,double T)
                {
                    const auto Offset=Dir*S.R;
                    const bool Cap=A->R==0. || B->R==0.;
                    return Add(O+Offset+Y*(S.Lateral*Side),N,Cap ? Offset.U : U,
                               Cap ? Offset.Z : T,A->Color);
                };
                const auto U0=(!J || A->R) ? Vertex(*A,0.) : P;
                const auto U1=(!J || B->R) ? Vertex(*B,H) : Q;
                if (J && A->R) Tri(P,U0,U1,Side<0.);
                if (J && B->R) Tri(P,U1,Q,Side<0.);
                P=U0;
                Q=U1;
            }
        }
    }

    void Rails()
    {
        // 375 мм до внутренней грани головки на каждой стороне, 120 мм
        // от постамента до поверхности катания. Шейка и подошва раздельны.
        constexpr double Layer[][2]={{0,65},{10,65},{21,15},{29,9},{80,9},{88,17},
                                      {95,36},{99,40},{115,40},{120,35}};
        for (double Side:{-1.,1.})
        {
            const auto At=[&](unsigned K,double D,double U)
            { return Point{U,415.*Side+D*Layer[K][1],Layer[K][0]}; };
            for (unsigned K=1;K<std::size(Layer);++K)
            {
                for (double D:{-1.,1.})
                {
                    Face(At(K-1,D,-5800.),At(K-1,D,5800.),At(K,D,5800.),At(K,D,-5800.),
                         Y*D,K>8 ? Steel : Iron);
                    const double U=5800.*D;
                    Face(At(K-1,-1.,U),At(K-1,1.,U),At(K,1.,U),At(K,-1.,U),X*D,Iron);
                }
            }
            Face(At(9,-1.,-5800.),At(9,1.,-5800.),At(9,1.,5800.),At(9,-1.,5800.),Z,Tread);
        }
    }

    void Frame()
    {
        // Оставляем верх рамы над колёсами. Под передние боковые
        // блоки оставлен монтажный зазор 0,5 мм, под будкой уступ 10 мм.
        constexpr double U[]={-3800.,-3700.5,-3040.,-2899.5,940.,1150.,2400.};
        constexpr double W[]={-850.,-569.5,-490.,-330.,330.,490.,569.5,850.};
        for (int A=0;A<6;++A) for (int B=0;B<7;++B)
        {
            const bool Cut=A==1 || A==2;
            if (Cut && (B==0 || B==6)) continue;
            const bool Pocket=(A==2 || A==3) && (B==2 || B==4);
            const double Low=Pocket ? 760. : 650.,Top=A==5 ? 800. : 810.;
            const auto At=[&](int H,int K,double L){return Point{U[A+H],W[B+K],L};};
            if (A<5) Face(At(0,0,Top),At(1,0,Top),At(1,1,Top),At(0,1,Top),Z,Paint);
            Face(At(0,0,Low),At(1,0,Low),At(1,1,Low),At(0,1,Low),Z*(-1.),Dark);
            if (A==4) Face(At(1,0,800.),At(1,0,Top),At(1,1,Top),At(1,1,800.),X,Paint);
            for (int D:{0,1})
            {
                const double Side=(D==0 ? -1. : 1.)*(Pocket ? -1. : 1.);
                const double High=Pocket ? 760. : Top;
                const bool Edge=(B==0 || B==6) && (D ? A==0 : A==3);
                if (A==5*D || Edge || (Pocket && A==2+D))
                    Face(At(D,0,650.),At(D,0,High),At(D,1,High),At(D,1,650.),X*Side,Paint);
                if (B==6*D || (Cut && B==1+4*D) || Pocket)
                    Face(At(0,D,650.),At(1,D,650.),At(1,D,High),At(0,D,High),Y*Side,Paint);
            }
        }
    }

    static Point Crank(Point O,double Side)
    {
        // Правая и левая кривошипные шейки сдвинуты на четверть оборота.
        return O+(Side>0. ? Z*(-125.) : X*125.);
    }

    void Wheel(Point O,double Side)
    {
        Turn(O,Side,64,{{244,345,Dark},{314,345,Iron},{320,350,Steel},{320,360,Steel},
                        {313,365,Steel},{300,370,Tread},{300,465,Steel},{295,470,Paint},
                        {250,470,Paint},{244,464,Dark},{244,345,0}});
        // Торцы спиц точно стыкуются с гранями обода и ступицы.
        constexpr double A=Pi/64.,H=Pi/16.;
        for (int N=0;N<8;++N)
        {
            const double B=A+Pi*N/4.;
            const Point D{std::cos(B),0.,std::sin(B)},Cross{-D.Z,0.,D.U};
            const Point P=O+Y*(Side*407.);
            const double S=80.*std::sin(H),T=244.*std::sin(A);
            Bar(P+D*(80.*std::cos(H)),P+D*(244.*std::cos(A)),Cross*S,Y*25.,T/S,Paint);
        }
        Turn(O,Side,16,{{0,338,Dark},{74,338,Paint},{80,344,Paint},{80,478,Paint},
                        {74,484,Dark},{33,484,Dark},{33,487,0}},A-H);
        const Point Pin=Crank(O,Side),D=(Pin-O).Unit();
        Bar(O-D*40.+Y*(Side*497.),Pin+D*40.+Y*(Side*497.),Point{-D.Z,0.,D.U}*52.,Y*10.,.8,Paint,true);
        Turn(Pin,Side,24,{{29,507,Tread},{29,566,0}});
    }

    // Тендер в исходном меше заканчивается днищем на высоте 650 мм.
    // Ходовая под ним реконструирована по месту. Неприводные дисковые
    // колёса Ø460 мм, ширина катания и положение гребней как у ведущих.
    void Tender()
    {
        // Сцепная тяга между торцом рамы и передней стенкой тендера.
        Bar({2400.,0.,715.},{2520.,0.,715.},Y*162.,Z*48.,.5,Iron);
        Bar({2520.,0.,715.},{2980.,0.,715.},Y*81.,Z*48.,1.,Steel);
        Bar({2980.,0.,715.},{3100.,0.,715.},Y*81.,Z*48.,2.,Iron);
        for (double Side:{-1.,1.})
        {
            // Продольные балки под днищем, снаружи от бандажей.
            const Point P{4400.,576.*Side,530.},U=X*1300.,W=Y*70.;
            Bar(P,P+Z*120.,U,W,1.,Iron);
            Face(P-U-W,P+U-W,P+U+W,P-U+W,Z*(-1.),Black);
        }
        for (double U:{3650.,5150.})
        {
            const Point O{U,0.,350.};
            Turn(O,1.,16,{{38,-345,Steel},{38,345,0}});
            for (double Side:{-1.,1.})
            {
                Turn(O,Side,32,{{38,345,Iron},{244,345,Iron},{250,350,Steel},{250,360,Steel},
                                {230,370,Tread},{230,465,Steel},{225,470,Iron},{190,470,Dark},
                                {70,443,Iron},{44,470,0}});
                Turn(O,Side,16,{{44,470,Steel},{44,526,0}});
                // Верхняя грань буксы без зазора переходит в опору.
                constexpr double A=Pi/12.;
                const Point P=O+Y*(Side*576.);
                Turn(O,Side,12,{{0,526,Black},{72,526,Iron},{72,626,Steel},{0,626,0}},A);
                Bar(P+Z*(72.*std::cos(A)),P+Z*180.,X*(72.*std::sin(A)),Y*40.,5.,Iron);
                Turn(O,Side,12,{{49,626,Steel},{46,641,Iron},{0,641,0}});
            }
        }
    }

    void Chassis()
    {
        Rails();
        Frame();
        Tender();
        // Монтажные прокладки за двумя исходными боковыми корпусами.
        // Торцы примыкают к боковой стенке рамы и внутренней грани корпуса.
        for (double D:{-1.,1.})
            Bar({-3300.,569.5*D,730.},{-3300.,570.*D,730.},X*300.,Z*56.,1.,Iron);
        for (double U:{-2700.,-1600.,-500.,600.})
        {
            const Point O{U,0.,420.};
            Turn(O,1.,24,{{52,-214,Iron},{52,214,0}});
            for (double Side:{-1.,1.})
            {
                // Наружные участки оси между буксой и ступицей.
                Turn(O,Side,24,{{52,306,Iron},{52,338,0}});
                const Point P=O+Y*(Side*260.);
                constexpr double A=Pi/12.;
                Bar(P+Z*(87.*std::cos(A)),P+Z*230.,X*(87.*std::sin(A)),Y*36.,2.6,Iron);
                Turn(O,Side,12,{{0,214,Black},{87,214,Iron},{87,306,Black},{0,306,0}},A);
                Wheel(O,Side);
            }
        }
    }

    // Раструб тяги стыкуется с четырьмя гранями головки. Закрытых
    // поперечных стенок между тремя участками шатуна нет.
    void Shoulder(Point O,double Direction)
    {
        const auto End=[&](int K,double Side,bool Inner)
        {
            const double A=Pi*K/12.;
            return O+Point{Direction*(Inner ? 56.*std::cos(A) : 132.),Side*14.,
                           (Inner ? 56. : 44.)*std::sin(A)};
        };
        for (double D:{-1.,1.})
        {
            for (int K=-2;K<2;++K)
                Face(End(K,D,true),End(K+1,D,true),End(K+1,D,false),End(K,D,false),Y*D,Rod);
            const int K=D>0. ? 2 : -2;
            Face(End(K,-1.,true),End(K,1.,true),End(K,1.,false),End(K,-1.,false),Z*D,Rod);
        }
    }

    void Coupling()
    {
        for (double Side:{-1.,1.}) for (int K=0;K<4;++K)
        {
            const auto Pin=Crank({-2700.+1100.*K,0.,420.},Side);
            Turn(Pin,Side,24,{{29,520,Steel},{36,520,Rod},{36,526,Rod},{56,526,Rod},
                              {56,562,Rod},{36,562,Rod},{36,565,Steel},{29,565,0}});
            Turn(Pin,Side,6,{{0,566,Steel},{34,566,Rod},{34,580,Rod},{29,585,Steel},{0,585,0}});
            if (K==3) continue;
            const Point A=Pin+Y*(Side*544.);
            Shoulder(A,1.);
            Bar(A+X*132.,A+X*968.,Z*22.,Y*14.,1.,Rod);
            Shoulder(A+X*1100.,-1.);
        }
    }
};

struct Patch { uint32_t First,Last,Start,End; };
inline constexpr Patch Solid[]={{942,961,1884,1923},{1046,1057,2120,2143},
                                {1154,1777,2360,3607},{1788,2411,3628,4875}};
inline constexpr Patch Link[]={{342,365,696,743}};

// Сохраняем номера граней и вершин у остального памятника. Новая сетка
// сначала заполняет все освобождённые ячейки, затем добавляется в хвост.
inline bool Build(uint32_t Section,std::vector<FVertex>& V,std::vector<uint32_t>& I)
{
    if (Section!=10 && Section!=14) return true;
    const bool Rods=Section==14;
    if (V.size()<(Rods ? 744u : 4916u) || I.size()<(Rods ? 366u : 2432u)*3) return false;
    const auto Slots=Rods ? std::span<const Patch>(Link) : std::span<const Patch>(Solid);
    std::vector<uint32_t> Map,Indices;
    std::vector<bool> Reused(V.size()),Changed(I.size());
    for (auto S:Slots)
    {
        for (uint32_t K=S.Start;K<=S.End;++K)
        {
            Reused[K]=true;
            Map.push_back(K);
        }
        for (uint32_t K=S.First*3;K<(S.Last+1)*3;++K)
        {
            if (I[K]<S.Start || I[K]>S.End) return false;
            Changed[K]=true;
            Indices.push_back(K);
        }
    }
    for (size_t K=0;K<I.size();++K)
        if (I[K]>=V.size() || Reused[I[K]]!=Changed[K]) return false;
    Builder B(Rods);
    if (Rods) B.Coupling(); else B.Chassis();
    if (B.V.size()<Map.size() || B.I.size()<Indices.size()) return false;
    V.reserve(V.size()+B.V.size()-Map.size());
    I.reserve(I.size()+B.I.size()-Indices.size());
    for (size_t K=0;K<B.V.size();++K)
    {
        if (K<Map.size()) V[Map[K]]=B.V[K];
        else { Map.push_back(uint32_t(V.size())); V.push_back(B.V[K]); }
    }
    for (size_t K=0;K<B.I.size();++K)
    {
        const auto A=Map[B.I[K]];
        if (K<Indices.size()) I[Indices[K]]=A;
        else I.push_back(A);
    }
    return true;
}
}
