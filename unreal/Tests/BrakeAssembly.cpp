// c++ -std=c++20 -O3 Tests/BrakeAssembly.cpp -o Saved/BrakeAssembly
// Saved/BrakeAssembly Saved/BrakeFit/factory/after Saved/BrakeFit/near Saved/BrakeFit/far > Saved/assembly.csv
// На входе только штатные узлы после FactoryBrake::Split. На выходе обе сетки Machine.
#include "ReleaseMesh.h"
#include "../Source/PosadkaBake/Private/P35BrakeCasting.h"
#include <iomanip>
#include <map>

namespace
{
using namespace PosadkaBake;
using ReleaseMesh::Box;
using ReleaseMesh::Face;
using ReleaseMesh::PanelMesh;
using ReleaseMesh::Point;
namespace fs=std::filesystem;

FRefinedSection Read(const fs::path& Path)
{
    const auto Bytes=ReleaseMesh::Read(Path);
    std::vector<FSection> Parts;
    if (Parse(Bytes,Parts) || Parts.size()!=1 || Parts.front().Material!=1)
        throw std::runtime_error(Path.string()+": expected factory brake");
    const auto& S=Parts.front();
    FRefinedSection M;
    for (unsigned I=0;I<S.NumVertices;++I) M.Vertices.push_back(S.Vertex(I));
    for (unsigned I=0;I<S.NumIndices;++I) M.Indices.push_back(S.IndexAt(I));
    return M;
}

void Write(const fs::path& Path,const FRefinedSection& M)
{
    const auto S=M.View(1);
    const std::uint32_t Header[]={1,1,1,S.NumVertices,S.NumIndices};
    std::ofstream Out(Path,std::ios::binary);
    Out.write("P35M",4);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(S.Vertices),sizeof(FVertex)*S.NumVertices);
    Out.write(reinterpret_cast<const char*>(S.Indices),4*S.NumIndices);
    Out.close();
    if (!Out) throw std::runtime_error(Path.string());
    const auto Copy=Read(Path);
    if (Copy.Indices!=M.Indices || Copy.Vertices.size()!=M.Vertices.size() ||
        std::memcmp(Copy.Vertices.data(),M.Vertices.data(),S.NumVertices*sizeof(FVertex)))
        throw std::runtime_error(Path.string()+": round trip");
}

double Norm2(Point P) { return P.Dot(P); }

// Точное расстояние между треугольниками. Для непересекающихся граней
// минимум достигается на паре вершина–грань либо ребро–ребро.
double ToFace(Point P,Face F)
{
    const auto N=(F.B-F.A).Cross(F.C-F.A);
    double Best=1.e9;
    bool Inside=true;
    for (auto E:{F,Face{F.B,F.C,F.A},Face{F.C,F.A,F.B}})
    {
        const auto U=E.B-E.A,W=P-E.A;
        Inside&=N.Dot(U.Cross(W))>=0.;
        Best=std::min(Best,Norm2(W-U*std::clamp(U.Dot(W)/Norm2(U),0.,1.)));
    }
    return Inside ? std::min(Best,N.Dot(P-F.A)*N.Dot(P-F.A)/Norm2(N)) : Best;
}

double Squared(Face A,Face B)
{
    if (A.Crosses(B)) return 0.;
    double Best=std::min({ToFace(A.A,B),ToFace(A.B,B),ToFace(A.C,B),
                          ToFace(B.A,A),ToFace(B.B,A),ToFace(B.C,A)});
    for (auto E:{A,Face{A.B,A.C,A.A},Face{A.C,A.A,A.B}})
    for (auto F:{B,Face{B.B,B.C,B.A},Face{B.C,B.A,B.B}})
    {
        const auto U=E.B-E.A,V=F.B-F.A,W=F.A-E.A,N=U.Cross(V);
        const double D=Norm2(N),S=N.Dot(W.Cross(V)),T=N.Dot(W.Cross(U));
        // Параллельные рёбра и концы уже учтены в ToFace.
        if (S>0. && S<D && T>0. && T<D) Best=std::min(Best,N.Dot(W)*N.Dot(W)/D);
    }
    return Best;
}

double Lower(Box A,Box B)
{
    const auto Gap=[](double P,double Q,double R,double S){ return std::max({0.,P-S,R-Q}); };
    return Norm2({Gap(A.Lo.X,A.Hi.X,B.Lo.X,B.Hi.X),Gap(A.Lo.Y,A.Hi.Y,B.Lo.Y,B.Hi.Y),
                  Gap(A.Lo.Z,A.Hi.Z,B.Lo.Z,B.Hi.Z)});
}

