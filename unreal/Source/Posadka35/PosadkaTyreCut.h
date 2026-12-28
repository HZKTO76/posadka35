// Локальный разрыв внешней боковины при повреждении корда. Единицы сетки — см.
// На входе LOD0 и угол в системе самого колеса до вращения. Физика и WPO
// не зависят от частоты пересборки. У прокола без разрыва сетка остаётся целой.
#pragma once
#include "PosadkaBodyField.h"
#include <array>
#include <cstdint>
#include <vector>

namespace PosadkaTyres::Cut
{
using PosadkaDamage::Point;
struct Vertex
{
    Point P{},N{},T{};
    double U=0.,V=0.,Sign=1.;
    std::array<std::uint8_t,4> Color{};
};
struct Mesh
{
    std::vector<Vertex> Nodes;
    std::vector<std::uint32_t> Indices;
};

inline Point Unit(Point P)
{
    const double M=P.Length();
    return M>1.e-10 ? P*(1./M) : Point{};
}

inline Vertex Blend(const Vertex& A,const Vertex& B,double K)
{
    Vertex V;
    V.P=A.P+(B.P-A.P)*K;
    V.N=Unit(A.N+(B.N-A.N)*K);
    V.T=Unit(A.T+(B.T-A.T)*K);
    V.U=std::lerp(A.U,B.U,K);
    V.V=std::lerp(A.V,B.V,K);
    V.Sign=K<.5 ? A.Sign : B.Sign;
    for (int I=0;I<4;++I) V.Color[I]=std::uint8_t(std::lround(std::lerp(double(A.Color[I]),double(B.Color[I]),K)));
    return V;
}

// Секущая поверхность в локальной плоскости колеса. Направление щели
// связываем с косой складкой TYRE_CONTACT. Рисунок остаётся в резине,
// в том числе при повороте колеса и переходе угла через ±π.
struct Slit
{
    Point Radial,Along;
    double Centre,Half,Wide,Side;
    bool Stamped,Print;
    Slit(double S,double F,double A,double Damage,bool Stock,bool Ink):
        Radial{std::cos(A),0.,std::sin(A)},Along{-Radial.Z,0.,Radial.X},
        // На R14 заканчиваем до внешней хорды, где меняется способ
        // интерполяции WPO приподнятой маркировки.
        Centre(F+(Stock && F>20. && F<21. ? .47 : .53)*(28.48-F)),
        Half(.21*(28.48-F)*(.35+.65*Damage)),
        Wide(std::min(.66,.14*(28.48-F))*Damage),Side(S),Stamped(Stock),Print(Ink) {}

