// Из unreal/ запустите Tests/StampCross.py с каталогом PartialContact.
// Сравниваем два слоя одной MI_1. Координаты в см в масштабе колеса.
#include "ReleaseMesh.h"
#include <array>
#include <limits>

namespace
{
using Point=ReleaseMesh::Point;
using Face=ReleaseMesh::Face;
using Triangle=std::array<Point,3>;
static_assert(sizeof(Triangle)==9*sizeof(double));
constexpr double Eps=1.e-7;

struct Span
{
    double Low,High;
    Span(const Triangle& T,Point N)
    {
        const double A=T[0].Dot(N),B=T[1].Dot(N),C=T[2].Dot(N);
        Low=std::min({A,B,C});
        High=std::max({A,B,C});
    }
};

bool Separated(const Triangle& T,const Triangle& U,Point Axis,bool& Interior)
{
    const double L=Axis.Length();
    if (L<1.e-15) return false;
    const Point N=Axis*(1./L);
    const Span A(T,N),B(U,N);
    const double Gap=std::max(B.Low-A.High,A.Low-B.High);
    if (Gap>=-Eps) Interior=false;
    return Gap>Eps;
}

// Биты 1 и 2 различают общую границу и поперечное пересечение.
// Бит 4 даёт независимую сверку открытых рёбер методом ReleaseMesh.
unsigned Contact(const Triangle& T,const Triangle& U)
{
    const Point A=(T[1]-T[0]).Cross(T[2]-T[0]),B=(U[1]-U[0]).Cross(U[2]-U[0]);
    if (A.Length()<1.e-13 || B.Length()<1.e-13) return 0;
    bool Interior=true;
    if (Separated(T,U,A,Interior) || Separated(T,U,B,Interior)) return 0;
    const bool Parallel=A.Cross(B).Length()<1.e-12*A.Length()*B.Length();
    for (int I=0;I<3;++I)
    {
        const auto E=T[(I+1)%3]-T[I],F=U[(I+1)%3]-U[I];
        if (Parallel && (Separated(T,U,E.Cross(A),Interior) || Separated(T,U,F.Cross(B),Interior))) return 0;
        for (int J=0;J<3;++J)
            if (Separated(T,U,E.Cross(U[(J+1)%3]-U[J]),Interior)) return 0;
    }
    const bool Hit=Face{T[0],T[1],T[2]}.Crosses({U[0],U[1],U[2]});
    return (Interior && !Parallel ? 2u : 1u) | (Hit ? 4u : 0u);
}

double Det(Point A,Point B) { return A.X*B.Z-A.Z*B.X; }

// На пересечении проекций треугольников в XZ разность осевых высот линейна.
// Проверять только вершины штриха нельзя. Худшая точка бывает внутри длинной
// фаски на ребре опоры. При складке минимум отсчитывается от наружного слоя.
void Range(const Triangle& Stamp,const Triangle& Base,int Side,double& Low,double& High)
{
    const Point A=Base[1]-Base[0],B=Base[2]-Base[0];
    const double D=Det(A,B);
    if (std::abs(D)<1.e-13) return;
    Point P[10]={Stamp[0],Stamp[1],Stamp[2]},Temp[10];
    int N=3;
    for (int K=0;K<3 && N>0;++K)
    {
        int Count=0;
        const Point E=Base[(K+1)%3]-Base[K];
        for (int I=0;I<N;++I)
        {
            const Point U=P[I],V=P[(I+1)%N];
            const double X=Det(E,U-Base[K])/D,Y=Det(E,V-Base[K])/D;
            if (X>=0.) Temp[Count++]=U;
            if ((X<0.)!=(Y<0.)) Temp[Count++]=U+(V-U)*(X/(X-Y));
        }
        N=Count;
        std::copy_n(Temp,N,P);
    }
    for (int I=0;I<N;++I)
    {
        const Point V=P[I]-Base[0];
        const double Height=10.*Side*(V.Y-A.Y*Det(V,B)/D-B.Y*Det(A,V)/D);
        Low=std::min(Low,Height);
        High=std::max(High,Height);
    }
}

struct Bounds
{
    Span X,Y,Z;
    explicit Bounds(const Triangle& T): X(T,{1,0,0}),Y(T,{0,1,0}),Z(T,{0,0,1}) {}
    static bool Overlap(Span A,Span B) { return A.Low<=B.High+Eps && B.Low<=A.High+Eps; }
    int Bin(double XPos) const { return std::clamp(int(XPos+64.),0,127); }
};

// На один штрих две записи, для погружения и выхода. Высоты в мм.
// Normal и Axial относятся к одной пересечённой грани Face. Projection
// хранит номер грани, давшей экстремум по всей проекции, даже при складке.
struct Depth
{
    double Normal=-1.,Axial=0.,Face=-1.,Projection=-1.;
    void Include(double Height,double Cosine,int Index)
    {
        if (Height*Cosine>Normal)
        {
            Normal=Height*Cosine;
            Axial=Height;
            Face=Index;
        }
    }
};
static_assert(sizeof(Depth)==4*sizeof(double));

void Compare(const Triangle* Base,int N,const Triangle* Stamps,int M,
             int Side,unsigned* Status,double* Heights,Depth* Pairs)
{
    std::array<std::vector<int>,128> Bins;
    std::vector<Bounds> Boxes;
    Boxes.reserve(N);
    for (int I=0;I<N;++I)
    {
        const auto& Box=Boxes.emplace_back(Base[I]);
        for (int K=Box.Bin(Box.X.Low-Eps);K<=Box.Bin(Box.X.High+Eps);++K) Bins[K].push_back(I);
    }
    for (int I=0;I<M;++I)
    {
        const Bounds S(Stamps[I]);
        unsigned Code=0;
        double Low=std::numeric_limits<double>::infinity(),High=-Low;
        Depth Both[2];
        const int First=S.Bin(S.X.Low-Eps);
        for (int K=First;K<=S.Bin(S.X.High+Eps);++K)
        {
            for (int J:Bins[K])
            {
                const auto& B=Boxes[J];
                if (K!=First && B.Bin(B.X.Low-Eps)!=K) continue;
                if (!Bounds::Overlap(S.X,B.X) || !Bounds::Overlap(S.Z,B.Z)) continue;
                const unsigned Hit=Bounds::Overlap(S.Y,B.Y) ? Contact(Stamps[I],Base[J]) : 0u;
                Code|=Hit;
                if (!Pairs)
                {
                    Range(Stamps[I],Base[J],Side,Low,High);
                    continue;
                }
                double L=std::numeric_limits<double>::infinity(),H=-L;
                Range(Stamps[I],Base[J],Side,L,H);
                if (L<Low) { Low=L; Both[0].Projection=J; }
                if (H>High) { High=H; Both[1].Projection=J; }
                if ((Hit&2u)==0 || L>H) continue;
                // Разность вдоль оси Y в точке XZ переводим в расстояние
                // до плоскости именно этого треугольника, до выбора максимума.
                const auto& T=Base[J];
                const Point Normal=(T[1]-T[0]).Cross(T[2]-T[0]);
                const double Cosine=std::abs(Normal.Y)/Normal.Length();
                Both[0].Include(-L,Cosine,J);
                Both[1].Include(H,Cosine,J);
            }
        }
        if (Pairs) std::copy_n(Both,2,Pairs+2*I);
        Status[I]=Code;
        Heights[I*2]=Low;
        Heights[I*2+1]=High;
    }
}
}

