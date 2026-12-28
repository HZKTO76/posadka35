// c++ -std=c++20 unreal/Tests/ShotPlan.cpp -o ShotPlan
#include "../Source/Posadka35/PosadkaShotPlan.h"
#include <cassert>
#include <iostream>
#include <set>
#include <string>

int main()
{
    using namespace PosadkaShots;
    using Step=Sequence::Step;
    Sequence Run;
    std::set<std::string> Names;
    int Total=0;
    for (int I=0;I<12;++I)
    {
        assert(Run.Index==I && Run.Next()==Step::Place);
        const auto& V=Views[I];
        assert(Names.emplace(V.Key).second && std::stoi(V.Key)==I+1);
        assert(V.Fov>=25.f && V.Fov<115.f);
        assert(std::hypot(V.Eye.X-V.Aim.X,V.Eye.Y-V.Aim.Y,V.Eye.Z-V.Aim.Z)>40.);
        assert((V.Anchor==Space::Garage)==(I>=5 && I<=9));
        assert(V.Portrait==(I==9));
        PosadkaWeather::Climate Sky;
        Sky.Reset(V.Light,V.Rain,V.Rain);
        assert((Sky.Rain.Value()>0.)==(I==3));
        if (I==2 || I==3)
        {
            assert(V.Anchor==Space::Crossing && Sky.Read().Headlights);
            assert(V.Eye.X==Views[2].Eye.X && V.Eye.Y==Views[2].Eye.Y && V.Eye.Z==Views[2].Eye.Z);
            assert(V.Aim.X==Views[2].Aim.X && V.Aim.Y==Views[2].Aim.Y && V.Aim.Z==Views[2].Aim.Z);
            assert(V.Fov==Views[2].Fov && V.Light==(I==2 ? Phase::Blue : Phase::Night));
        }
        Run.Advance();
        for (int K=0;K<180;++K) { assert(Run.Next()==Step::Settle); Run.Advance(); }
        for (int K=1;K<=120;++K)
        {
            assert(Run.Next()==Step::Measure && Run.Frame-Warmup==K);
            ++Total;
            Run.Advance();
        }
        assert(Run.Next()==Step::Capture);
        Run.Advance();
        for (int K=0;K<20;++K) { assert(Run.Next()==Step::Wait && Run.Index==I); Run.Advance(); }
        Run.Advance(true);
    }
    assert(Run.Next()==Step::Finish && Total==1440);
    std::cout<<"Shot plan: 12 views, 1440 measurements, no screenshots during sampling\n";
}
