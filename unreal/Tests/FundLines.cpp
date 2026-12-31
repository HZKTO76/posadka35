// №59. ./FundLines [lines59.json] > fund-lines.csv
// Без аргумента сверяем оригинал и проверяем достижимость всех дублей.
#include "FundTakes.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>

int main(int argc,char** argv)
{
    using namespace PosadkaFund;
    using Text=std::string_view;
    if (argc>2) return 2;
    static_assert(Dialogue::Limit==2400);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Totals[4]{};
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m59_") && !Speech.empty());
        assert(Speech.find_first_of("\r\n\t")==Text::npos);
        assert(Catalog.emplace(Id,W).second);
        ++Totals[int(W.Actor)];
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Totals[int(Voice::Tsarev)]==15 && Totals[int(Voice::Utug)]==11 && Totals[int(Voice::Roma)]==2);

    std::set<Text> Heard;
    std::cout<<"phase,yard,item,left_anton,bag_lost,bus_paid,pick,start_ms,end_ms,key,speaker\n";
    FundTakes([&](const char* Scene,Take V)
    {
        assert(V.Say(-1).Actor==Voice::None && V.Say(V.Parts()).Actor==Voice::None);
        for (int I=0;I<V.Parts();++I)
        {
            const auto W=V.Say(I);
            const auto& Original=Catalog.at(W.Id);
            assert(Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            assert((W.Actor==Voice::Roma)==(V.Now==Phase::Entry && I==0 && V.Yard));
            if (V.Now==Phase::Review && V.Pick==1 && !I)
                assert(Text(W.Id)==(V.Amount()>=2000000 ? "m59_enough":"m59_short"));
            Heard.insert(W.Id);
            std::cout<<Scene<<','<<V.Yard<<','<<V.Item<<','<<V.LeftAnton<<','<<V.BagLost<<','<<V.BusPaid<<','
                     <<V.Pick<<','<<I*Dialogue::Limit<<','<<(I+1)*Dialogue::Limit<<','<<W.Id<<','<<Dialogue::Actor(W.Actor)<<'\n';
        }
        for (int Hz:{30,60,120}) for (int N=0;N<=V.Parts()*12*Hz/5;++N)
        {
            V.T=double(N)/Hz;
            assert(Text(V.Say().Id)==V.Say(5*N/(12*Hz)).Id);
        }
    });
    assert(Heard.size()==Catalog.size());
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Fund/lines59.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
