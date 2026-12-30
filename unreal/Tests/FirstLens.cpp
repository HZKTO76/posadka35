// c++ -std=c++20 -O3 -Wall -Wextra -Werror Tests/FirstLens.cpp -o lens
// ./lens DATA UTUG WARDROBE [frames.csv] > lens.csv
// Пиксели в активном окне 2,39:1 при 1920x1080. Граница видимости
// глаза — луч к переднему полюсу роговицы, без собственной мимики и век.
// Для REC проверяем 25 лучей к поверхности клавиши, включая её центр.
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaFirstDeck.h"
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
using PosadkaFirst::Cross;
using PoseBones=std::array<float,27*12>;
namespace fs=std::filesystem;
constexpr float W=1920.f,H=W/2.39f;
constexpr float Ignore=1.e6f;

std::vector<uint8_t> Read(const fs::path& File)
{
    std::ifstream F(File,std::ios::binary);
    if (!F) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(F),{}};
}
template<class T>
void Load(T& Out,const fs::path& File)
{
    const auto Data=Read(File);
    if (!Out.Load(Data.data(),Data.size())) throw std::runtime_error(File.string());
}

Vec AsVec(PosadkaFirst::Point P) {return {float(P.X),float(P.Y),float(P.Z)};}
Vec operator-(Vec A,Vec B) {return A+B*(-1.f);}
struct Screen
{
    Vec Eye,Forward,Right,Up;
    float F;
    explicit Screen(PosadkaFirst::Shot S)
    {
        Eye=AsVec(S.Eye);
        Forward=(AsVec(S.Target)-Eye).Unit();
        Right=Cross({0,0,1},Forward).Unit();
        Up=Cross(Forward,Right);
        F=float(W*.5/std::tan(S.Fov*std::numbers::pi/360.));
    }
    // Z = осевая глубина. X/Y относительно центра экрана.
    Vec Map(Vec P) const
    {
        const Vec D=P-Eye;
        const float Z=D.Dot(Forward);
        const float K=F/std::max(.0001f,Z);
        return {K*D.Dot(Right),-K*D.Dot(Up),Z};
    }
    static float Margin(Vec P)
    {
        return P.Z<=0.f ? -Ignore:std::min(W*.5f-std::abs(P.X),H*.5f-std::abs(P.Y));
    }
};

struct Actor
{
    Model Rig;
    PosadkaFace::Patch Cheeks;
    Section Local;
    Vec Cornea[2]{};
    std::size_t UpperLip=0;
    bool Friend=false;
    float C=0,S=0;
    Vec Root{};
    void Open(bool Other,const fs::path& Data,const fs::path& Wear)
    {
        Friend=Other;
        const auto Stage=PosadkaFirst::Stage(Other);
        C=std::cos(Stage.Yaw*.01745329252f); S=std::sin(Stage.Yaw*.01745329252f);
        Root={Stage.X,Stage.Y,Stage.Z};
        const std::string Tag=Other ? "utug":"hero";
        Load(Rig,Data/"runtime"/(Tag+".rig"));
        if (Other!=PosadkaUtug::IsWitness(Rig) ||
            (!Other && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))))
            throw std::runtime_error("Unexpected head");
        Local=Rig.Parts[Face];
        Cheeks.Prepare(Local,Other);
        const int Slot=PosadkaFirst::Costume(Other);
        const auto Bytes=Read(Wear/"runtime/wardrobe"/(Tag+"_"+std::to_string(Slot)+".wear"));
        if (!PosadkaWardrobe::Read(Rig.Parts[Body],Other,Slot,Bytes.data(),Bytes.size()))
            throw std::runtime_error("Unexpected body");
        for (const auto& V:Rig.Parts[Eyes].Rest)
        {
            const int I=V.Joint[0]-25;
            if (I>=0 && I<2 && V.P.Z>Cornea[I].Z) Cornea[I]=V.P;
        }
        for (auto P:Cornea) if (P.Z<=0.) throw std::runtime_error("No cornea");
        float Best=Ignore;
        for (std::size_t J=0;J<Rig.Parts[Face].Rest.size();++J)
        {
            const float Dist=(Rig.Parts[Face].Rest[J].P-Vec{0,1.595f,.164f}).Size2();
            if (Dist<Best) {UpperLip=J; Best=Dist;}
        }
        if (Best>.0001f) throw std::runtime_error("No mouth");
    }
    Vec World(Vec V) const {return Root+Vec{C*V.X-S*V.Y,S*V.X+C*V.Y,V.Z};}
};

