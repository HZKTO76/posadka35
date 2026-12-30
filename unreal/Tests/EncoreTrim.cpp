// Из unreal/: c++ -std=c++20 -O2 Tests/EncoreTrim.cpp -o /tmp/EncoreTrim
// /tmp/EncoreTrim DATA UTUG > EncoreTrim.csv (каталоги над runtime/)
// Настоящие P35H, поза и вторая секция пелерины. Без UE, аудио и рендера.
// Единицы геометрии — см UE, метрики расстояний в таблице — мм.
#include "../Source/Posadka35/PosadkaEncoreTrim.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
using PosadkaEncore::Crown::V;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Encore;

template<class T>
void Load(T& Out,const std::filesystem::path& File)
{
    std::ifstream F(File,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(F),{}};
    if (!F || Data.empty() || !Out.Load(Data.data(),Data.size())) throw std::runtime_error(File.string());
}

V Pos(const float* P) {return {P[0],P[1],P[2]};}
double Length(V P) {return std::sqrt(P.Dot(P));}
V Axis(PosadkaRig::Vec P) {return {P.Z,-P.X,P.Y};}

// Как MakeFromXZ в PosadkaHero. Два независимых компонента в системе актёра.
struct Frame
{
    V X,Y,Z,O;
    explicit Frame(PosadkaRig::Transform B)
    {
        X=Axis(B.Rotate({0,0,1})).Unit();
        Y=Axis(B.Rotate({0,1,0})).Cross(X).Unit();
        Z=X.Cross(Y);
        O=Axis(B.Point({0,0,0}))*100.;
    }
    V Place(V P) const {return O+X*P.X+Y*P.Y+Z*P.Z;}
};

// Оси стыков берём по кольцам реального вкладыша и продолжения шнура.
// Верхний конец на 0,9 мм внутри резиновой втулки.
V Centre(const Mesh& M,V Near,int Count)
{
    int N=0;
    V Sum{};
    for (const auto& A:M.Vertices)
    {
        const V P=Pos(A.Position);
        if (std::abs(P.Z-Near.Z)<.0001 && Length(P-Near)<.25) {Sum=Sum+P; ++N;}
    }
    if (N!=Count) throw std::runtime_error("missing cable socket");
    return Sum*(1./N);
}

struct Sockets
{
    V Top[2],Bottom[2];
    std::size_t Equator[2]{};
    Sockets()
    {
        const auto Buds=PosadkaEncore::Headwear();
        const auto Collar=PosadkaEncore::Cape();
        const auto& Rest=PosadkaEncore::TrimRest();
        for (int I=0;I<2;++I)
        {
            const int S=I*2-1;
            Top[I]=Centre(Buds,{6.99,S*7.64,160.09},24)+V{0,0,.07};
            Bottom[I]=Centre(Collar,{10.,S*7.5,152.},8);
            for (auto K=Rest.WireCount;K<Rest.Bind.Vertices.size();++K)
                if (Length(Pos(Rest.Bind.Vertices[K].Position)-V{17.18,1.59*S,142.46})<.001) Equator[I]=K;
            if (!Equator[I]) throw std::runtime_error("missing bell equator");
        }
    }
    V Bell(const Mesh& M) const
    {
        return (Pos(M.Vertices[Equator[0]].Position)+Pos(M.Vertices[Equator[1]].Position))*.5;
    }
};

