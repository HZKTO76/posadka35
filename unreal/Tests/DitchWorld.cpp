// bash Tests/DitchWorld.sh <out> из unreal/. Без сервера, микшера и мира UE.
// Выполняем настоящие методы игрового режима с тестовым устройством вывода.
#include "PosadkaDitch.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <deque>
#include <type_traits>

using int16=std::int16_t;
using int32=std::int32_t;
using uint8=std::uint8_t;
constexpr int BytesPerBlock=2*sizeof(int16)*PosadkaDitch::Radio::Block;
constexpr float INDEFINITELY_LOOPING_DURATION=10000.f;
enum Net { NM_Standalone,NM_DedicatedServer };

struct FVector
{
    double X=0.,Y=0.,Z=0.;
    double SizeSquared() const {return X*X+Y*Y+Z*Z;}
    static double DistSquared2D(FVector A,FVector B)
    {
        return (A.X-B.X)*(A.X-B.X)+(A.Y-B.Y)*(A.Y-B.Y);
    }
};
struct FRotator { double Yaw=0.; };
namespace FMath
{
double DegreesToRadians(double D){return D*3.141592653589793/180.;}
double Abs(double D){return std::abs(D);}
}

struct Object {bool Alive=true;};
template<class T> bool IsValid(T* Item){return Item && Item->Alive;}
struct Actor:Object
{
    FVector At;
    bool Hidden=false,Hero=true,Grounded=true;
    FVector Velocity;
    double Age=0.;
    bool IsHidden() const {return Hidden;}
    FVector GetActorLocation() const {return At;}
    FVector GetVelocity() const {return Velocity;}
    bool HasHero() const {return Hero;}
    Actor* GetCharacterMovement(){return this;}
    bool IsMovingOnGround() const {return Grounded;}
    double GetGameTimeSinceCreation() const {return Age;}
};
struct Controller
{
    Actor* Pawn=nullptr;
    double Yaw=-90.;
    Actor* GetPawn() const {return Pawn;}
    void GetPlayerViewPoint(FVector& At,FRotator& Look) const
    {
        At={0.,0.,0.}; // Источник должен звучать относительно героя, не позиции камеры.
        Look.Yaw=Yaw;
    }
};

struct USoundWaveProcedural:Object
{
    int Rate=0,NumChannels=0,Queued=0,Blocks=0;
    float Duration=0.f;
    int16 L=0,R=0;
    void SetSampleRate(int Value,bool){Rate=Value;}
    int GetAvailableAudioByteCount() const {return Queued;}
    void QueueAudio(const uint8* P,int Bytes)
    {
        assert(Alive && Bytes==BytesPerBlock && Rate==48000 && NumChannels==2);
        assert(Queued<8*BytesPerBlock);
        Queued+=Bytes;
        ++Blocks;
        std::memcpy(&L,P+Bytes-4,sizeof L);
        std::memcpy(&R,P+Bytes-2,sizeof R);
    }
};
struct UAudioComponent:Object
{
    USoundWaveProcedural* Source=nullptr;
    bool bAutoActivate=true,bAutoDestroy=true,bAllowSpatialization=true;
    bool Recorded=false,Playing=false;
    void RegisterComponent(){assert(!Recorded && !bAutoActivate); Recorded=true;}
    void SetSound(USoundWaveProcedural* V){assert(Alive && !Playing); Source=V;}
    void Play()
    {
        assert(Alive && !Playing && Recorded && !bAutoDestroy && !bAllowSpatialization);
        assert(IsValid(Source) && Source->Queued==8*BytesPerBlock);
        assert(Source->Duration==INDEFINITELY_LOOPING_DURATION);
        Playing=true;
    }
    void Stop(){assert(Alive); Playing=false;}
    void DestroyComponent(){assert(Alive && !Playing && !Source); Alive=false;}
};
namespace PosadkaDitch
{
// Только тестовое значение, с ним проверяем знак и величину панорамы.
std::vector<int16> Beacon(const int*) {return std::vector<int16>(8*48000*2,1000);}
}