double Distance(PanelMesh& A,PanelMesh& B)
{
    for (auto* M:{&A,&B})
    {
        if (M->Faces.empty()) throw std::runtime_error("missing rotor or caliper");
        M->Split(0,unsigned(M->Faces.size()));
        M->Bounds.resize(M->Faces.size());
        M->Now.resize(M->Rest.size());
        M->Update(nullptr,{});
    }
    double Best=1.e9;
    const auto Visit=[&](auto& Self,unsigned I,unsigned J)->void
    {
        const auto& L=A.Tree[I];
        const auto& R=B.Tree[J];
        if (Lower(L.Bounds,R.Bounds)>=Best) return;
        if (L.Left && (!R.Left || L.End-L.Begin>R.End-R.Begin))
        {
            Self(Self,L.Left,J); Self(Self,L.Right,J);
        }
        else if (R.Left)
        {
            Self(Self,I,R.Left); Self(Self,I,R.Right);
        }
        else for (unsigned U=L.Begin;U<L.End;++U)
             for (unsigned V=R.Begin;V<R.End;++V)
                 if (Lower(A.Bounds[U],B.Bounds[V])<Best)
                     Best=std::min(Best,Squared(A.Get(U),B.Get(V)));
    };
    Visit(Visit,0,0);
    return std::sqrt(Best);
}

Point Vector(const float* V) { return {V[0],V[1],V[2]}; }

