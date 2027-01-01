// №81. ./LineLines [lines81.json] > line-lines.csv
#include "LineTakes.h"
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
    using namespace PosadkaLine;
    using Text=std::string_view;
    if (argc>2) return 2;
    constexpr int Slot=Foley::BeatMs;
    static_assert(Slot==3000 && Dialogue::Limit==Slot);
    std::ostringstream Script;
    Script<<"[\n";
    std::map<Text,Word> Catalog;
    int Utug=0,Tsarev=0,Batya=0;
    for (const Word& W:Sheet)
    {
        const Text Actor=Dialogue::Actor(W.Actor),Id=W.Id,Speech=W.Text;
        assert(!Actor.empty() && Id.starts_with("m81_") && !Speech.empty() && !W.Silent);
        assert(Speech.find_first_of("\r\n\t")==Text::npos && Catalog.emplace(Id,W).second);
        const auto Length=std::count_if(Speech.begin(),Speech.end(),[](unsigned char C){return (C&0xc0)!=0x80;});
        assert(Length*1000<=(Dialogue::Limit-300)*12);
        Batya+=Actor=="Batya";Utug+=Actor=="Utug";Tsarev+=Actor=="Tsarev";
        if (Catalog.size()>1) Script<<",\n";
        Script<<"  {\"key\": "<<std::quoted(Id)<<", \"speaker\": "<<std::quoted(Actor)
              <<", \"text\": "<<std::quoted(Speech)<<", \"limit_ms\": "<<Dialogue::Limit<<"}";
    }
    Script<<"\n]\n";
    assert(Utug==6 && Tsarev==8 && Batya==2 && Catalog.size()==16);
    std::set<Text> Seen;
    int Speech=0;
    std::cout<<"phase,pick,order,letter,lift,father,horn,start_ms,end_ms,key,speaker,source\n";
    LineTakes([&](const char* Scene,Beat Part,const auto& Book,int Pick,std::initializer_list<Text> Keys)
    {
        assert(Cue(Part,-1,Book,Pick).Silent && Cue(Part,Parts(Part),Book,Pick).Silent);
        assert(int(Keys.size())==Parts(Part));
        for (int I=0;I<Parts(Part);++I)
        {
            const Word W=Cue(Part,I,Book,Pick);
            const Text Id=W.Id;
            assert(Id==Keys.begin()[I]);
            const auto& Original=Catalog.at(Id);
            assert(!W.Silent && Original.Actor==W.Actor && Text(Original.Text)==W.Text);
            if (Part==Beat::Call)
                assert(W.Actor==(I==1 ? Voice::Tsarev:I==3 ? Voice::Utug:Voice::Batya));
            else assert(W.Actor!=Voice::Batya);
            ++Speech;Seen.insert(Id);
            std::cout<<Scene<<','<<Pick<<','<<Book.ExitOrder<<','<<Book.LetterIntact<<','<<Book.First(53)
                     <<','<<Book.FatherRow()<<','<<Book.Extra(45)<<','<<I*Slot<<','<<(I+1)*Slot<<','
                     <<Id<<','<<Dialogue::Actor(W.Actor)<<','<<(W.Actor==Voice::Batya ? "phone":"direct")<<'\n';
        }
        for (int Hz:{30,60,120})
        {
            double T=0.;
            for (int Frame=0;Frame<Parts(Part)*3*Hz;++Frame)
            {
                const int Index=int((T+1.e-6)/SlotSeconds);
                assert(Index==Frame/(3*Hz) && Cue(Part,Index,Book,Pick).Id==Keys.begin()[Index]);
                T+=1./Hz;
            }
        }
    });
    assert(Seen.size()==Catalog.size() && Speech==25);
    for (int Pick:{0,4}) assert(Cue(Beat::Call,0,{},Pick).Silent);
    if (argc==2)
    {
        std::ofstream Dest(argv[1]);
        Dest<<Script.str();
        Dest.close();
        return Dest.good() ? 0:1;
    }
    const std::string Source="Docs/Handoff/Line/lines81.json";
    std::ifstream File(Source);
    if (!File) File.open("unreal/"+Source);
    return std::string(std::istreambuf_iterator<char>(File),{})==Script.str() ? 0:1;
}