struct Ray
{
    Vec Aim,Pixel;
    int Owner; // 0 Царёв, 1 Утюг, 2 кнопка
    int Blocker=-1;
    bool Lip=false;
    bool Hits(Vec A,Vec B,Vec C,Vec Eye) const
    {
        const Vec E1=B-A,E2=C-A,T=Eye-A,D=Aim-Eye;
        const Vec H1=Cross(D,E2),K=Cross(T,E1);
        const float Det=E1.Dot(H1);
        if (std::abs(Det)<1.e-8f) return false;
        const float X=T.Dot(H1)/Det,Y=D.Dot(K)/Det,Z=E2.Dot(K)/Det;
        return X>=0 && Y>=0 && X+Y<=1 && Z>0.f && Z<1.f;
    }
};

struct Report
{
    float Seconds=0;
    int Cut=0,HiddenEyes=0,ArmEyes=0;
    float Eye=Ignore,Crown=Ignore,Head=Ignore,Key=Ignore;
    int Visible=0,Centre=0,HiddenLip=0;
    float Mouth=Ignore;
};

struct Probe
{
    std::vector<Vec> Position,Projected;
    std::vector<Ray> Rays;
    void Surface(const Screen& Lens,const Section& Piece,int LayerId,int Who)
    {
        // Отсечение по экранным прямоугольникам. Если ближняя грань
        // пересекает плоскость камеры, сразу проверяем треугольник в 3D.
        float LoX=Ignore,LoY=Ignore,HiX=-Ignore,HiY=-Ignore,Far=0;
        for (const auto& R:Rays) if (R.Blocker<0 && (LayerId==Body || Who!=R.Owner))
        {
            LoX=std::min(LoX,R.Pixel.X); LoY=std::min(LoY,R.Pixel.Y);
            HiX=std::max(HiX,R.Pixel.X); HiY=std::max(HiY,R.Pixel.Y);
            Far=std::max(Far,R.Pixel.Z);
        }
        if (Far==0) return;
        const auto& Index=Piece.Index;
        for (std::size_t I=0;I<Index.size();I+=3)
        {
            const auto A=Index[I],B=Index[I+1],C=Index[I+2];
            const auto P=Projected[A],Q=Projected[B],R=Projected[C];
            const float Near=std::min({P.Z,Q.Z,R.Z});
            if (Near>Far || std::max({P.Z,Q.Z,R.Z})<=0.f) continue;
            if (Near>0.f && (std::max({P.X,Q.X,R.X})<LoX || std::min({P.X,Q.X,R.X})>HiX ||
                              std::max({P.Y,Q.Y,R.Y})<LoY || std::min({P.Y,Q.Y,R.Y})>HiY)) continue;
            for (auto& Test:Rays)
            {
                if (Test.Blocker>=0 || (Who==Test.Owner && LayerId!=Body)) continue;
                if (!Test.Hits(Position[A],Position[B],Position[C],Lens.Eye)) continue;
                const auto Joint=Piece.Rest[A].Joint[0];
                const bool Arm=LayerId==Body && ((Joint>=5 && Joint<=12) || Joint>=21);
                Test.Blocker=Arm ? 1:0;
            }
        }
    }

