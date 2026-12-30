// Tests/StorySheets.sh extracts the complete production loader. UE containers,
// content paths and texture objects are doubles. File reads and decoding are
// real. This does not test UFS mounting, Unreal's decoder, GC or GPU residency.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <span>
#include <string>
#include <vector>

using TCHAR=char;
using int32=std::int32_t;
using int64=std::int64_t;
using uint8=std::uint8_t;
#define TEXT(S) S
#define check(X) assert(X)
#define UE_LOG(...) ((void)0)
bool IsInGameThread() {return true;}
struct FString
{
    std::string Value;
    const char* operator*() const {return Value.c_str();}
    static FString Printf(const char* Pattern,const char* Folder,int Index)
    {
        char Name[128];
        const int Result=std::snprintf(Name,sizeof Name,Pattern,Folder,Index);
        assert(Result>0 && Result<int(sizeof Name));
        return {Name};
    }
    FString operator/(const FString& Other) const {return {Value+"/"+Other.Value};}
};
namespace FPaths {FString ProjectContentDir() {return {"Content"};}}
template<class T> struct TArray:std::vector<T>
{
    int32 Num() const {return int32(this->size());}
    auto GetData() const {return this->data();}
    void Reset() {this->clear();}
    void Add(T V) {this->push_back(V);}
    template<class P> bool ContainsByPredicate(P Predicate) const
    {return std::any_of(this->begin(),this->end(),Predicate);}
};
template<class T> using TArrayView64=std::span<T>;
template<class T> struct TObjectPtr
{
    T* Object;
    TObjectPtr(T* P):Object(P) {}
    T* Get() const {return Object;}
};
struct UTexture2D
{
    int W,H;
    std::string Path;
    bool Alive=true;
    int GetSizeX() const {return W;}
    int GetSizeY() const {return H;}
};
bool IsValid(const UTexture2D* Frame) {return Frame && Frame->Alive;}
struct APosadkaMode
{
    TArray<TObjectPtr<UTexture2D>> ProjectorFrames,WaybillFrames,BulletinFrames;
    void LoadBulletinFrames();
    bool LoadProjector();
    bool LoadWaybills();
    bool LoadReceipt();
    void ReleaseProjector();
    void ReleaseWaybills();
};

enum class Fault { None,Missing,Oversize,Read,Short,Segment,Dimensions,Scan,Texture };
struct Probe
{
    Fault Fail=Fault::None;
    int FailAt=3,Stats=0,Files=0,Calls=0,Rejected=0;
    std::string Path{};
    int64 Disk=0,RGBA=0,Largest=0;
    bool Break() const {return Stats==FailAt;}
} Trial;
struct IFileManager
{
    static IFileManager Get() {return {};}
    int64 FileSize(const char* Path) const
    {
        ++Trial.Stats;
        if (Trial.Break() && Trial.Fail==Fault::Missing) return -1;
        if (Trial.Break() && Trial.Fail==Fault::Oversize) return 2*1024*1024+1;
        return int64(std::filesystem::file_size(Path));
    }
};
namespace FFileHelper
{
bool LoadFileToArray(TArray<uint8>& Bytes,const char* Path)
{
    ++Trial.Files;
    Trial.Path=Path;
    std::ifstream File(Path,std::ios::binary|std::ios::ate);
    assert(File);
    Bytes.resize(size_t(File.tellg()));
    File.seekg(0);
    File.read(reinterpret_cast<char*>(Bytes.data()),std::streamsize(Bytes.size()));
    assert(File && Bytes.size()>64);
    Trial.Disk+=Bytes.Num();
    Trial.Largest=std::max(Trial.Largest,int64(Bytes.Num()));
    if (!Trial.Break()) return true;
    switch (Trial.Fail)
    {
        case Fault::Read: return false;
        case Fault::Short: Bytes.pop_back(); break;
        case Fault::Segment: Bytes[4]=Bytes[5]=0xff; break;
        case Fault::Dimensions:
        case Fault::Scan:
        {
            // Keep SOI, SOF and EOI intact for the entropy stream failure.
            const uint8 Marker=Trial.Fail==Fault::Scan ? 0xda:0xc0;
            size_t I=2;
            while (I+18<Bytes.size() && Bytes[I+1]!=Marker)
            {
                assert(Bytes[I]==0xff);
                I+=2+256*Bytes[I+2]+Bytes[I+3];
            }
            assert(I+18<Bytes.size() && Bytes[I+1]==Marker);
            if (Marker==0xc0) Bytes[I+8]^=1; // SOF width
            else std::fill(Bytes.begin()+I,Bytes.end()-2,0);
            break;
        }
        default: break;
    }
    return true;
}
}
namespace FImageUtils
{
// Stand-ins carry metadata only. Reset must drop references, not emulate GC.
std::vector<std::unique_ptr<UTexture2D>> Objects;
UTexture2D* ImportBufferAsTexture2D(TArrayView64<const uint8> Data)
{
    ++Trial.Calls;
    std::cout<<"jpeg "<<Data.size()<<"\n";
    std::cout.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size())).flush();
    int W=0,H=0;
    int64 Payload=0;
    assert(std::cin>>W>>H>>Payload);
    if (!W) {++Trial.Rejected; return nullptr;}
    assert(Payload==int64(W)*H*4);
    Trial.RGBA+=Payload;
    if (Trial.Break() && Trial.Fail==Fault::Texture) ++W;
    Objects.push_back(std::make_unique<UTexture2D>(UTexture2D{W,H,Trial.Path}));
    return Objects.back().get();
}
}
#include "StoryLoader.inl"

