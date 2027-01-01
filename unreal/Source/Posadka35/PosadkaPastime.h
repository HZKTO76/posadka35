// Ожидающий герой остаётся там, где его оставили. Все часы идут в игровом времени.
#pragma once
#include "PosadkaReunion.h"
#include "PosadkaTwoKeys.h"
#include <random>

namespace PosadkaReunion
{
struct Places
{
    using Stop=PosadkaStory::Stop;
    struct Point
    {
        Stop Id;
        Place Label;
        const char* Custom=nullptr;
        double X=0.,Y=0.;
        bool Valid=false;
        const char* Name() const {return Custom ? Custom:PosadkaStory::PointId(Id);}
    };
    Point Points[7]={{Stop::Projector,Place::Club},{Stop::Shop,Place::Shop},
        {Stop::Garage,Place::Garage},{Stop::Station,Place::Station},{Stop::Station,Place::Station,"вокзал"},
        {Stop::Start,Place::Bridge,"мост"},{Stop::Square,Place::Square}};
    Place At(double X,double Y,bool FreeCity=true) const
    {
        Place Result=Place::Street;
        double Best=0.;
        for (const auto& P:Points)
        {
            if (!P.Valid || (!FreeCity && (P.Label==Place::Bridge || P.Label==Place::Square))) continue;
            const double Dx=P.X-X,Dy=P.Y-Y,D2=Dx*Dx+Dy*Dy;
            const double R=100.*PosadkaStory::Campaign::Radius(P.Id);
            if (D2<=R*R && (Result==Place::Street || D2<Best))
            {
                Best=D2;
                Result=P.Label;
            }
        }
        return Result;
    }
};

class Pastime
{
    std::minstd_rand Random;
    int Previous[2]={-1,-1};
    double Until=0.;
    Activity Recent;
    int Pick(const Situation& S,int Last)
    {
        auto& Prior=Previous[S.Utug];
        Prior=PickActivity(S,Last,Prior,unsigned(Random()));
        return Prior;
    }
public:
    Places Town;
    void Seed(unsigned Value) {Random.seed(Value);}
    void Clear() {Until=0.;Recent={};}
    const Activity& LastAction() const {return Recent;}
    // Считываем окружение только в начале действия. За один кадр делаем максимум
    // один выбор. Приказ идти, погоня и выход из режима дуэта сбрасывают сцену.
    template<class Sample>
    void Wait(double Dt,bool CanWait,bool Apart,bool Utug,int Last,Sample Read)
    {
        if (!CanWait || (Recent.Beat>=0 && Recent.Start.Utug!=Utug)) {Clear();return;}
        if (!(Dt>0.) || !std::isfinite(Dt)) return;
        const double Step=std::min(Dt,.125);
        if (Recent.Beat>=0) Recent.Elapsed+=Step;
        if (!Apart)
        {
            Until=0.;
            if (Recent.Elapsed>Life::Window+34.) Recent={};
            return;
        }
        if (Until==0.) Until=15.+double(Random()%17);
        Until-=Step;
        if (Until>1.e-6) return;
        const auto Context=Read();
        if (!Context.Present) {Clear();return;}
        Recent={Context,Pick(Context,Last),std::max(0.,-Until)};
        Until+=18.+double(Random()%17);
    }
};
}