    Report Sample(double T,const PosadkaGait::Library& Gait,Actor (&Actors)[2])
    {
        const auto Shot=PosadkaFirst::Camera(T);
        const Screen Lens(Shot);
        const int K=Shot.Cut;
        const bool Both=K==0 || K==7;
        const bool Focus[]={Both || K==2 || K==4 || K==5,Both || K==1};
        Report Result;
        Result.Cut=K;
        Result.Seconds=float(T);
        Rays.clear();
        PoseBones Bones[2]{};
        float Shut[2]{};
        for (int I=0;I<2;++I)
        {
            auto& A=Actors[I];
            const auto Expression=PosadkaFace::Recording(I,false,float(T));
            A.Cheeks.Apply(A.Local,Expression.Smile,Expression.Tension);
            Shut[I]=Expression.Lids(PosadkaFirst::Pose(I,float(T),Gait,A.Rig,Bones[I].data()));
            if (!Focus[I]) continue;
            const auto Head=PosadkaFirst::Get(Bones[I].data(),4);
            for (int J=0;J<2;++J)
            {
                const auto Eye=PosadkaFirst::Get(Bones[I].data(),25+J);
                const auto P=A.World(Head.Point(Eye.Point(A.Cornea[J])).UE(100));
                const auto Pixel=Lens.Map(P);
                Result.Eye=std::min(Result.Eye,Screen::Margin(Pixel));
                Rays.push_back({P,Pixel,I});
            }
            const auto& Lip=A.Rig.Parts[Face].Rest[A.UpperLip];
            auto P=Bone(Bones[I].data(),Lip).Point(A.Local.Rest[A.UpperLip].P).UE(100);
            PosadkaFirst::Mouth(I,PosadkaFirst::Speech(I,float(T)),Bones[I].data(),Lip,P);
            P=A.World(P);
            Rays.push_back({P,Lens.Map(P),I,-1,true});
        }
        if (K==0 || K==3)
        {
            const float Height=float(PosadkaStory::FirstDeck::KeyZ(T));
            for (int X=-2;X<=2;++X) for (int Y=-2;Y<=2;++Y)
            {
                const Vec P{-4.f+X*.812f,12.f+Y*.47f,Height-(X || Y ? .012f:0.f)};
                const auto Pixel=Lens.Map(P);
                Result.Key=std::min(Result.Key,Screen::Margin(Pixel));
                Rays.push_back({P,Pixel,2});
            }
        }
        for (int I=0;I<2;++I)
        {
            const Actor& A=Actors[I];
            const auto* M=Bones[I].data();
            const auto Diction=PosadkaFirst::Speech(I,float(T));
            const auto Expression=PosadkaFace::Recording(I,false,float(T));
            const auto Head=PosadkaFirst::Get(M,4);
            const auto Shift=[&](const auto& V,Vec P)
            {
                Vec Delta{};
                PosadkaFace::Brow(V,Delta,Expression.Brow,I);
                return P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
            };
            for (auto Id:{Body,Face,Hair})
            {
                const auto& Part=A.Rig.Parts[Id];
                Position.resize(Part.Rest.size()); Projected.resize(Part.Rest.size());
                const auto Record=[&](std::size_t J,Vec P)
                {
                    Position[J]=A.World(P);
                    const Vec Pixel=Projected[J]=Lens.Map(Position[J]);
                    // Низ секции Face тянется до груди. По P35H подбородок
                    // обоих актёров начинается на 154 см в позе привязки.
                    const auto Rest=Part.Rest[J].P;
                    if (Focus[I] && Id!=Body && Rest.Y>=1.54f)
                    {
                        if (Id==Face && Rest.Y>=1.58f && Rest.Y<=1.61f &&
                            std::abs(Rest.X)<.032f && Rest.Z>.143f)
                            Result.Mouth=std::min(Result.Mouth,Screen::Margin(Pixel));
                        Result.Head=std::min(Result.Head,Screen::Margin(Pixel));
                        Result.Crown=std::min(Result.Crown,H*.5f+Pixel.Y);
                    }
                };
                if (Id==Hair)
                {
                    // P35H разрешает только вес кости №4 у всех прядей.
                    for (std::size_t J=0;J<Part.Rest.size();++J)
                        Record(J,Shift(Part.Rest[J],Head.Point(Part.Rest[J].P).UE(100)));
                }
                else
                    Skin(Id==Face ? A.Local:Part,M,Shut[I],[&](std::size_t J,Vec P,Vec,Vec)
                    {
                        if (I && Id==Body) PosadkaFirst::Gather(float(T),M,Part.Rest[J],P);
                        if (Id==Face) PosadkaFirst::Mouth(I,Diction,M,Part.Rest[J],P);
                        Record(J,Id==Face ? Shift(Part.Rest[J],P):P);
                    });
                Surface(Lens,Part,Id,I);
            }
        }
        for (const auto& R:Rays)
        {
            if (R.Owner==2)
            {
                const bool Seen=R.Blocker<0 && Screen::Margin(R.Pixel)>=0;
                Result.Visible+=int(Seen);
                if (R.Aim.X==-4 && R.Aim.Y==12) Result.Centre=Seen;
            }
            else if (R.Lip) Result.HiddenLip+=int(R.Blocker>=0);
            else
            {
                Result.HiddenEyes+=int(R.Blocker>=0);
                Result.ArmEyes+=int(R.Blocker==1);
            }
        }
        return Result;
    }
};
}

