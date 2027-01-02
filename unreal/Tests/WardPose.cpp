// Из unreal/: c++ -std=c++20 -O2 -UNDEBUG Tests/WardPose.cpp -o WardPose
// ./WardPose Content/PosadkaData [OUT] > ward.csv
#include "../Source/Posadka35/PosadkaWardPose.h"
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaGurney.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "WardExport.h"
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion::Gesture;
namespace fs=std::filesystem;
namespace Ward=PosadkaWard;
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
using Skeleton=std::array<Joint,25>;
using Mesh=PosadkaStory::Handset::Mesh;
std::vector<uint8_t> Read(const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    assert(File);
    return {std::istreambuf_iterator<char>(File),{}};
}

void Bed(const Mesh& M,const fs::path& Path)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
    Out.close();
}

void Export(const fs::path& File,const Model& Hero,const PosadkaGait::Library& Gait,float T,bool Held)
{
    Bones B{};
    const auto Cue=Ward::Face(T,Held);
    const auto Closed=Cue.Lids(Ward::Pose(T,Held,Gait,Hero,B.data()));
    WardSkin(File,Hero,B,Cue,Closed,false);
}

// Опора затылка по фактическим треугольникам подушки. Координаты UE в см.
struct Cushion
{
    static constexpr int W=241,H=153;
    std::vector<float> Z=std::vector<float>(W*H,83.f);
    explicit Cushion(const Mesh& Bed)
    {
        const auto VertexAt=[&](std::size_t K)
        {
            const auto [X,Y,Z0]=Bed.Vertices.at(Bed.Indices[K]).Position;
            return Vec{X*4+120,Y*4+384,Z0};
        };
        for (std::size_t K=0;K<Bed.Indices.size();K+=3)
        {
            const Vec A=VertexAt(K),B=VertexAt(K+1),C=VertexAt(K+2);
            if (A.Z<84 || A.Y<0 || A.Y>=H) continue;
            const Vec U=B+A*(-1),V=C+A*(-1);
            const float D=U.X*V.Y-U.Y*V.X;
            if (std::abs(D)<1.e-6f) continue;
            for (int J=std::max(0,int(std::min({A.Y,B.Y,C.Y})));J<H && J<=std::max({A.Y,B.Y,C.Y});++J)
                for (int I=std::max(0,int(std::min({A.X,B.X,C.X})));I<W && I<=std::max({A.X,B.X,C.X});++I)
                {
                    const float X=I-A.X,Y=J-A.Y,F=(X*V.Y-Y*V.X)/D,G=(U.X*Y-U.Y*X)/D;
                    if (F>=0 && G>=0 && F+G<=1) Z[J*W+I]=std::max(Z[J*W+I],A.Z+F*U.Z+G*V.Z);
                }
        }
    }
    float Gap(Vec P) const
    {
        const int I=int(std::round(P.X*4))+120,J=int(std::round(P.Y*4))+384;
        return P.Z-((I>=0 && I<W && J>=0 && J<H) ? Z[J*W+I]:83.f);
    }
};
struct Bounds
{
    float Low=1.e6f,High=-1.e6f;
    void Push(float X)
    {
        Low=std::min(X,Low);
        High=std::max(X,High);
    }
};

