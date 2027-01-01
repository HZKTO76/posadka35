// Из unreal/ после подготовки персонажей и экспорта torp_0..14 через Coachwork.
// c++ -std=c++20 -O2 Tests/PassengerClearance.cpp -o PassengerClearance
// ./PassengerClearance PosadkaData UtugData panels > clearance.csv
// ./PassengerClearance PosadkaData UtugData panels --close > close.csv
// Штатная одежда. Проверяем треугольники рук с обеих сторон, включая манжеты.
// Все размеры в сантиметрах UE. Зазор до лица — консервативная граница по X.
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaPhoneClose.h"
#include "../Source/Posadka35/PosadkaHandset.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
namespace Phone=PosadkaStory::Handset;
using PosadkaRig::Vec;
using PosadkaPassenger::Cross;
constexpr auto Seat=PosadkaLineup::Layout(PosadkaLineup::Torp).Driver;
constexpr Vec Base{float(Seat.X),float(-Seat.Y),float(Seat.Z)};

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

std::vector<uint8_t> Read(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    if (!In) throw std::runtime_error(Path.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

Vec operator-(Vec A,Vec B) { return A+B*(-1.f); }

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
    bool PiercedBy(const Triangle& T) const { return Cuts(T.A,T.B) || Cuts(T.B,T.C) || Cuts(T.C,T.A); }
};

struct Box
{
    Vec Lo{1.e6f,1.e6f,1.e6f},Hi{-1.e6f,-1.e6f,-1.e6f};
    void Include(const Triangle& T)
    {
        for (Vec P:{T.A,T.B,T.C})
        {
            Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
            Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
        }
    }
    bool Meets(const Box& B) const
    {
        return Hi.X>=B.Lo.X && Hi.Y>=B.Lo.Y && Hi.Z>=B.Lo.Z &&
               Lo.X<=B.Hi.X && Lo.Y<=B.Hi.Y && Lo.Z<=B.Hi.Z;
    }
};

// Для каждой из сотен поз проверяем одни и те же панели и корпус телефона.
struct Surface
{
    struct Node { Box Bounds; int Begin,End,Left=-1,Right=-1; };
    std::vector<Node> Tree;
    std::vector<Triangle> Faces;

    int Split(int Begin,int End)
    {
        Node N{{},Begin,End};
        for (int I=Begin;I<End;++I) N.Bounds.Include(Faces[I]);
        const int Index=int(Tree.size());
        Tree.push_back(N);
        if (End-Begin>8)
        {
            const Vec D=N.Bounds.Hi-N.Bounds.Lo;
            const auto Centre=[D](const Triangle& T)
            {
                const Vec V=T.A+T.B+T.C;
                return D.Z>std::max(D.X,D.Y) ? V.Z : D.Y>D.X ? V.Y:V.X;
            };
            const int Mid=(Begin+End)/2;
            std::nth_element(Faces.begin()+Begin,Faces.begin()+Mid,Faces.begin()+End,
                [&](const Triangle& A,const Triangle& B){return Centre(A)<Centre(B);});
            const int L=Split(Begin,Mid),R=Split(Mid,End);
            Tree[Index].Left=L;
            Tree[Index].Right=R;
        }
        return Index;
    }

    void Test(const Triangle& T,const Box& Bounds,const char* Why,int Index=0) const
    {
        const auto& N=Tree[Index];
        if (!Bounds.Meets(N.Bounds)) return;
        if (N.Left>=0)
        {
            Test(T,Bounds,Why,N.Left);
            Test(T,Bounds,Why,N.Right);
            return;
        }
        for (int J=N.Begin;J<N.End;++J)
            Check(!Faces[J].PiercedBy(T) && !T.PiercedBy(Faces[J]),Why);
    }
    void Test(const Triangle& T,const char* Why) const
    {
        Box Bounds;
        Bounds.Include(T);
        Test(T,Bounds,Why);
    }
};

[[maybe_unused]] Surface Cabin(const fs::path& Folder)
{
    Surface Panels;
    for (int I=0;I<15;++I)
    {
        auto Bytes=Read(Folder/("torp_"+std::to_string(I)+".p35"));
        std::vector<PosadkaBake::FSection> Parts;
        if (auto Why=PosadkaBake::Parse(Bytes,Parts)) throw std::runtime_error(Why);
        for (const auto& S:Parts)
        {
            auto P=[&](uint32_t J)
            {
                const auto V=S.Vertex(S.IndexAt(J));
                return Vec{V.Position[0],V.Position[1],V.Position[2]};
            };
            for (uint32_t J=0;J<S.NumIndices;J+=3) Panels.Faces.push_back({P(J),P(J+1),P(J+2)});
        }
    }
    Panels.Split(0,int(Panels.Faces.size()));
    return Panels;
}

Surface Handset()
{
    const auto Mesh=Phone::Build();
    const auto P=[&](size_t I)
    {
        const auto& V=Mesh.Vertices.at(Mesh.Indices[I]);
        return Vec{V.Position[0],V.Position[1],V.Position[2]};
    };
    Surface Body;
    for (size_t I=0;I<Mesh.Indices.size();I+=3) Body.Faces.push_back({P(I),P(I+1),P(I+2)});
    Body.Split(0,int(Body.Faces.size()));
    return Body;
}

int Joint(const PosadkaRig::Vertex& V)
{
    return V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
}

[[maybe_unused]] float Measure(const PosadkaRig::Model& Hero,const PosadkaGait::Library& Gait,const Surface& Panels,
             const Surface& Device,bool Utug,const PosadkaPassenger::Frame& F,float Time,float Raise,bool Sleeves=false)
{
    float M[27*12]{};
    auto Layer=PosadkaDuoPose::State{}.Frame(Time,Utug,true);
    if (F.Close)
    {
        PosadkaPassenger::Focus(F,Layer);
        Layer.Gaze(Hero,M,0);
    }
    Gait.Sample(Time,0,0,0,0,0,0,M,F.Close ? &Layer.Posture:nullptr);
    PosadkaPassenger::Pose(F,M);
    float MinElbow=180,MaxElbow=0,MaxWrist=0;
    for (int Arm:{5,9})
    {
        const float Side=Arm==5 ? 1.f:-1.f;
        const auto Bone=[&](int I){return PosadkaReunion::Gesture::Get(M,I);};
        const Vec Shoulder=Bone(Arm).Point({Side*.1803f,1.383f,-.005f});
        const Vec Elbow=Bone(Arm+1).Point({Side*.1803f,1.093f,-.005f});
        const Vec Wrist=Bone(Arm+2).Point({Side*.1803f,.838f,-.005f});
        const Vec Knuckle=Bone(Arm+3).Point({Side*.1783f,.723f,-.0027f});
        const auto Angle=[](Vec A,Vec B)
        {
            return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))/PosadkaPassenger::Rad;
        };
        const float Flex=Angle(Shoulder-Elbow,Wrist-Elbow);
        MinElbow=std::min(MinElbow,Flex);
        MaxElbow=std::max(MaxElbow,Flex);
        MaxWrist=std::max(MaxWrist,Angle(Wrist-Elbow,Knuckle-Wrist));
    }
    Check(MinElbow>45 && MaxElbow<165 && MaxWrist<80,"review passenger joint angles");
    const PosadkaPassenger::Mount PhoneFrame(F);
    const auto World=[&](Vec V){return Base+PhoneFrame.Point(V.X,V.Y,V.Z).UE(100);};
    const Vec Lens=World({float(Phone::LensX),float(Phone::LensY),float(Phone::LensZ)});
    float MinPhone=1.e6f,MinHand=1.e6f,MaxFace=-1.e6f,MinLens=1.e6f;
    for (const auto& T:Device.Faces)
    {
        const Triangle Tri{World(T.A),World(T.B),World(T.C)};
        Panels.Test(Tri,"phone crosses cabin");
        MinPhone=std::min({MinPhone,Tri.A.X,Tri.B.X,Tri.C.X});
    }
    Skin(Hero.Parts[PosadkaRig::Face],M,Layer.Closed,[&](size_t,Vec P,Vec,Vec)
    {
        MaxFace=std::max(MaxFace,P.X+Base.X);
    });
    const auto& Body=Hero.Parts[PosadkaRig::Body];
    std::vector<Vec> Vertices(Body.Rest.size()),Local(Body.Rest.size());
    std::vector<bool> Arm(Body.Rest.size());
    float Grip[2]{1.e6f,1.e6f};
    Skin(Body,M,F.Close ? Layer.Closed:0.f,[&](size_t I,Vec P,Vec,Vec)
    {
        if (F.Hold()>0.f) PosadkaPassenger::Fingers(PhoneFrame,Body.Rest[I],P);
        const int J=Joint(Body.Rest[I]);
        Arm[I]=(J>=5 && J<=12) || J>=21;
        Vertices[I]=P+Base;
        const Vec V=Vec{-P.Y,P.Z,P.X}-PhoneFrame.Centre*100.f;
        const Vec H{V.Dot(PhoneFrame.Forward),V.Dot(PhoneFrame.Right),V.Dot(PhoneFrame.Up)};
        Local[I]=H;
        if (J!=7 && J!=8 && J!=11 && J!=12 && J<21) return;
        MinHand=std::min(MinHand,Vertices[I].X);
        MinLens=std::min(MinLens,(Vertices[I]-Lens).Size2());
        const int Side=J==7 || J==8 || J==21 || J==23 ? 0:1;
        // Расстояние от ближайшей вершины пальца до описанного габарита,
        // отдельно от теста пересечений с фактической скруглённой сеткой.
        const Vec D{std::max(0.f,std::abs(H.X)-.425f),std::max(0.f,std::abs(H.Y)-7.5f),
                    std::max(0.f,std::abs(H.Z)-3.65f)};
        Grip[Side]=std::min(Grip[Side],D.Size2());
    });
    // Пропускаем шов проймы. От локтя до пальцев ткань и руки
    // не должны проходить сквозь перед куртки.
    Surface Torso;
    if (Sleeves)
    {
        for (size_t I=0;I<Body.Index.size();I+=3)
        {
            const int A=Body.Index[I],B=Body.Index[I+1],C=Body.Index[I+2];
            if (!Arm[A] && !Arm[B] && !Arm[C])
                Torso.Faces.push_back({Vertices[A],Vertices[B],Vertices[C]});
        }
        Check(!Torso.Faces.empty(),"torso geometry");
        Torso.Split(0,Torso.Faces.size());
    }
    const auto Distal=[&](int I)
    {
        const int J=Joint(Body.Rest[I]);
        return Arm[I] && ((J!=5 && J!=9) || Body.Rest[I].P.Y<=1.14f);
    };
    for (size_t I=0;I<Body.Index.size();I+=3)
    {
        const int A=Body.Index[I],B=Body.Index[I+1],C=Body.Index[I+2];
        if (!Arm[A] && !Arm[B] && !Arm[C]) continue;
        if (Sleeves && (Distal(A) || Distal(B) || Distal(C)))
            Torso.Test({Vertices[A],Vertices[B],Vertices[C]},"sleeve crosses torso");
        Panels.Test({Vertices[A],Vertices[B],Vertices[C]},"arm crosses cabin");
        Device.Test({Local[A],Local[B],Local[C]},"arm crosses phone");
    }
    std::printf("%d,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f\n",int(Utug),F.Close && !Sleeves ? Time:Raise,F.Yaw,F.Pitch,
        MinPhone-MaxFace,MinHand-MaxFace,std::sqrt(MinLens),10*std::sqrt(Grip[0]),10*std::sqrt(Grip[1]),
        MinElbow,MaxElbow,MaxWrist);
    Check(MinPhone-MaxFace>15 && MinHand-MaxFace>5 && MinLens>1,"face or lens clearance");
    Check(Grip[0]<.01f && Grip[1]<.01f,"missing grip");
    return MaxWrist;
}
}

