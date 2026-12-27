// Координаты из runtime/world.json подаёт tools/test/unreal-weather.mjs.
#include "../Source/Posadka35/PosadkaStreet.h"
#include <cassert>
#include <iostream>
#include <set>

int main()
{
    using namespace PosadkaWeather;
    StreetPool Pool;
    int Count=0;
    std::cin>>Count;
    assert(Count>100);
    Pool.Sites.resize(Count);
    for(auto& P:Pool.Sites) std::cin>>P.X>>P.Y>>P.Z;
    double X,Y;
    int Samples=0,MaxCount=0,MaxShadow=0,Retained=0;
    while(std::cin>>X>>Y)
    {
        const auto Before=Pool.Slots;
        Pool.Update(X,Y,1.);
        std::set<int> Unique;
        int Shadows=0;
        for(int I=0;I<StreetPool::Capacity;++I)
        {
            const auto S=Pool.Slots[I];
            if(S.Id<0) { assert(S.Lumens==0 && !S.Shadow); continue; }
            assert(S.Id<Count && Unique.insert(S.Id).second);
            const auto P=Pool.Sites[S.Id];
            const double Dist=std::hypot(P.X-X,P.Y-Y);
            assert(Dist<17000. && S.Lumens>=0. && S.Lumens<=4650.);
            if (S.Shadow) {assert(Dist<4800.); ++Shadows;}
            for(int K=0;K<StreetPool::Capacity;++K)
                if (Before[K].Id==S.Id) {assert(K==I); ++Retained;}
        }
        assert(Shadows<=StreetPool::Shadows);
        MaxCount=std::max(MaxCount,int(Unique.size()));
        MaxShadow=std::max(MaxShadow,Shadows);
        if(Samples<5)
        {
            assert(!Unique.empty() && Shadows>0);
            Pool.Update(X,Y,.25);
            for (const auto& S : Pool.Slots) if (S.Id>=0) assert(S.Lumens<=1162.5 && Unique.count(S.Id));
        }
        ++Samples;
    }
    assert(Samples>500 && MaxCount==StreetPool::Capacity && MaxShadow==StreetPool::Shadows && Retained>1500);
    Pool.Update(X,Y,0.);
    for (const auto& S : Pool.Slots) assert(S.Id<0 && !S.Shadow && S.Lumens==0.f);
    std::cout<<"Street OK, "<<Count<<" lamps, "<<Samples<<" samples, "<<MaxCount<<" spots, "<<MaxShadow<<" shadows, "<<Retained<<" stable slots\n";
}
