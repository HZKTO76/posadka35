// c++ -std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic Tests/KeyLens.cpp -o keylens
// ./keylens DATA UTUG WARDROBE [frames.csv] > KeyLens.csv
// Проверка вставки с ключом в 1920x1080. Растеризуем сам ключ и ещё
// раз ту же область с обоими актёрами в костюмах. Пиксели внутри номера
// считаем отдельно от всей головки. Без теней, освещения и TAA.
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaFirstTake.h"
#include "../Source/Posadka35/PosadkaBoxKey.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaRig;
namespace fs=std::filesystem;
namespace KeyMesh=PosadkaFirst::BoxKey;
using PosadkaFirst::Cross;
using Take=PosadkaStory::FirstTake;
constexpr int Width=1920,Height=1080;

std::vector<uint8_t> Read(const fs::path& File)
{
    std::ifstream F(File,std::ios::binary);
    if (!F) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(F),{}};
}

template<class T>
void Load(T& Item,const fs::path& File)
{
    const auto B=Read(File);
    if (!Item.Load(B.data(),B.size())) throw std::runtime_error(File.string());
}

Vec AsVec(PosadkaFirst::Point V) {return {float(V.X),float(V.Y),float(V.Z)};}
Vec operator-(Vec A,Vec B) {return A+B*(-1.f);}
enum Label { Empty,Metal,Three,Five,Tsarev,Utyug };
struct Pixel {float Inverse=0;Label Part=Empty;};
struct Result
{
    int All=0,Seen=0,Stamp[2]{},Clear[2]{},Blocked[2]{};
    int InkW=0,InkH=0;
    float Edge=Width;
};

struct Raster
{
    Vec Eye,Right,Up,Forward;
    float Scale;
    int Left,Top,RightEdge,Bottom;
    std::vector<Pixel> Buffer;
    std::vector<Vec> Points;
    float FarthestZ=0;
    explicit Raster(const PosadkaFirst::Shot& Camera)
    {
        Eye=AsVec(Camera.Eye);
        Forward=(AsVec(Camera.Target)-Eye).Unit();
        Right=Cross({0,0,1},Forward).Unit();
        Up=Cross(Forward,Right);
        const auto Gate=PosadkaFirst::Gate(Width,Height);
        Scale=float(Width*.5/std::tan(Gate.Fov(Camera.Fov)*std::numbers::pi/360.));
    }
    // Храним горизонтальную и вертикальную координаты в однородном виде.
    Vec Transform(Vec P) const
    {
        const auto D=P-Eye;
        return {Right.Dot(D)*Scale,-Up.Dot(D)*Scale,Forward.Dot(D)};
    }
    static Vec Project(Vec P)
    {
        return {Width*.5f+P.X/P.Z,Height*.5f+P.Y/P.Z,1.f/P.Z};
    }
    static int Start(float V){return int(std::ceil(V-.5f));}

    void Fill(Vec A,Vec B,Vec C,Label Part)
    {
        const int L=std::max(Left,Start(std::min({A.X,B.X,C.X})));
        const int R=std::min(RightEdge,Start(std::max({A.X,B.X,C.X})));
        if (L>=R) return;
        const int T=std::max(Top,Start(std::min({A.Y,B.Y,C.Y})));
        const int D=std::min(Bottom,Start(std::max({A.Y,B.Y,C.Y})));
        if (T>=D) return;
        const Vec AB=B-A,AC=C-A;
        const float Area=AB.X*AC.Y-AB.Y*AC.X;
        if (std::abs(Area)<1.e-7f) return;
        const float Inv=1.f/Area;
        for (int Y=T;Y<D;++Y) for (int X=L;X<R;++X)
        {
            const float U=X+.5f-A.X,V=Y+.5f-A.Y;
            const float S=(U*AC.Y-V*AC.X)*Inv,K=(AB.X*V-AB.Y*U)*Inv;
            if (S<0 || K<0 || S+K>1) continue;
            const float Z=A.Z+S*AB.Z+K*AC.Z;
            auto& P=Buffer[(Y-Top)*(RightEdge-Left)+X-Left];
            if (Z>P.Inverse) P={Z,Part};
        }
    }

