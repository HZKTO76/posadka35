// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic Tests/DebrisOverlap.cpp -o DebrisOverlap
// ./DebrisOverlap Content/PosadkaData/runtime <корень экспортов Coachwork> > overlap.csv
// Стенд «Стена», 70 км/ч. У вогнутых деталей в объём внешней выпуклой
// оболочки входит воздух. Поэтому объёмы служат для диагностики. Тест
// требует покоя всех пяти деталей и отсутствия проколов граней в конце.
#include "DebrisFixture.h"
#include <array>
#include <sstream>

namespace
{
using namespace DebrisFixture;
constexpr int Directions=49;

struct Slab
{
    Vec N{};
    double Lo=1.e9,Hi=-1.e9;
    void Add(double D) { Lo=std::min(Lo,D); Hi=std::max(Hi,D); }
};
struct Bounds
{
    Slab X,Y,Z;
    void Add(Vec V) { X.Add(V.X); Y.Add(V.Y); Z.Add(V.Z); }
    bool Overlaps(const Bounds& B) const
    {
        return X.Lo<=B.X.Hi && X.Hi>=B.X.Lo && Y.Lo<=B.Y.Hi && Y.Hi>=B.Y.Lo && Z.Lo<=B.Z.Hi && Z.Hi>=B.Z.Lo;
    }
};
struct Envelope : Bounds
{
    Cloud Vertices;
    std::vector<Slab> Local,World;
    bool Fixed=false;
    int Mode=0;
    void Build(const Cloud& Stock,const Field* Grid)
    {
        Vertices=Stock;
        if (Grid) for (auto& V:Vertices)
        {
            const auto D=Grid->At({V.Z*100.,-V.X*100.,V.Y*100.});
            V=V+Vec{-D.Y,D.Z,D.X}*.01;
        }
        // Измеряем проекции всех вершин P35M по 49 осям сетки 5³.
        // Здесь нет опор или плоскостей, выбранных решателем столкновений.
        Local.clear();
        for (int I=0;I<=2;++I) for (int J=-2;J<=2;++J) for (int K=-2;K<=2;++K)
        {
            if (I==0 && (J<0 || (J==0 && K<=0))) continue;
            if (I%2==0 && J%2==0 && K%2==0) continue;
            Slab S{{double(I),double(J),double(K)}};
            for (auto V:Vertices) S.Add(S.N.Dot(V));
            Local.push_back(S);
        }
        if (Local.size()!=Directions) throw std::runtime_error("invalid projection grid");
    }
    void Place(const Pose& P)
    {
        Mode=P.Mode;
        World.clear();
        for (auto S:Local)
        {
            const auto N=P.Apply(S.N);
            const double D=N.Dot(P.Origin);
            World.push_back({N,S.Lo+D,S.Hi+D});
        }
        X=Y=Z={};
        for (auto V:Vertices)
        {
            const auto Q=P.Origin+P.Apply(V);
            if (!std::isfinite(Q.Squared())) throw std::runtime_error("invalid debris pose");
            Add(Q);
        }
    }
};

// Выпуклый многоугольник в плоскости Y = const. Одна полуплоскость
// добавляет не более одной вершины к четырём углам общей рамки.
struct Slice
{
    static constexpr int Capacity=4+2*2*Directions;
    Vec A[Capacity],B[Capacity];
    Vec* In=A;
    Vec* Out=B;
    int Count=4;
    void Cut(Vec Normal,double D)
    {
        auto P=In[Count-1];
        double U=Normal.Dot(P)-D;
        int Next=0;
        for (int I=0;I<Count;++I)
        {
            const auto Q=In[I];
            const double V=Normal.Dot(Q)-D;
            if (Next+int(U*V<0.)+int(V<=0.)>Capacity) throw std::runtime_error("invalid convex slice");
            if (U*V<0.) Out[Next++]=P+(Q-P)*(U/(U-V));
            if (V<=0.) Out[Next++]=Q;
            U=V;
            P=Q;
        }
        std::swap(In,Out);
        Count=Next;
    }
    double Area(const Envelope& L,const Envelope& R)
    {
        for (auto* S:{&L,&R}) for (const auto& Bound:S->World)
        {
            Cut(Bound.N,Bound.Hi);
            if (Count<3) return 0.;
            Cut(Bound.N*(-1.),-Bound.Lo);
            if (Count<3) return 0.;
        }
        double Sum=0.;
        for (int I=1;I<Count-1;++I) Sum+=Cross(In[I]-In[0],In[I+1]-In[0]).Y;
        return std::abs(Sum)*.5;
    }
};

double Millilitres(const Envelope& L,const Envelope& R)
{
    const double A=std::max(L.X.Lo,R.X.Lo),B=std::min(L.X.Hi,R.X.Hi);
    const double C=std::max(L.Z.Lo,R.Z.Lo),D=std::min(L.Z.Hi,R.Z.Hi);
    const double Lo=std::max(L.Y.Lo,R.Y.Lo),Hi=std::min(L.Y.Hi,R.Y.Hi);
    if (A>=B || C>=D || Lo>=Hi) return 0.;
    // Квадратура по серединам слоёв толщиной не более 1 см.
    const int N=std::max(2,int(std::ceil((Hi-Lo)*100.)));
    const double H=(Hi-Lo)/N;
    double Volume=0.;
    for (int I=0;I<N;++I)
    {
        const double Y=Lo+(I+.5)*H;
        Slice P;
        P.In[0]={A,Y,C}; P.In[1]={B,Y,C}; P.In[2]={B,Y,D}; P.In[3]={A,Y,D};
        Volume+=P.Area(L,R)*H;
    }
    return Volume*1.e6;
}

// В последней позе ищем прокол треугольников P35M открытым ребром.
// Касание концом ребра и совпадение в плоскости допускаются.
struct Face : Bounds
{
    Vec P[3];
    bool Cuts(const Face& Other) const
    {
        const auto U=P[1]-P[0],V=P[2]-P[0];
        for (int K=0;K<3;++K)
        {
            const auto Point=Other.P[K],Ray=Other.P[(K+1)%3]-Point;
            const auto H=Cross(Ray,V);
            const double D=H.Dot(U);
            if (std::abs(D)<1.e-14) continue;
            const auto T=Point-P[0],Q=Cross(T,U);
            const double A=T.Dot(H)/D,B=Ray.Dot(Q)/D,L=V.Dot(Q)/D;
            if (A>=0. && B>=0. && A+B<=1. && L>1.e-7 && L<1.-1.e-7) return true;
        }
        return false;
    }
};
std::vector<Face> Faces(const fs::path& File,const Envelope& S,const Pose& P,const Envelope& Other)
{
    const auto Bytes=Read(File);
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(Error);
    std::vector<Face> Out;
    std::size_t Base=0;
    for (const auto& Part:Sections)
    {
        for (unsigned I=0;I<Part.NumIndices;I+=3)
        {
            Face T{};
            for (int J=0;J<3;++J)
            {
                auto& V=T.P[J];
                V=P.Origin+P.Apply(S.Vertices.at(Base+Part.IndexAt(I+J)));
                T.Add(V);
            }
            if (T.Overlaps(Other)) Out.push_back(T);
        }
        Base+=Part.NumVertices;
    }
    return Out;
}

bool Crosses(const std::vector<Face>& A,const std::vector<Face>& B)
{
    for (const auto& L:A) for (const auto& R:B)
        if (L.Overlaps(R) && (L.Cuts(R) || R.Cuts(L)))
            return true;
    return false;
}

// Шаг решателя 120 Гц, замер через такт. Отделяем начальные 200 мс,
// первый отскок до 1 с и последующее движение вплоть до покоя.
struct Pair
{
    double Peak[3]{},Last=0.;
    int At[3]{};
    void Measure(const Envelope& A,const Envelope& B,int Tick)
    {
        if (A.Mode<2 || B.Mode<2) return;
        const int Phase=Tick<=24 ? 0 : Tick<=120 ? 1 : 2;
        Last=Millilitres(A,B);
        if (!std::isfinite(Last)) throw std::runtime_error("invalid overlap");
        if (Last>Peak[Phase]) { Peak[Phase]=Last; At[Phase]=Tick; }
    }
};

bool Test(Bodies& Garage,int Id,const fs::path& Root,std::ostream& Rows)
{
    const auto& Car=PosadkaLineup::Cars[Id];
    if (!Garage.Select(Car.Base,Id)) throw std::runtime_error("vehicle selection");
    Garage.Repair();
    const auto Folder=Root/std::to_string(Id);
    const auto Name=std::string(Bodies::File(Car.Source));
    auto World=FromPanels(Folder,Name);
    auto& Panels=Garage.Panels();
    auto& Body=Garage.Shell();
    const Vec P{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z},N{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z};
    Body.Hit(P,N,Trial.Speed,Trial.Radius,Trial.Slip);
    Panels.Hit(Profile(Id,Car.Base),P,N,Trial.Speed,Trial.Radius,Trial.Slip);
    std::array<Envelope,Rack::Count> Pieces{};
    Pair Pairs[Rack::Count][Rack::Count];
    Field Temp;
    for (int Tick=1;Tick<=Steps;++Tick)
    {
        Body.Step(PosadkaDrive::StepTime);
        Panels.Step(PosadkaDrive::StepTime,Body,{},&World);
        if (Tick%2) continue;
        bool Ready=false,Sleep=true;
        for (int I:Parts)
        {
            auto& A=Pieces.at(I);
            const auto Pose=Panels.Get(I,{});
            if (Pose.Mode<3) Sleep=false;
            if (Pose.Mode<2) continue;
            if (A.Mode==3 && Pose.Mode==3) continue;
            if (!A.Fixed)
            {
                const Field* Grid=Panels.Frozen(I);
                A.Fixed=!Panels.HasLive(I);
                if (!A.Fixed)
                {
                    if (!Ready) Ready=Garage.Refresh();
                    if (!Ready || !Panels.BuildLive(I,Garage.Grid,Temp)) throw std::runtime_error("live sheet");
                    Grid=&Temp;
                }
                if (!Grid && I!=3 && I!=4) throw std::runtime_error("missing deformation field");
                A.Build(World.Source[I],Grid);
            }
            A.Place(Pose);
        }
        for (int I:Parts) for (int J:Parts) if (I<J)
            Pairs[I][J].Measure(Pieces[I],Pieces[J],Tick);
        if (Sleep && Tick>120) break;
    }
    bool Ok=true;
    for (int I:Parts)
    {
        if (Pieces[I].Mode==3) continue;
        std::cerr<<Car.Spec.Type<<" panel "<<I<<(Pieces[I].Mode<2 ? " stayed attached" : " still moving")<<'\n';
        Ok=false;
    }
    const auto Load=[&](int A,int B)
    {
        const auto File=Name+"_"+std::to_string(A<3 ? A+1:A+2)+".p35";
        return Faces(Folder/File,Pieces[A],Panels.Get(A,{}),Pieces[B]);
    };
    for (int I:Parts) for (int J:Parts) if (I<J)
    {
        const auto& R=Pairs[I][J];
        Rows<<Id<<','<<Car.Spec.Type<<','<<I<<','<<J;
        for (int K=0;K<3;++K) Rows<<','<<R.Peak[K]<<','<<R.At[K];
        const bool Pierce=Pieces[I].Overlaps(Pieces[J]) && Crosses(Load(I,J),Load(J,I));
        Rows<<','<<R.Last<<','<<Pierce<<'\n';
        if (Pierce)
        {
            std::cerr<<Car.Spec.Type<<" intersecting panels "<<I<<" and "<<J<<'\n';
            Ok=false;
        }
    }
    return Ok;
}
}

int main(int Count,char** Args)
try
{
    if (Count!=3) throw std::runtime_error("usage: DebrisOverlap RUNTIME COACHWORK_ROOT");
    Bodies Garage;
    for (int I=0;I<Bodies::Size;++I)
    {
        const auto File=fs::path(Args[1])/(std::string(Bodies::File(I))+".soft");
        if (!Garage.Load(I,Read(File))) throw std::runtime_error("invalid "+File.string());
    }
    // При неполном комплекте панелей не отдаём частичную таблицу.
    std::ostringstream Rows;
    Rows<<"variant,car,a,b,first_ml,first_tick,bounce_ml,bounce_tick,late_ml,late_tick,final_ml,final_pierce\n";
    bool Ok=true;
    for (int I=0;I<PosadkaLineup::Count;++I) Ok&=Test(Garage,I,Args[2],Rows);
    std::cout<<Rows.str();
    if (!std::cout) return 2;
    return Ok ? 0:1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
