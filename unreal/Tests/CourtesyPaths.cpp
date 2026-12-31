// №55. Сравнить обе версии встречи с охранником при одном и том же прошлом.
// Все решения вводятся через Reading::Record, возврат через Undo и Decode.
#include "PosadkaChapters.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <map>
#include <tuple>

int main()
{
    using namespace PosadkaChapters;
    std::map<std::tuple<int,int,int>,int> Counts;
    int Runs=0;
    for (int Show:{1,2}) for (int Kasper:{1,2,3}) for (bool Stamp:{false,true}) for (int Way:{1,2})
    {
        Reading Before;
        while (Before.Page<54)
        {
            const int Page=Before.Page;
            assert(Before.Record(Page==36 ? Show:Page==37 ? Kasper:Page==53 ? Way:1,true));
            if (Page==49) Before.Waiver=Stamp;
        }
        const bool Call=Kasper==3 && Way==2;
        assert(Before.BusCall()==Call && Before.OptionsNow().Count()==2+int(Stamp || Call));
        for (int Bus=1;Bus<=Before.OptionsNow().Count();++Bus)
        for (int Door:{1,2}) for (int Wait:{1,2}) for (int Fund:{1,2,3})
        {
            auto Bank=Before;
            assert(Bank.Record(Bus,true));
            const bool Cover=Bus==3 || (Way==2 && Bus==2);
            assert(Bank.FareCovered()==Cover && Bank.Page==55);
            // Дополнительный выезд к стадиону остаётся условием сбора БПАН.
            const int Amount=Fund==1 ? 2100000:Fund==2 ? 1500000:1950000;
            const int Cash=Amount-50000*(!Cover+(Door==2 && Show==2))-100000*(Wait==2);
            std::string Previous;
            for (int Help:{1,2})
            {
                auto B=Bank;
                assert(!B.Record(3,true) && B.Record(Help,true));
                assert(B.GuardStatement()==(Help==1) && B.Page==56);
                const std::string Message=B.Recall();
                assert(!Message.empty() && Message!=Previous);
                Previous=Message;
                assert(B.Record(Door,true) && B.Record(Wait,true));
                Reading Read;
                assert(Read.Decode(B.Encode()) && Read.Page==58 && Read.GuardStatement()==(Help==1));
                assert((std::string_view(Read.Recall()).find("Сторож")!=std::string_view::npos)==(Help==1));
                assert(Read.Record(1,true) && !Read.Record(3,false) && Read.Record(Fund,true));
                auto Past=Read.History();
                assert(Past.GarageDollars==Cash && Past.Bond==Trust::InSync && Past.Record==Profile::Clean);
                // На дату раздела денег. Дальнейшие события ещё могут изменить общак.
                const auto Bridge=Resolve(Vitya::Shoot,Decision::Swim,Past);
                assert(Bridge && (Bridge->Id==Ending::TwoYearsLater)==(Cash>=GarageTarget));
                ++Counts[{Help,Cover,Cash}];
                ++Runs;
                while (Read.Page>55) assert(Read.Undo());
                assert(Read.Encode()==Bank.Encode() && !Read.GuardStatement());
            }
        }
    }
    assert(Runs>1000);
    int AtBoundary=0;
    std::puts("pick55,fare_covered,cash59,routes,meets_target_at_split");
    for (const auto& [Key,N]:Counts)
    {
        const auto [Help,Cover,Cash]=Key;
        assert(Counts.at({3-Help,Cover,Cash})==N);
        if (Cash==GarageTarget) AtBoundary+=N;
        std::printf("%d,%d,%d,%d,%d\n",Help,Cover,Cash,N,Cash>=GarageTarget);
    }
    assert(AtBoundary>0);
    std::fprintf(stderr,"Bank ledger %d paths, %d exactly at target\n",Runs,AtBoundary);
}
