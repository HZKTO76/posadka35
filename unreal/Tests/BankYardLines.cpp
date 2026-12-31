// №53. ./BankYardLines [lines53.json] > bankyard-lines.csv
// Без аргумента сверяет лист с репликами игры.
#include "../Source/Posadka35/PosadkaBankYardLines.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>

int main(int argc,char** argv)
{
    using namespace PosadkaBankYard;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr Text Names[]={"None","Start","MissingSub","MissingKit","Live","Fork","Raise",
        "Bypass","TooLow","Slow","Pass","Call","NoCall","Arrive"};
    static_assert(std::size(Names)==int(Event::Arrive)+1);
    static_assert(DurationMs==2400);
    static_assert(Text(Who(Event::None)).empty() && Text(Line(Event::None)).empty());
    std::set<Text> Keys,Words;
    int Totals[4]{};
    std::ostringstream Sheet;
    Sheet<<"[\n";
    std::cout<<"event,start_ms,end_ms,key,speaker\n";
    for (int I=1;I<=int(Event::Arrive);++I)
    {
        const Event E=Event(I);
        const auto C=Say(E);
        const Text Actor=Dialogue::Actor(C.Role),Key=C.Key,Label=Who(E),Speech=Line(E);
        assert(Key.starts_with("m53_") && Keys.insert(Key).second);
        assert(!Speech.empty() && Speech==C.Text && Words.insert(Speech).second);
        assert(Speech.find_first_of("\r\n\t")==Text::npos);
        assert((Actor=="Utug" && Label=="УТЮГ") || (Actor=="Tsarev" && Label=="ЦАРЁВ") ||
            (Actor=="Kasper" && Label=="КАСПЕР"));
        assert((Actor=="Kasper")== (E==Event::Call));
        ++Totals[int(C.Role)];
        std::cout<<Names[I]<<",0,"<<DurationMs<<','<<Key<<','<<Actor<<'\n';
        if (I>1) Sheet<<",\n";
        Sheet<<"  {\"key\": "<<std::quoted(Key)<<", \"speaker\": "<<std::quoted(Actor)
             <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<DurationMs<<"}";
    }
    assert(Totals[int(Voice::Tsarev)]==7 && Totals[int(Voice::Utug)]==5 && Totals[int(Voice::Kasper)]==1);
    Sheet<<"\n]\n";
    if (argc==2)
    {
        std::ofstream Out(argv[1]);
        Out<<Sheet.str();
        Out.close();
        return Out.good() ? 0:1;
    }
    const std::string Name="Docs/Handoff/BankYard/lines53.json";
    std::ifstream Saved(Name);
    if (!Saved) Saved.open("unreal/"+Name);
    return std::string(std::istreambuf_iterator<char>(Saved),{})==Sheet.str() ? 0:1;
}