// Два массива по треугольникам оттиска. Каждый контакт считаем один раз на
// фаску независимо от того, сколько опорных треугольников она задевает.
extern "C" void StampCross(const Triangle* Base,int N,const Triangle* Stamps,int M,
                           int Side,unsigned* Status,double* Heights)
{
    Compare(Base,N,Stamps,M,Side,Status,Heights,nullptr);
}

extern "C" void StampDepth(const Triangle* Base,int N,const Triangle* Stamps,int M,
                           int Side,unsigned* Status,double* Heights,Depth* Pairs)
{
    Compare(Base,N,Stamps,M,Side,Status,Heights,Pairs);
}

// Independent finite segment test for exposed ridges and embedded feet.
// A bevel normally cuts through the sidewall. Its two edges should stay on
// opposite sides. Unlike Range, this does not project across distant folds.
extern "C" void StampEdges(const Triangle* Base,int N,const Point* Edges,int M,unsigned* Hits)
{
    std::array<std::vector<int>,128> Bins;
    std::vector<Bounds> Boxes;
    Boxes.reserve(N);
    for (int I=0;I<N;++I)
    {
        const auto& Box=Boxes.emplace_back(Base[I]);
        for (int K=Box.Bin(Box.X.Low);K<=Box.Bin(Box.X.High);++K) Bins[K].push_back(I);
    }
    for (int I=0;I<M;++I)
    {
        const Point P=Edges[2*I],Q=Edges[2*I+1];
        const Bounds S(Triangle{P,Q,Q});
        Hits[I]=0;
        for (int K=S.Bin(S.X.Low);K<=S.Bin(S.X.High) && !Hits[I];++K)
        {
            for (int J:Bins[K])
            {
                const auto& B=Boxes[J];
                if (!Bounds::Overlap(S.X,B.X) || !Bounds::Overlap(S.Y,B.Y) || !Bounds::Overlap(S.Z,B.Z)) continue;
                if (Face{Base[J][0],Base[J][1],Base[J][2]}.Cuts(P,Q))
                {
                    Hits[I]=1;
                    break;
                }
            }
        }
    }
}
