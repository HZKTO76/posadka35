// UtugSeam DATA UTUG [--hem] [--measure]. По умолчанию только брюки.
// --hem считает инверсии пол пиджака и их пересечения с брюками.
// CSV в stdout. В --measure номера проблемных треугольников Body (от 0)
// и число кадров с инверсией выводятся отдельно в stderr.
#include "../Source/Posadka35/PosadkaWarmStage.h"
#include "../Source/Posadka35/PosadkaPlant.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <algorithm>
#include <array>
#include <map>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace
{
namespace W=PosadkaWarm;
namespace R=PosadkaRig;
namespace L=PosadkaLocomotion;
using P=W::Phase;
using R::Vec;
using PosadkaReunion::Gesture::Cross;
using PosadkaGait::Library;

template<class T> void Read(T& Out,const std::filesystem::path& File)
{
    std::ifstream Input(File,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(Input),{}};
    if (!Input || !Out.Load(Data.data(),Data.size())) throw std::runtime_error(File.string());
}

struct Suit
{
    struct Face {int Id,A,B,C;};
    R::Section Cloth;
    std::vector<Face> Faces,Pants;
    std::vector<Vec> Points,Normals;

    std::vector<int> Weld;

    Suit(const R::Model& Pilot,bool Hem)
    {
        if (!PosadkaUtug::IsWitness(Pilot)) throw std::runtime_error("Expected Utug P35H");
        const auto& Body=Pilot.Parts[R::Body];
        // Тот же компонент, что в UtugClothes._Cut. Не захватывать
        // ботинки и пиджак при изменении порядка вершин в исходной сетке.
        constexpr int First=5658,End=6985;
        constexpr int JacketEnd=13738;
        if (Body.Rest.size()<JacketEnd) throw std::runtime_error("Missing suit");
        Cloth.Rest.assign(Body.Rest.begin()+First,Body.Rest.begin()+End);
        // Дубли UV с общей позицией в покое не образуют независимых граней.
        std::map<std::array<float,3>,int> Original;
        for (const auto& V:Cloth.Rest)
        {
            if (V.Color[0]!=230) throw std::runtime_error("Wrong trouser vertex range");
            const std::array<float,3> Key{V.P.X,V.P.Y,V.P.Z};
            Weld.push_back(Original.emplace(Key,int(Original.size())).first->second);
        }
        for (size_t I=0;I<Body.Index.size();I+=3)
        {
            const int A=Body.Index[I],B=Body.Index[I+1],C=Body.Index[I+2];
            const auto In=[](int J){return J>=First && J<End;};
            if (!In(A) && !In(B) && !In(C)) continue;
            if (!In(A) || !In(B) || !In(C)) throw std::runtime_error("Mixed trouser triangle");
            Faces.push_back({int(I/3),A-First,B-First,C-First});
        }
        if (Faces.size()!=2187) throw std::runtime_error("Unexpected trouser topology");
        if (Hem)
        {
            Pants.swap(Faces);
            // У нижней границы рукава и пол близкая высота. Выбор по
            // исходной позе и старшему суставу фиксирован для всех кадров.
            const auto Sleeve=[&](int I)
            {
                const int J=Body.Rest[I].Joint[0];
                return (J>=5 && J<=7) || (J>=9 && J<=11);
            };
            // Keep the original vertex indices for the runtime lap corrective.
            Cloth=Body;
            for (auto& F:Pants) {F.A+=First;F.B+=First;F.C+=First;}
            for (size_t I=0;I<Body.Index.size();I+=3)
            {
                const int A=Body.Index[I],B=Body.Index[I+1],C=Body.Index[I+2];
                if (std::min({A,B,C})<End || std::max({A,B,C})>=JacketEnd) continue;
                if (std::min({Body.Rest[A].P.Y,Body.Rest[B].P.Y,Body.Rest[C].P.Y})>=1.15f) continue;
                if (Sleeve(A) || Sleeve(B) || Sleeve(C)) continue;
                Faces.push_back({int(I/3),A,B,C});
            }
            if (Faces.size()!=2804) throw std::runtime_error("Unexpected hem topology");
        }
        Points.resize(Cloth.Rest.size());
        Normals.resize(Cloth.Rest.size());
    }

    using Triangle=std::array<Vec,3>;
    // Как в KasperStanceTest.crossings, обе грани пересекают плоскость
    // другой. Касание и копланарные складки не считаем пробоем ткани.
    static bool Pierce(const Triangle& A,const Triangle& B)
    {
        constexpr float Tol=.00002f; // 0,2 мкм при координатах UE в см
        const auto Span=[](const Triangle& T,Vec Origin,Vec Axis)
        {
            const float X=(T[0]+Origin*(-1)).Dot(Axis);
            const float Y=(T[1]+Origin*(-1)).Dot(Axis);
            const float Z=(T[2]+Origin*(-1)).Dot(Axis);
            return std::minmax({X,Y,Z});
        };
        const auto Edge=[](const Triangle& T,int I){return T[(I+1)%3]+T[I]*(-1);};
        const auto Straddle=[&](const Triangle& U,const Triangle& V)
        {
            const Vec Normal=Cross(Edge(U,0),Edge(U,1)).Unit();
            const auto [Lo,Hi]=Span(V,U[0],Normal);
            return Lo< -Tol && Hi>Tol;
        };
        if (!Straddle(A,B) || !Straddle(B,A)) return false;
        // Оставшиеся девять разделяющих осей задают пары рёбер.
        for (int I=0;I<3;++I) for (int J=0;J<3;++J)
        {
            const Vec Axis=Cross(Edge(A,I),Edge(B,J));
            const float Margin=Tol*std::sqrt(Axis.Size2());
            const auto [X,Y]=Span(A,A[0],Axis);
            const auto [U,V]=Span(B,A[0],Axis);
            if (Y-U<Margin || V-X<Margin) return false;
        }
        return true;
    }

    int Crossings() const
    {
        struct Box {Vec Lo,Hi;const Face* F;bool Trousers;};
        std::vector<Box> Order;
        Order.reserve(Faces.size()+Pants.size());
        const auto Add=[&](const Face& F,bool Trousers)
        {
            const Vec A=Points[F.A],B=Points[F.B],C=Points[F.C];
            Order.push_back({{std::min({A.X,B.X,C.X}),std::min({A.Y,B.Y,C.Y}),std::min({A.Z,B.Z,C.Z})},
                             {std::max({A.X,B.X,C.X}),std::max({A.Y,B.Y,C.Y}),std::max({A.Z,B.Z,C.Z})},&F,Trousers});
        };
        for (const auto& F:Faces) Add(F,false);
        for (const auto& F:Pants) Add(F,true);
        std::sort(Order.begin(),Order.end(),[](const Box& A,const Box& B){return A.Lo.Z<B.Lo.Z;});
        int Pairs=0;
        for (auto I=Order.begin();I!=Order.end();++I)
            for (auto J=I+1;J!=Order.end() && J->Lo.Z<=I->Hi.Z;++J)
            {
                if (J->Lo.X>I->Hi.X || J->Hi.X<I->Lo.X || J->Lo.Y>I->Hi.Y || J->Hi.Y<I->Lo.Y) continue;
                const auto& A=*I->F;
                const auto& B=*J->F;
                if (!Pants.empty())
                {
                    // При полной сетке индексы вершин уже не локальные.
                    if (I->Trousers==J->Trousers) continue;
                }
                else
                {
                    const auto Shared=[&](int K)
                    {
                        return Weld[K]==Weld[B.A] || Weld[K]==Weld[B.B] || Weld[K]==Weld[B.C];
                    };
                    if (Shared(A.A) || Shared(A.B) || Shared(A.C)) continue;
                }
                Pairs+=Pierce({Points[A.A],Points[A.B],Points[A.C]},{Points[B.A],Points[B.B],Points[B.C]});
            }
        return Pairs;
    }
};

struct Sample
{
    Suit& Mesh;
    std::vector<int> Hits;
    int Frames=0,Bad=0,Peak=0,PeakTick=-1,Cut=-1;

    int Probes=0,Pierced=0,MaxPairs=0,PairTick=-1;

    explicit Sample(Suit& M):Mesh(M),Hits(M.Faces.size()) {}
    void Check(const float* Bones,bool Probe=true,int Shot=-1)
    {
        auto& X=Mesh.Points;
        auto& N=Mesh.Normals;
        R::Skin(Mesh.Cloth,Bones,0.f,[&](size_t I,Vec At,Vec Normal,Vec Tangent)
        {
            if (!At.Valid(300.f) || !Normal.Valid(1.01f) || Normal.Size2()<.99f ||
                !Tangent.Valid(1.01f) || Tangent.Size2()<.99f || std::abs(Normal.Dot(Tangent))>.001f)
                throw std::runtime_error("Invalid skinning");
            X[I]=At; N[I]=Normal;
        });
        int Flips=0;
        for (size_t I=0;I<Mesh.Faces.size();++I)
        {
            const auto& F=Mesh.Faces[I];
            const Vec AB=X[F.B]+X[F.A]*(-1),AC=X[F.C]+X[F.A]*(-1);
            // Переход из исходных осей в (Z,-X,Y) меняет знак.
            if (Cross(AB,AC).Dot(N[F.A]+N[F.B]+N[F.C])>=0.f) {++Flips;++Hits[I];}
        }
        if (Flips) ++Bad;
        if (Flips>Peak) {Peak=Flips;PeakTick=Frames;Cut=Shot;}
        if (Probe)
        {
            ++Probes;
            const int Pairs=Mesh.Crossings();
            if (Pairs) ++Pierced;
            if (Pairs>MaxPairs) {MaxPairs=Pairs;PairTick=Frames;}
        }
        ++Frames;
    }
    bool Report(int Hz,const char* Name,bool Measure) const
    {
        const auto Count=std::count_if(Hits.begin(),Hits.end(),[](int H){return H>0;});
        std::printf("%d,%s,%d,%zu,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Name,Frames,Mesh.Faces.size(),Bad,
                    int(Count),Peak,PeakTick,Cut,Probes,Pierced,MaxPairs,PairTick);
        if (Measure && Count && (!Mesh.Pants.empty() || Hz==0 || Hz==120))
        {
            if (!Mesh.Pants.empty()) std::fprintf(stderr,"%d ",Hz);
            std::fprintf(stderr,"%s",Name);
            for (size_t I=0;I<Hits.size();++I) if (Hits[I])
                std::fprintf(stderr," %d:%d",Mesh.Faces[I].Id,Hits[I]);
            std::fputc('\n',stderr);
        }
        // У пол уже в покое есть инверсии кромки. Зафиксировать предел
        // для регрессий с запасом на округление в узких гранях пуговиц.
        const bool Facing=Mesh.Pants.empty() ? Bad==0 : Peak<=32;
        return Frames>0 && Probes>0 && !Pierced && Facing;
    }
};
}