    struct Sample { std::uint32_t Id; double X,Z,Y; };
    Sample Project(Point P,std::uint32_t Id) const
    {
        const double X=Radial.Dot(P)-Centre;
        return {Id,X,Along.Dot(P)+.52*X,Side*P.Y};
    }
    double Distance(Sample P) const
    {
        const double U=P.X/Half;
        const double Wall=1.-U*U;
        const double Shift=.113*std::sin(7.*P.X)+.062*std::sin(19.*P.X+.6)+.025*std::sin(36.*P.X);
        const double Ridge=.85+.09*std::sin(13.*P.X+.9)+.057*std::sin(32.*P.X);
        const double D=std::abs(P.Z+Shift)-Wide*Ridge*Wall;
        return std::abs(D)<.0002 ? 0. : D;
    }
    static constexpr double CurlWidth=.38,Margin=.6;
    // Срез кромки заворачивается сильнее со стороны растяжения.
    // Функция одинакова у основания надписи и у самой надписи.
    double Lift(Sample P) const
    {
        if (P.Y<=5. || std::abs(P.X)>Half+.25 || std::abs(P.Z)>Wide+Margin) return 0.;
        const double Edge=std::clamp(1.-std::abs(Distance(P))/CurlWidth,0.,1.);
        const double T=Edge*Edge*(3.-2.*Edge);
        const double K=std::max(0.,1.-P.X*P.X/(Half*Half));
        return Side*Wide*T*K*(.21+.12*std::sin(8.*P.X+P.Z)+.08*std::sin(15.*P.X-2.*P.Z)+.125*P.Z);
    }
    bool Near(Sample A,Sample B,bool Broad=false) const
    {
        // Оба треугольника общего ребра обязаны выбрать одни точки
        // деления. Иначе на складке между ними откроется щель после WPO.
        // На плече у протектора делим ещё 1,25 мм за концом разрыва.
        // На внутренней стороне оставляем исходный переход к борту.
        const double Pad=Stamped && Broad ? CurlWidth : .27;
        return std::min(A.X,B.X)<Half+.125 && std::max(A.X,B.X)>-Half-.04 &&
               std::min(A.Z,B.Z)<Wide+Pad && std::max(A.Z,B.Z)>-Wide-Pad &&
               std::max(A.Y,B.Y)>6.;
    }
};

struct Builder
{
    using Index=std::uint32_t;
    using Sample=Slit::Sample;
    Mesh& Part;
    const Slit Shape;
    std::vector<Index> Next;
    std::size_t Budget;
    bool Changed=false,Failed=false;
    int Walls=0;
    Builder(Mesh& In,Slit S):Part(In),Shape(S),Budget(In.Nodes.size()+50000)
    {
        Next.reserve(In.Indices.size()+14000);
    }

    Index Add(Vertex V)
    {
        if (Part.Nodes.size()>=Budget) { Failed=true; return 0; }
        Part.Nodes.push_back(V);
        return Index(Part.Nodes.size()-1);
    }
    void Tri(Index A,Index B,Index C)
    {
        Next.push_back(A);Next.push_back(B);Next.push_back(C);
    }
    Sample Mix(Sample A,Sample B,double K)
    {
        if (K<=0.) return A;
        if (K>=1.) return B;
        const auto I=Add(Blend(Part.Nodes[A.Id],Part.Nodes[B.Id],K));
        return Shape.Project(Part.Nodes[I].P,I);
    }

