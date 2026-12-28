// Minimal adapter for the standalone test only. No UE headers are required.
#pragma once
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>
#include <string_view>
using int32=std::int32_t;
#define TEXT(X) X
#define MoveTemp(X) std::move(X)
template<class T> struct TArray:std::vector<T>
{
    int32 Num() const { return int32(this->size()); }
    void Add(T V) { this->push_back(std::move(V)); }
};
template<class T> struct TSharedPtr:std::shared_ptr<T>
{
    using std::shared_ptr<T>::shared_ptr;
    bool IsValid() const { return !!*this; }
};
template<class T,class V> auto MakeShared(V&& X) { return std::make_shared<T>(std::forward<V>(X)); }
struct FJsonValue;
using Items=TArray<TSharedPtr<FJsonValue>>;
struct FJsonValue
{
    virtual ~FJsonValue()=default;
    virtual bool TryGetArray(const Items*&) const { return false; }
    virtual bool TryGetNumber(double&) const { return false; }
};
struct FJsonValueArray final:FJsonValue
{
    Items Data;
    explicit FJsonValueArray(Items V):Data(std::move(V)){}
    bool TryGetArray(const Items*& Dest) const override { Dest=&Data; return true; }
};
struct FJsonValueNumber final:FJsonValue
{
    double Number;
    explicit FJsonValueNumber(double X):Number(X){}
    bool TryGetNumber(double& V) const override { V=Number; return true; }
};
struct FJsonObject
{
    Items Data;
    bool TryGetArrayField(std::string_view Key,const Items*& V) const
    {
        if (Key!="roads") return false;
        V=&Data;
        return true;
    }
    void SetArrayField(std::string_view Key,Items V)
    {
        if (Key=="roads") Data=std::move(V);
    }
};
