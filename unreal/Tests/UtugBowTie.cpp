// UtugBowTie DATA UTUG [--measure]. Сетка свидетеля P35H. Все расстояния в мм.
#define P35_SEAM_LIBRARY
#include "UtugSeam.cpp"
#include "PosadkaLetterStage.h"
#include "LetterReview.h"
#include <cassert>

namespace
{
constexpr int Start=13738,End=14946,Left=14260,Right=13764,Knot=14790,Stud=4327;
float Mm(Vec A,Vec B){return 10.f*std::sqrt((A+B*(-1.f)).Size2());}
struct Tie
{
    Suit M;
    struct Pair {int A,B;float Length;};
    std::vector<Pair> Edges,Wings,Seams;
    explicit Tie(const R::Model& Pilot):M(Pilot,true)
    {
        M.Faces.clear();
        M.Pants.clear();
        const auto& S=M.Cloth;
        const auto Rest=[&](int I){return S.Rest[I].P.UE(100);};
        const auto Edge=[&](int A,int B){return Pair{A,B,Mm(Rest(A),Rest(B))};};
        for (const int I:{Left,Right}) Wings.push_back(Edge(I,Knot));
        Wings.push_back(Edge(Left,Right));
        std::map<std::array<float,3>,int> Weld;
        for (int I=Start;I<End;++I)
        {
            const auto V=S.Rest[I].P;
            const auto [It,New]=Weld.emplace(std::array<float,3>{V.X,V.Y,V.Z},I);
            if (!New) Seams.push_back(Edge(I,It->second));
        }
        const auto Inside=[](int I){return I>=Start && I<End;};
        for (size_t I=0;I<S.Index.size();I+=3)
        {
            const int A=S.Index[I],B=S.Index[I+1],C=S.Index[I+2];
            assert(Inside(A)==Inside(B) && Inside(B)==Inside(C));
            const Suit::Face F{int(I/3),A,B,C};
            if (Inside(A))
            {
                M.Faces.push_back(F);
                for (auto E:{Edge(A,B),Edge(B,C),Edge(C,A)}) Edges.push_back(E);
            }
            else for (int J:{A,B,C})
            {
                const auto V=S.Rest[J].P;
                if (V.Y<1.32f || V.Y>1.62f || V.Z<0.f || std::abs(V.X)>.14f) continue;
                M.Pants.push_back(F); // вторая поверхность для Suit::Crossings
                break;
            }
        }
        assert(M.Faces.size()==2187 && Weld.size()==1204 && Seams.size()==4);
    }
};
struct Sweep
{
    int Frames=0,Probes=0,Pierced=0,Peak=0;
    float Edges=0,Wings=0,Seams=0,StudError=0;
    void Check(Tie& T,const float* Bones,bool Probe)
    {
        ++Frames;
        auto& M=T.M;
        auto& X=M.Points;
        R::Skin(M.Cloth,Bones,0.f,[&](size_t I,Vec Position,Vec N,Vec U)
        {
            if (I>=Start && I<End)
                assert(Position.Valid(300.f) && std::abs(N.Size2()-1)<.001f && std::abs(U.Size2()-1)<.001f &&
                       std::abs(N.Dot(U))<.001f);
            X[I]=Position;
        });
        const auto Error=[&](float& PeakError,const auto& Pairs)
        {
            for (const auto& E:Pairs) PeakError=std::max(PeakError,std::abs(Mm(X[E.A],X[E.B])-E.Length));
        };
        Error(Edges,T.Edges);
        Error(Wings,T.Wings);
        Error(Seams,T.Seams);
        // Отдельно от диаметра сверяем зазор между узлом и пуговицей
        // по всем вершинам бабочки. Разрешена толщина прокладки до 2 мм.
        const auto Base=M.Cloth.Rest[Stud].P.UE(100);
        for (int I=Start;I<End;++I)
            StudError=std::max(StudError,std::abs(Mm(X[I],X[Stud])-Mm(M.Cloth.Rest[I].P.UE(100),Base)));
        if (Probe)
        {
            ++Probes;
            const int Pairs=M.Crossings();
            Pierced+=Pairs>0;
            Peak=std::max(Peak,Pairs);
        }
    }
    bool Report(int Hz,const char* Label) const
    {
        std::printf("%d,%s,%d,%.5f,%.5f,%.5f,%.5f,%d,%d,%d\n",
            Hz,Label,Frames,Edges,Wings,Seams,StudError,Probes,Pierced,Peak);
        return Edges<.001f && Wings<.001f && Seams<.001f && StudError<2.f && Probes && !Pierced;
    }
};
}
int main(int argc,char** argv)
{
    const bool Measure=argc==4 && std::string_view(argv[3])=="--measure";
    if (argc!=3 && !Measure) return 2;
    Library G;
    R::Model Pilot;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    Tie T(Pilot);
    std::puts("hz,phase,poses,edge_error_mm,span_error_mm,seam_mm,stud_error_mm,probes,pierced,max_pairs");
    // Сохраняем исходную посадку без матриц отдельно от проверки в движении.
    Sweep Raw;
    Raw.Check(T,nullptr,true);
    Raw.Report(0,"Bind");
    bool Pass=true;
    float Bones[27*12]{};
    for (int Hz:{30,60,120})
    {
        Sweep Walk,Steer,Visit;
        auto N=LetterReview::Start(4);
        for (int I=0;I<34*Hz;++I)
        {
            const float Time=float(I)/Hz;
            const bool Probe=I%(Hz/10)==0;
            if (I<2*Hz)
            {
                G.Sample(Time,Time*200.f/Library::StrideCm(0.f),1.f,0.f,0.f,0.f,2.f,Bones);
                Walk.Check(T,Bones,Probe);
            }
            if (I<4*Hz)
            {
                G.Sample(Time,0.f,0.f,0.f,0.f,0.f,std::sin(Time*1.570796327f),Bones);
                Steer.Check(T,Bones,Probe);
            }
            PosadkaMothersYard::Pose(N.Visit,true,G,Pilot,Bones);
            Visit.Check(T,Bones,Probe);
            LetterReview::Next(N,4,I*(120/Hz),Hz);
        }
        assert(N.Visit.Ready());
        Pass&=Walk.Report(Hz,"Walk");
        Pass&=Steer.Report(Hz,"Steer");
        Pass&=Visit.Report(Hz,"Letter42");
    }
    return Pass || Measure ? 0:1;
}
