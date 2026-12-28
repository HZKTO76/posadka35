// Дополнение общего массива осей в памяти. Порядок 299 исходных линий
// сохранён. Отдельные маршруты автомобилей в traffic.bin не затрагиваются.
#pragma once

#include "PosadkaNorthRoad.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace PosadkaNorthMap
{
inline bool Append(FJsonObject& Data)
{
    using namespace PosadkaNorthRoad;
    using Values=TArray<TSharedPtr<FJsonValue>>;
    const Values* Roads=nullptr;
    if (!Data.TryGetArrayField(TEXT("roads"),Roads) || Roads->Num()!=299) return false;
    const auto Matches=[&](int32 Route,int32 Count,int32 Index,XY Expected)
    {
        const Values *Line=nullptr,*Point=nullptr;
        const auto& Value=(*Roads)[Route];
        double X=0.,Y=0.;
        return Value.IsValid() && Value->TryGetArray(Line) && Line->Num()==Count &&
            (*Line)[Index].IsValid() && (*Line)[Index]->TryGetArray(Point) && Point->Num()==2 &&
            (*Point)[0].IsValid() && (*Point)[1].IsValid() &&
            (*Point)[0]->TryGetNumber(X) && (*Point)[1]->TryGetNumber(Y) &&
            std::abs(X-Expected.X*100.)<.001 && std::abs(Y-Expected.Y*100.)<.001;
    };
    if (!Matches(151,46,44,Previous) || !Matches(151,46,45,Nodes.front())) return false;
    for(int32 Index=0;Index<5;++Index)
        if(!Matches(229,5,Index,Line229[Index])) return false;

    Values Segment;
    const auto Add=[&](double S)
    {
        const auto P=Road.At(S);
        Values Pair;
        Pair.Add(MakeShared<FJsonValueNumber>(100.*P.X));
        Pair.Add(MakeShared<FJsonValueNumber>(100.*P.Y));
        Segment.Add(MakeShared<FJsonValueArray>(MoveTemp(Pair)));
    };
    // На дуге хорда короче 0,5 м. На прямом участке нужны только концы.
    const auto Span=[&](double A,double B,int32 Count)
    {
        for (int32 I=1;I<=Count;++I) Add(A+(B-A)*I/Count);
    };
    const auto& A=Road.Bends[0];
    const auto& B=Road.Bends[1];
    Add(0.);
    Span(0.,A.Start,6);
    Span(A.Start,A.End,9);
    Add(B.Start);
    Span(B.Start,B.End,22);
    Span(B.End,Road.Length,10);
    Values Lines=*Roads;
    Lines.Add(MakeShared<FJsonValueArray>(MoveTemp(Segment)));
    Data.SetArrayField(TEXT("roads"),MoveTemp(Lines));
    return true;
}
}
