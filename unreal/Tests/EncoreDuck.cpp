// g++ -std=c++20 Tests/EncoreDuck.cpp -o /tmp/EncoreDuck && /tmp/EncoreDuck
// Синтетическая речь с паузой, без движка и файлов озвучки.
#include "../Source/Posadka35/PosadkaKeysLines.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace PosadkaStory;
    std::vector<uint8_t> Data(48000);
    for (size_t I=0;I<Data.size();I+=2)
    {
        const auto Ms=I/48;
        if ((Ms>=200 && Ms<430) || (Ms>=820 && Ms<920))
            Data[I+1]=I%200<100 ? 24:232;
    }
    for (auto Mix:{Job::Kept,Job::Broken}) for (int Hz:{30,60,120})
    {
        Encore Scene;
        Scene.Start(Hero::Tsarev,Mix,false);
        Keys::EncoreBed Bed;
        Keys::Cursor Clock;
        int Takes=0,Verse=0;
        do
        {
            const auto At=Keys::Select({}, {},Scene,{},false,false);
            if (Clock.Change(At))
            {
                if (!At.Part) Bed={};
                else
                {
                    ++Takes;
                    const auto Voice=Keys::Render(At,Data.data(),Data.size(),&Bed);
                    assert(!Voice.empty() && Voice==Keys::Render(At,Data.data(),Data.size()));
                    assert(Bed.Gain(.1)==1.f && Bed.Gain(.25)>.25f && Bed.Gain(.25)<1.f);
                    assert(Bed.Gain(.3)==.25f);
                    assert(Bed.Gain(.5)==.25f && Bed.Gain(.62)>.25f && Bed.Gain(.62)<1.f);
                    assert(Bed.Gain(.72)==1.f && Bed.Gain(.86)==.25f && Bed.Gain(1.)==1.f);
                }
            }
            if (Scene.Time>=9.4 && Scene.Time<14.)
            {
                assert(!At.Part && Bed.Gain(.3)==1.f);
                ++Verse;
            }
            if (At.Elapsed>.28 && At.Elapsed<.4) assert(Bed.Gain(At.Elapsed)==.25f);
            if (At.Elapsed>1.) assert(Bed.Gain(At.Elapsed)==1.f);
        } while (Scene.Advance(1./Hz,false,false,false));
        assert(Takes==4 && Verse==46*Hz/10);
        const Keys::Cue Resumed{&Keys::Sheet[0],.31};
        const auto Tail=Keys::Render(Resumed,Data.data(),Data.size(),&Bed);
        assert(Tail.size()==2*(Data.size()-size_t(.31*Keys::Rate)) && Bed.Gain(.31)==.25f);
        assert(Keys::Render(Resumed,nullptr,0,&Bed).empty() && Bed.Gain(.31)==1.f);
        std::printf("%d Hz %s: %d cues, %d verse frames at unity\n",Hz,
            Mix==Job::Kept ? "kept":"broken",Takes,Verse);
    }
}