struct APosadkaMode
{
    PosadkaDitch::Search Ditch;
    PosadkaDitch::Radio DitchMix;
    PosadkaChapters::Rehearsal Chapters;
    struct {int Stars=0;} Pursuit;
    Actor Player,Pedestrian,Wreck;
    Actor *Car=&Player,*Walker=nullptr,*LostCar=nullptr;
    Controller Pad,*Driver=&Pad;
    std::deque<USoundWaveProcedural> Waves;
    std::deque<UAudioComponent> Components;
    UAudioComponent* DitchAudio=nullptr;
    USoundWaveProcedural* DitchWave=nullptr;
    bool bMap=false,bGarage=false,Ground=true,RightHero=true;
    int StoryMaster=0,Spawned=0,Removed=0,Lights=0;
    Net Mode=NM_Standalone;
    bool ChapterRole() const {return RightHero;}
    Net GetNetMode() const {return Mode;}
    void LoadStoryMaster(){++StoryMaster;}
    bool PlaceLostCar(double X,double Y,double Yaw,float Dt)
    {
        assert(Dt>=0.f);
        const auto S=PosadkaDitch::NearClub(Chapters.Book.First(3));
        assert(S.X==X && S.Y==Y && S.Yaw==Yaw);
        if (!IsValid(LostCar))
        {
            ++Spawned;
            Wreck={};
            LostCar=&Wreck;
            Wreck.Age=8.25;
            Wreck.Hidden=true;
        }
        if (Wreck.Hidden && Ground)
        {
            Wreck.At={100.*X,100.*Y,-27.};
            Wreck.Hidden=false;
        }
        if (!Wreck.Hidden) ++Lights;
        return !Wreck.Hidden;
    }
    void ClearLostCar()
    {
        if (IsValid(LostCar)) { ++Removed; Wreck.Alive=false; }
        LostCar=nullptr;
    }
    void StopBeacon();
    void UpdateDitchWorld(float Dt);
    explicit APosadkaMode(bool Main=true)
    {
        Pad.Pawn=Car;
        for (int Pick:{3,1,1,Main ? 1:2,1}) assert(Chapters.Book.Record(Pick,true));
    }
    void Tick(float Dt=.016f){UpdateDitchWorld(Dt);}
    void At(double M)
    {
        const auto S=PosadkaDitch::NearClub(Chapters.Book.First(3));
        Car->At={100.*(S.X+M),100.*S.Y,0.};
        Tick();
    }
    void Quiet() const
    {
        assert(!DitchWave && !DitchAudio && DitchMix.Samples.empty() && !DitchMix.Index);
        for (const auto& A:Components) assert(!A.Alive);
    }
};
template<class T> T* NewObject(APosadkaMode* Owner)
{
    if constexpr (std::is_same_v<T,UAudioComponent>) return &Owner->Components.emplace_back();
    else return &Owner->Waves.emplace_back();
}
#include "DitchWorld.inl"

static void Play(int Hz,bool Main)
{
    APosadkaMode M(Main);
    M.At(160.); M.Quiet();
    M.At(0.); M.Quiet();
    M.At(5.); M.Quiet();
    assert(!M.Spawned && M.Ditch.Ear.MoveCar && !M.Ditch.Ear.StepBack);
    M.Ground=false;
    M.At(47.); M.Quiet();
    assert(M.Spawned==1 && !M.Ditch.Ear.Ready && !M.Ditch.Ear.MoveCar);
    M.Ground=true;
    M.Tick();
    assert(M.Ditch.Ear.Ready && M.Spawned==1 && M.Pad.Pawn==M.Car);
    assert(M.DitchMix.Index==2*(12000+8*480));
    auto* Wave=M.DitchWave;
    assert(Wave && Wave->L>3*Wave->R && Wave->R>0);
    for (int I=0;I<2*Hz;++I)
    {
        Wave->Queued-=4*(48000/Hz);
        assert(Wave->Queued>=0);
        if (I==Hz) M.Pad.Yaw=90.;
        M.Tick(1.f/Hz);
        assert(M.DitchWave==Wave && M.Components.size()==1 && M.DitchAudio->Playing);
        assert(Wave->Queued>=8*BytesPerBlock && Wave->Queued<9*BytesPerBlock);
    }
    assert(Wave->R>3*Wave->L && Wave->L>0 && Wave->Blocks==208);
    const auto Last=M.Lights;
    M.At(159.); M.Quiet();
    assert(M.Lights==Last+1);
    assert(M.LostCar && !M.Removed);
    M.At(181.); M.Quiet();
    assert(!M.LostCar && M.Removed==1);
    M.At(19.);
    assert(M.Spawned==2 && M.DitchAudio->Playing && M.Ditch.Ear.Ready);
    M.Ditch.Freed=true;
    M.Tick(); M.Quiet();
    assert(M.LostCar && M.Chapters.Book.Record(1,true));
    const auto AtEnd=M.Lights;
    M.Tick(); M.Quiet();
    assert(M.Lights==AtEnd+1);
    assert(M.LostCar && !M.Ditch.Ear.Ready);
    M.At(182.); M.Quiet();
    assert(!M.LostCar && M.Removed==2);
    std::printf("%c %d Hz, two seconds, %d blocks, %d spawns, %d removals\n",
        Main ? 'A':'B',Hz,Wave->Blocks,M.Spawned,M.Removed);
}

static void Pause()
{
    APosadkaMode M;
    M.bGarage=true;
    M.At(30.); M.Quiet();
    assert(!M.Spawned);
    M.bGarage=false;
    M.Tick();
    const auto Check=[&]()
    {
        M.Tick();
        M.Quiet();
        assert(M.Spawned==1 && M.LostCar);
    };
    const auto Resume=[&]()
    {
        M.Wreck.Age=17.5;
        M.Tick();
        assert(M.DitchAudio && M.DitchAudio->Playing && M.Spawned==1);
        assert(M.DitchMix.Index==2*(72000+8*480));
    };
    for (bool* Flag:{&M.bMap,&M.bGarage,&M.Chapters.Open,&M.Ditch.Pull})
    {
        *Flag=true; Check();
        *Flag=false; Resume();
    }
    M.Pursuit.Stars=1; Check();
    M.Pursuit.Stars=0; Resume();
    M.RightHero=false; Check();
    M.RightHero=true; Resume();
    M.Mode=NM_DedicatedServer; Check();
    M.Mode=NM_Standalone; Resume();
    M.DitchWave->Alive=false; Resume();
    M.DitchAudio->Alive=false; Resume();
    M.StopBeacon(); M.StopBeacon(); M.Quiet();
}