    void ActorTriangle(Vec A,Vec B,Vec C,Label Who)
    {
        constexpr float NearPlane=10.f;
        if (std::max({A.Z,B.Z,C.Z})<=NearPlane || std::min({A.Z,B.Z,C.Z})>=FarthestZ) return;
        if (std::min({A.Z,B.Z,C.Z})>=NearPlane)
        {
            Fill(Project(A),Project(B),Project(C),Who);
            return;
        }
        // Сечение треугольника ближней плоскостью. Нельзя выбрасывать
        // весь рукав, когда одна вершина оказалась за камерой.
        Vec Q[4];
        int N=0;
        Vec Prev=C;
        for (auto P:{A,B,C})
        {
            if ((Prev.Z<NearPlane)!=(P.Z<NearPlane))
                Q[N++]=Project(Prev+(P-Prev)*((NearPlane-Prev.Z)/(P.Z-Prev.Z)));
            if (P.Z>=NearPlane) Q[N++]=Project(P);
            Prev=P;
        }
        for (int I=2;I<N;++I) Fill(Q[0],Q[I-1],Q[I],Who);
    }

    void Key(const KeyMesh::Mesh& Mesh,float Time,float Hold,Result& R)
    {
        const auto Frame=PosadkaFirst::Key(Time,Hold);
        Points.resize(Mesh.Vertices.size());
        const auto Gate=PosadkaFirst::Gate(Width,Height);
        float X0=Width,Y0=Height,X1=0,Y1=0;
        for (std::size_t I=0;I<Points.size();++I)
        {
            const auto& [X,Y,Z]=Mesh.Vertices[I].Position;
            const auto Local=Transform(Frame.Point({X,Y,Z}));
            if (Local.Z<=10.f) throw std::runtime_error("Key crosses near plane");
            FarthestZ=std::max(FarthestZ,Local.Z);
            const auto P=Points[I]=Project(Local);
            X0=std::min(X0,P.X); Y0=std::min(Y0,P.Y);
            X1=std::max(X1,P.X); Y1=std::max(Y1,P.Y);
        }
        R.Edge=std::min({X0-Gate.Side,Width-X1-Gate.Side,Y0-Gate.Band,Height-Y1-Gate.Band});
        Left=Start(std::max(Gate.Side,X0));
        RightEdge=Start(std::min(Width-Gate.Side,X1));
        Top=Start(std::max(Gate.Band,Y0));
        Bottom=Start(std::min(Height-Gate.Band,Y1));
        if (RightEdge<=Left || Bottom<=Top) return;
        Buffer.resize((RightEdge-Left)*(Bottom-Top));
        for (std::size_t I=0;I<Mesh.Indices.size();I+=3)
        {
            const auto A=Mesh.Indices[I],B=Mesh.Indices[I+1],C=Mesh.Indices[I+2];
            const auto& V=Mesh.Vertices[A];
            const auto RGB=(unsigned(V.Color[0])<<16)|(unsigned(V.Color[1])<<8)|V.Color[2];
            const bool Ink=RGB==KeyMesh::Detail::Ink.RGB;
            // Знак на обратной стороне ориентирован зеркально в локальных осях.
            const bool First=(V.Position[1]-KeyMesh::HeadY)*V.Position[2]<0.;
            Fill(Points[A],Points[B],Points[C],Ink ? (First ? Three:Five):Metal);
        }
    }

