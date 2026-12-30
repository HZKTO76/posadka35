// Из unreal/ после UtugBake. Третий каталог включает все шесть сменных костюмов.
// c++ -std=c++20 -O2 Tests/FirstPose.cpp -o FirstPose
// ./FirstPose PosadkaData UtugData [WardrobeData] > FirstPose.csv
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaFirstDeck.h"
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
namespace Deck=PosadkaStory::FirstDeck;
using namespace PosadkaFirst;
using namespace PosadkaRig;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("FirstPose.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

std::vector<uint8_t> Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

Vec operator-(Vec A,Vec B) {return A+B*(-1);}

struct Triangle
{
    Vec A,B,C;
    bool Cuts(Vec P,Vec Q) const
    {
        const Vec U=B-A,V=C-A,D=Q-P,W=P-A,H=Cross(D,V),K=Cross(W,U);
        const float Det=U.Dot(H);
        if (std::abs(Det)<1.e-8f) return false;
        const float X=W.Dot(H)/Det,Y=D.Dot(K)/Det,T=V.Dot(K)/Det;
        return X>=0 && Y>=0 && X+Y<=1 && T>=0 && T<=1;
    }
    bool Crossed(const Triangle& T) const {return Cuts(T.A,T.B) || Cuts(T.B,T.C) || Cuts(T.C,T.A);}
};

struct Box
{
    Vec Lo{1.e6f,1.e6f,1.e6f},Hi{-1.e6f,-1.e6f,-1.e6f};
    void Add(const Triangle& T)
    {
        for (Vec V:{T.A,T.B,T.C})
        {
            Lo={std::min(Lo.X,V.X),std::min(Lo.Y,V.Y),std::min(Lo.Z,V.Z)};
            Hi={std::max(Hi.X,V.X),std::max(Hi.Y,V.Y),std::max(Hi.Z,V.Z)};
        }
    }
    bool Miss(const Box& B) const
    {
        return B.Hi.X<Lo.X || B.Hi.Y<Lo.Y || B.Hi.Z<Lo.Z || B.Lo.X>Hi.X || B.Lo.Y>Hi.Y || B.Lo.Z>Hi.Z;
    }
};

// Два стула и неподвижные части магнитофона. Контакт с движущейся
// клавишей замеряем отдельно у самой нижней вершины пальцев.
struct Set
{
    struct Node { Box Extent; int Begin,End,L=-1,R=-1; };
    std::vector<Triangle> Faces;
    std::vector<Node> Tree;

    int Build(int First,int Last)
    {
        const int Id=int(Tree.size());
        Node N{{},First,Last};
        for (int J=First;J<Last;++J) N.Extent.Add(Faces[J]);
        Tree.push_back(N);
        if (Last-First>10)
        {
            const Vec D=N.Extent.Hi-N.Extent.Lo;
            const auto Key=[D](const Triangle& T)
            {
                const Vec V=T.A+T.B+T.C;
                return D.Z>std::max(D.X,D.Y) ? V.Z : D.X>D.Y ? V.X:V.Y;
            };
            const int Mid=(First+Last)/2;
            std::nth_element(Faces.begin()+First,Faces.begin()+Mid,Faces.begin()+Last,
                             [&](const Triangle& A,const Triangle& B){return Key(A)<Key(B);});
            Tree[Id].L=Build(First,Mid);
            Tree[Id].R=Build(Mid,Last);
        }
        return Id;
    }

    Set()
    {
        const auto Mesh=Deck::BuildStatic();
        const auto Point=[&](size_t I)
        {
            const auto& P=Mesh.Vertices.at(Mesh.Indices[I]).Position;
            return Vec{P[0],P[1],P[2]};
        };
        for (size_t I=0;I<Mesh.Indices.size();I+=3) Faces.push_back({Point(I),Point(I+1),Point(I+2)});
        Build(0,int(Faces.size()));
    }

    void Clear(const Triangle& T,const Box& B,int Id=0) const
    {
        const auto& N=Tree[Id];
        if (B.Miss(N.Extent)) return;
        if (N.L>=0)
        {
            Clear(T,B,N.L);
            Clear(T,B,N.R);
        }
        else for (int I=N.Begin;I<N.End;++I) CHECK(!T.Crossed(Faces[I]) && !Faces[I].Crossed(T));
    }
};

void Run(const Set& Props,const PosadkaGait::Library& Gait,const Model& Avatar,const Section& Suit,
         bool Utug,int Slot,int Hz)
{
    const Mark M=Stage(Utug);
    const float Angle=M.Yaw*.01745329252f,C=std::cos(Angle),S=std::sin(Angle);
    const auto World=[&](Vec P){return Vec{M.X+C*P.X-S*P.Y,M.Y+S*P.X+C*P.Y,M.Z+P.Z};};
    std::vector<Vec> SkinPoints(Suit.Rest.size());
    float Wrist=0,Jaw=0,Error=0,Elbow=180,Fastest=0;
    int Contact=0;
    Vec Last{};
    for (int Frame=0;Frame<=12*Hz;++Frame)
    {
        const float Time=float(Frame)/Hz;
        float Bones[27*12]{};
        const float Blinked=Pose(Utug,Time,Gait,Avatar,Bones);
        CHECK(Blinked>=0 && Blinked<=1);
        for (int I=0;I<27;++I)
        {
            const auto A=Axes::Read(Get(Bones,I));
            CHECK(std::abs(Cross(A.X,A.Y).Dot(A.Z)-1)<1.e-4f);
        }
        for (int Arm:{5,9})
        {
            const float Side=Arm==5 ? 1.f:-1.f;
            const auto Shoulder=Get(Bones,Arm).Point({Side*.1803f,1.383f,-.005f});
            const auto Bend=Get(Bones,Arm+1).Point({Side*.1803f,1.093f,-.005f});
            const auto Hand=Get(Bones,Arm+2).Point({Side*.1803f,.838f,-.005f});
            const auto Knuckle=Get(Bones,Arm+3).Point({Side*.1783f,.723f,-.0027f});
            const auto Degrees=[](Vec A,Vec B){return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))*57.29578f;};
            CHECK(std::abs((Shoulder-Bend).Size2()-.29f*.29f)<.00001f);
            CHECK(std::abs((Hand-Bend).Size2()-.255f*.255f)<.00001f);
            Elbow=std::min(Elbow,Degrees(Shoulder-Bend,Hand-Bend));
            Wrist=std::max(Wrist,Degrees(Hand-Bend,Knuckle-Hand));
            if ((Arm==5)==Utug)
            {
                if (Frame) Fastest=std::max(Fastest,std::sqrt((Knuckle-Last).Size2())*Hz);
                Last=Knuckle;
                if (!Utug && Time==4.5f) CHECK(Knuckle.Y>1.43f);
            }
        }

        const auto Head=Get(Bones,4);
        const Vec Look=Head.Rotate(Get(Bones,25).Rotate({0,0,1}));
        if (Time>=11.5f)
        {
            const Mark Other=Stage(!Utug);
            const Vec Eye=Head.Point((Avatar.Centers[0]+Avatar.Centers[1])*.5f);
            CHECK(Look.Dot((Local(M,{Other.X,Other.Y,165})-Eye).Unit())>.97f);
        }
        if (Utug && Time>=5.4f && Time<=5.6f) CHECK(Look.Y<-.9f);
        const auto& Lip=Avatar.Parts[Face].Rest.at(2317);
        Vec Change{};
        Mouth(Utug,Speech(Utug,Time),Bones,Lip,Change,2317);
        CHECK(Change.Valid(1));
        if (Utug!=(Time>=2 && Time<4)) CHECK(Change.Size2()==0);
        Jaw=std::max(Jaw,std::sqrt(Change.Size2()));

        // Частоты делят 120 без остатка. Делаем полный обход треугольников
        // на самом частом шаге и замер сетки кисти на каждом из трёх.
        if (Hz!=120 && (!Utug || Time<5.f || Time>6.3f)) continue;
        Vec Lowest{0,0,1.e6f};
        float Floor=1.e6f;
        for (size_t I=0;I<Suit.Rest.size();++I)
        {
            const auto& V=Suit.Rest[I];
            auto LocalPoint=Bone(Bones,V).Point(V.P).UE(100);
            if (Utug) Gather(Time,Bones,V,LocalPoint);
            const Vec P=World(LocalPoint);
            CHECK(P.Valid(255));
            SkinPoints[I]=P;
            Floor=std::min(Floor,P.Z);
            if (V.Joint[0]==21 && P.Z<Lowest.Z) Lowest=P;
        }
        CHECK(Floor>-.25f && Floor<.25f);
        if (Utug && Time>=5.4f && Time<=5.9f)
        {
            const Vec Expected{-4,12,float(Deck::KeyZ(Time))};
            Error=std::max(Error,std::sqrt((Lowest-Expected).Size2()));
            CHECK(Error<.001f);
            ++Contact;
        }
        if (Utug && ((Time>=5.12f && Time<5.4f) || (Time>5.9f && Time<6.2f)))
            CHECK(Lowest.Z>Deck::KeyZ(Time));
        if (Hz!=120) continue;
        for (size_t I=0;I<Suit.Index.size();I+=3)
        {
            const Triangle T{SkinPoints[Suit.Index[I]],SkinPoints[Suit.Index[I+1]],SkinPoints[Suit.Index[I+2]]};
            if (std::min({T.A.Z,T.B.Z,T.C.Z})>Props.Tree.front().Extent.Hi.Z) continue;
            Box B;
            B.Add(T);
            Props.Clear(T,B);
        }
    }
    std::printf("%d,%d,%d,%d,%.6f,%.3f,%.3f,%.4f,%.3f\n",int(Utug),Slot,Hz,Contact,Error*10,Elbow,Wrist,Fastest,Jaw*10);
    CHECK(Contact==(Utug ? Hz/2+1:0) && Elbow>50 && Wrist<80 && Fastest<4.f && Jaw>.4f);
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=3 && Argc!=4) return 2;
    const Set Props;
    const auto Clip=Read(fs::path(Argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    CHECK(Gait.Load(Clip.data(),Clip.size()));
    std::puts("utug,costume,hz,contact_samples,max_key_error_mm,min_elbow_deg,max_wrist_deg,max_knuckle_m_s,max_lip_mm");
    for (bool Utug:{false,true})
    {
        const std::string Name=Utug ? "utug":"hero";
        const auto Rig=Read(fs::path(Argv[Utug ? 2:1])/"runtime"/(Name+".rig"));
        Model Avatar;
        CHECK(Avatar.Load(Rig.data(),Rig.size()) && PosadkaUtug::IsWitness(Avatar)==Utug);
        if (!Utug) CHECK(PosadkaPortrait::Fit(Avatar) && PosadkaScalp::Fit(Avatar));
        CHECK(PosadkaOral::Fit(Avatar,Utug));
        // Compare actual head axes in the same frame. The friend who
        // did not hesitate should lead the two nods. Both recover by 12 s.
        const auto Head=[&](float T,float Hold)
        {
            float B[27*12]{};
            Pose(Utug,T,Gait,Avatar,B,Hold);
            return Get(B,4).Rotate({0,0,1});
        };
        const float First=Utug ? -.75f:.75f;
        CHECK((Head(11.38f,First)-Head(11.38f,0)).Size2()>.005f);
        CHECK((Head(11.38f,-First)-Head(11.38f,0)).Size2()<1.e-9f);
        CHECK((Head(11.63f,-First)-Head(11.63f,0)).Size2()>.002f);
        CHECK((Head(12,First)-Head(12,0)).Size2()<1.e-9f);
        for (int Slot=0;Slot<(Argc==4 ? PosadkaWardrobe::Count:1);++Slot)
        {
            Section Wear;
            if (Slot)
            {
                const auto Packet=Read(fs::path(Argv[3])/"runtime/wardrobe"/(Name+"_"+std::to_string(Slot)+".wear"));
                CHECK(PosadkaWardrobe::Read(Wear,Utug,Slot,Packet.data(),Packet.size()));
            }
            for (int Hz:{30,60,120}) Run(Props,Gait,Avatar,Slot ? Wear:Avatar.Parts[Body],Utug,Slot,Hz);
        }
    }
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
