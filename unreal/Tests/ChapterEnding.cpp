// Из unreal/. Два ввода в разное время, без запуска движка.
// c++ -std=c++20 -O2 -UNDEBUG Tests/ChapterEnding.cpp -o /tmp/chapter-ending
// /tmp/chapter-ending > /tmp/chapter-ending.csv
#include "../Source/Posadka35/PosadkaChapterEnding.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaChapters;
static_assert(GarageTarget==2'000'000);
static_assert(!Resolve(Vitya::Deal,Decision::Swim,{}));
static_assert(!Resolve(Vitya::Shoot,Decision::StayDown,{}));
static_assert(!Resolve(Vitya::Deal,Decision::Surrender,{Trust::Split}));
static_assert(!Resolve(Vitya::Shoot,Decision::CoverUtyug,{Trust::InSync}));
static_assert(!Resolve(Vitya::Shoot,Decision::Swim,{Trust::InSync,Profile::Clean,-1}));
static_assert(!Resolve(Vitya::Deal,Decision::Surrender,{Trust::Partners,Profile(9)}));
static_assert(Choices(Vitya(9),Trust::Split).empty() && Choices(Vitya::Shoot,Trust(9)).empty());
static_assert(Resolve(Vitya::Shoot,Decision::Swim,{Trust::InSync})->Id==Ending::TakeBlame);
static_assert(Resolve(Vitya::Shoot,Decision::Swim,
    {Trust::InSync,Profile::Clean,std::numeric_limits<std::int64_t>::max()})->Id==Ending::TwoYearsLater);

// Время искусственных нажатий относится только к тесту. В игре выбор
// не ограничен частотой кадров. Номер ответа относится к текущей сцене.
Outcome Replay(int Hz,Facts Past,Vitya First,std::size_t Button)
{
    std::span<const Decision> Menu;
    for (int Frame=0;Frame<Hz;++Frame)
    {
        if (Frame*1000<173*Hz) continue;
        if (Menu.empty()) Menu=Choices(First,Past.Bond);
        if (Frame*1000<829*Hz) continue;
        assert(Button<Menu.size());
        const auto Final=Resolve(First,Menu[Button],Past);
        assert(Final);
        return Final.value();
    }
    std::abort();
}

void Check(int Hz)
{
    constexpr Decision All[]={Decision::Surrender,Decision::StayDown,Decision::Defend,Decision::Charge,
        Decision::Swim,Decision::LeaveAlone,Decision::CoverUtyug,Decision::GoSeparateWays};
    std::array<int,11> Counts{};
    int Valid=0,Rejected=0;
    for (auto First:{Vitya::Deal,Vitya::Shoot}) for (auto Bond:{Trust::Partners,Trust::InSync,Trust::Split})
    for (auto Record:{Profile::Clean,Profile::Violent}) for (int Cash:{1'999'999,2'000'000,2'000'001})
    {
        const Facts Past{Bond,Record,Cash};
        const bool Split=Bond==Trust::Split,Funded=Cash>=2'000'000;
        const auto Menu=Choices(First,Bond);
        const bool Tower=First==Vitya::Deal;
        assert(Menu.size()==(Split || Tower ? 3u:2u));
        for (auto D:All)
        {
            const auto Button=std::find(Menu.begin(),Menu.end(),D);
            const auto Result=Resolve(First,D,Past);
            if (Button==Menu.end())
            {
                assert(!Result);
                ++Rejected;
                continue;
            }
            const auto Index=std::size_t(Button-Menu.begin());
            const auto End=Replay(Hz,Past,First,Index);
            assert(Result && Result->Id==End.Id && End.MoneyForCar==Result->MoneyForCar &&
                   Result->Adapted==End.Adapted);
            // Таблица сценария. Дополнительный доллар ровно на пороге
            // меняет исход 6 только у сыгравшихся друзей с чистым профилем.
            const int Swim=Record==Profile::Violent ? 5 : (Bond==Trust::InSync && Funded ? 7:6);
            const int Expected=Split ? 8+int(Index) : Tower ? 1+int(Index) : Index==0 ? 4:Swim;
            assert(int(End.Id)==Expected && Provisional(End.Id)==Split);
            assert(End.MoneyForCar==((Expected==4 || Expected==5) && Funded));
            assert(End.Adapted==(Split || (Expected==6 && Funded)));
            const std::string_view Text=Epilogue(End);
            assert(*Prompt(D) && *Title(End.Id) && !Text.empty());
            assert((Text.find("Общак")!=Text.npos)==End.MoneyForCar);
            ++Counts[Expected];
            ++Valid;
            std::printf("%d,%s,%s,%s,%d,%zu,%d,%d,%d,%d,\"%s\",\"%s\",\"%s\"\n",Hz,
                Tower ? "башня после сделки":"мост после выстрела",
                Split ? "распад":Bond==Trust::InSync ? "Спелись":"напарники",
                Record==Profile::Clean ? "чистый":"жестокий",Cash,Index+1,Expected,
                int(End.MoneyForCar),int(End.Adapted),int(Provisional(End.Id)),
                Prompt(D),Title(End.Id),Epilogue(End));
        }
    }
    assert((Counts==std::array<int,11>{0,12,12,12,12,6,4,2,12,12,12}));
    assert(Valid==96 && Rejected==192);
    std::fprintf(stderr,"%d Hz: %d valid, %d invalid, 7 endings + 3 provisional\n",Hz,Valid,Rejected);
}
}

int main()
{
    std::puts("hz,route,trust,profile,garage_usd,button,id,money_for_car,adapted,provisional,action,title,epilogue");
    for (int Hz:{30,60,120}) Check(Hz);
    return std::fflush(stdout)==0 ? 0:1;
}