enum class Set { Projector,Waybills,Receipt,Bulletin };
void Run(APosadkaMode& Mode,Set Pick)
{
    const bool Receipt=Pick==Set::Receipt,Bulletin=Pick==Set::Bulletin;
    const bool Bills=Receipt || Pick==Set::Waybills;
    auto& Frames=Bulletin ? Mode.BulletinFrames:Bills ? Mode.WaybillFrames:Mode.ProjectorFrames;
    const auto Load=[&]()
    {
        if (Bulletin)
        {
            Mode.LoadBulletinFrames();
            return !Frames.empty();
        }
        return Receipt ? Mode.LoadReceipt():Bills ? Mode.LoadWaybills():Mode.LoadProjector();
    };
    const auto Release=[&]()
    {
        if (Bulletin) Mode.BulletinFrames.Reset();
        else if (Bills) Mode.ReleaseWaybills();
        else Mode.ReleaseProjector();
    };
    const int Count=Receipt || Bulletin ? 2:Bills ? 7:8;
    const int W=Bulletin ? 512:Bills ? 1560:960,H=Bulletin ? 512:Bills ? 876:540;
    const std::string Folder=Bulletin ? "Bulletin":Bills ? "Kopirka":"Projector";
    Trial={};
    assert(Frames.Num()==(Receipt ? 7:0));
    const auto CheckPaths=[&]()
    {
        assert(Frames.Num()==Count);
        for (int I=0;I<Count;++I)
        {
            assert(Frames[I].Get()->Path=="Content/PosadkaStory/"+Folder+"/frame"+std::to_string((Receipt ? 5:0)+I)+".jpg");
        }
    };
    assert(Load() && Trial.Calls==Count);
    CheckPaths();
    assert(Trial.Stats==Count && Trial.Files==Count && Trial.RGBA==int64(W)*H*4*Count);
    const auto Clean=Trial;
    auto* First=Frames.front().Get();
    assert(Load() && Frames.front().Get()==First && Trial.Stats==Count && Trial.Calls==Count);
    Frames.back().Get()->Alive=false;
    assert(Load() && Frames.front().Get()!=First && Trial.Calls==2*Count);
    Release();
    Release();
    assert(Frames.empty());
    int Failures=0;
    for (auto F:{Fault::Missing,Fault::Oversize,Fault::Read,Fault::Short,Fault::Segment,
                 Fault::Dimensions,Fault::Scan,Fault::Texture})
    {
        const int At=std::min(Count,3); // always fail after at least one good frame
        Trial={F,At};
        assert(!Load() && Frames.empty() && Trial.Stats==At);
        assert(Trial.Files==(F==Fault::Missing || F==Fault::Oversize ? At-1:At));
        assert(Trial.Calls==(F==Fault::Scan || F==Fault::Texture ? At:At-1));
        assert(Trial.Rejected==int(F==Fault::Scan));
        if (Pick!=Set::Projector) assert(Mode.ProjectorFrames.Num()==8);
        if (!Bills) assert(Mode.WaybillFrames.Num()==(Bulletin ? 2:0));
        if (!Bulletin) assert(Mode.BulletinFrames.empty());
        ++Failures;
    }
    Trial={};
    assert(Load() && Trial.Calls==Count && Trial.Disk==Clean.Disk && Frames.Num()==Count);
    CheckPaths();
    std::cout<<(Receipt ? "Receipt":Folder)<<','<<Count<<','<<W<<','<<H<<','<<Clean.Disk<<','
             <<Clean.Largest<<','<<Clean.RGBA<<','<<Failures<<"\n";
}

int main()
{
    APosadkaMode Mode;
    std::cout<<"set,frames,width,height,jpeg_bytes,largest_file,base_rgba_bytes,rejected_cases\n";
    Run(Mode,Set::Projector);
    Run(Mode,Set::Waybills);
    Run(Mode,Set::Receipt);
    Run(Mode,Set::Bulletin);
    // The two variants share the same UPROPERTY. A failed replacement must
    // not leave a stale pair available as the seven-page archive or vice versa.
    Trial={Fault::Missing,1};
    assert(!Mode.LoadWaybills() && Mode.WaybillFrames.empty() && !Trial.Files);
    Trial={};
    assert(Mode.LoadWaybills() && Trial.Calls==7 && Mode.WaybillFrames.Num()==7);
    Trial={Fault::Missing,1};
    assert(!Mode.LoadReceipt() && Mode.WaybillFrames.empty() && !Trial.Files);
    Trial={};
    assert(Mode.LoadReceipt() && Trial.Calls==2 && Mode.WaybillFrames.Num()==2);
    Trial={};
    assert(Mode.LoadWaybills() && Trial.Calls==7 && Mode.WaybillFrames.Num()==7);
    Mode.ReleaseProjector();
    assert(Mode.ProjectorFrames.empty() && Mode.WaybillFrames.Num()==7);
    Mode.ReleaseWaybills();
    assert(Mode.WaybillFrames.empty() && Mode.BulletinFrames.Num()==2);
    Mode.LoadBulletinFrames();
    assert(Trial.Calls==7); // два кадра эфира остались в кэше
}