bool Check(int Hz,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,std::vector<Mesh>& Common)
{
    const auto& Rest=PosadkaEncore::TrimRest();
    const Sockets Pins;
    const int Count=int(Hz*Encore::Duration);
    double Head=0,Neck=0,Step=0,Normal=0,Peak=0,When=0,Rebound=0,Settled=0,Radius=0;
    std::vector<V> Previous(Rest.Bind.Vertices.size());
    int Bad=0,Repeated=0;
    auto Sample=[&](int I,float* Bones)
    {
        const float T=float(double(I)/Hz);
        PosadkaEncore::Pose(true,T,Gait,Rig,Bones);
        return PosadkaEncore::Trim(Bones,T);
    };
    auto Same=[](const Mesh& A,const Mesh& B)
    {
        return A.Indices==B.Indices && A.Vertices.size()==B.Vertices.size() &&
            !std::memcmp(A.Vertices.data(),B.Vertices.data(),A.Vertices.size()*sizeof(A.Vertices.front()));
    };
    for (int I=0;I<Count;++I)
    {
        float Bones[27*12]{};
        const auto M=Sample(I,Bones);
        const double T=double(I)/Hz;
        if (M.Vertices.size()!=Previous.size() || M.Indices!=Rest.Bind.Indices) return false;
        const Frame Chest(PosadkaFirst::Get(Bones,2)),Skull(PosadkaFirst::Get(Bones,4));
        for (std::size_t K=0;K<M.Vertices.size();++K)
        {
            const auto& A=M.Vertices[K];
            const V P=Chest.Place(Pos(A.Position));
            const double D=std::abs(Length(Pos(A.Normal))-1.);
            if (!(D<.00001 && Length(P)<200.)) ++Bad;
            Normal=std::max(Normal,D);
            if (I) Step=std::max(Step,10.*Length(P-Previous[K]));
            Previous[K]=P;
        }
        for (int Side=0;Side<2;++Side)
        {
            // Две последние вершины каждого провода — центры заглушек.
            const auto K=(Side+1)*Rest.WireCount/2-2;
            Head=std::max(Head,10.*Length(Previous[K]-Skull.Place(Pins.Top[Side])));
            Neck=std::max(Neck,10.*Length(Previous[K+1]-Chest.Place(Pins.Bottom[Side])));
        }
        const auto B=Pins.Bell(M);
        Radius=std::max(Radius,std::abs(10.*Length(B-V{17.18,0,144.49})-20.3));
        if (-10.*B.Y>Peak) {Peak=-10.*B.Y; When=T;}
        if (T>Encore::Ring && T<Encore::Ring+.25) Rebound=std::max(Rebound,10.*B.Y);
        if (T<Encore::Ring-.16 || T>Encore::Ring+1.5) Settled=std::max(Settled,10.*std::abs(B.Y));
        if (I%(Hz/30)==0)
        {
            if (Hz==30) Common.push_back(M);
            else if (!Same(M,Common.at(I/(Hz/30)))) ++Bad;
        }
    }
    // Имитируем перемотку в произвольную точку после последнего кадра.
    for (int I=Count-1;I>=0;--I)
    {
        float A[27*12]{},B[27*12]{};
        const auto FrameA=Sample(I,A);
        const auto FrameB=Sample(Count-1-I,B);
        if (Same(FrameA,Sample(I,A)) && Same(FrameB,Sample(Count-1-I,B))) ++Repeated;
    }
    std::printf("%d,%d,%zu,%zu,%d,%.6f,%.6f,%.4f,%.9f,%.4f,%.6f,%.4f,%.5f,%.6f,%d,%d\n",
        Hz,Count,Rest.Bind.Vertices.size(),Rest.Bind.Indices.size()/3,4*Count,Head,Neck,Step,Normal,
        Peak,When,Rebound,Settled,Radius,Repeated,Bad);
    return Bad==0 && Repeated==Count && Head<.01 && Neck<.01 && Step*Hz<350. && Radius<.001 &&
        Peak>4.7 && Peak<5.1 && std::abs(When-Encore::Ring)<1./Hz && Rebound>2. && Settled<.01;
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    using std::filesystem::path;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Utyug;
    Load(Gait,path(argv[1])/"runtime/hero.gait");
    Load(Utyug,path(argv[2])/"runtime/utug.rig");
    if (!PosadkaUtug::IsWitness(Utyug)) return 3;
    std::puts("hz,frames,vertices,triangles,anchors,ear_max_mm,neck_max_mm,step_max_mm,normal_error,peak_mm,peak_s,rebound_mm,settled_max_mm,radius_error_mm,repeated,bad");
    std::vector<Mesh> Common;
    bool Ok=true;
    for (int Hz:{30,60,120}) Ok&=Check(Hz,Gait,Utyug,Common);
    return Ok ? 0:1;
}
