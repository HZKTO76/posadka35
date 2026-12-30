// Из unreal/ — c++ -std=c++20 -O2 Tests/StoryLines.cpp -o /tmp/StoryLines && /tmp/StoryLines
// Story.cpp проверяет достижимость. Здесь проверяем реплики при каждой
// комбинации ролей, в том числе после смены водителя и загрузки эпилога.
#include "../Source/Posadka35/PosadkaFinale.h"
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Text=std::string_view;
constexpr Hero Heroes[]={Hero::Tsarev,Hero::Utyug};
int Scenes=0,Endings=0,Legacy=0,Longest=0;
std::array<int,5> Counts{};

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

void ReplayLines(const Campaign& C)
{
    const auto Plans=Read(C);
    const auto Record=C.Encode();
    Campaign Replay;
    Check(Replay.Decode(Record.data(),Record.size()),"ending load");
    Check(!Replay.Advance(.01,Input{.Press=true}),"unexpected write");
    Check(Replay.Mode==Phase::Scene && Replay.Encode()==Record && Replay.Legacy==C.Legacy,"ending replay");
    for (int I=0;I<3;++I)
    {
        Replay.Time=(C.Legacy ? 0.:20.)+4.*I;
        const auto Loaded=CurrentLine(Replay);
        Check(Text(Loaded.Words)==Plans[I].Words && Text(Loaded.Speaker)==Plans[I].Speaker &&
              Loaded.Camera==Plans[I].Camera,"changed after load");
    }

    if (C.Tragedy())
    {
        const auto Remaining=C.Final==Ending::TsarevAlone ? Hero::Tsarev:Hero::Utyug;
        Check(!C.Legacy && Text(Plans[0].Speaker)==Name(Remaining) && Text(Plans[1].Speaker)=="Каспер" &&
              Text(Plans[2].Speaker)==Name(Remaining),"wrong voices at memorial");
        return;
    }
    const Text Answer=Speech(Plans,"Каспер");
    Campaign Other=C;
    Other.Lead=C.Partner();
    const int Driver=C.Final==Ending::SecondTake || (C.Legacy && C.Final==Ending::TsarevAlone) ? 1:2;
    if (C.WitnessStopsLive())
    {
        Check(Text(Plans[2].Speaker)=="Царёв" && Text(Plans[2].Words)==Dialogue(Other)[2].Words &&
              Plans[2].Camera!=Dialogue(Other)[2].Camera,"the invitation belongs to Tsarev");
        return;
    }
    Check(Text(Plans[Driver].Speaker)==Name(C.Lead) && Text(Plans[Driver].Words)!=Dialogue(Other)[Driver].Words,
          "same protagonist line");
    if (C.Final==Ending::SecondTake)
        Check(C.Together && C.Negative && Answer.find("остались")!=Text::npos,"missing payoff");
    else if (!C.Negative)
    {
        // После находки в гараже вариант без разговора уже недостижим.
        Other=C;
        Other.Together=!C.Together;
        Check(Answer!=Speech(Dialogue(Other),"Каспер"),"choice had no effect on Kasper");
    }
}

void Epilogue(Campaign C,int Pick)
{
    C.Mode=Phase::Choice;
    const Ending Expected=C.Resolve(Pick);
    Check(C.Advance(.01,Input{.Pick=Pick}) && C.Place==Stop::End && C.Final==Expected,"ending choice");
    Check(!C.Legacy && C.Encode()[3]==2 && C.Live==(Pick==2),"ending version");
    ReplayLines(C);
    ++Endings;
    ++Counts.at(int(C.Final));
}

void OldEpilogue(const Campaign& C,int Index)
{
    // Фиксированные старые индексы. При воспроизведении значение 2
    // по-прежнему означает экспертизу, 3 означает продажу Читырки.
    const int Flags=C.Film+2*C.Together+4*C.Caught+8*C.Negative+16*int(C.Lead)+32*int(C.StationDriver);
    const std::array<uint8_t,8> Data={'P','3','5',1,8,uint8_t(Flags),uint8_t(Index),
                                     uint8_t(73+11*8+17*Flags+31*Index)};
    Campaign Old;
    Check(Old.Decode(Data.data(),Data.size()) && Old.Legacy && !Old.Tragedy() && Old.Encode()==Data,"v1 ending");
    const Text Opening=Dialogue(Old)[0].Words;
    if (Index==2) Check(Opening.find("эксперт")!=Text::npos,"lost expert ending");
    if (Index==3) Check(Opening.find("Без Читырки")!=Text::npos || Opening.find("продали")!=Text::npos,
                        "lost sale ending");
    ReplayLines(Old);
    ++Legacy;
}

void Meeting(Campaign C)
{
    const auto Plans=Read(C);
    Check(Text(Plans[0].Speaker)==Name(C.Caught ? Campaign::Other(C.StationDriver) : C.Partner()),
          "wrong witness at square");
    Check(Text(Plans[2].Speaker)=="Царёв","decision changes with driver");
    Check(C.Choices()==2 && Text(Option(C.Place,1))!=Option(C.Place,2),"wrong choices");
    if (!C.Together) Check(Text(Plans[2].Words).find("Каспер")==Text::npos,"named a private witness");
    for (int Old=1;Old<=(C.Negative ? 4:3);++Old) OldEpilogue(C,Old);
    for (int Pick:{1,2})
    {
        Epilogue(C,Pick);
        Campaign Changed=C;
        Changed.Mix=Changed.Keys=Job::Broken;
        Epilogue(Changed,Pick);
        if (Pick==2 && !C.Film && C.Together && !C.Caught)
        {
            Changed.Receipt=true;
            Changed.Mix=Job::Missed;
            Epilogue(Changed,Pick);
            Changed.Mix=Job::Broken;
            Changed.Keys=Job::Missed;
            Epilogue(Changed,Pick);
        }
        if (C.Negative)
        {
            Changed.Compared=true;
            Changed.Mix=Changed.Keys=Job::Kept;
            Epilogue(Changed,Pick);
        }
    }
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
        Check(Text(Opening[0].Speaker)=="Царёв" && Text(Opening[1].Speaker)=="Утюг" &&
              Text(Opening[2].Speaker)=="Царёв","opening POV changed with driver");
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
    Check(Legacy==112 && Endings==160 && Counts==std::array<int,5>{0,124,16,16,4},"missing endings");
    std::printf("scenes=%d epilogues_v1=%d epilogues_v2=%d endings=%d/%d/%d/%d longest_caption=%d\n",
                Scenes,Legacy,Endings,Counts[1],Counts[2],Counts[3],Counts[4],Longest);
    return 0;
}
catch (const std::exception& Error)
{
    std::fprintf(stderr,"%s\n",Error.what());
    return 1;
}