void Check(const Model& Hero,const PosadkaGait::Library& Gait,const Skeleton& Joints,const Cushion& Pillow,bool Held)
{
    std::vector<Bones> Shared(211);
    std::vector<PosadkaFace::Cue> Expressions(211);
    std::vector<float> Blinks(211);
    std::vector<Vertex> Hairline;
    for (const auto& V:Hero.Parts[Hair].Rest)
        if (V.P.Z<-.015f && std::abs(V.P.X)<.071f) Hairline.push_back(V);
    assert(!Hairline.empty());
    for (int Hz:{30,60,120})
    {
        Bounds HairGap,BodyGap,Feet[2],HandGap,SleeveGap,Speed,Mouth;
        int Hits=0,Matched=0;
        bool Contact=false;
        Vec Last{};
        float Error=0,At[2]{};
        for (int I=0;I<=7*Hz;++I)
        {
            const float T=float(I)/Hz;
            Bones B{};
            const auto Blink=Ward::Pose(T,Held,Gait,Hero,B.data());
            const auto C=Ward::Face(T,Held);
            assert(C.Lids(Blink)>=0 && C.Lids(Blink)<=1 && std::abs(C.Brow)<=1 && C.Tension>=0 && C.Tension<=1);
            Mouth.Push(C.Jaw);
            if (T<=5.f)
            {
                Bones Other{};
                const float Blink2=Ward::Pose(T,!Held,Gait,Hero,Other.data());
                assert(B==Other && C==Ward::Face(T,!Held) && Blink2==Blink);
            }
            if (I==Hz*6)
            {
                Bones Other{};
                Ward::Pose(T,!Held,Gait,Hero,Other.data());
                assert(B!=Other && C!=Ward::Face(T,!Held));
            }
            if (T>3.52f && T<3.67f) assert(Blink>.98f);
            if (T>3.8f && T<5.f) assert(C.Tension>.79f);
            if (I%(Hz/30)==0)
            {
                const auto K=I/(Hz/30);
                if (Hz==30) {Shared[K]=B; Expressions[K]=C; Blinks[K]=Blink;}
                else assert(B==Shared[K] && C==Expressions[K] && Blink==Blinks[K]);
                ++Matched;
            }
            for (int K=0;K<25;++K)
            {
                const auto M=Get(B.data(),K);
                const auto A=Axes::Read(M);
                assert(std::abs(A.X.Size2()-1)<.00002f && std::abs(A.Y.Size2()-1)<.00002f &&
                       std::abs(A.Z.Size2()-1)<.00002f && Cross(A.X,A.Y).Dot(A.Z)>.99998f);
                if (!K) continue;
                const auto [Parent,Rest]=Joints[K];
                const auto D=M.Point(Rest)+Get(B.data(),Parent).Point(Rest)*(-1);
                Error=std::max(Error,std::sqrt(D.Size2()));
            }
            const Vec Wrist=Get(B.data(),11).Point(Joints[11].Rest);
            if (I) Speed.Push(Hz*std::sqrt((Wrist+Last*(-1)).Size2()));
            Last=Wrist;
            const auto Head=Get(B.data(),4);
            float Hair=100,Heel[2]{100,100},Gap=100,BodyMin=100,Sleeve=100;
            for (const auto& V:Hairline)
                Hair=std::min(Hair,Pillow.Gap(Head.Point(V.P).UE(100)));
            for (const auto& V:Hero.Parts[Body].Rest)
            {
                const Vec P=Bone(B.data(),V).Point(V.P).UE(100);
                assert(P.Valid(180) && std::abs(P.Y)<98.f);
                const auto K=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
                const float Z=Pillow.Gap(P);
                BodyMin=std::min(BodyMin,Z);
                if (K>=13 && K<21) Heel[K>=17]=std::min(Heel[K>=17],Z);
                if (std::abs(P.X)<26) continue;
                // Реальные стойки и средняя поперечина Gurney. Локти
                // и рукава должны оставаться с внутренней стороны рамы.
                const float R=std::abs(P.X)-41;
                if (P.Z<105)
                {
                    assert(R*R+(P.Z-90)*(P.Z-90)>1.01f*1.01f);
                    for (float Y:{-67.f,-34.f,-2.f,30.f,63.f})
                        assert(R*R+(P.Y-Y)*(P.Y-Y)>1.45f*1.45f);
                }
                const float Dist=std::sqrt(R*R+(P.Z-105)*(P.Z-105))-1.82f;
                if (K==11 || K==12 || K==22 || K==24) Gap=std::min(Gap,Dist);
                else Sleeve=std::min(Sleeve,Dist);
            }
            Feet[0].Push(Heel[0]);
            Feet[1].Push(Heel[1]);
            HairGap.Push(Hair);
            BodyGap.Push(BodyMin);
            HandGap.Push(Gap);
            SleeveGap.Push(Sleeve);
            const bool Touch=Gap<.18f;
            if (Touch && !Contact)
            {
                assert(Hits<2);
                At[Hits++]=T;
            }
            if (T>1.23f && T<1.32f) assert(Gap>3.f);
            Contact=Touch;
        }
        // Два отдельных касания. На 30 Гц пик попадает между кадрами.
        assert(Hits==2 && std::abs(At[0]-1.15f)<.024f && std::abs(At[1]-1.43f)<.024f);
        assert(HandGap.Low>=-.06f && HandGap.Low<.06f && SleeveGap.Low>.97f);
        // Ворс подушки, контакт с матрасом и короткий отрыв на толчке.
        assert(HairGap.Low>-.9f && HairGap.High<.55f && BodyGap.Low>-.31f);
        for (auto Heel:Feet) assert(Heel.High<.16f && Heel.Low>-.3f);
        assert(Matched==211 && Speed.High<1.5f && Mouth.High>.65f && Error<.000005f);
        std::printf("%d,%d,%d,%.6f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                    Hz,Held,Hits,Error,At[0],At[1],HairGap.Low,HairGap.High,BodyGap.Low,Feet[0].Low,Feet[0].High,
                    Feet[1].Low,Feet[1].High,HandGap.Low,SleeveGap.Low,Speed.High,Mouth.High);
    }
}
}