    // Внутренняя поверхность проходит через четыре слоя. На верхнем
    // ребре точно повторяем координаты разрезанного треугольника.
    void Strip(const Vertex& A,const Vertex& B,double Low,double High,std::uint8_t Tone)
    {
        const auto Inset=[&](Point P,double Depth)
        {
            const auto S=Shape.Project(P,0);
            const double Curl=Depth*(.46-Depth)*(.88+.28*std::sin(17.*S.X+3.*S.Z));
            return P+Point{0.,Shape.Lift(S)-Shape.Side*Depth,0.}-Shape.Along*(Curl*S.Z)-Shape.Radial*(.15*Curl*S.X);
        };
        const Point P=Inset(A.P,Low),Q=Inset(B.P,Low),R=Inset(A.P,High),S=Inset(B.P,High);
        const Point N=Unit((R-Q).Cross(P-Q));
        const auto Make=[&](Vertex V,Point Pos)
        {
            V.P=Pos;V.N=N;V.T=Unit(Q-P);V.Sign=1.;
            V.Color={Tone,Tone,std::uint8_t(Tone+1),251};
            if (Shape.Stamped) { V.U=-12.88;V.V=-12.; }
            return Add(V);
        };
        const auto I=Make(A,P),J=Make(B,Q),K=Make(A,R),L=Make(B,S);
        Tri(J,I,K);
        Tri(J,K,L);
    }
    void Fibre(Vertex Root,double Sign,unsigned Key)
    {
        // Обрыв текстильного пучка. Небольшой разброс длины, изгиба и
        // потемнения воспроизводим при каждом открытии одного колеса.
        auto Random=[&]()
        {
            Key=Key*1664525u+1013904223u;
            return double(Key>>8)/16777216.;
        };
        const double Fray=Random();
        double Length=(.215+.65*Fray*Fray)*std::min(1.,Shape.Wide/.55);
        const double Width=.014+.019*Random();
        const auto Shade=std::uint8_t(12+41*Random());
        // Порядок вычисления двух слагаемых отличается у компиляторов.
        // Сначала берём касательную составляющую, затем радиальную.
        const double Along=.52+.50*Random();
        const double Radial=.31+.87*Random();
        const Point Axis=Unit(Shape.Radial*Radial+Shape.Along*Along)*(-Sign);
        const Point Y{0.,Shape.Side,0.};
        const Point Z=Unit(Axis.Cross(Y));
        // Не выводим оборванный конец через противоположный край.
        for (int Step=1;Step<=12;++Step)
        {
            const double L=Length*(Step/12.);
            if (L>.14 && Shape.Distance(Shape.Project(Root.P+Axis*L,0))>-.075)
            {
                Length=L-.06;
                break;
            }
        }
        if (Length<.15) return;
        const double Curve=(Random()-.5)*Length*.32;
        const double Spring=(Random()-.60)*Length*.40;
        Root.P.Y+=Shape.Lift(Shape.Project(Root.P,0));
        Root.P=Root.P+Y*(-.22-.045*Random())-Axis*.075;
        Root.Color={Shade,std::uint8_t(.81*Shade),std::uint8_t(.54*Shade),250};
        if (Shape.Stamped) { Root.U=-12.79;Root.V=-12.; }
        constexpr int Sides=7;
        const auto First=Index(Part.Nodes.size());
        for (int K=0;K<4;++K)
        {
            const double T=K/3.;
            const Point Centre=Root.P+Axis*(Length*T)+Y*(T*T*Spring)+Z*(T*T*Curve);
            for (int J=0;J<Sides;++J)
            {
                const double A=J*(6.283185307179586/Sides)+.24*T;
                Vertex V=Root;
                V.N=Y*std::cos(A)+Z*std::sin(A);
                V.P=Centre+V.N*(Width*(1.-.65*T*T*T));
                V.T=Axis;V.Sign=1.;
                Add(V);
            }
            if (Failed) return;
            if (!K) continue;
            for (int J=0;J<Sides;++J)
            {
                const Index P=First+(K-1)*Sides+J,Q=First+(K-1)*Sides+(J+1)%Sides;
                Tri(P,P+Sides,Q); Tri(Q,P+Sides,Q+Sides);
            }
        }
        const Index End=Index(Part.Nodes.size());
        for (int J=0;J<Sides;++J)
        {
            Vertex Tip=Part.Nodes[End-Sides+J];
            Tip.N=Axis;
            Tip.T=Y;
            Add(Tip);
        }
        for (int J=1;J<Sides-1;++J) Tri(End,End+J+1,End+J);
    }