template<class Sweep>
int RunSeam(Suit& Mesh,Library& G,R::Model& Pilot,bool Measure)
{
    Sweep Bind(Mesh);
    Bind.Check(nullptr);
    bool Pass=Bind.Report(0,"Bind",Measure);
    float Bones[27*12]{};
    for (int Hz:{30,60,120})
    {
        // Два полных цикла и более, скорость и длина шага из hero.gait.
        for (int Run:{0,1})
        {
            Sweep Steps(Mesh);
            for (int I=0;I<2*Hz;++I)
            {
                const float T=float(I)/Hz;
                const float Phase=T*(Run ? 550.f:200.f)/Library::StrideCm(float(Run));
                G.Sample(T,Phase,1.f,float(Run),0.f,0.f,2.f,Bones);
                Steps.Check(Bones);
            }
            Pass&=Steps.Report(Hz,Run ? "Run":"Walk",Measure);
        }
        // Переходы 0 → 2 → 5.5 → 0 м/с с плавным разгоном и опорой стоп
        // на ровной дороге. Фазу задаёт реальный путь капсулы в см.
        Sweep Travel(Mesh);
        L::State Walk;
        L::Feet Soles;
        L::Root Root;
        for (int I=0;I<=6*Hz;++I)
        {
            const float T=float(I)/Hz;
            const float Speed=200.f*L::Smooth(T)+350.f*L::Smooth(T-2.f)-550.f*L::Smooth(T-4.f);
            Root.X+=Speed/Hz;
            Walk.Advance(Root,1.f/Hz,false,0.f);
            if (I && Walk.Cut) return 2;
            auto Motion=PosadkaDuoPose::State{}.Frame(T,true,false).Posture;
            Walk.Act(Motion);
            G.Sample(T,Walk.Phase,Walk.Move*Walk.Amplitude,Walk.Run,Walk.Air,0.f,2.f,Bones,&Motion);
            PosadkaFooting::Align(Pilot,Bones,Walk.Run,Walk.Air,2.f);
            Soles.Apply(Walk,Bones,Pilot,2.f,[](Vec){return L::Floor{};});
            Travel.Check(Bones);
        }
        if (Walk.Current!=L::Mode::Rest) return 2;
        Pass&=Travel.Report(Hz,"Travel",Measure);

        Sweep Steer(Mesh);
        for (int I=0;I<=4*Hz;++I)
        {
            const float T=float(I)/Hz;
            G.Sample(T,0.f,0.f,0.f,0.f,0.f,std::sin(T*1.570796327f),Bones);
            Steer.Check(Bones,I%(Hz/2)==0);
        }
        Pass&=Steer.Report(Hz,"Steer",Measure);

        W::Take V;
        V.Cut(P::Arrival);
        Sweep Film(Mesh);
        int Cuts=0;
        for (int I=0;I<42*Hz && V.Now!=P::Wait;++I)
        {
            if (V.Filming())
            {
                W::Pose(V,true,G,Pilot,Bones);
                const int Cut=W::ReelCamera(V).Cut;
                if (Cut<124 || Cut>137) return 2;
                Cuts|=1<<(Cut-124);
                // По одному кадру в середине каждой из восьми фаз съёмки.
                const double Span=W::Take::Duration(V.Now);
                const bool Probe=Span>0 && std::lround(V.T*Hz)==std::lround(Span*.5*Hz);
                Film.Check(Bones,Probe,Cut);
            }
            V.Advance(1./Hz,V.Now==P::Edit && V.T+1.e-6>=1. ? 3:0,V.Now==P::Choose);
        }
        if (V.Now!=P::Wait || Cuts!=0x3fff || Film.Probes!=8) return 2;
        Pass&=Film.Report(Hz,"Film37",Measure);
    }
    return Pass || Measure ? 0:1;
}