bool Inspect(const std::string& Name,int Side,bool Far,const FRefinedSection& M,std::size_t RotorFaces)
{
    const double Front=Name.starts_with("klassik_") ? -3.65 : -4.25;
    PanelMesh Rotor,CaliperMesh;
    double Unit=0.,MinDot=1.,MinArea=1e9,Radius=0.,Seat=0.,TrackFront=-100.,TrackBack=100.;
    unsigned Flange=0,PadFaces=0,Inverted=0;
    using XYZ=std::array<float,3>;
    // Ротор замкнут. Стыкуем совпадающие координаты поясов с разными нормалями.
    std::map<std::pair<XYZ,XYZ>,std::pair<int,int>> Edges;
    for (const auto& V:M.Vertices)
    {
        Unit=std::max(Unit,std::abs(Norm2(Vector(V.Normal))-1.));
        if (V.Color[3]!=255 || V.UV[0]>-12 || V.UV[1]>-12 || V.UV[0]<-13 || V.UV[1]<-13)
            throw std::runtime_error(Name+": invalid MI_1");
        Rotor.Rest.push_back(Vector(V.Position));
    }
    CaliperMesh.Rest=Rotor.Rest;
    const auto Key=[](Point P){ return XYZ{float(P.X),float(P.Y),float(P.Z)}; };
    for (std::size_t J=0;J<M.Indices.size();J+=3)
    {
        const bool Disc=J/3<RotorFaces;
        auto& Mesh=Disc ? Rotor : CaliperMesh;
        const auto& F=Mesh.Faces.emplace_back(ReleaseMesh::Triangle{M.Indices[J],M.Indices[J+1],M.Indices[J+2]});
        const auto P=Mesh.Rest.at(F[0]);
        const auto N=(Mesh.Rest.at(F[2])-P).Cross(Mesh.Rest.at(F[1])-P);
        const double Area=N.Length();
        if (!(Area>1.e-10)) throw std::runtime_error(Name+": collapsed triangle");
        MinArea=std::min(MinArea,Area*.5);
        double Projection=1.;
        for (int I=0;I<3;++I)
        {
            const auto& V=M.Vertices.at(F[I]);
            const auto A=Mesh.Rest[F[I]],B=Mesh.Rest[F[(I+1)%3]];
            Projection=std::min(Projection,N.Dot(Vector(V.Normal))/Area);
            if (!Disc) continue;
            const auto L=Key(A),R=Key(B);
            auto& Edge=Edges[std::minmax(L,R)];
            ++Edge.first; Edge.second+=L<R ? 1 : -1;
            const double Y=Side*A.Y,R0=std::hypot(A.X,A.Z);
            Radius=std::max(Radius,R0);
            if (R0>8. && R0<12.61)
            {
                TrackFront=std::max(TrackFront,Y);
                TrackBack=std::min(TrackBack,Y);
            }
            // Проверяем рабочую плоскость кольца, пропуская фаски и паз.
            if (Y>-1.20+.0001) throw std::runtime_error(Name+": proud of hub seat");
            if (R0>=3.4599 && R0<=5.8001 && Side*V.Normal[1]>.999)
            {
                ++Flange;
                Seat=std::max(Seat,std::abs(Y+1.20));
            }
        }
        if (!Disc)
        {
            const auto* C=M.Vertices[F[0]].Color;
            PadFaces+=((unsigned(C[0])<<16)|(unsigned(C[1])<<8)|C[2])==Caliper::Pad.RGB;
        }
        MinDot=std::min(MinDot,Projection);
        Inverted+=Projection<=0.;
    }
    unsigned Loose=0;
    for (const auto& [KeyPair,E]:Edges) Loose+=E.first!=2 || E.second;
    const double Gap=Distance(Rotor,CaliperMesh);
    const auto Hits=Rotor.Count(CaliperMesh);
    std::cout<<Name<<','<<Far<<','<<M.Vertices.size()<<','<<M.Indices.size()/3<<','<<RotorFaces<<','<<PadFaces
             <<','<<Unit<<','<<MinDot<<','<<Inverted<<','<<100.*MinArea<<','<<Loose<<','<<10.*Radius
             <<','<<10.*TrackFront<<','<<10.*TrackBack<<','<<10.*Seat<<','<<Hits<<','<<10.*Gap<<'\n';
    return Unit<1.e-5 && !Inverted && !Loose && std::abs(Radius-12.8)<.0001 &&
           std::abs(TrackFront-Front)<.0001 && std::abs(TrackBack-Front+1.2)<.0001 &&
           Flange && Seat<.0001 && (Far || PadFaces) && !Hits && Gap>.01 && Gap<.03;
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=4) return 2;
    // Проверка метрики на известных расстояниях: пара плоскостей, скрещённые
    // рёбра, пересечение граней и совпадение в одной плоскости.
    const Face Base{{-2,0,0},{2,0,0},{0,-3,0}};
    const Face Parallel{{0,-1,2},{0,-2,2},{.5,-1,2}},Skew{{0,0,-1},{0,0,1},{0,2,0}};
    if (Squared(Base,Parallel)!=4. || Squared(Base,{{0,-1,-1},{0,-1,1},{0,2,0}})!=0. ||
        Squared(Base,{{0,1,-1},{0,1,1},{0,2,0}})!=1. || Squared(Base,Base)!=0. ||
        Squared(Skew,Base)!=0.) throw std::runtime_error("triangle distance");
    const fs::path Input=Argv[1],Folders[]={Argv[2],Argv[3]};
    for (const auto& Out:Folders)
    {
        fs::create_directories(Out);
        if (fs::equivalent(Input,Out)) return 2;
    }
    if (fs::equivalent(Folders[0],Folders[1])) return 2;
    std::cout<<"name,lod,vertices,triangles,rotor_triangles,pad_triangles,max_normal_error2,min_dot,inverted,"
                "min_area_mm2,rotor_open_edges,radius_mm,track_front_mm,track_rear_mm,seat_error_mm,crossings,gap_mm\n"
             <<std::setprecision(10);
    int Errors=0;
    for (const std::string Id:{"klassik","klin","torp","partner","granit","dps"})
    for (int K=0;K<4;++K)
    {
        const auto Name=Id+"_brake_"+std::to_string(K)+".p35";
        const auto Source=Read(Input/Name);
        const int Side=K%2 ? 1 : -1;
        FRefinedSection LOD[2];
        std::size_t Faces[2]{};
        if (BrakeCasting::Machine(Source,-Side,LOD[0],LOD[1]) ||
            !BrakeCasting::Machine(Source,Side,LOD[0],LOD[1],Faces,Faces+1))
            throw std::runtime_error(Name+": machining failed");
        if (LOD[0].Indices.size()<=LOD[1].Indices.size()) throw std::runtime_error(Name+": ineffective LOD");
        for (int Level:{0,1})
        {
            const bool Valid=Inspect(Name,Side,Level!=0,LOD[Level],Faces[Level]);
            Errors+=!Valid;
            if (Valid) Write(Folders[Level]/Name,LOD[Level]);
        }
    }
    std::cerr<<"24 assemblies, 48 meshes, "<<Errors<<" failed\n";
    return Errors || !std::cout ? 1 : 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n'; return 2;
}