    void Edge(Sample A,Sample B)
    {
        const Vertex P=Part.Nodes[A.Id],Q=Part.Nodes[B.Id];
        if ((P.P-Q.P).Length()<1.e-7) return;
        ++Walls;
        Strip(P,Q,0.,.054,6);
        Strip(P,Q,.054,.19,3);
        Strip(P,Q,.19,.27,10);
        Strip(P,Q,.27,.46,2);
        // Задаём шаг по материалу, а не по числу треугольников на боковине.
        constexpr double Pitch=.117;
        const double L=std::min(A.X,B.X),H=std::max(A.X,B.X);
        const double Sign=A.Z+B.Z>0. ? 1. : -1.;
        const double Start=Pitch*(Sign>0. ? .27 : .71);
        for (int I=int(std::ceil((L-Start)/Pitch));I*Pitch+Start<H;++I)
        {
            const double X=I*Pitch+Start;
            if (std::abs(X)>=.91*Shape.Half) continue;
            const double K=(X-A.X)/(B.X-A.X);
            Fibre(Blend(P,Q,K),Sign,unsigned(I+100)*963421u+(Sign>0. ? 30452u : 752123u));
        }
    }
    void Clip(Sample A,Sample B,Sample C,bool Solid)
    {
        const Sample S[]={A,B,C};
        // На фаске букв высота измеряется долями миллиметра. Если
        // прорезь ближе 10 мкм к вершине рельефа, используем саму
        // вершину, иначе при записи float остаются узкие иглы.
        const auto Distance=[&](Sample P)
        {
            const double Value=Shape.Distance(P);
            return !Solid && std::abs(Value)<.001 ? 0. : Value;
        };
        const double D[]={Distance(A),Distance(B),Distance(C)};
        Sample Polygon[6]{},Exit{},Enter{};
        int Count=0;
        bool Cut=false;
        for (int I=0;I<3;++I)
        {
            const int J=(I+1)%3;
            if (D[I]>=0.) Polygon[Count++]=S[I];
            else Changed=true;
            if ((D[I]<0.)==(D[J]<0.)) continue;
            const auto V=Mix(S[I],S[J],D[I]/(D[I]-D[J]));
            if (D[I]>=0.) Exit=V; else Enter=V;
            Polygon[Count++]=V;
            Cut=true;
        }
        for (int K=2;K<Count;++K)
        {
            const auto I=Polygon[0].Id,J=Polygon[K-1].Id,L=Polygon[K].Id;
            if (I!=J && I!=L && J!=L) Tri(I,J,L);
        }
        if (Solid && Cut) Edge(Exit,Enter);
    }
    void Divide(Sample A,Sample B,Sample C,bool Solid,int Level=0)
    {
        if (Failed) return;
        if (Level>26) { Failed=true;return; }
        const Sample P[]={A,B,C};
        int Split=-1;
        double Best=.178*.178;
        for (int I=0;I<3;++I)
        {
            const Sample J=P[I],K=P[(I+1)%3];
            if (!Shape.Near(J,K))
            {
                // Переход к длинным исходным рёбрам. За кромкой делим
                // только фаску оттиска внутри полосы загиба и края
                // боковины у конца прорези, сохраняя сам контур разреза.
                if (!Shape.Stamped || !Shape.Near(J,K,true)) continue;
                if (Solid ? std::max(std::abs(J.X),std::abs(K.X))<Shape.Half :
                    std::max(std::abs(J.Z),std::abs(K.Z))>Shape.Wide+Slit::Margin) continue;
                if (std::min(Shape.Distance(J),Shape.Distance(K))<Slit::CurlWidth) continue;
            }
            const double DX=J.X-K.X,DZ=J.Z-K.Z;
            double Length=DX*DX+DZ*DZ;
            if (Shape.Stamped && !Solid)
            {
                // В координатах наклонной прорези длинная фаска буквы
                // укорачивается. Для оттиска нужна длина до проекции.
                const Point D=Part.Nodes[J.Id].P-Part.Nodes[K.Id].P;
                Length=D.Dot(D);
            }
            if (Length>Best) { Best=Length;Split=I; }
        }
        if (Split<0) { Clip(A,B,C,Solid);return; }
        const auto U=P[Split],V=P[(Split+1)%3],W=P[(Split+2)%3];
        const auto Mid=Mix(U,V,.5);
        Divide(U,Mid,W,Solid,Level+1);
        Divide(Mid,V,W,Solid,Level+1);
    }

