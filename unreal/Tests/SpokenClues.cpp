// c++ -std=c++20 -O2 -UNDEBUG Tests/SpokenClues.cpp -o SpokenClues && ./SpokenClues
#include "../Source/Posadka35/PosadkaConfrontation.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaStory;

// Compare the spoken timing, without rewriting the evidence on the HUD.
int check(Campaign c,int hz,const char* scene,const char* printed,const char* spoken,
          Hero actor,double start,bool dispute=false)
{
    Confrontation talk;
    if (dispute)
    {
        assert(talk.Tick(c,0,true,false,0) && talk.Tick(c,0,false,false,2));
        assert(talk.ShowingReceipt(c));
    }
    int differences=0,early=0,late=0;
    for (int i=0;i<4*hz;++i)
    {
        const double local=double(i)/hz;
        if (!dispute) c.Time=start+local;
        const auto line=dispute ? talk.Exchange(c):CurrentLine(c,true,true);
        const double clock=dispute ? talk.Time:c.Time;
        assert(std::string_view(line.Words)==printed && std::string_view(line.Speaker)==Name(actor));
        const auto speaker=PosadkaFace::Story(c,actor,line,clock,dispute);
        const auto listener=PosadkaFace::Story(c,Campaign::Other(actor),line,clock,dispute);
        assert(listener.Jaw==0 && listener.Round==0);
        PosadkaFace::Cue expected;
        PosadkaFace::Say(expected,spoken,float(local),4.f);
        differences+=(std::abs(expected.Jaw-speaker.Jaw)>.0001f || std::abs(expected.Round-speaker.Round)>.0001f);
        if (speaker.Jaw>.1f)
        {
            early+=local<1.;
            late+=local>2.5;
        }
        if (i==0 || i==4*hz-1) assert(speaker.Jaw==0 && speaker.Round==0);
        if (dispute) assert(talk.Tick(c,1./hz,false,false,0));
    }
    std::printf("%d,%s,%s,%d,%d,%d\n",hz,scene,Name(actor),early,late,differences);
    return differences+(early==0 || late==0);
}
}

int main()
{
    std::puts("hz,scene,speaker,open_first_second,open_after_2_5s,timing_mismatches");
    int errors=0;
    for (int hz:{30,60,120})
    {
        Campaign c;
        c.Receipt=true;
        c.Mode=Phase::Choice;
        c.Place=Stop::Square;
        c.Lead=Hero::Tsarev;
        errors+=check(c,hz,"receipt","Х 713. В 00:12 ты расписался у киоска.",
            "Ха семьсот тринадцать. В ноль двенадцать ты расписался у киоска.",c.Lead,0,true);
        c.Lead=Hero::Utyug;
        errors+=check(c,hz,"receipt","Твой росчерк, Гром. Х 713. В 00:12.",
            "Твой росчерк, Гром. Ха семьсот тринадцать. В ноль двенадцать.",c.Lead,0,true);
        c.Mode=Phase::Scene;
        c.Place=Stop::Parts;
        errors+=check(c,hz,"order","Киоск. В 00:12 там был фургон х 713.",
            "Киоск. В ноль двенадцать там был фургон ха семьсот тринадцать.",c.Lead,8);
        c.Place=Stop::Shop;
        errors+=check(c,hz,"shop","Посидим? Ты видел х 713 у киоска в 00:12?",
            "Посидим? Ты видел ха семьсот тринадцать у киоска в ноль двенадцать?",c.Lead,4);
        c.Lead=Hero::Tsarev;
        errors+=check(c,hz,"shop","Я рядом. В 00:12 у киоска стоял х 713?",
            "Я рядом. В ноль двенадцать у киоска стоял ха семьсот тринадцать?",c.Lead,4);
        c.Film=true;
        c.Receipt=false;
        c.Place=Stop::Projector;
        errors+=check(c,hz,"projector","Я совместил. Смотри, опять вагон 5872.",
            "Я совместил. Смотри, опять вагон пятьдесят восемь, семьдесят два.",c.Partner(),0);
        c.Place=Stop::End;
        c.Final=Ending::SecondTake;
        errors+=check(c,hz,"finale","Два. Вагон 5872. Отмотай до первого удара.",
            "Два. Вагон пятьдесят восемь, семьдесят два. Отмотай до первого удара.",c.Lead,8);
    }
    return errors!=0;
}
