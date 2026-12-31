// №61. Профили на границах монтажа и старого 128-байтового журнала.
#include "PosadkaCylinderFace.h"
#include "PosadkaSuiteRun.h"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace PosadkaCylinder;
namespace
{
void Speech()
{
    for (int Hz:{30,60,120}) for (int I=1;I<=int(Event::Bad);++I)
    {
        Run V;
        V.Playing=Event(I);V.Desk=true;
        float Peak=0.f;
        for (int Frame=0;Frame<=Hz*DurationMs/1000;++Frame)
        {
            V.Left=(Hz*DurationMs/1000-Frame)/double(Hz);
            auto F=Expression(V);
            assert(std::isfinite(F.Jaw) && std::isfinite(F.Brow) && F.Smile<=.32f);
            Peak=std::max(Peak,F.Jaw);
            if (!Frame || !V.Left) assert(F==PosadkaFace::Cue{});
            V.Desk=false;assert(!Expression(V).Glance);V.Desk=true;
        }
        assert((Peak>0.f)==(Part(V.Playing).Role==Voice::Tsarev));
    }
}
void Old()
{
    auto Prefix=std::string("R/K/E30/B29/L20/D28/S26/P35A3/0E/");
    const auto First=std::string("111133133113211111211112133233332")+std::string(61,'1')+".";
    for (char Room:std::string_view("12VW")) for (char Car:std::string_view("12XY"))
    {
        auto Text=Prefix+First;
        Text[Prefix.size()+60]=Room;Text[Prefix.size()+61]=Car;
        Reading Check;
        assert(Text.size()==128 && Check.Decode(Text) && Check.Encode()==Text);
        const bool Full=Car=='X' || Car=='Y';
        assert(Check.FullReel==Full && Check.Result());
        Text[Prefix.size()+62]='3';
        assert(Check.Decode(Text)==Full);
        while (Check.Page>62) assert(Check.Undo() && Check.FullReel==Full);
        assert(Check.Undo() && !Check.FullReel && Check.SuiteKnock==(Room=='V' || Room=='W'));
        const auto Long=Order{7,7}.Save(Check,"");
        assert(Long.size()<=128 && Long.starts_with("C61/88/"));
    }
}
}
int main()
{
    Old();Speech();
    std::puts("scene,knock,own,rent,usd,x,y,journal");
    for (int Echo:{0,1})
    {
        Reading B;
        while (B.Page<61) assert(B.Record(1,true));
        B.SuiteKnock=bool(Echo);
        const auto Add=[&](const char* Scene,Order O)
        {
            const auto Data=O.Save(B,B.Encode());
            Reading R;
            assert(R.Decode(Data.substr(O.Active() ? 7:0)) && R.Encode()==B.Encode());
            std::printf("%s%s,%d,%d,%d,%lld,%.6f,%.6f,%s\n",Scene,Echo ? "_knock":"",Echo,O.Own,O.Rent,
                static_cast<long long>(B.History().GarageDollars),Home.X,Home.Y,Data.c_str());
        };
        Add("entry",{});Add("own_empty",{0,-1});Add("rent_full",{-1,7});
        Add("yard",{7,2});Add("vintage",{1,7});Add("both",{7,7});Add("miss",{0,0});
    }
}
