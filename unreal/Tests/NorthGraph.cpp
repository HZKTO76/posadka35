// Run via NorthGraph.py. The JSON adapter exercises production index selection,
// validation and append. Data and path coordinates are from the project.
#include "PosadkaNorthMap.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace PosadkaNorthRoad;
static void Require(bool OK)
{
    if (!OK) throw std::runtime_error("north road axis or map mismatch");
}

static FJsonObject Input()
{
    FJsonObject Data;
    int32 Count;
    std::cin>>Count;
    Require(Count==299);
    for (int32 I=0;I<Count;++I)
    {
        Items Line;
        int32 Size=0;
        std::cin>>Size;
        for (int32 J=0;J<Size;++J)
        {
            Items Pair;
            for (int32 K=0;K<2;++K)
            {
                double X;
                Require(bool(std::cin>>X));
                Pair.Add(MakeShared<FJsonValueNumber>(X));
            }
            Line.Add(MakeShared<FJsonValueArray>(std::move(Pair)));
        }
        Data.Data.Add(MakeShared<FJsonValueArray>(std::move(Line)));
    }
    return Data;
}

static void Reject(FJsonObject Data)
{
    const auto Old=Data.Data;
    Require(!PosadkaNorthMap::Append(Data) && Old==Data.Data);
}

int main()
{
    auto Data=Input();
    const auto Original=Data.Data;
    auto Wrong=Data;
    Wrong.Data.pop_back();
    Reject(Wrong);
    for (auto I:{151,229})
    {
        Wrong=Data;
        Wrong.Data[I]=nullptr;
        Reject(Wrong);
        Wrong.Data[I]=MakeShared<FJsonValueNumber>(0.);
        Reject(Wrong);
        const Items* Row=nullptr;
        Require(Data.Data[I]->TryGetArray(Row));
        auto Short=*Row;
        Short.pop_back();
        Wrong.Data[I]=MakeShared<FJsonValueArray>(std::move(Short));
        Reject(Wrong);
        for (int J=0;J<(I==151 ? 2 : 5);++J)
        {
            const int K=I==151 ? 44+J : J;
            for (int M=0;M<2;++M)
            {
                auto Line=*Row;
                const Items* P=nullptr;
                Require(Line[K]->TryGetArray(P));
                auto Pair=*P;
                double V;
                Require(Pair[M]->TryGetNumber(V));
                Pair[M]=MakeShared<FJsonValueNumber>(V+1.);
                Line[K]=MakeShared<FJsonValueArray>(Pair);
                Wrong.Data[I]=MakeShared<FJsonValueArray>(Line);
                Reject(Wrong);
            }
        }
    }
    Require(PosadkaNorthMap::Append(Data) && Data.Data.Num()==300);
    Require(std::equal(Original.begin(),Original.end(),Data.Data.begin()));
    Reject(Data);
    std::cout<<std::setprecision(16);
    const Items* New=nullptr;
    Require(Data.Data.back()->TryGetArray(New));
    for (auto& Pair:*New)
    {
        const Items* P=nullptr;
        double X=0.,Y=0.;
        Require(Pair->TryGetArray(P) && P->Num()==2 && (*P)[0]->TryGetNumber(X) && (*P)[1]->TryGetNumber(Y));
        std::cout<<"map "<<X*.01<<' '<<Y*.01<<'\n';
    }
    for (int I=0;I<=1000;++I)
    {
        const double S=Road.Length*I*.001;
        const auto P=Road.At(S),A=Road.At(S-1.e-4),B=Road.At(S+1.e-4);
        Require(std::abs(1.-std::hypot(P.DX,P.DY))<1.e-10);
        Require(std::hypot(P.DX-(B.X-A.X)*5000.,P.DY-(B.Y-A.Y)*5000.)<1.e-5);
        std::cout<<"axis "<<P.X<<' '<<P.Y<<' '<<S<<'\n';
    }
    for (auto D:{0.,Road.Bends[0].Start,Road.Bends[0].End,Road.Bends[1].Start,Road.Bends[1].End,Road.Length})
    {
        const auto A=Road.At(D-1.e-6),B=Road.At(D+1.e-6);
        Require(std::hypot(B.X-A.X,B.Y-A.Y)<2.01e-6 && std::hypot(B.DX-A.DX,B.DY-A.DY)<3.e-7);
    }
}
