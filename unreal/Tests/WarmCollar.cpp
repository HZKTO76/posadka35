// №37. WarmCollar DATA UTUG WARDROBE SLOT [--measure].
// Сравниваем старые P35W с новыми на одном маршруте съёмки без выбора пауз.
#include "PosadkaWarmStage.h"
#include "WarmSuit.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <utility>

namespace
{
namespace W=PosadkaWarm;
namespace R=PosadkaRig;
using P=W::Phase;
using R::Vec;
using PosadkaReunion::Gesture::Cross;

template<class T> void Read(T& Out,const std::filesystem::path& File)
{
    std::ifstream Input(File,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    if (!Input || !Out.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(File.string());
}

struct Triangle
{
    int A,B,C;
    float AB,BC,CA;
};

// Зазор от края ворота до шеи по лучу изнутри. Точки и направление
// преобразуются матрицей вершины одежды, сама шея берётся из слоя Face.
struct Neck
{
    struct Ray
    {
        R::Vertex Edge;
        Vec Direction;
        std::vector<std::array<int,3>> Candidates;
    };
    std::vector<Ray> Rays;
    R::Section Skin;
    std::vector<Vec> P;

    Neck(const R::Section& Body,const R::Section& Face,int Slot,bool Measure)
    {
        const int Fabric=Slot==3 ? 189:205; // стойка рубашки или резинка футболки
        const float EdgeV=Slot==3 ? .69f:.409f;
        std::vector<int> Remap(Face.Rest.size(),-1);
        for (const auto& V:Body.Rest)
        {
            if (V.Color[0]!=Fabric || std::abs(V.V-EdgeV)>.00001f) continue;
            Ray Q{V,Vec{V.P.X,0,V.P.Z-.026f}.Unit(),{}};
            // Отсекаем дальние треугольники в покое с запасом 30 мм по
            // высоте и поперёк луча. Дубли на UV-швах остаются в проверке.
            const Vec Across{Q.Direction.Z,0,-Q.Direction.X};
            for (size_t I=0;I<Face.Index.size();I+=3)
            {
                std::array<int,3> Tri{Face.Index[I],Face.Index[I+1],Face.Index[I+2]};
                bool Near=false;
                for (int Id:Tri)
                {
                    const Vec Delta=Face.Rest[Id].P+V.P*(-1);
                    Near|=std::abs(Delta.Y)<.03f && std::abs(Delta.Dot(Across))<.03f
                        && Delta.Dot(Q.Direction)>-.05f;
                }
                if (!Near) continue;
                for (int& Id:Tri)
                {
                    if (Remap[Id]<0)
                    {
                        Remap[Id]=int(Skin.Rest.size());
                        Skin.Rest.push_back(Face.Rest[Id]);
                    }
                    Id=Remap[Id];
                }
                Q.Candidates.push_back(Tri);
            }
            Rays.push_back(std::move(Q));
        }
        if (Rays.size()!=(Slot==3 ? 97u:129u) && !(Measure && Slot==3 && Rays.size()==89u)) throw std::runtime_error("Missing collar edge");
        P.resize(Skin.Rest.size());
    }

    float Clearance(const float* Bones,float& Wide)
    {
        R::Skin(Skin,Bones,0.f,[&](size_t I,Vec At,Vec,Vec){ P[I]=At; });
        float Gap=100.f;
        for (const auto& Q:Rays)
        {
            const auto M=R::Bone(Bones,Q.Edge);
            const Vec Origin=M.Point(Q.Edge.P).UE(100), D=M.Rotate(Q.Direction).UE().Unit();
            float FromSkin=100.f;
            for (const auto& F:Q.Candidates)
            {
                const Vec A=P[F[0]],U=P[F[1]]+A*(-1),V=P[F[2]]+A*(-1);
                const Vec H=Cross(D,V), T=Origin+A*(-1);
                const float Den=H.Dot(U);
                if (std::abs(Den)<1.e-7f) continue;
                const float X=T.Dot(H)/Den;
                if (X<-.0001f || X>1.0001f) continue;
                const Vec K=Cross(T,U);
                const float Y=K.Dot(D)/Den;
                if (Y<-.0001f || X+Y>1.0001f) continue;
                FromSkin=std::min(FromSkin,-K.Dot(V)/Den);
            }
            if (FromSkin>=100.f) throw std::runtime_error("Neck ray missed the mesh");
            Gap=std::min(Gap,FromSkin);
            Wide=std::max(Wide,10.f*FromSkin);
        }
        return Gap*10.f;
    }
};

struct Collar
{
    R::Section Upper;
    std::vector<Triangle> Faces;
    std::vector<Vec> Points,Normals;

    explicit Collar(const R::Section& Body)
    {
        // Вырез по исходной высоте (м) сохраняет ворот, плечи, верх рукавов и пуговицы.
        std::vector<int> Id(Body.Rest.size(),-1);
        for (size_t I=0;I<Body.Rest.size();++I)
            if (Body.Rest[I].P.Y>1.30f)
            {
                Id[I]=int(Upper.Rest.size());
                Upper.Rest.push_back(Body.Rest[I]);
            }
        for (size_t I=0;I<Body.Index.size();I+=3)
        {
            const int A=Id[Body.Index[I]],B=Id[Body.Index[I+1]],C=Id[Body.Index[I+2]];
            if (A<0 || B<0 || C<0) continue;
            const auto& V=Upper.Rest;
            const Vec AB=V[B].P+V[A].P*(-1),BC=V[C].P+V[B].P*(-1),CA=V[A].P+V[C].P*(-1);
            if (!(Cross(AB,BC).Dot(V[A].N+V[B].N+V[C].N)>0))
                throw std::runtime_error("Invalid collar triangle in bind pose");
            // Skin выдаёт сантиметры, исходные рёбра заданы в метрах.
            Faces.push_back({A,B,C,.0001f/AB.Size2(),.0001f/BC.Size2(),.0001f/CA.Size2()});
        }
        Points.resize(Upper.Rest.size());
        Normals.resize(Upper.Rest.size());
        if (Faces.empty()) throw std::runtime_error("Missing upper garment");
    }

    int Check(const float* Bones,float& Peak2)
    {
        R::Skin(Upper,Bones,0.f,[&](size_t I,Vec At,Vec N,Vec)
        {
            if (!At.Valid(300.f) || !N.Valid(1.01f)) throw std::runtime_error("Invalid skinning");
            Points[I]=At;Normals[I]=N;
        });
        int Flips=0;
        for (const auto& F:Faces)
        {
            const Vec AB=Points[F.B]+Points[F.A]*(-1),BC=Points[F.C]+Points[F.B]*(-1);
            const Vec CA=Points[F.A]+Points[F.C]*(-1);
            // При переводе в UE (Z,-X,Y) меняется знак векторного произведения.
            if (Cross(AB,BC).Dot(Normals[F.A]+Normals[F.B]+Normals[F.C])>=0) ++Flips;
            Peak2=std::max({Peak2,AB.Size2()*F.AB,BC.Size2()*F.BC,CA.Size2()*F.CA});
        }
        return Flips;
    }
};
}

int main(int argc,char** argv)
{
    const bool Measure=argc==6 && std::string_view(argv[5])=="--measure";
    if (argc!=5 && !Measure) return 2;
    PosadkaGait::Library G;
    R::Model Pilot;
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    const int Slot=WarmSuit(Pilot,argv[3],argv[4]);
    Collar Mesh(Pilot.Parts[R::Body]);
    Neck Fit(Pilot.Parts[R::Body],Pilot.Parts[R::Face],Slot,Measure);
    std::puts("slot,hz,phase,frames,triangles,bad_frames,max_flips,flip_tick,max_stretch,stretch_tick,rays,min_gap_mm,max_gap_mm");
    bool Pass=true;
    for (int Hz:{30,60,120})
    {
        W::Take V;
        V.Cut(P::Arrival);
        int Count=0;
        for (int I=0;I<42*Hz && V.Now!=P::Wait;)
        {
            const P Scene=V.Now;
            const char* Label=nullptr;
            switch (Scene)
            {
            case P::Greeting: Label="Greeting";break;
            case P::Unbox: Label="Unbox";break;
            case P::Ponder: Label="Ponder";break;
            case P::Vow: Label="Vow";break;
            case P::Call: Label="Call";break;
            case P::Squint: Label="Squint";break;
            case P::TakeOne: Label="TakeOne";break;
            case P::Watch: Label="Watch";break;
            default: break;
            }
            int Frames=0,Bad=0,Flips=0,FlipTick=-1,PeakTick=-1;
            float Peak2=0.f,Gap=1000.f,Wide=-1000.f;
            do
            {
                if (Label)
                {
                    float Bones[27*12]{},Frame2=0.f;
                    W::Pose(V,true,G,Pilot,Bones);
                    const int Current=Mesh.Check(Bones,Frame2);
                    Gap=std::min(Gap,Fit.Clearance(Bones,Wide));
                    if (Current) ++Bad;
                    if (Current>Flips) {Flips=Current;FlipTick=Frames;}
                    if (Frame2>Peak2) {Peak2=Frame2;PeakTick=Frames;}
                }
                V.Advance(1./Hz,Scene==P::Edit && Frames>=Hz ? 3:0,Scene==P::Choose);
                ++Frames;++I;
            } while (V.Now==Scene && I<42*Hz);
            if (!Label) continue;
            ++Count;
            std::printf("%d,%d,%s,%d,%zu,%d,%d,%d,%.4f,%d,%zu,%.3f,%.3f\n",Slot,Hz,Label,Frames,
                Mesh.Faces.size(),Bad,Flips,FlipTick,std::sqrt(Peak2),PeakTick,Fit.Rays.size(),Gap,Wide);
            if (Frames!=int(std::ceil((W::Take::Duration(Scene)-1.e-6)*Hz))) return 2;
            // Приёмка этой посадки. Проверяем также слишком свободный ворот.
            if (Flips || Peak2>1.6f*1.6f || Gap<1.f || Wide>28.f) Pass=false;
        }
        if (Count!=8 || V.Now!=P::Wait) return 2;
    }
    return Pass || Measure ? 0:1;
}
