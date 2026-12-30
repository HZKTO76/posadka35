// Из unreal/ после UtugBake. Тест двух костюмов из самого воспоминания.
// c++ -std=c++20 -O2 Tests/KeyPose.cpp -o KeyPose
// ./KeyPose PosadkaData UtugData WardrobeData > KeyPose.csv
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include "../Source/Posadka35/PosadkaFirstPose.h"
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

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaFirst;
using namespace PosadkaRig;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("KeyPose.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

std::vector<uint8_t> Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

Vec operator-(Vec A,Vec B) {return A+B*(-1);}
float Distance(Vec A,Vec B) {return std::sqrt((A-B).Size2());}
struct Face3
{
    Vec V[3];

    // Верхняя оценка зазора по проекциям вершин на реальные треугольники.
    float Bound2(Vec P) const
    {
        const Vec N=Cross(V[1]-V[0],V[2]-V[0]);
        if (N.Size2()<1.e-16f) return 100;
        float Best=100;
        bool Inside=true;
        for (int I=0;I<3;++I)
        {
            const Vec E=V[(I+1)%3]-V[I],Q=P-V[I];
            if (Cross(E,Q).Dot(N)<0) Inside=false;
            const float T=std::clamp(Q.Dot(E)/std::max(E.Size2(),1.e-16f),0.f,1.f);
            Best=std::min(Best,(Q-E*T).Size2());
        }
        const float H=(P-V[0]).Dot(N);
        return Inside ? H*H/N.Size2():Best;
    }
    bool Cuts(const Face3& Other) const
    {
        const Vec U=V[1]-V[0],W=V[2]-V[0];
        for (int I=0;I<3;++I)
        {
            const Vec A=Other.V[I]-V[0],E=Other.V[(I+1)%3]-Other.V[I],P=Cross(E,W),Q=Cross(A,U);
            const float Det=U.Dot(P);
            if (std::abs(Det)<1.e-9f) continue;
            const float X=A.Dot(P)/Det,Y=E.Dot(Q)/Det,T=W.Dot(Q)/Det;
            if (X>=0 && Y>=0 && X+Y<=1 && T>=0 && T<=1) return true;
        }
        return false;
    }
};
struct Box
{
    Vec Lo{999,999,999},Hi{-999,-999,-999};
    void Add(const Face3& F)
    {
        for (Vec V:F.V)
        {
            Lo={std::min(V.X,Lo.X),std::min(V.Y,Lo.Y),std::min(V.Z,Lo.Z)};
            Hi={std::max(V.X,Hi.X),std::max(V.Y,Hi.Y),std::max(V.Z,Hi.Z)};
        }
    }
    bool Far(const Box& Q,float Gap) const
    {
        return Q.Hi.X+Gap<Lo.X || Q.Lo.X>Hi.X+Gap || Q.Hi.Y+Gap<Lo.Y || Q.Lo.Y>Hi.Y+Gap ||
               Q.Hi.Z+Gap<Lo.Z || Q.Lo.Z>Hi.Z+Gap;
    }
};
struct Contact
{
    float Gap=.25f;
    int Cuts=0;
    Vec At;
};
struct Tree
{
    struct Node { Box B; int Begin,End,L=-1,R=-1; };
    std::vector<Node> Nodes;
    std::vector<Face3> Faces;
    int Split(int Begin,int End)
    {
        Node N{{},Begin,End};
        for (int I=Begin;I<End;++I) N.B.Add(Faces[I]);
        const int Id=int(Nodes.size());
        Nodes.push_back(N);
        if (End-Begin<=8) return Id;
        const Vec D=N.B.Hi-N.B.Lo;
        auto Centre=[D](const Face3& F){
            const auto V=F.V[0]+F.V[1]+F.V[2];
            return D.Z>std::max(D.X,D.Y) ? V.Z : D.X>D.Y ? V.X:V.Y;
        };
        const int Mid=(Begin+End)/2;
        std::nth_element(Faces.begin()+Begin,Faces.begin()+Mid,Faces.begin()+End,
                         [&](const auto& A,const auto& B){return Centre(A)<Centre(B);});
        Nodes[Id].L=Split(Begin,Mid);
        Nodes[Id].R=Split(Mid,End);
        return Id;
    }
    Tree()
    {
        const auto Mesh=BoxKey::Build();
        for (size_t I=0;I<Mesh.Indices.size();I+=3)
        {
            Face3 F;
            for (int J=0;J<3;++J)
            {
                auto P=Mesh.Vertices[Mesh.Indices[I+J]].Position;
                F.V[J]={P[0],P[1],P[2]};
            }
            Faces.push_back(F);
        }
        Split(0,int(Faces.size()));
    }
    void Check(const Face3& F,const Box& B,Contact& C,int Id=0) const
    {
        const auto& N=Nodes[Id];
        if (B.Far(N.B,C.Gap)) return;
        if (N.L>=0) {Check(F,B,C,N.L); Check(F,B,C,N.R); return;}
        for (int I=N.Begin;I<N.End;++I)
        {
            const auto& K=Faces[I];
            if (F.Cuts(K) || K.Cuts(F)) {++C.Cuts; C.At=K.V[0]; C.Gap=0;}
            for (int J=0;J<3;++J)
            {
                const float G=std::min(F.Bound2(K.V[J]),K.Bound2(F.V[J]));
                if (G<C.Gap*C.Gap) {C.Gap=std::sqrt(G); C.At=K.V[J];}
            }
        }
    }
};

// Опорная кисть и свободная рука этого же героя. Разделяющая плоскость
// между ладонями двух героев задаётся отдельно в локальной системе ключа.
int Hand(int J)
{
    if (J==7 || J==8 || J==21 || J==23) return 1;
    if (J==11 || J==12 || J==22 || J==24) return 0;
    return -1;
}

void Run(const Tree& K,const PosadkaGait::Library& Gait,const Model& Avatar,const Section& Suit,bool U,int Hz)
{
    const Mark M=Stage(U);
    const float Angle=M.Yaw*.01745329252f,C=std::cos(Angle),S=std::sin(Angle);
    const auto World=[&](Vec P){return Vec{M.X+C*P.X-S*P.Y,M.Y+S*P.X+C*P.Y,M.Z+P.Z};};
    const int Arm=U ? 5:9;
    std::vector<Vec> Skin(Suit.Rest.size()),Original(Skin.size());
    Vec Prev{};
    float Speed=0,Gap=0,ThumbGap=0,Separation=99,Own=99,Aim=1;
    float Stretch=1,Extra=0,Small=0,Fore=0;
    int Poses=0,Shared=0;
    auto Sample=[&](float T,float Hold,bool Continuous)
    {
        float B[27*12]{};
        ++Poses;
        Pose(U,T,Gait,Avatar,B,Hold);
        const auto Frame=Key(T,Hold);
        CHECK(std::abs(Cross(Frame.X,Frame.Y).Dot(Frame.Z)-1.f)<1.e-5f);
        const auto Head=Get(B,4);
        const Vec Eye=Head.Point((Avatar.Centers[0]+Avatar.Centers[1])*.5f);
        const float Gaze=Head.Rotate(Get(B,25).Rotate({0,0,1})).Dot((Local(M,Frame.At)-Eye).Unit());
        const Vec Wrist=Get(B,Arm+2).Point({U?.1803f:-.1803f,.838f,-.005f});
        const Vec Shoulder=Get(B,Arm).Point({U?.1803f:-.1803f,1.383f,-.005f});
        CHECK(Distance(Wrist,Shoulder)<=.5451f);
        if (T>=10.12f && T<=10.45f)
        {
            Aim=std::min(Aim,Gaze);
            ++Shared;
        }
        if (Continuous) Speed=std::max(Speed,Distance(Wrist,Prev)*Hz);
        Prev=Wrist;
        Contact Near[2];
        float Left=999,Right=-999;
        for (size_t I=0;I<Skin.size();++I)
        {
            const auto& V=Suit.Rest[I];
            const auto PoseBone=Bone(B,V);
            auto P=PoseBone.Point(V.P).UE(100);
            auto Normal=PoseBone.Rotate(V.N).UE().Unit(),Tangent=PoseBone.Rotate(V.T).UE().Unit();
            if (U)
            {
                Original[I]=P;
                Gather(T,B,V,P,&Normal,&Tangent);
                const float Shift=Distance(P,Original[I]);
                if (T<=10.38f) CHECK(Shift==0);
                if (V.Joint[0]==21 && V.P.Z<-.044f) Small=std::max(Small,Shift);
                if (V.Joint[0]==21 && V.P.Z>.024f) Fore=std::max(Fore,Shift);
            }
            if (U && V.Joint[0]==21) CHECK(std::abs(Normal.Size2()-1)<.0001f && std::abs(Tangent.Size2()-1)<.0001f);
            const auto A=World(P)-Frame.At;
            Skin[I]={Frame.X.Dot(A),Frame.Y.Dot(A),Frame.Z.Dot(A)};
            const int J=V.Joint[0];
            if (Hand(J)==int(U)) Separation=std::min(Separation,(Skin[I].Y+3.6f)*(U ? 1:-1));
            if (T>9.04f && Hand(J)>=0)
            {
                const float X=Frame.Vector(Skin[I]).X*(U ? -1:1);
                if (Hand(J)==1) Left=std::min(Left,X); else Right=std::max(Right,X);
            }
        }
        for (size_t I=0;I<Suit.Index.size();I+=3)
        {
            const int A=Suit.Index[I],L=Suit.Index[I+1],D=Suit.Index[I+2];
            if (U && T>10.38f)
            {
                // Острый излом мизинца отмечался на границе весов двух фаланг.
                for (int J=0;J<3;++J)
                {
                    const int V=Suit.Index[I+J],W=Suit.Index[I+(J+1)%3];
                    const int H=Suit.Rest[V].Joint[0];
                    if (H!=8 && H!=21) continue;
                    const float Before=Distance(Original[V],Original[W]),After=Distance(Skin[V],Skin[W]);
                    Extra=std::max(Extra,After-Before);
                    if (Before>.01f) Stretch=std::max(Stretch,After/Before);
                }
            }
            const Face3 F{{Skin[A],Skin[L],Skin[D]}};
            Box Bounds;
            Bounds.Add(F);
            const bool Thumb=Suit.Rest[A].Joint[0]==24;
            K.Check(F,Bounds,Near[int(Thumb)]);
        }
        CHECK(!Near[0].Cuts && !Near[1].Cuts);
        Own=std::min(Own,Left-Right);
        if (U ? T>=10.12f : T<=10.45f)
        {
            Gap=std::max(Gap,Near[0].Gap);
            if (!U) ThumbGap=std::max(ThumbGap,Near[1].Gap);
            CHECK(U ? Near[0].At.Y> -2.7f : (Near[0].At.Y< -4.f && Near[1].At.Y< -4.f));
        }
    };

    for (int N=0;N<=12*Hz;++N) Sample(float(N)/Hz,0,N!=0);
    for (int Sign:{-1,1})
    {
        // В том числе точный кадр 10,25, лежащий между двумя тиками при 30 Гц.
        for (int I=0;I<=6*Hz/5;++I) Sample(10.25f,Sign*float(I)/Hz,I!=0);
        for (int I=1;I<=Hz/5;++I) Sample(10.25f+float(I)/Hz,Sign*1.2f,true);
        CHECK(Distance(Key(10.25f,Sign*1.2f).At,{-17,-12+Sign*.65f,115.21f})<.0001f);
        CHECK(Distance(Key(10.45f,Sign*1.2f).At,Key(10.45f).At)==0);
    }
    std::printf("%d,%d,%d,%d,%.4f,%.4f,%.3f,%.3f,%.4f,%.6f,%.3f,%.3f,%.3f,%.3f\n",U,Hz,Poses,Shared,Gap*10,ThumbGap*10,
                Separation*10,Own*10,Speed,Aim,Small*10,Fore*10,Stretch,Extra*10);
    if (U) CHECK(Small>1 && Fore>3 && Stretch<1.6f && Extra<.4f);
    CHECK(Gap<.01f && ThumbGap<.01f && Separation>0 && Own>0 && Speed<1.6f && Aim>.995f);
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=4) return 2;
    const auto Clip=Read(fs::path(Argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    CHECK(Gait.Load(Clip.data(),Clip.size()));
    const Tree K;
    std::puts("utug,hz,poses,shared,contact_max_mm,thumb_max_mm,plane_margin_mm,own_hands_mm,wrist_m_s,gaze_dot,little_curl_mm,index_curl_mm,max_stretch,max_added_mm");
    for (bool U:{false,true})
    {
        const std::string Name=U ? "utug":"hero";
        const auto Rig=Read(fs::path(Argv[U ? 2:1])/"runtime"/(Name+".rig"));
        Model Avatar;
        CHECK(Avatar.Load(Rig.data(),Rig.size()) && PosadkaUtug::IsWitness(Avatar)==U);
        if (!U) CHECK(PosadkaPortrait::Fit(Avatar) && PosadkaScalp::Fit(Avatar));
        Section Wear;
        const int Slot=Costume(U);
        const auto Packet=Read(fs::path(Argv[3])/"runtime/wardrobe"/(Name+"_"+std::to_string(Slot)+".wear"));
        CHECK(PosadkaWardrobe::Read(Wear,U,Slot,Packet.data(),Packet.size()));
        for (int Hz:{30,60,120}) Run(K,Gait,Avatar,Wear,U,Hz);
    }
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