int main(int argc,char** argv)
{
    if (argc<4 || argc>5) return 2;
    Actor Actors[2];
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Actors[0].Open(false,argv[1],argv[3]);
    Actors[1].Open(true,argv[2],argv[3]);
    std::ofstream Frames;
    if (argc==5)
    {
        Frames.exceptions(std::ios::failbit|std::ios::badbit);
        Frames.open(argv[4]);
        Frames<<"seconds,cut,eye_px,head_px,crown_px,rec_px,hidden_eyes,arm_eyes,visible_rec_25,centre_visible,mouth_px,hidden_mouth\n";
    }
    std::array<Report,1441> Rows;
    Probe P;
    const auto Number=[](float A){return A==Ignore ? std::string{}:std::to_string(A);};
    for (int I=0;I<=1440;++I)
    {
        const auto R=Rows[I]=P.Sample(I/120.,Gait,Actors);
        if (argc==5) Frames<<R.Seconds<<','<<R.Cut<<','<<Number(R.Eye)<<','<<Number(R.Head)<<','
            <<Number(R.Crown)<<','<<Number(R.Key)<<','<<R.HiddenEyes<<','<<R.ArmEyes<<','<<R.Visible<<','<<R.Centre<<','
            <<Number(R.Mouth)<<','<<R.HiddenLip<<'\n';
    }
    bool Pass=true;
    std::cout<<"hz,cut,frames,eye_px,head_px,crown_px,rec_px,eye_blocked_frames,arm_eye_frames,rec_min_of_25,rec_centre_occluded,head_crop_frames,mouth_px,mouth_blocked_frames\n";
    for (int Hz:{30,60,120}) for (int Cut=0;Cut<=7;++Cut)
    {
        float Eye=Ignore,Head=Ignore,Crown=Ignore,Key=Ignore;
        int Count=0,Blocked=0,Arms=0,Seen=25,Hidden=0,Cropped=0,Lips=0;
        float Mouth=Ignore;
        for (int I=0;I<=1440;I+=120/Hz)
        {
            const auto& R=Rows[I];
            if (R.Cut!=Cut) continue;
            ++Count;
            Eye=std::min(Eye,R.Eye); Head=std::min(Head,R.Head);
            Crown=std::min(Crown,R.Crown); Key=std::min(Key,R.Key);
            Blocked+=int(R.HiddenEyes>0); Arms+=int(R.ArmEyes>0);
            Cropped+=int(R.Head<0);
            Mouth=std::min(Mouth,R.Mouth); Lips+=int(R.HiddenLip>0);
            if (R.Key!=Ignore)
            {
                Seen=std::min(Seen,R.Visible);
                Hidden+=!R.Centre;
            }
        }
        std::cout<<Hz<<','<<Cut<<','<<Count<<','<<Number(Eye)<<','<<Number(Head)<<','<<Number(Crown)<<','
                 <<Number(Key)<<','<<Blocked<<','<<Arms<<','<<(Key==Ignore ? -1:Seen)<<','<<Hidden<<','<<Cropped<<','
                 <<Number(Mouth)<<','<<Lips<<'\n';
        Pass&=Count>0 && Eye>0 && Key>0 && !Blocked && Seen>0 && Mouth>0 && !Lips;
        if (Cut!=3 && Cut!=6) Pass&=Eye<Ignore && Mouth<Ignore && Head>=0 && Head<Ignore;
        if (Cut==0 || Cut==3) Pass&=Key<Ignore;
    }
    return Pass ? 0:1;
}