    void Actor(const Model& Rig,const PosadkaGait::Library& Gait,float Time,float Hold,bool Friend)
    {
        float Bones[27*12]{};
        const float Blink=PosadkaFirst::Pose(Friend,Time,Gait,Rig,Bones,Hold);
        const auto Speech=PosadkaFirst::Speech(Friend,Time);
        const auto Root=PosadkaFirst::Stage(Friend);
        const float A=Root.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
        for (const auto Id:{Body,Face,Hair})
        {
            const auto& Part=Rig.Parts[Id];
            Points.resize(Part.Rest.size());
            bool Near=false;
            Skin(Part,Bones,Blink,[&](std::size_t J,Vec V,Vec,Vec)
            {
                if (Friend && Id==Body) PosadkaFirst::Gather(Time,Bones,Part.Rest[J],V);
                if (Id==Face) PosadkaFirst::Mouth(Friend,Speech,Bones,Part.Rest[J],V,J);
                const Vec P{Root.X+C*V.X-S*V.Y,Root.Y+S*V.X+C*V.Y,Root.Z+V.Z};
                const auto Q=Points[J]=Transform(P);
                Near|=Q.Z<FarthestZ;
            });
            if (!Near) continue;
            const auto& Tri=Part.Index;
            for (std::size_t I=0;I<Tri.size();I+=3)
                ActorTriangle(Points[Tri[I]],Points[Tri[I+1]],Points[Tri[I+2]],Friend ? Utyug:Tsarev);
        }
    }
};

struct Set
{
    Model Rig[2];
    PosadkaGait::Library Gait;
    KeyMesh::Mesh Mesh=KeyMesh::Build();

    Set(const fs::path& Data,const fs::path& Other,const fs::path& Wear)
    {
        Load(Gait,Data/"runtime/hero.gait");
        Load(Rig[0],Data/"runtime/hero.rig");
        Load(Rig[1],Other/"runtime/utug.rig");
        if (PosadkaUtug::IsWitness(Rig[0]) || !PosadkaUtug::IsWitness(Rig[1]) ||
            !PosadkaPortrait::Fit(Rig[0]) || !PosadkaScalp::Fit(Rig[0]) ||
            !PosadkaOral::Fit(Rig[0],false) || !PosadkaOral::Fit(Rig[1],true)) throw std::runtime_error("Wrong head");
        for (bool Friend:{false,true})
        {
            const int Slot=PosadkaFirst::Costume(Friend);
            const auto Tag=std::string(Friend ? "utug_":"hero_")+std::to_string(Slot);
            const auto Bytes=Read(Wear/"runtime/wardrobe"/(Tag+".wear"));
            if (!PosadkaWardrobe::Read(Rig[Friend].Parts[Body],Friend,Slot,Bytes.data(),Bytes.size()))
                throw std::runtime_error("Wrong wardrobe");
        }
    }
    Result Measure(PosadkaFirst::Shot Shot,float T,float Hold) const
    {
        Raster Camera(Shot);
        Result R;
        Camera.Key(Mesh,T,Hold,R);
        if (Camera.Buffer.empty()) return R;
        const auto Mask=Camera.Buffer;
        for (int I=0;I<2;++I) Camera.Actor(Rig[I],Gait,T,Hold,I!=0);
        const int Pitch=Camera.RightEdge-Camera.Left;
        int X0=Width,Y0=Height,X1=-1,Y1=-1;
        for (int I=0;I<int(Mask.size());++I)
        {
            const auto Code=Mask[I].Part;
            if (Code==Empty) continue;
            ++R.All;
            const auto Final=Camera.Buffer[I].Part;
            const bool Clear=Final==Code;
            if (!Clear) ++R.Blocked[Final-Tsarev];
            else ++R.Seen;
            if (Code==Metal) continue;
            ++R.Stamp[Code-Three];
            if (!Clear) continue;
            ++R.Clear[Code-Three];
            X0=std::min(X0,I%Pitch); X1=std::max(X1,I%Pitch);
            Y0=std::min(Y0,I/Pitch); Y1=std::max(Y1,I/Pitch);
        }
        if (X1>=X0) {R.InkW=X1-X0+1; R.InkH=Y1-Y0+1;}
        return R;
    }
};

