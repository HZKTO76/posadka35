// №91. Замеры именно в плане 978. Сравниваем результат E, звук и поверхность руки.
#include "PosadkaDeskScene.h"
#include "PosadkaDelivery.h"
#include "PosadkaUtug.h"
#include "WardExport.h"
#include <iostream>
#include <iterator>
#include <limits>

namespace
{
namespace X=PosadkaDesk;
namespace fs=std::filesystem;
using namespace PosadkaRig;
using State=X::WallReply::State;

template<class T> void Load(T& ModelData,const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && ModelData.Load(Bytes.data(),Bytes.size()));
}

void Props(int Id)
{
    assert(Id==X::OakDesk || Id==X::Heat);
    const auto M=X::Part(Id);
    const uint32_t Header[]{0x4d353350,1,1,1,uint32_t(M.Vertices.size()),uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    std::cout.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    std::cout.write(reinterpret_cast<const char*>(M.Vertices.data()),Header[4]*36);
    std::cout.write(reinterpret_cast<const char*>(M.Indices.data()),Header[5]*4);
}

X::Take Ready(int Hz)
{
    X::Take V;
    V.Rhythm=true;
    V.Cut(X::Phase::Choice);
    V.Advance(1./Hz,0,true);
    assert(V.SoundCue==1);
    for (int I=1;I<2*Hz;++I) V.Advance(1./Hz,0,false);
    assert(V.Reply.Now==State::Ready && X::Camera(V).Cut==978);
    return V;
}

// Проверяем луч к рабочему кончику пальца. Последние 3 см принадлежат
// самому пальцу. На 16:9 учитываем узкую полосу игрового кадра 2,39:1.
Vec Cm(X::Point P){return {float(P.X),float(P.Y),float(P.Z)};}
Vec Cross(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}
void Sight(const X::Take& V,const Model& Rig,const float* B)
{
    const auto Lens=X::Camera(V);
    const Vec O=Cm(Lens.Eye),Ray=Cm(X::UtugFinger(V,false))+O*(-1);
    const Vec Axis=(Cm(Lens.Target)+O*(-1)).Unit(),Side=Cross(Axis,{0,0,1}).Unit();
    const double Width=Ray.Dot(Axis)*std::tan(.5*Lens.Fov*X::Rad);
    const bool Framed=std::abs(Ray.Dot(Side))<.9*Width && std::abs(Ray.Dot(Cross(Side,Axis)))<.9*Width/2.39;
    const auto Blocked=[&](Vec A,Vec C,Vec D)
    {
        const Vec U=C+A*(-1),W=D+A*(-1),P=Cross(Ray,W),R=O+A*(-1);
        const float Den=U.Dot(P);
        if (std::abs(Den)<1.e-6f) return false;
        const float S=R.Dot(P)/Den;
        if (S<0 || S>1) return false;
        const Vec Q=Cross(R,U);
        const float T=Ray.Dot(Q)/Den,L=W.Dot(Q)/Den;
        return T>=0 && S+T<=1 && L>0 && L<1.-3./std::sqrt(Ray.Size2());
    };
    const auto& Coat=Rig.Parts[Body];
    std::vector<Vec> P;
    for (const auto& U:Coat.Rest) P.push_back(Bone(B,U).Point(U.P).UE(100));
    bool Hidden=false;
    for (size_t J=0;J<Coat.Index.size();J+=3)
        if (Blocked(P[Coat.Index[J]],P[Coat.Index[J+1]],P[Coat.Index[J+2]])) {Hidden=true;break;}
#ifdef P35_PRE_STRIKE
    assert(Framed && Hidden);
#else
    assert(Framed && !Hidden);
    // На широком экране берём худшую высоту панели ответа вместе
    // с предупреждением о записи. Lens принудительно держит 2,39:1.
    const double Down=-Ray.Dot(Cross(Side,Axis))*.5/Width;
    for (auto View:std::array<std::pair<int,int>,5>{{{1024,576},{1280,720},{1920,1080},{2560,1440},{3840,1080}}})
    {
        const auto [W,H]=View;
        const double Scale=std::min(W/1280.,H/720.);
        const double Y=.5*H+Down*std::min(double(W),H*2.39);
        assert(Y<(H-(Lens.Cut==978 ? 218.:186.)*Scale)-8.*Scale);
    }
    // Неподвижные предметы кабинета, в том числе лампа вблизи камеры.
    static const auto Decor=[]
    {
        std::vector<Vec> Points;
        for (int I=0;I<=X::Door;++I)
        {
            if (I==X::Cell) continue;
            const auto M=X::Part(I);
            for (auto K:M.Indices)
            {
                const auto& A=M.Vertices[K].Position;
                Points.push_back({A[0],A[1],A[2]});
            }
        }
        return Points;
    }();
    for (size_t J=0;J<Decor.size();J+=3)
        assert(!Blocked(Decor[J],Decor[J+1],Decor[J+2]));
#endif
}
void Views(const PosadkaGait::Library& G,const Model& Rig)
{
    for (int Cut:{978,983})
    {
        auto V=Ready(30);
        if (Cut==983) V.Advance(1./30,1,false);
        for (int I=0;I<21;++I)
        {
            if (Cut==978 || I) V.Advance(1./30,0,Cut==978 && (I==0 || I==11));
            assert(X::Camera(V).Cut==Cut);
            float B[27*12]{};
            X::Pose(V,true,G,Rig,B);
            Sight(V,Rig,B);
        }
    }
}
#ifndef P35_PRE_STRIKE
void Interruptions(int Hz)
{
    const double Dt=1./Hz;
    auto A=Ready(Hz);
    A.Advance(Dt,0,true);
    for (double D:{-1.,0.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
    {
        A.Advance(D,1,false);
        assert(!A.PendingPick && !A.ImpactCue && A.SinceStrike==-X::Take::Downswing);
    }
    A.Advance(.8,0,false);
    assert(A.ImpactCue==2 && X::Knock(A,true)==1.);
    A.Advance(Dt,0,true);
    assert(A.LateMiss);
    A.Advance(Dt,0,true);
    assert(A.ImpactCue==1 && !A.Strike && !A.LateMiss);
    for (int I=0;I<Hz;++I) {A.Advance(Dt,0,false);assert(!A.ImpactCue);}
    // Выбор в любом месте замаха или двойного удара. Не теряем первое
    // решение, даже если на следующем кадре нажать другую цифру.
    for (int Second:{-1,1,Hz/3}) for (int Pick:{1,2,3,0})
    for (int Delay=1;Delay<=Hz/5;++Delay)
    {
        if (!Pick && Second<0) continue;
        auto V=Ready(Hz);
        V.CopyHeld=true;
        int Hits=0;
        for (int I=0;I<2*Hz;++I)
        {
            const int D=I-std::max(0,Second)-Delay;
            V.Advance(Dt,D==0 ? Pick:D==1 ? 2:0,I==0 || I==Second,false,!Pick && D==0);
            if (V.ImpactCue)
            {
                assert(X::Knock(V,true)==1.);
                assert(V.ImpactCue==(!Hits ? 2:Second==1 ? 4:3));
                ++Hits;
            }
            if (V.Now!=X::Phase::Choice) break;
        }
        assert(Hits==(Second<0 ? 1:2) && !V.Strike && !V.PendingPick && !V.PendingCopy);
        assert(V.Now==(Pick ? X::Phase::Answer:X::Phase::Copy) && V.Pick==Pick);
        assert(V.Matched==(Second>1 && Pick<=1));
    }
}
#endif

// Меряем смещение всех вершин кистей в момент смены плана.
void Switch(const PosadkaGait::Library& G,const Model& Rig,int Hz)
{
    const double Dt=1./Hz;
    auto Start=Ready(Hz);
    Start.CopyHeld=true;
    Start.Advance(Dt,0,true);
    for (int I=1;I<Hz/3;++I) Start.Advance(Dt,0,false);
    Start.Advance(Dt,0,true);
    for (int I=0;I<3*Hz/5;++I) Start.Advance(Dt,0,false);
    assert(Start.Matched);
    const auto Measure=[&](const X::Take& A,const X::Take& Z,const char* Event)
    {
        float Pre[27*12]{},Post[27*12]{};
        X::Pose(A,true,G,Rig,Pre);
        X::Pose(Z,true,G,Rig,Post);
        float Peak[2]{};
        for (const auto& U:Rig.Parts[Body].Rest)
        {
            const int K=U.Joint[std::max_element(U.Weight,U.Weight+4)-U.Weight];
            const bool Left=K==7 || K==8 || K==21 || K==23;
            if (!Left && K!=11 && K!=12 && K!=22 && K!=24) continue;
            const auto D=Bone(Pre,U).Point(U.P)+Bone(Post,U).Point(U.P)*(-1);
            Peak[Left]=std::max(Peak[Left],100.f*std::sqrt(D.Size2()));
        }
        std::printf("%d,%s,%.5f,%.5f\n",Hz,Event,Peak[0],Peak[1]);
#ifndef P35_PRE_STRIKE
        assert(Peak[0]<1. && Peak[1]<1.);
#endif
    };
    X::Take Idle;
    Idle.Rhythm=Idle.CopyHeld=true;
    Idle.Cut(X::Phase::Choice);
    Idle.Clock=20.;
    auto Direct=Idle;
    Direct.Advance(Dt,1,false);
    Measure(Idle,Direct,"direct");
    for (int Part:{0,1,2})
    {
        auto Paper=Idle;
        Paper.Cut(X::Phase::Paper);
        Paper.Turn=std::min(.5*Part,1.-Dt);
        auto Back=Paper;
        Back.Advance(Dt,0,false,true);
        Measure(Paper,Back,Part==0 ? "tab_start":Part==1 ? "tab_half":"tab_end");
#ifndef P35_PRE_STRIKE
        assert(X::PaperAngle(Back)==X::PaperAngle(Paper));
        for (int I=0;I<Hz;++I)
        {
            const double Prior=X::PaperAngle(Back);
            Back.Advance(Dt,0,false);
            assert(X::PaperAngle(Back)<=Prior);
        }
        assert(!X::PaperAngle(Back) && !X::LeafContact(Back));
#endif
    }
    for (int Pick:{1,2,3,0})
    {
        auto V=Start;
        V.Advance(Dt,Pick,false,false,!Pick);
        assert(V.Now==(Pick ? X::Phase::Answer:X::Phase::Copy));
        Measure(Start,V,Pick==1 ? "ally":Pick==2 ? "terms":Pick==3 ? "evidence":"play");
        if (Pick) continue;
        for (int I=0;I<9*Hz;++I)
        {
            const auto Before=V;
            if (I==Hz/2 || I==7*Hz)
            {
                auto Skip=V;
                Skip.Advance(Dt,0,false,false,true);
                Measure(Before,Skip,I==Hz/2 ? "cancel_early":"cancel_late");
            }
            V.Advance(Dt,0,false);
            if (I==9*Hz-1) Measure(Before,V,"end");
        }
        assert(V.Now==X::Phase::Choice && V.Matched);
    }
}

void Run(const PosadkaGait::Library& G,const Model& Rig,int Hz,int Second,bool Mesh)
{
    auto V=Ready(Hz);
    std::array<float,27*12> B{},Previous{};
    std::vector<const Vertex*> Right;
    for (const auto& U:Rig.Parts[Body].Rest)
    {
        const int K=U.Joint[std::max_element(U.Weight,U.Weight+4)-U.Weight];
        if (K==11 || K==12 || K==22 || K==24) Right.push_back(&U);
    }
    assert(!Right.empty());
    const int End=Mesh ? 12:Hz;
    int Hits=0;
    for (int I=-1;I<=End;++I)
    {
        if (I>=0) V.Advance(1./Hz,0,I==0 || I==Second);
        assert(X::Camera(V).Cut==978 && X::ActorVisible(V,true));
        const float Blink=X::Pose(V,true,G,Rig,B.data());
        if (Mesh)
        {
            if (I<0) continue;
            const auto C=X::Face(V,true);
            WardStream(std::cout,Rig,B,C,C.Lids(Blink),true,false);
            continue;
        }
        if (I>=0)
        {
            double Gap=200.,Max=0.;
            for (const auto* U:Right)
            {
                const auto A=Bone(B.data(),*U).Point(U->P).UE(100);
                const auto Z=Bone(Previous.data(),*U).Point(U->P).UE(100);
                assert(A.Valid(220.f));
                Max=std::max(Max,std::sqrt(double((A+Z*(-1)).Size2())));
                if (A.Y>=40.f && A.Y<=133.f)
                    Gap=std::min(Gap,std::hypot(A.X-X::Pipe.X,A.Z-X::Pipe.Z+3.5)-3.5);
            }
#ifdef P35_PRE_STRIKE
            const int Sound=V.SoundCue;
#else
            const int Sound=V.ImpactCue;
#endif
            assert(Gap>=0. && Gap<15.);
            if (Sound)
            {
                assert(Gap<.06);
                ++Hits;
            }
            std::printf("%d,%d,%d,%d,%d,%d,%d,%.5f,%.5f,%.5f\n",Hz,Second,I,int(V.Reply.Now),
                int(V.Matched),V.SoundCue,Sound,Gap,Max,X::Knock(V,true));
        }
        Previous=B;
    }
    if (Mesh) return;
    assert(Hits==(Second<0 ? 1:2));
    assert(V.Matched==(Second>=0 && Second>=.28*Hz && Second<.46*Hz));
}
}

int main(int argc,char** argv)
{
    if (argc==4 && std::string_view(argv[3])=="--camera")
    {
        const auto L=X::Camera(Ready(30));
        std::printf("%.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",
            L.Eye.X,L.Eye.Y,L.Eye.Z,L.Target.X,L.Target.Y,L.Target.Z,L.Fov);
        return 0;
    }
    if (argc==5 && std::string_view(argv[3])=="--piece") {Props(std::stoi(argv[4]));return 0;}
    const bool Mesh=argc==4 && std::string_view(argv[3])=="--mesh";
    const bool Cuts=argc==4 && std::string_view(argv[3])=="--switch";
    if (argc!=3 && !Mesh && !Cuts) return 2;
    Model Rig;
    PosadkaGait::Library G;
    Load(G,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig,fs::path(argv[2])/"runtime/utug.rig");
    assert(PosadkaUtug::IsWitness(Rig) && PosadkaOral::Fit(Rig,true));
    if (Mesh) {Run(G,Rig,30,-1,true);return 0;}
    if (Cuts)
    {
        std::puts("hz,transition,right_cm,left_cm");
        for (int Hz:{30,60,120}) Switch(G,Rig,Hz);
        return 0;
    }
    Views(G,Rig);
    std::puts("hz,second,tick,state,matched,key_cue,contact_cue,gap_cm,hand_step_cm,knock");
    for (int Hz:{30,60,120})
    {
#ifndef P35_PRE_STRIKE
        Interruptions(Hz);
#endif
        const int Open=int(std::ceil(.28*Hz)),End=int(std::ceil(.46*Hz));
        for (int Second:{-1,1,Hz/5,Open-1,Open,Hz/3,End-1}) Run(G,Rig,Hz,Second,false);
    }
}
