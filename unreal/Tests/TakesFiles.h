// Файловый адаптер для проверки игровых загрузчиков речи без UE.
// Задать Content до первого вызова. В счётчиках ключи без каталога и .pcm.
#pragma once
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <iterator>
namespace fs=std::filesystem;
static fs::path Content;
static std::map<std::string,int> Requests,Reads,Played;
using FString=fs::path;
#define TEXT(S) S
#define UTF8_TO_TCHAR(S) S
inline const char* operator*(const FString& P){return P.c_str();}
inline FString operator+(const FString& P,const char* S){return P.string()+S;}
namespace FPaths {FString ProjectContentDir(){return Content;}}
struct IFileManager
{
    static IFileManager Get(){return {};}
    int64_t FileSize(const char* Name) const
    {
        const fs::path P(Name);
        ++Requests[P.stem().string()];
        return fs::is_regular_file(P) ? int64_t(fs::file_size(P)):-1;
    }
};
template<class T> struct TArray:std::vector<T>
{
    int Num() const {return int(this->size());}
    const T* GetData() const {return this->data();}
};
namespace FFileHelper
{
bool LoadFileToArray(TArray<uint8_t>& Data,const char* Name)
{
    std::ifstream In(Name,std::ios::binary);
    if (!In) return false;
    ++Reads[fs::path(Name).stem().string()];
    Data.assign(std::istreambuf_iterator<char>(In),{});
    return !In.bad();
}
}
