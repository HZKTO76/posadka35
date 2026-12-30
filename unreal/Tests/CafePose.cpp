// c++ -std=c++20 -O2 -UNDEBUG Tests/CafePose.cpp -o CafePose
// ./CafePose PosadkaData UtugData WardrobeData > cafe-pose.csv
// Реальная сетка костюма, включая пальцы. Метры P35H переводим в см UE.
#include "../Source/Posadka35/PosadkaCafePose.h"
#include "../Source/Posadka35/PosadkaBoxKey.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <cassert>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaCafe;
using namespace PosadkaRig;
std::vector<uint8_t> Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(In),{}};
}
Vec World(Vec P)
{
    const auto M=Actor;
    const float Angle=M.Yaw*.01745329252f,C=std::cos(Angle),S=std::sin(Angle);
    return {M.X+C*P.X-S*P.Y,M.Y+S*P.X+C*P.Y,M.Z+P.Z};
}
Vec operator-(Vec A,Vec B) {return A+B*(-1);}
float Dist(Vec A,Vec B){return std::sqrt((A-B).Size2());}

struct Triangle
{
    Vec V[3];
    float Left,Right,Front,Back,Height;
    explicit Triangle(Vec A,Vec B,Vec C):V{A,B,C},
        Left(std::min({A.X,B.X,C.X})),Right(std::max({A.X,B.X,C.X})),
        Front(std::min({A.Y,B.Y,C.Y})),Back(std::max({A.Y,B.Y,C.Y})),
        Height(std::max({A.Z,B.Z,C.Z})){}
};

// Просвет по вертикали линеен на пересечении проекций. Минимум
// достигается в вершине одного из треугольников или на пересечении рёбер.
double Area(Vec A,Vec B){return double(A.X)*B.Y-double(A.Y)*B.X;}
void TestVertex(Vec P,const Triangle& T,float Sign,float& Gap)
{
    const Vec A=T.V[0],B=T.V[1]-A,C=T.V[2]-A,D=P-A;
    const double W=Area(B,C);
    if (std::abs(W)<1.e-12) return;
    const double U=Area(D,C)/W,V=Area(B,D)/W;
    if (U>=0 && V>=0 && U+V<=1)
        Gap=std::min(Gap,Sign*float(D.Z-U*B.Z-V*C.Z));
}

void Compare(const Triangle& Finger,const Triangle& Prop,float& Gap)
{
    if (Prop.Left>Finger.Right || Prop.Right<Finger.Left || Prop.Front>Finger.Back || Prop.Back<Finger.Front) return;
    for (int I=0;I<3;++I)
    {
        const Vec A=Finger.V[I],B=Finger.V[(I+1)%3]-A;
        TestVertex(A,Prop,1,Gap);
        TestVertex(Prop.V[I],Finger,-1,Gap);
        for (int J=0;J<3;++J)
        {
            const Vec C=Prop.V[J],D=Prop.V[(J+1)%3]-C;
            const double W=Area(B,D);
            if (std::abs(W)<1.e-12) continue;
            const double U=Area(C-A,D)/W,V=Area(C-A,B)/W;
            if (U>=0 && U<=1 && V>=0 && V<=1)
                Gap=std::min(Gap,float(A.Z-C.Z+U*B.Z-V*D.Z));
        }
    }
}

struct Object
{
    std::vector<Triangle> Faces;
    Vec Lo{999,999,999},Hi{-999,-999,-999};
    explicit Object(bool Phone)
    {
        const auto Mesh=Phone ? Recorder():PosadkaFirst::BoxKey::Build();
        const auto At=[&](size_t I)
        {
            const auto& P=Mesh.Vertices[Mesh.Indices[I]].Position;
            return Phone ? Vec{P[0],P[1],P[2]}:Vec{-P[1],P[0],P[2]};
        };
        for (size_t I=0;I<Mesh.Indices.size();I+=3)
        {
            auto& F=Faces.emplace_back(At(I),At(I+1),At(I+2));
            for (Vec P:F.V)
            {
                Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
                Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
            }
        }
        std::sort(Faces.begin(),Faces.end(),[](const auto& A,const auto& B){return A.Height>B.Height;});
        float L=999,R=-999;
        for (const auto& F:Faces) for (const auto& P:F.V) if (P.Z-Lo.Z<.0001f)
        {
            L=std::min(L,P.X);
            R=std::max(R,P.X);
        }
        assert(R-L>(Phone ? 12.f:1.f));
    }
};