static void Reread()
{
    APosadkaMode M;
    M.At(32.);
    auto& B=M.Chapters.Book;
    assert(M.LostCar && M.Ditch.Ear.Ready);
    M.Chapters.Open=true;
    M.Tick();
    M.Quiet();
    const auto First=M.Wreck.At;
    assert(B.Undo() && B.Undo());
    M.Tick();
    assert(M.LostCar && !M.Ditch.Ear.Ready);
    assert(B.Record(2,true) && B.Record(1,true));
    M.Tick();
    M.Quiet();
    assert(M.LostCar && M.Spawned==2 && M.Removed==1);
    assert(M.Wreck.At.Y==First.Y-5500.);
    M.Chapters.Open=false;
    M.Tick();
    assert(M.DitchAudio && M.DitchAudio->Playing && M.Ditch.Ear.Ready);
    M.StopBeacon(); M.ClearLostCar();

    // Скрытый актор ждёт загрузки дорожной плитки. Даже если он
    // успел принять координаты цели, не проявляем его поверх игрока.
    M.Ground=false;
    M.At(50.);
    assert(M.LostCar && M.LostCar->Hidden);
    const auto Site=PosadkaDitch::NearClub(false);
    M.LostCar->At={100.*Site.X,100.*Site.Y,0.};
    M.Ground=true;
    M.At(4.);
    M.Quiet();
    assert(M.LostCar && M.LostCar->Hidden && !M.Ditch.Ear.Ready);
    M.At(159.);
    assert(!M.LostCar && M.Removed==3);
}

static void Door()
{
    APosadkaMode M;
    auto& E=M.Ditch.Ear;
    const auto S=PosadkaDitch::NearClub(true);
    M.Walker=&M.Pedestrian;
    auto& P=M.Pedestrian;
    P.At={100.*(S.X+8.),100.*S.Y,60.};
    M.At(4.);
    assert(!M.LostCar && E.MoveCar && !E.StepBack);
    P.At={100.*S.DoorX(),100.*S.DoorY(),60.};
    M.At(8.);
    assert(!M.LostCar && !E.MoveCar && E.StepBack);
    P.At.X+=800.; M.Tick();
    assert(E.Ready);
    P.At.X-=800.; M.Tick();
    assert(!E.AtDoor() && !E.MoveCar && !E.StepBack);
    M.Pad.Pawn=&P; M.Tick();
    assert(E.AtDoor());
    P.Grounded=false; M.Tick(); assert(!E.AtDoor());
    P.Grounded=true; P.Hero=false; M.Tick(); assert(!E.AtDoor());
    P.Hero=true; P.Velocity.Y=10.; M.Tick(); assert(!E.AtDoor());
    P.Velocity.Y=0.; P.At.Z+=170.; M.Tick(); assert(!E.AtDoor());
    P.At.Z-=170.; M.Tick(); assert(E.AtDoor());
    M.StopBeacon(); M.Quiet();
    M.ClearLostCar();
}

static void ReloadNearSite()
{
    for (bool Main:{false,true}) for (bool Right:{false,true}) for (char Flags:{'1','2','3'})
    {
        APosadkaMode M(Main);
        auto& D=M.Ditch;
        auto& B=M.Chapters.Book;
        assert(B.Undo() && B.Record(3,true));
        PosadkaFreight::Trip F;
        PosadkaCafe::Trip Cafe;
        const auto Disk=std::string("D1/")+Flags+"/"+B.Encode();
        assert(D.Load(Disk,B,F,Cafe));
        M.RightHero=Right;
        const auto S=PosadkaDitch::NearClub(Main);
        M.Walker=&M.Pedestrian;
        M.Pad.Pawn=M.Walker;
        M.Walker->At={100.*S.X+500.,100.*S.Y,60.};
        M.At(5.);
        assert(!M.Spawned && D.Ear.MoveCar && D.Ear.StepBack);
        M.At(5.01);
        assert(!M.Spawned && !D.Ear.MoveCar && D.Ear.StepBack);
        M.Walker->At.X+=1.;
        M.Tick();
        assert(M.Spawned==1 && D.Ear.Ready && !D.Ear.MoveCar && !D.Ear.StepBack);
        M.Walker->At={100.*S.DoorX(),100.*S.DoorY(),60.};
        M.Tick();
        assert(D.Ear.AtDoor() && D.Save(B,F,Cafe)==Disk && M.Spawned==1);
        if (!Right || D.Freed) M.Quiet();
        M.StopBeacon();
        M.ClearLostCar();
    }
}

int main()
{
    for (int Hz:{30,60,120}) for (bool Main:{true,false}) Play(Hz,Main);
    Pause();
    Reread();
    ReloadNearSite();
    Door();
    std::puts("DitchWorld OK");
}