#ifndef POSADKA_CONTACT_LIBRARY
int main(int argc,char** argv)
try
{
    const bool Insert=argc==5 && std::string(argv[4])=="--insert";
    const bool Close=Insert || (argc==5 && std::string(argv[4])=="--close");
    if (!Close && argc!=4) return 2;
    const auto Panels=Cabin(argv[3]),Device=Handset();
    const auto Clips=Read(fs::path(argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    Check(Gait.Load(Clips.data(),Clips.size()),"hero.gait");
    std::printf("utug,%s,yaw_deg,pitch_deg,phone_face_x_cm,hand_face_x_cm,lens_vertex_cm,left_box_mm,right_box_mm,"
              "elbow_min_deg,elbow_max_deg,wrist_max_deg\n",Close ? "seconds":"raise");
    for (bool Utug:{false,true})
    {
        const auto Bytes=Read(fs::path(argv[Utug?2:1])/"runtime"/(Utug?"utug.rig":"hero.rig"));
        PosadkaRig::Model Hero;
        Check(Hero.Load(Bytes.data(),Bytes.size()) && PosadkaUtug::IsWitness(Hero)==Utug,"passenger");
        if (!Utug) Check(PosadkaPortrait::Fit(Hero) && PosadkaScalp::Fit(Hero),"portrait");
        if (Close)
        {
            // Полный цикл дыхания каждого актёра и кадр из PassengerFrame (0.85 с).
            // В режиме --insert каждый отсчёт плана до склейки, 120 Гц.
            for (int Step=0;Step<(Insert ? 228:71);++Step)
            {
                const float Time=Step/(Insert ? 120.f:20.f);
                const auto F=PosadkaPassenger::ShowPrint(Utug,Time);
                Check(F.Close,"missing phone insert");
                Measure(Hero,Gait,Panels,Device,Utug,F,Time,0);
            }
            continue;
        }
        for (int Step=0;Step<=10;++Step)
            for (float Yaw:{-18.f,-8.f,0.f,8.f,18.f})
                for (float Pitch:{-6.f,-1.f,8.f})
                {
                    const float Raise=Step*.1f,Time=Raise*3.5f;
                    Measure(Hero,Gait,Panels,Device,Utug,PosadkaPassenger::At(Utug,Raise,Yaw,Pitch,Time),Time,Raise);
                }
    }
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"PassengerClearance: %s\n",E.what());
    return 1;
}
#endif
