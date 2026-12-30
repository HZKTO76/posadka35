// Checks the actual game-mode methods with a temporary Saved folder, real journal
// files and the real Remix clock. Camera ownership and actor spawning are mocked.
#include "ChapterFileMock.h"
#include "PosadkaChapters.h"
#include "PosadkaEncore.h"

#define UTF8_TO_TCHAR(X) (X)
namespace PosadkaLineup { constexpr int Torp=3; }
enum class EKeys {None,F6,PageDown,E,BackSpace,R,F,G,M,Tab,One,Two,Three,I,Enter};
using FKey=EKeys;
struct FVector2D
{
    double X,Y;
    static double Distance(FVector2D A,FVector2D B){return std::hypot(A.X-B.X,A.Y-B.Y);}
};
struct Vehicle
{
    bool Overturned=false;
    FVector2D At{};
    FVector2D GetActorLocation() const {return At;}
    const Vehicle& TyreState() const {return *this;}
};
bool IsValid(const Vehicle* V){return V!=nullptr;}
struct APosadkaMode
{
    PosadkaChapters::Rehearsal Chapters;
    PosadkaStory::Campaign Story;
    PosadkaStory::Encore Remix;
    struct Points
    {
        FVector2D Here{};
        bool Valid=true;
        const FVector2D* Find(const char* S) const
        {
            assert(std::string_view(S)=="гараж" || std::string_view(S)=="продукты" ||
                   std::string_view(S)=="привокзал" || std::string_view(S)=="стадион");
            return Valid ? &Here:nullptr;
        }
    } StoryPoints;
    Vehicle Auto,*Car=&Auto;
    struct Input
    {
        EKeys Key=EKeys::None;
        Vehicle* Pawn=nullptr;
        bool WasInputKeyJustPressed(EKeys K) const {return Key==K;}
        bool IsInputKeyDown(EKeys K) const {return Key==K;}
        Vehicle* GetPawn() const {return Pawn;}
    } User,*Driver=&User;
    struct Heat { int Stars=0; } Pursuit;
    bool Walker=false,Steady=true,Stage=true,Camera=true;
    int Variant=PosadkaLineup::Torp,Loads=0,Closed=0;
    std::string ChapterDisk;
    FString ChapterWarning;
    APosadkaMode(){User.Pawn=Car;}
    bool CanPassKey() const {return Steady && !Pursuit.Stars && !Remix.Open();}
    int Bell=0,Tap=0;
    void ChapterReply(bool WithBell){if (WithBell) ++Bell; else ++Tap;}
    bool StartEncore() {assert(Remix.Open());return Stage;}
    bool UpdateEncore() const {return Camera;}
    void StopEncore() {++Closed;Remix.Close();}
    void LoadStoryMaster() {++Loads;}
    void BeginChapters();
    void SaveChapters();
    bool ChapterRole() const;
    double ChapterDistance() const;
    bool TickChapters(float Dt);
    void Key(EKeys K,int Hz=60) {User.Key=K;TickChapters(1.f/Hz);User.Key=EKeys::None;}
};
#include "LiveChapterMode.inl"
using K=EKeys;
using Hero=PosadkaStory::Hero;
namespace
{
void Stage(int Hz,int Which)
{
    APosadkaMode M;
    auto& R=M.Chapters.Book;
    for (int I=0;I<12;++I) assert(R.Record(1,false));
    M.SaveChapters();
    assert(M.ChapterWarning.IsEmpty());
    M.Key(K::I);
    M.Stage=Which!=5;
    M.Key(Which==6 ? K::Two:K::Three);
    assert(M.Loads==1 && M.Remix.Open()==M.Stage);
    if (M.Stage)
    {
        APosadkaMode Reopen;
        Reopen.BeginChapters();
        assert(Reopen.Chapters.Book.Page==12 && !Reopen.Remix.Open());
        if (Which==2) M.Key(K::BackSpace);
        if (Which==3) M.Key(K::F6);
        if (Which==4) M.Camera=false;
        for (int I=0;I<18*Hz && M.Remix.Open();++I)
        {
            const bool Sample=Which==0 && I==8*Hz;
            M.Key(Sample ? K::E:K::None,Hz);
        }
    }
    assert(!M.Remix.Open() && M.Closed==1);
    const bool Aborted=Which==3 || Which==4;
    assert(R.Page==(Aborted ? 12:13) && M.Chapters.Open!=Aborted);
    assert(R.Choice[12]==(Aborted ? 0:Which==0 ? 3:Which==6 ? 2:1));
    APosadkaMode Loaded;
    Loaded.BeginChapters();
    assert(Loaded.Chapters.Book.Encode()==R.Encode());
    if (!Aborted)
    {
        auto& L=Loaded.Chapters.Book;
        while (L.Page<68) assert(L.Record(1,false));
        assert(L.OptionsNow().Count()==(Which==0 ? 3:2));
        Loaded.Key(K::I);
        Loaded.Key(K::Three);
        assert(Loaded.Bell==(Which==0 ? 1:0));
        if (Which!=0) Loaded.Key(K::One);
        assert(L.Page==69 && Loaded.Tap==(Which==0 ? 0:1));
        Loaded.Key(K::BackSpace);
        assert(L.Page==68 && Loaded.Bell+Loaded.Tap==1);
    }
}
void Disk()
{
    APosadkaMode M;
    M.BeginChapters();
    M.Key(K::I);
    M.Key(K::Three);
    assert(!M.ChapterRole() && !M.Chapters.Book.Page); // Царёв за рулём
    M.Story.Lead=Hero::Utyug;
    M.Car->At.X=4501;
    M.Key(K::Three);
    assert(!M.Chapters.Book.Page);
    M.Car->At.X=4500;
    M.Key(K::Three);
    assert(M.Chapters.Book.Extra(0) && !M.ChapterRole() && M.Tap==1);
    M.Story.Lead=Hero::Tsarev;
    M.StoryPoints.Valid=false;
    M.Key(K::Three);
    assert(M.Chapters.Book.Page==1);
    M.Key(K::Tab);
    assert(M.Chapters.Open);
    M.Key(K::M);
    assert(!M.Chapters.Open);
    M.Key(K::I);
    M.Pursuit.Stars=1;
    M.Key(K::One);
    assert(!M.Chapters.Open && M.Chapters.Book.Page==1);
    M.Pursuit.Stars=0;
    APosadkaMode Other;
    Other.BeginChapters();
    assert(Other.Chapters.Book.Extra(0));
    M.Key(K::I); M.Key(K::One);
    Other.Key(K::I); Other.Key(K::Two);
    assert(!Other.ChapterWarning.IsEmpty());
    APosadkaMode Winner;
    Winner.BeginChapters();
    assert(Winner.Chapters.Book.First(1));
    IFileManager::Get().FailMove=true;
    Winner.Key(K::I); Winner.Key(K::One);
    assert(!Winner.ChapterWarning.IsEmpty());
    IFileManager::Get().FailMove=false;
    APosadkaMode Backup;
    Backup.BeginChapters();
    assert(Backup.Chapters.Book.Page==2);
    const auto Path=ChapterFile();
    for (const auto& Bad:std::vector<std::string>{"",std::string("P35C1/1.\0xx",11),"P35C1/4.",std::string(129,'9')})
    {
        std::ofstream(Path.c_str(),std::ios::binary)<<Bad;
        APosadkaMode Recovery;
        Recovery.BeginChapters();
        assert(!Recovery.ChapterWarning.IsEmpty());
        Recovery.SaveChapters();
        std::ifstream File(Path.c_str(),std::ios::binary);
        assert((std::string{std::istreambuf_iterator<char>(File),{}}==Bad));
    }
}
}
int main(int argc,char** argv)
{
    assert(argc==2);
    const fs::path Root(argv[1]);
    FPaths::Root=(Root/"disk").string();
    Disk();
    for (int Hz:{30,60,120}) for (int Which=0;Which<7;++Which)
    {
        FPaths::Root=(Root/(std::to_string(Hz)+"-"+std::to_string(Which))).string();
        Stage(Hz,Which);
    }
    std::puts("ChapterMode mock OK: driver, map, 45 m, journal conflict, 4 corrupt files, move failure, 21 takes and returns to #68");
}
