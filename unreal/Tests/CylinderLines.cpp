// №61. ./CylinderLines [lines61.json] > cylinder-lines.csv
// Без аргумента сверяет лист с репликами игры.
#include "../Source/Posadka35/PosadkaCylinderLines.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>

int main(int argc,char** argv)
{
    using namespace PosadkaCylinder;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr Text Names[]={"None","Intro","Song","Own","Rent","Kept","Missed","Done","Whole","Clip","Vintage","Bad"};
    static_assert(std::size(Names)==int(Event::Bad)+1);
    static_assert(DurationMs==2800);
    static_assert(Text(Who(Event::None)).empty() && Text(Say(Event::None)).empty());
    std::set<Text> Keys,Words;
    int Totals[3]{};
    std::ostringstream Sheet;
    Sheet<<"[\n";
    std::cout<<"event,start_ms,end_ms,key,speaker\n";
    for (int I=1;I<=int(Event::Bad);++I)
    {
        const Event E=Event(I);
        const auto C=Part(E);
        const Text Actor=Dialogue::Actor(C.Role),Key=C.Key,Label=Who(E),Speech=Say(E);
        std::cout<<Names[I]<<",0,"<<Foley::SpanMs(E)<<','<<Key<<','<<Actor<<'\n';
        if (E==Event::Kept || E==Event::Missed)
        {
            assert(Actor.empty() && Label.empty() && Key.empty() && Speech.empty());
            continue;
        }
        assert(Key.starts_with("m61_") && Keys.insert(Key).second);
        assert(!Speech.empty() && Speech==C.Text && Words.insert(Speech).second);
        assert(Speech.find_first_of("\r\n\t")==Text::npos);
        assert((Actor=="Utug" && Label=="УТЮГ") || (Actor=="Tsarev" && Label=="ЦАРЁВ"));
        ++Totals[int(C.Role)];
        if (Keys.size()>1) Sheet<<",\n";
        Sheet<<"  {\"key\": "<<std::quoted(Key)<<", \"speaker\": "<<std::quoted(Actor)
             <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<DurationMs<<"}";
    }
    assert(Totals[int(Voice::Tsarev)]==3 && Totals[int(Voice::Utug)]==6);
    Sheet<<"\n]\n";
    if (argc==2)
    {
        std::ofstream Out(argv[1]);
        Out<<Sheet.str();
        Out.close();
        return Out.good() ? 0:1;
    }
    const std::string Name="Docs/Handoff/Cylinder/lines61.json";
    std::ifstream Saved(Name);
    if (!Saved) Saved.open("unreal/"+Name);
    return std::string(std::istreambuf_iterator<char>(Saved),{})==Sheet.str() ? 0:1;
}