int main(int argc,char** argv)
{
    if (argc<2 || argc>4) return 2;
    const fs::path Data=fs::path(argv[1])/"runtime";
    const auto Keys=Read(Data/"hero.gait"),Rig=Read(Data/"hero.rig");
    Model Hero;
    PosadkaGait::Library Gait;
    assert(Gait.Load(Keys.data(),Keys.size()) && Hero.Load(Rig.data(),Rig.size()));
    assert(!PosadkaUtug::IsWitness(Hero) && PosadkaPortrait::Fit(Hero) && PosadkaScalp::Fit(Hero));
    assert(PosadkaOral::Fit(Hero,false));
    Skeleton Joints{};
    std::memcpy(Joints.data(),Keys.data()+32,sizeof(Joints));
    const auto Trolley=PosadkaBeat::Gurney(false);
    if (argc==4 && std::string_view(argv[3])=="--miss")
    {
        // Один и тот же кадр на 30, 60 и 120 Гц, через 4/30 с после промаха.
        const fs::path Out(argv[2]);
        fs::create_directories(Out);
        Bed(Trolley,Out/"gurney.p35");
        Export(Out/"miss.bin",Hero,Gait,154.f/30.f,false);
        return 0;
    }
    if (argc==4)
    {
        Export(fs::path(argv[2])/"take.bin",Hero,Gait,float(std::atof(argv[3])),true);
        return 0;
    }
    if (argc==3)
    {
        const fs::path Out(argv[2]);
        fs::create_directories(Out);
        Bed(Trolley,Out/"gurney.p35");
        Export(Out/"knock.bin",Hero,Gait,1.15f,true);
        Export(Out/"speech.bin",Hero,Gait,2.36f,true);
        Export(Out/"shock.bin",Hero,Gait,3.56f,false);
        Export(Out/"rest.bin",Hero,Gait,6.52f,true);
    }
    const Cushion Pillow(Trolley);
    std::puts("hz,caught,contacts,joint_error_m,tap1_s,tap2_s,head_min_cm,head_max_cm,body_min_cm,left_min_cm,left_max_cm,right_min_cm,right_max_cm,palm_min_cm,sleeve_min_cm,wrist_max_m_s,jaw_peak");
    for (bool Held:{true,false}) Check(Hero,Gait,Joints,Pillow,Held);
}
