// Tiny UE file/command-line adapters. Save data actually goes to a fresh disk directory.
#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fcntl.h>
#ifdef _WIN32
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#else
#include <sys/file.h>
#include <unistd.h>
#endif
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>
#include "PosadkaStory.h"

namespace fs=std::filesystem;
using int32=int32_t;
using int64=int64_t;
using uint8=uint8_t;
#define TEXT(s) s

struct FString : std::string
{
    using std::string::string;
    FString(const std::string& s):std::string(s){}
    const char* operator*() const {return c_str();}
    bool IsEmpty() const {return empty();}
    FString operator/(const char* name) const {return (fs::path(c_str())/name).string();}
    friend FString operator+(const FString& path,const char* ext){return std::string(path)+ext;}
};
template<typename T> struct TArray : std::vector<T>
{
    int32 Num() const {return int32(this->size());}
    void Append(const T* data,int32 count){this->assign(data,data+count);}
    const T* GetData() const {return this->data();}
};

namespace FPaths
{
    FString Root;
    FString ProjectSavedDir(){return Root;}
    FString GetPath(const FString& path){return fs::path(*path).parent_path().string();}
}
using Options=std::set<std::string>;
namespace FCommandLine
{
    Options Flags;
    const Options& Get(){return Flags;}
}
namespace FParse
{
    bool Param(const Options& options,const char* name){return options.contains(name);}
}

constexpr int COPY_OK=0;
struct IFileManager
{
    bool FailCopy=false,FailMove=false;
    static IFileManager& Get(){static IFileManager files;return files;}
    bool MakeDirectory(const char* path,bool tree)
    {
        assert(tree);
        return fs::create_directories(path) || fs::is_directory(path);
    }
    int64 FileSize(const char* path)
    {
        std::error_code ec;
        const auto size=fs::file_size(path,ec);
        return ec ? -1 : int64(size);
    }
    FString ConvertToAbsolutePathForExternalAppForRead(const char* path){return fs::absolute(path).string();}
    FString ConvertToAbsolutePathForExternalAppForWrite(const char* path)
    {
        // The chapter writer uses a native same-directory rename. Point its
        // source at an absent file to force a real rename failure.
        const auto File=fs::absolute(path);
        if (FailMove && File.extension()==".tmp") return (File/"missing").string();
        return File.string();
    }
    int Copy(const char* to,const char* from,bool replace)
    {
        assert(replace);
        return !FailCopy && fs::copy_file(from,to,fs::copy_options::overwrite_existing) ? COPY_OK : 1;
    }
    bool Move(const char* to,const char* from,bool replace)
    {
        assert(replace);
        if (FailMove) return false;
        fs::rename(from,to);
        return true;
    }
};
namespace FFileHelper
{
    bool LoadFileToArray(TArray<uint8>& bytes,const char* name)
    {
        std::ifstream file(name,std::ios::binary);
        if (!file) return false;
        bytes.assign(std::istreambuf_iterator<char>(file),{});
        return !file.bad();
    }
    bool SaveArrayToFile(const TArray<uint8>& bytes,const char* name)
    {
        std::ofstream file(name,std::ios::binary);
        file.write(reinterpret_cast<const char*>(bytes.data()),bytes.Num());
        file.close();
        return bool(file);
    }
}

struct Avatar
{
    bool Utyug=false,Missing=false;
    bool Begun=true;
    bool HasBegunPlay() const {return Begun;}
    bool SetPartner(bool other)
    {
        if (other && Missing) return false;
        Utyug=other;
        return true;
    }
    bool HasRole(bool role) const {return Utyug==role;}
};
struct APosadkaMode
{
    Avatar Model;
    struct Vehicle {Avatar* Pilot;} VehicleInstance{&Model};
    Vehicle* Car=&VehicleInstance;
    PosadkaStory::Campaign Story;
    std::array<uint8_t,8> StoryDisk{};
    bool bFreeDuo=false,bStoryPrimary=false,bStoryRehearsal=false;
    FString StoryWarning;
    bool ReadStory();
    bool SaveStory();
    bool bLeadPending=false;
    void RestoreLead();
    void RecordLead();
};
