// Из unreal/ — c++ -std=c++20 -O2 Tests/StoryLines.cpp -o /tmp/StoryLines && /tmp/StoryLines
// Story.cpp проверяет достижимость. Здесь проверяем реплики при каждой
// комбинации ролей, в том числе после смены водителя и загрузки эпилога.
#include "../Source/Posadka35/PosadkaTwoKeys.h"
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Text=std::string_view;
constexpr Hero Heroes[]={Hero::Tsarev,Hero::Utyug};
int Scenes=0,Endings=0,Longest=0;

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

int Length(Text S)
{
    return int(std::count_if(S.begin(),S.end(),[](unsigned char C){return (C&0xc0)!=0x80;}));
}

Text Speech(const Scene& Plans,Text Speaker)
{
    for (const auto& L:Plans) if (Speaker==L.Speaker) return L.Words;
    throw std::runtime_error("missing speaker");
}

Scene Read(const Campaign& C)
{
    const auto Plans=Dialogue(C);
    ++Scenes;
    Check(C.CanStart() && *Task(C),"unavailable scene");
    for (const auto& L:Plans)
    {
        Check(L.Speaker && *L.Speaker && L.Words && *L.Words,"empty line");
        // Не более 12 знаков в секунду на неизменном плане в четыре секунды.
        Longest=std::max(Longest,Length(L.Words));
        Check(Longest<=48 && Text(L.Words).find_first_of("\r\n")==Text::npos,"long caption");
        if (L.Camera==Shot::Witness) Check(Text(L.Speaker)==Name(C.Partner()),"wrong passenger");
        if (L.Camera==Shot::Driver) Check(Text(L.Speaker)==Name(C.Lead),"wrong voice behind the wheel");
        if (C.Final!=Ending::SecondTake)
            Check(Text(L.Words).find("эвакуатор")==Text::npos,"premature reveal");
    }
    return Plans;
}

void Epilogue(Campaign C,int Pick)
{
    C.Mode=Phase::Choice;
    Input In;
    In.Pick=Pick;
    Check(C.Advance(.01,In) && C.Place==Stop::End && C.Final==Ending(Pick),"ending choice");
    const auto Plans=Read(C);
    const auto Record=C.Encode();
    Campaign Replay;
    Check(Replay.Decode(Record.data(),Record.size()),"ending load");
    In={};
    In.Press=true;
    Replay.Advance(.01,In);
    Check(Replay.Mode==Phase::Scene && Replay.Encode()==Record,"ending replay");
    const auto Loaded=Dialogue(Replay);
    for (int I=0;I<3;++I)
        Check(Text(Loaded[I].Words)==Plans[I].Words && Text(Loaded[I].Speaker)==Plans[I].Speaker &&
              Loaded[I].Camera==Plans[I].Camera,"changed after load");

    const Text Answer=Speech(Plans,"Каспер");
    Campaign Other=C;
    Other.Lead=C.Partner();
    Check(Speech(Plans,Name(C.Lead))!=Speech(Dialogue(Other),Name(Other.Lead)),"same protagonist line");
    if (C.Final==Ending::SecondTake)
        Check(C.Together && C.Negative && Answer.find("остались")!=Text::npos,"missing payoff");
    else if (!C.Negative)
    {
        // После находки в гараже вариант без разговора уже недостижим.
        Other=C;
        Other.Together=!C.Together;
        Check(Answer!=Speech(Dialogue(Other),"Каспер"),"choice had no effect on Kasper");
    }
    ++Endings;
}

void Meeting(Campaign C)
{
    const auto Plans=Read(C);
    Check(Text(Plans[0].Speaker)==Name(C.Caught ? Campaign::Other(C.StationDriver) : C.Partner()),
          "wrong witness at square");
    Check(C.Choices()==(C.Negative ? 4:3),"wrong number of choices");
    if (!C.Together) Check(Text(Plans[2].Words).find("Каспер")==Text::npos,"named a private witness");
    for (int Pick=1;Pick<=C.Choices();++Pick) Epilogue(C,Pick);
    if (!C.Clue()) return;
    Input In;
    In.Press=true;
    In.Metres=1000.;
    C.Advance(.01,In);
    Check(C.Place==Stop::Garage && !C.Negative,"detour");
    Read(C);
    In.Skip=true;
    Check(C.Advance(.01,In) && C.Place==Stop::Square && C.Negative && !C.Clue(),"lost original");
    Meeting(C);
}
}

int main()
try
{
    for (auto Lead:Heroes)
    {
        Campaign C;
        C.Lead=Lead;
        const auto Opening=Read(C);
        Check(Text(Opening[0].Speaker)==Name(C.Partner()),"caller");
        C.Place=Lead==Hero::Tsarev ? Stop::Projector:Stop::Parts;
        C.Film=C.Place==Stop::Projector;
        Read(C);
        C.Place=Stop::Shop;
        const auto Talk=Read(C);
        C.Film=!C.Film;
        const auto Alternate=Read(C);
        Check(Text(Talk[1].Words)!=Alternate[1].Words && Text(Talk[2].Words)!=Alternate[2].Words,
              "unrelated clue at the shop");
        C.Place=Stop::Station;
        Check(Text(Task(C)).find(Name(C.Partner()))!=Text::npos,"camera operator before QTE");
        for (auto Driver:Heroes) for (bool Film:{false,true}) for (bool Together:{false,true})
        {
            C.Place=Stop::Paint;
            C.Film=Film;
            C.Together=Together;
            C.StationDriver=Driver;
            C.Caught=false;
            const auto Paint=Read(C);
            Check(Text(Paint[0].Speaker)==Name(Driver) && Text(Paint[1].Speaker)==Name(Campaign::Other(Driver)),
                  "station roles changed");
            C.Place=Stop::Square;
            Meeting(C);
            C.Caught=true;
            Meeting(C);
        }
    }
    Check(Endings==112,"missing endings");
    std::printf("scenes=%d epilogues=%d longest_caption=%d\n",Scenes,Endings,Longest);
    return 0;
}
catch (const std::exception& Error)
{
    std::fprintf(stderr,"%s\n",Error.what());
    return 1;
}
