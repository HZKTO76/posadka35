// Из unreal/ после Prepare. Загружаем обе игровые сетки и hero.gait.
// c++ -std=c++20 -O2 Tests/DuoPose.cpp -o Saved/duo
// Saved/duo Content/PosadkaData Saved/Duo [папка PosadkaData для Утюга]
#include "../Source/Posadka35/PosadkaDuoPose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaRig;
using PosadkaDuoPose::State;
using Library=PosadkaGait::Library;
using Bones=std::array<float,27*12>;
constexpr float Deg=57.295779513f;
constexpr float Facing=23.f/Deg, Gap=98.f;

template<class T> void Load(T& Item,const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    if (!Item.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

Transform Read(const Bones& M,int Joint)
{
    Transform Result;
    std::memcpy(Result.M,M.data()+12*Joint,sizeof(Result.M));
    return Result;
}

float Yaw(const Transform& R) { return std::atan2(-R.M[2],R.M[10])*Deg; }

struct Pose
{
    Bones M{};
    float Lid;
    Pose(const Library& G,const Model& Rig,const State* Motion,bool Utug,float Time,float Move=0,
         float Steer=2,float Air=0)
    {
        const auto Layer=Motion ? Motion->Frame(Time,Utug,Steer!=2) : PosadkaDuoPose::Layer{};
        Lid=Motion ? Layer.Closed : Blink(Time);
        if (Motion) Layer.Gaze(Rig,M.data(),Steer);
        else Rig.Gaze(M.data(),Time,Steer,true);
        G.Sample(Time,Time*1.3f,Move,.5f,Air,0,Steer,M.data(),Motion ? &Layer.Posture : nullptr);
        const auto Head=Read(M,4);
        // Компонент Head в UPosadkaHero несёт локальные матрицы глаз.
        // В WALK записываем уже собранное положение в пространстве героя.
        for (int J=0;J<2;++J)
        {
            const auto Eye=Read(M,25+J);
            const Vec C=Rig.Centers[J];
            assert((Eye.Point(C)+C*(-1)).Size2()<1.e-12f);
            for (int I=0;I<4;++I)
            {
                const Vec V{Eye.M[I],Eye.M[4+I],Eye.M[8+I]};
                const auto R=I<3 ? Head.Rotate(V) : Head.Point(V);
                auto* Out=M.data()+12*(25+J)+I;
                Out[0]=R.X; Out[4]=R.Y; Out[8]=R.Z;
            }
            assert((Head.Point(C)+Read(M,25+J).Point(C)*(-1)).Size2()<1.e-12f);
        }
        for (float V:M) assert(std::isfinite(V));
        for (int J:{2,3,4,5,9,25,26})
        {
            const auto R=Read(M,J);
            const Vec X=R.Rotate({1,0,0}),Y=R.Rotate({0,1,0}),Z=R.Rotate({0,0,1});
            assert(std::abs(X.Size2()-1)<1.e-5f && std::abs(Y.Size2()-1)<1.e-5f &&
                   std::abs(Z.Size2()-1)<1.e-5f && std::abs(X.Dot(Y))<1.e-5f &&
                   std::abs(PosadkaPortrait::Cross(X,Y).Dot(Z)-1)<1.e-5f);
        }
    }

    float Save(const fs::path& Path,const Model& Rig,bool Utug) const
    {
        const float C=std::cos(Facing),S=(Utug ? 1 : -1)*std::sin(Facing);
        const auto Rotate=[=](Vec V){return Vec{C*V.X-S*V.Y,S*V.X+C*V.Y,V.Z};};
        std::ofstream Out(Path,std::ios::binary);
        Out.write("WALK",4);
        float Side=0;
        for (const auto& Part:Rig.Parts)
        {
            Skin(Part,M.data(),Lid,[&](size_t,Vec P,Vec N,Vec T)
            {
                assert(P.Valid(220) && std::abs(N.Size2()-1)<.0001f && std::abs(N.Dot(T))<.001f);
                P=Rotate(P);
                N=Rotate(N);
                Side=std::max(Side,(Utug ? 1 : -1)*P.Y);
                P.Y+=(Utug ? -.5f : .5f)*Gap;
                Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
                Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
            });
        }
        Out.close();
        assert(Out);
        return Side;
    }
};

void CheckBounds(const Library& G,const Model& Rig,bool Utug)
{
    State S;
    for (const Vec V:{Vec{},Vec{-130,0,0},Vec{-200,120,0},Vec{0,615,0},Vec{185,0,200},
                     Vec{80,std::numeric_limits<float>::quiet_NaN(),0}})
    {
        S.Advance(.1f,Utug,V.X,V.Y,V.Z);
        const auto L=S.Frame(0,Utug,false);
        assert(L.Posture.Focus==0 && L.Posture.Turn==0 && L.EyeYaw==0);
    }
    for (int I=0;I<120;++I) S.Advance(1.f/60,Utug,0,260,24);
    const auto L=S.Frame(2,Utug,false);
    assert(L.Posture.Focus>.999f && L.Posture.Turn>.8f && L.EyePitch>0);
    for (float Steer:{-1.f,0.f,1.f})
    {
        const Pose A(G,Rig,nullptr,Utug,2.89f,0,Steer);
        const Pose B(G,Rig,&S,Utug,2.89f,0,Steer);
        assert(A.M==B.M && A.Lid==B.Lid);
    }
    for (float Move:{0.f,.25f,1.f})
    {
        const Pose A(G,Rig,nullptr,Utug,.22f,Move),B(G,Rig,&S,Utug,.22f,Move);
        for (int J=13;J<=20;++J) assert(!std::memcmp(&A.M[J*12],&B.M[J*12],12*sizeof(float)));
        const Pose Flight(G,Rig,&S,Utug,.22f,Move,2,1),Old(G,Rig,nullptr,Utug,.22f,Move,2,1);
        assert(!std::memcmp(Flight.M.data(),Old.M.data(),25*12*sizeof(float)));
    }
    // Смена роли на первом шаге. Быстрый переход в ходьбу не бросает
    // голову в нейтраль за один кадр и не меняет фазу контакта подошв.
    for (int Hz:{30,60,120})
    {
        State Handover=S;
        float Previous=Yaw(Read(Pose(G,Rig,&S,Utug,2).M,4));
        float PeakSpeed=0;
        for (int I=1;I<=2*Hz;++I)
        {
            Handover.Advance(1.f/Hz,Utug,0,0,0);
            const float Time=2.f+float(I)/Hz,Move=std::min(1.f,9.f*I/Hz);
            const Pose Next(G,Rig,&Handover,Utug,Time,Move);
            const Pose Base(G,Rig,nullptr,Utug,Time,Move);
            const float Angle=Yaw(Read(Next.M,4));
            PeakSpeed=std::max(PeakSpeed,std::abs(Angle-Previous)*Hz);
            Previous=Angle;
            for (int B=13;B<=20;++B)
                assert(!std::memcmp(&Next.M[12*B],&Base.M[12*B],12*sizeof(float)));
        }
        std::cout<<(Utug ? "Utug " : "Tsarev ")<<Hz<<" Hz, first step peak deg/s "<<PeakSpeed<<'\n';
        assert(PeakSpeed<360);
    }
    float Last=Yaw(Read(Pose(G,Rig,&S,Utug,2).M,4));
    for (int I=1;I<=420;++I)
    {
        S.Advance(1.f/120,Utug,0,I<120 ? -260.f : 0,0);
        const auto Now=Yaw(Read(Pose(G,Rig,&S,Utug,2+I/120.f).M,4));
        assert(std::abs(Now)<64 && std::abs(Now-Last)*120<360);
        Last=Now;
    }
    assert(S.Frame(5.5f,Utug,false).Posture.Focus<.0001f);
}

// Бок о бок на расстоянии двух радиусов PosadkaWalk::Radius.
// Проверяем проекции настоящих сеток на ось между центрами, а не кости.
void CheckClearance(const Library& G,const Model (&Cast)[2])
{
    for (bool After:{false,true})
    {
        float GapCm=66;
        for (int Side:{-1,1})
        {
            State S[2];
            for (int I=0;I<120;++I)
            {
                float Space=66;
                for (int J=0;J<2;++J)
                {
                    const float Sign=float(J ? Side : -Side);
                    const float Target=(J==int(I<60)) ? 66.f*Sign : 0;
                    S[J].Advance(1.f/30,J!=0,0,Target,0);
                    const Pose P(G,Cast[J],After ? &S[J] : nullptr,J!=0,float(I+1)/30);
                    float Edge=0;
                    for (int L=0;L<Glasses;++L)
                        Skin(Cast[J].Parts[L],P.M.data(),P.Lid,[&](size_t,Vec Point,Vec,Vec)
                        {
                            Edge=std::max(Edge,Sign*Point.Y);
                        });
                    Space-=Edge;
                }
                GapCm=std::min(GapCm,Space);
            }
        }
        std::cout<<(After ? "After" : "Before")<<" handover, capsule contact, min mesh gap "<<GapCm<<" cm\n";
        assert(GapCm>0);
    }
}

using Key=std::array<float,6>;
std::vector<Key> Run(const Library& G,const Model (&Cast)[2],int Hz,const fs::path& Out,std::ostream& Csv)
{
    State S[2];
    float Peak=0,Rate=0,Prior[2]{},Error[2]{},Clearance=Gap;
    int Common[2]{};
    std::vector<Key> Curve;
    for (int I=0;I<=16*Hz;++I)
    {
        const float Time=float(I)/Hz;
        const bool Swap=I>3*Hz && I<=7*Hz;
        const bool Photo=Hz==60 && (I==2*Hz || I==5*Hz);
        float Lids[2][2]{},Edge[2]{};
        Key K{};
        for (int J=0;J<2;++J)
        {
            const bool Utug=J==1;
            const bool Wait=I<=7*Hz && (Utug!=Swap);
            const float D=Wait ? Gap : 0.f;
            if (I) S[J].Advance(1.f/Hz,Utug,D*std::sin(Facing),(Utug ? D : -D)*std::cos(Facing),0);
            const Pose Old(G,Cast[J],nullptr,Utug,Time),Now(G,Cast[J],&S[J],Utug,Time);
            for (int B=13;B<=20;++B)
                assert(!std::memcmp(&Old.M[12*B],&Now.M[12*B],12*sizeof(float)));
            const float A=Yaw(Read(Old.M,4)),B=Yaw(Read(Now.M,4));
            const float C=Yaw(Read(Now.M,2)),E=Yaw(Read(Now.M,25));
            Peak=std::max(Peak,std::abs(B));
            if (I) Rate=std::max(Rate,std::abs(B-Prior[J])*Hz);
            Prior[J]=B;
            Lids[0][J]=Old.Lid;
            Lids[1][J]=Now.Lid;
            K[J*3]=B; K[J*3+1]=C; K[J*3+2]=E;
            Csv<<Hz<<','<<I<<','<<Time<<','<<(Utug ? "utug":"tsarev")<<','<<Wait
               <<','<<A<<','<<B<<','<<C<<','<<Yaw(Read(Old.M,25))<<','<<E<<','<<Old.Lid<<','<<Now.Lid<<'\n';
            if ((I==2*Hz || I==5*Hz) && Wait)
            {
                const float Target=(Utug ? 1.f:-1.f)*(90-Facing*Deg);
                Error[0]+=std::abs(Yaw(Read(Old.M,25))-Target)*.5f;
                Error[1]+=std::abs(E-Target)*.5f;
                assert(std::abs(E-Target)<10 && std::abs(C)>6 && std::abs(B)>48);
            }
            if (Photo)
            {
                const std::string Name=std::string(Swap ? "tsarev-":"utug-")+(Utug ? "utug.bin":"hero.bin");
                Edge[0]+=Old.Save(Out/("before-"+Name),Cast[J],Utug);
                Edge[1]+=Now.Save(Out/("after-"+Name),Cast[J],Utug);
            }
        }
        for (int J=0;J<2;++J)
        {
            if (Lids[J][0]>.5f && Lids[J][1]>.5f) ++Common[J];
            if (Photo) Clearance=std::min(Clearance,Gap-Edge[J]);
        }
        if (!(I%(Hz/30))) Curve.push_back(K);
    }
    assert(Clearance>10 && Peak<64 && Rate<360 && Common[0]>0 && Common[1]==0 && Error[1]<Error[0]);
    std::cout<<Hz<<" Hz, eye yaw error deg "<<Error[0]<<" -> "<<Error[1]
             <<", simultaneous blink frames "<<Common[0]<<" -> "<<Common[1]
             <<", peak head deg "<<Peak<<", max deg/s "<<Rate;
    if (Hz==60) std::cout<<", min photo gap cm "<<Clearance;
    std::cout<<'\n';
    return Curve;
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=3 && Argc!=4) return 2;
    const fs::path Data=Argv[1],Out=Argv[2],Witness=Argc==4 ? Argv[3] : Argv[1];
    fs::create_directories(Out);
    Model Cast[2];
    Library G;
    Load(G,Data/"runtime/hero.gait");
    Load(Cast[0],Data/"runtime/hero.rig");
    Load(Cast[1],Witness/"runtime/utug.rig");
    assert(!PosadkaUtug::IsWitness(Cast[0]) && PosadkaUtug::IsWitness(Cast[1]));
    if (!PosadkaPortrait::Fit(Cast[0]) || !PosadkaScalp::Fit(Cast[0])) return 3;
    CheckBounds(G,Cast[0],false);
    CheckBounds(G,Cast[1],true);
    CheckClearance(G,Cast);
    std::ofstream Csv(Out/"DuoPose.csv");
    Csv<<"hz,frame,time_s,actor,waiting,head_before_deg,head_after_deg,chest_deg,eye_before_deg,eye_after_deg,blink_before,blink_after\n";
    std::vector<Key> Base;
    for (int Hz:{30,60,120})
    {
        const auto Curve=Run(G,Cast,Hz,Out,Csv);
        if (Base.empty()) Base=Curve;
        assert(Curve.size()==Base.size());
        float Max=0;
        for (size_t I=0;I<Base.size();++I)
            for (size_t J=0;J<Base[I].size();++J) Max=std::max(Max,std::abs(Curve[I][J]-Base[I][J]));
        std::cout<<"max delta to 30 Hz at common times "<<Max<<" deg\n";
        assert(Max<.01f);
    }
    Csv.close();
    return Csv ? 0:1;
}