void Run(const PosadkaGait::Library& Gait,const Model& Avatar,const Section& Wear,bool U)
{
    const Object Key(false),Handset(true);
    std::vector<Vec> Points(Wear.Rest.size());
    // Проверяем ориентир именно на пальце сетки костюма Утюга.
    size_t Pad=0;
    if (U)
    {
        while (Pad<Wear.Rest.size() && Dist(Wear.Rest[Pad].P,{.13525f,.645f,.051375f})>1.e-6f) ++Pad;
        assert(Pad<Wear.Rest.size() && Wear.Rest[Pad].Joint[0]==21);
    }
    // 1 — передать ключ, 2 — телефон, 3 — получить ключ, 4 — промах при передаче.
    for (int Route:{1,2,3,4}) for (int Hz:{30,60,120})
    {
        const bool Phone=Route==2;
        const auto& Item=Phone ? Handset:Key;
        Take Shot;
        Shot.Open=true;
        Shot.Hit=Route!=4;
        Shot.Pick=Phone ? 2:1;
        Shot.Return=Route==3;
        float Table=999,Gap=999,Touch=0,Drift=0,Speed=0,Top=0;
        Vec Prev{};
        int Frames=0,Count=0;
        float FirstT=0,LowT=0;
        const float Below=Item.Lo.Z+(Phone ? 0:KeyAt(Shot).Z)-103.f;
        for (int I=0;I<=10*Hz;++I)
        {
            Shot.T=double(I)/Hz;
            if (Shot.Author()==U) continue;
            const Vec Origin=Phone ? Vec{}:KeyAt(Shot);
            if (Route==4)
            {
                assert(Dist(Origin,{-14.11f,-19.8f,103.325f})<.0001f);
                assert(Shot.Actual()==(Shot.T>=Take::End ? 2:1));
            }
            assert(Item.Lo.X+Origin.X>-114 && Item.Hi.X+Origin.X<114);
            assert(Item.Lo.Y+Origin.Y>-54 && Item.Hi.Y+Origin.Y< -15);
            float Bones[27*12]{};
            Pose(Shot,Gait,Avatar,Bones);
            const Vec Tip=World(PosadkaFirst::Get(Bones,21).Point({.13525f,.645f,.051375f}).UE(100));
            if (Frames++) Speed=std::max(Speed,Dist(Tip,Prev)*Hz*.01f);
            Prev=Tip;
            for (size_t J=0;J<Points.size();++J)
            {
                const auto& V=Wear.Rest[J];
                Points[J]=World(Bone(Bones,V).Point(V.P).UE(100));
            }
            float Now=.2f;
            for (size_t J=0;J<Wear.Index.size();J+=3)
            {
                const Vec A=Points[Wear.Index[J]],B=Points[Wear.Index[J+1]],C=Points[Wear.Index[J+2]];
                const float Front=std::min({A.Y,B.Y,C.Y});
                const float Bottom=std::min({A.Z,B.Z,C.Z});
                // Нижняя оценка просвета по граням прямоугольного бруса.
                // Максимум знаковых расстояний до верхней и лицевой плоскостей
                // положителен, если треугольник выше или перед кромкой.
                const float Margin=std::max(Front+15.f,Bottom-103.f);
                if (Margin<Table) {Table=Margin; FirstT=float(Shot.T);}
                if (Front>-15) continue;
                if (Bottom-Origin.Z>Item.Hi.Z+Now) continue;
                Triangle F(A-Origin,B-Origin,C-Origin);
                if (F.Left>Item.Hi.X || F.Right<Item.Lo.X || F.Front>Item.Hi.Y || F.Back<Item.Lo.Y) continue;
                for (const auto& P:Item.Faces)
                {
                    if (Bottom-Origin.Z>P.Height+Now) break;
                    Compare(F,P,Now);
                }
            }
            if (Now<Gap) {Gap=Now;LowT=float(Shot.T);}
            if (Shot.T>=4.1 && Shot.T<=4.75)
            {
                ++Count;
                Touch=std::max(Touch,Now);
                Drift=std::max(Drift,Dist(TargetPad(Shot),Points[Pad]));
                float AtTip=1.f;
                for (const auto& F:Item.Faces)
                {
                    if (Points[Pad].Z-Origin.Z>F.Height+AtTip) break;
                    TestVertex(Points[Pad]-Origin,F,1,AtTip);
                }
                // Ближайшая точка может лежать на ребре подушечки,
                // а не на опорной вершине, особенно над латунным клеймом.
                Top=std::max(Top,AtTip);
                assert(AtTip>=Now-.0001f && AtTip<.005f);
            }
        }
        std::printf("%d,%d,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.3f,%.4f,%.4f\n",U,Route,Hz,Frames,Count,
                    Below*10,Table*10,Gap*10,Touch*10,Top*10,Drift*10,Speed,FirstT,LowT);
        assert(std::abs(Below)<.0001f && Table>0.f && Gap>.0005f && Speed<1.5f);
        if (U) assert(Count>Hz/2 && Touch<.005f && Drift<.0001f);
        else assert(Count==0);
    }
}
}
int main(int Argc,char** Argv)
{
    if (Argc!=4) return 2;
    const auto Clip=Read(fs::path(Argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    assert(Gait.Load(Clip.data(),Clip.size()));
    std::puts("utug,route,hz,frames,held,prop_table_mm,skin_table_mm,gap_capped_2mm,max_hold_mm,max_pad_mm,target_error_mm,tip_m_s,table_low_s,prop_low_s");
    for (bool U:{true,false})
    {
        const std::string Name=U ? "utug":"hero";
        const auto Rig=Read(fs::path(Argv[U ? 2:1])/"runtime"/(Name+".rig"));
        Model Avatar;
        assert(Avatar.Load(Rig.data(),Rig.size()) && PosadkaUtug::IsWitness(Avatar)==U);
        if (!U) assert(PosadkaPortrait::Fit(Avatar) && PosadkaScalp::Fit(Avatar));
        Section Wear;
        const int Slot=PosadkaFirst::Costume(U);
        const auto Packet=Read(fs::path(Argv[3])/"runtime/wardrobe"/(Name+"_"+std::to_string(Slot)+".wear"));
        assert(PosadkaWardrobe::Read(Wear,U,Slot,Packet.data(),Packet.size()));
        Run(Gait,Avatar,Wear,U);
    }
}