    bool Run()
    {
        const auto Size=Part.Nodes.size();
        Part.Nodes.reserve(Size+11000);
        for (std::size_t K=0;K<Part.Indices.size();K+=3)
        {
            const Index I=Part.Indices[K],J=Part.Indices[K+1],L=Part.Indices[K+2];
            if (I>=Size || J>=Size || L>=Size) { Failed=true;break; }
            const auto& A=Part.Nodes[I];
            const auto& B=Part.Nodes[J];
            const auto& C=Part.Nodes[L];
            const auto U=Shape.Project(A.P,I),V=Shape.Project(B.P,J),W=Shape.Project(C.P,L);
            if (std::min({U.Y,V.Y,W.Y})<5. || (!Shape.Near(U,V,true) && !Shape.Near(V,W,true) && !Shape.Near(W,U,true)))
            {
                Tri(I,J,L);
                continue;
            }
            // Отдельно обрезаем оттиск и выступающие грунтозацепы.
            // Для толщины берём только несущую боковину, иначе на одном
            // разрезе получилось бы несколько пересекающихся торцов.
            const double Lo=std::min({A.U,B.U,C.U}),Hi=std::max({A.U,B.U,C.U});
            const bool Relief=Shape.Stamped && std::abs(Lo+12.79)<.005 &&
                (std::abs(Hi+12.60)<.005 || std::abs(Hi+12.79)<.005);
            Divide(U,V,W,!Relief && !Shape.Print);
            if (Failed) break;
        }
        if (Failed || !Changed || (!Shape.Print && Walls<3))
        {
            Part.Nodes.resize(Size);
            return false;
        }
        for (auto& V:Part.Nodes)
        {
            if (V.Color[3]==250 || V.Color[3]==251) continue;
            const auto P=Shape.Project(V.P,0);
            const double D=Shape.Lift(P);
            if (D==0.) continue;
            V.P.Y+=D;
            constexpr double H=.012;
            const auto Gradient=[&](Point Axis)
            {
                return (Shape.Lift(Shape.Project(V.P+Axis*H,0))-Shape.Lift(Shape.Project(V.P-Axis*H,0)))/(.02+2.*H);
            };
            V.N=Unit(V.N-(Shape.Radial*Gradient(Shape.Radial)+Shape.Along*Gradient(Shape.Along))*V.N.Y);
            V.T=Unit(V.T-V.N*V.N.Dot(V.T));
        }
        // На тонких фасках и обрезанных буквах градиент гладкой
        // поверхности иногда смотрит за край. Разрываем сглаживание
        // только здесь. Проверяем положение после округления до float.
        const auto Quantize=[](Point P){return Point{float(P.X),float(P.Y),float(P.Z)};};
        for (std::size_t K=0;K<Next.size();K+=3)
        {
            const auto I=Next[K],J=Next[K+1],L=Next[K+2];
            const auto& A=Part.Nodes[I];
            if (A.Color[3]!=255 || (I<Size && J<Size && L<Size &&
                std::abs(A.P.Dot(Shape.Radial)-Shape.Centre)>Shape.Half+.5)) continue;
            const auto& B=Part.Nodes[J];
            const auto& C=Part.Nodes[L];
            const Point Origin=Quantize(A.P);
            const Point Face=(Quantize(C.P)-Origin).Cross(Quantize(B.P)-Origin);
            const Point Average=A.N+B.N+C.N;
            const double D=Face.Dot(Average);
            if (D>0. && D*D>.04*Face.Dot(Face)*Average.Dot(Average)) continue;
            const auto Normal=Unit(Face);
            if (Normal.Dot(Normal)<.5) continue;
            // При исчерпании лимита оставляем сглаженные нормали на
            // оставшихся гранях. Геометрия уже построена и проверена.
            if (Part.Nodes.size()+3>Budget) break;
            for (int N=0;N<3;++N)
            {
                auto V=Part.Nodes[Next[K+N]];
                V.N=Normal;
                V.T=Unit(V.T-Normal*Normal.Dot(V.T));
                Next[K+N]=Add(V);
            }
        }
        Part.Indices.swap(Next);
        return true;
    }
};

inline bool Open(Mesh& Part,double Side,double Flange,double Angle,double Amount,bool Stamped,bool Print=false)
{
    if (Side*Side!=1. || !(Amount>0. && Amount<=1.) || !std::isfinite(Angle) ||
        !(Flange>=19. && Flange<=24.) || Part.Indices.size()%3 || Part.Nodes.size()>200000 ||
        Part.Indices.size()>600000) return false;
    return Builder(Part,Slit(Side,Flange,Angle,Amount,Stamped,Print)).Run();
}
}