struct Stats
{
    int Count=0,Clipped=0,Hidden=0,InkW=Width,InkH=Height,At=0;
    float Margin=Width;
    double Coverage=1.,ThreeRatio=1.,FiveRatio=1.;
    void Add(const Result& R,int Tick)
    {
        ++Count;
        Clipped+=R.Edge<0;
        Hidden+=R.Seen==0;
        Margin=std::min(Margin,R.Edge);
        InkW=std::min(InkW,R.InkW);
        InkH=std::min(InkH,R.InkH);
        const double Visible=double(R.Seen)/std::max(R.All,1);
        if (Visible<Coverage) {Coverage=Visible;At=Tick;}
        ThreeRatio=std::min(ThreeRatio,double(R.Clear[0])/std::max(1,R.Stamp[0]));
        FiveRatio=std::min(FiveRatio,double(R.Clear[1])/std::max(1,R.Stamp[1]));
    }
    bool Report(int Hz,int Held,int Meet) const
    {
        std::cout<<Hz<<','<<Held<<','<<Meet<<','<<Count<<','<<Clipped<<','<<Hidden<<','
            <<Margin<<','<<Coverage*100<<','<<At/120.<<','<<ThreeRatio*100<<','<<FiveRatio*100
            <<','<<InkW<<','<<InkH<<'\n';
        return Count>0 && !Hidden && (!Meet || (!Clipped && Coverage>.35 && ThreeRatio>=.90 &&
               FiveRatio>=.90 && InkW>=14 && InkH>=8));
    }
};
}

int main(int argc,char** argv)
{
    if (argc<4 || argc>5) return 2;
    Set Scene(argv[1],argv[2],argv[3]);
    Stats Totals[3][3][2]{};
    std::ofstream Detail;
    if (argc==5)
    {
        Detail.exceptions(std::ios::failbit|std::ios::badbit);
        Detail.open(argv[4]);
        Detail<<"hold,real_s,pose_s,wait_s,edge_px,key_px,seen_px,by_tsarev,by_utyug,three_px,three_seen,five_px,five_seen,ink_width,ink_height\n";
    }
    // hold = −1 при удержании Царёвым, 0 без него, 1 у Утюга.
    // Камера использует модуль времени, кисти и ключ учитывают знак.
    for (int Held:{0,-1,1})
    {
        Take Shot;
        Shot.Start(Held>0 ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev,false);
        for (int I=0;Shot.Open();++I)
        {
            if (I>int((Take::Duration+Take::MaxWait+1.)*120)) return 3;
            const double Real=I/120.;
            const double T=Shot.Time,Wait=Shot.KeyWait();
            const float Hold=Shot.KeyHold();
            if (std::abs(Hold-float(Wait*Held))>1.e-5f) return 5;
            const bool Down=Held!=0 && T>=Take::KeySignal;
            Shot.Advance(1./120.,Down,false,false);
            const auto Camera=PosadkaFirst::Camera(T,Wait);
            if (Camera.Cut!=6) continue;
            const auto R=Scene.Measure(Camera,float(T),Hold);
            const bool Contact=T>=10.12-1.e-6 && T<=10.45+1.e-6;
            for (int J=0;J<3;++J) if (I%(4>>J)==0)
            {
                Totals[J][Held+1][0].Add(R,I);
                if (Contact) Totals[J][Held+1][1].Add(R,I);
            }
            if (argc==5) Detail<<Held<<','<<Real<<','<<T<<','<<Wait<<','<<R.Edge<<','<<R.All<<','<<R.Seen
                <<','<<R.Blocked[0]<<','<<R.Blocked[1]<<','<<R.Stamp[0]<<','<<R.Clear[0]<<','<<R.Stamp[1]
                <<','<<R.Clear[1]<<','<<R.InkW<<','<<R.InkH<<'\n';
        }
        if (std::abs(Shot.KeyWait()-(Held ? Take::MaxWait:0.))>.00001) return 4;
    }
    std::cout<<"hz,hold,contact,frames,clipped,hidden,edge_px,key_min_pct,worst_real_s,three_min_pct,five_min_pct,ink_min_w,ink_min_h\n";
    bool Pass=true;
    for (int I=0;I<3;++I) for (int Held:{0,-1,1}) for (int Meet:{0,1})
        Pass&=Totals[I][Held+1][Meet].Report(30<<I,Held,Meet);
    return Pass ? 0:1;
}