#ifndef P35_SEAM_LIBRARY
int main(int argc,char** argv)
{
    if (argc<3) return 2;
    bool Hem=false,Measure=false;
    for (int I=3;I<argc;++I)
    {
        const std::string_view Arg=argv[I];
        if (!Hem && Arg=="--hem") Hem=true;
        else if (!Measure && Arg=="--measure") Measure=true;
        else return 2;
    }
    Library G;
    R::Model Pilot;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    if (!G.SupportsFootIK()) return 2;
    Suit Mesh(Pilot,Hem);
    std::puts("hz,phase,frames,triangles,bad_frames,unique_flips,max_flips,peak_tick,peak_cut,probes,pierced_frames,max_pairs,pair_tick");
    if (Hem)
    {
        // Контроль чувствительности. Сохраняем настоящие номера вершин
        // обоих слоёв. Проверяем один пробой, затем две разнесённые грани.
        auto Probe=Mesh;
        Probe.Pants.resize(1);
        Probe.Faces.resize(1);
        const auto& A=Probe.Pants.front();
        const auto& B=Probe.Faces.front();
        auto& X=Probe.Points;
        X[A.A]={0,0,0}; X[A.B]={4,0,0}; X[A.C]={0,4,0};
        X[B.A]={1,1,-1}; X[B.B]={1,1,1}; X[B.C]={2,1,1};
        if (Probe.Crossings()!=1) return 2;
        X[B.A].Z=2.f;
        if (Probe.Crossings()!=0) return 2;
    }
    return RunSeam<Sample>(Mesh,G,Pilot,Measure);
}
#endif
