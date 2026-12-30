// №37 «Пока тёплая». Связи киоска, рынка, кассы и автобуса.
// Из unreal/ с C++20. В stdout только компактная матрица последствий.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Rows=0,Finals=0,Rejected=0,Loads=0,Undos=0,Longest=0;
int Tea=0,Refund=0,Bus=0,Exact=0;

Reading Again(const Reading& Book)
{
    const auto Save=Book.Encode();
    Longest=std::max(Longest,int(Save.size()));
    Reading Copy;
    assert(Save.size()<=128 && Copy.Decode(Save));
    assert(Copy.Page==Book.Page && Copy.Choice==Book.Choice && Copy.Encode()==Save);
    assert(Copy.OptionsNow().Count()==Book.OptionsNow().Count());
    assert(std::string_view(Copy.Recall())==Book.Recall());
    ++Loads;
    return Copy;
}

void Back(Reading Book,const Reading& Before)
{
    while (Book.Page>Before.Page) assert(Book.Undo());
    assert(Book.Encode()==Before.Encode() && Book.Choice==Before.Choice);
    assert(Book.OptionsNow().Count()==Before.OptionsNow().Count());
    ++Undos;
}

void Deny(Reading& Book,const std::string& Bad)
{
    const auto Before=Book.Encode();
    assert(!Book.Decode(Bad) && Book.Encode()==Before);
    ++Rejected;
}

void Check(Reading& B,int Count)
{
    const auto Saved=B.Encode();
    assert(B.OptionsNow().Count()==Count);
    for (int Pick:{-1,0,Count+1})
    {
        assert(!B.Record(Pick,true) && B.Encode()==Saved);
        auto Bad=Saved;
        Bad.insert(Bad.end()-1,char('0'+Pick));
        Deny(B,Bad);
    }
}

// Подменяем раннюю развилку, оставляя её позднее следствие в журнале.
void BreakLink(Reading& B,int Page,int Changed)
{
    auto Bad=B.Encode();
    assert(Page<B.Page && B.Choice[Page]!=Changed);
    Bad[Bad.size()-1-B.Page+Page]=char('0'+Changed);
    Deny(B,Bad);
}

void Recall(const Reading& B,const char* Word)
{
    assert(std::string_view(B.Recall()).find(Word)!=std::string_view::npos);
}

Reading Start(int Past,int Order,int Show)
{
    Reading B;
    while (B.Page<33)
    {
        const int N=B.Page;
        assert(B.Record(N==2 ? Past:N==12 || N==22 ? 2:1,true));
    }
    // Исполненный вдвоём сигнал №32 и выход через пандус открывают заём Данка.
    B.Relay32=Order==3;
    assert(B.Record(B.Relay32 ? 3:1,true) && B.Record(1,true));
    Check(B,B.Relay32 ? 3:2);
    assert(B.Record(Order,true));
    Recall(B,Order==1 ? "твоих":Order==2 ? "машине брата":"Данка");
    if (Order==3) BreakLink(B,33,1);
    assert(B.Record(Show,true));
    Recall(B,Show==2 ? "афиши":Order==2 ? "машины брата":"лучший кадр");
    Check(B,Past==2 ? 2:3);
    return Again(B);
}

int Finish(const Reading& Bank)
{
    auto B=Again(Bank);
    const auto Facts=B.History();
    assert(!B.Result() && B.Page==92);
    int Mask=0;
    for (int Where:{1,2})
    {
        auto Place=B;
        assert(Place.Record(Where,true));
        const bool Apart=Facts.Bond==Trust::Split;
        Check(Place,Apart || Where==1 ? 3:2);
        for (int Pick=1;Pick<=Place.OptionsNow().Count();++Pick)
        {
            auto End=Place;
            assert(End.Record(Pick,true) && End.Finished());
            auto Copy=Again(End);
            const auto Result=Copy.Result();
            assert(Result && End.Result() && Result->Id==End.Result()->Id);
            assert(Provisional(Result->Id)==Apart);
            if (!Apart && Where==2 && Pick==2)
            {
                const auto Expected=Facts.Record==Profile::Violent ? Ending::FailedSwim:
                    Facts.Bond==Trust::InSync && Facts.GarageDollars>=GarageTarget ?
                    Ending::TwoYearsLater:Ending::TakeBlame;
                assert(Result->Id==Expected);
            }
            Mask|=1<<(int(Result->Id)-1);
            ++Finals;
            Back(Copy,B);
        }
    }
    return Mask;
}

void Follow(const Reading& Market,int Yard,int Timetable)
{
    const bool Free=Yard==2 && Timetable!=1;
    int Mask=0;
    const int Previous=Finals;
    // Пять продолжений. Общак на границе, промах у двери, драка,
    // распад дуэта и дружба, которой не хватило до «Спелись».
    for (int Run=0;Run<5;++Run)
    {
        auto B=Market;
        while (B.Page<53)
        {
            const int N=B.Page;
            const bool Fight=N==44 && Run==2;
            const bool Disagree=(N==45 || N==49) && Run>=3;
            assert(B.Record(Fight || Disagree ? 2:1,true));
        }
        assert(B.Record(Yard,true));
        Check(B,B.Extra(37) && Yard==2 ? 3:2);
        if (Timetable==3) assert(std::string_view(B.OptionsNow().C).find("Каспера")!=std::string_view::npos);
        assert(B.Record(Timetable,true));
        if (Timetable==3) {BreakLink(B,53,1);BreakLink(B,37,1);}
        Recall(B,Free ? "Автобус уехал":"50 тысяч");
        B=Again(B);
        while (B.Page<92)
        {
            const int N=B.Page;
            if (N==57 && Run==1) Recall(B,B.First(36) ? "Бпанчик":"сумок");
            const bool Split=Run==3 && (N==66 || N==76 || N==90 || N==91);
            const int Choice=N==59 ? (Run==1 ? 2:3):Split || (Run==1 && N==56) ? 2:1;
            assert(B.Record(Choice,true));
        }
        const auto Total=(Run==1 ? 1'600'000:2'050'000)-(Free ? 0:50'000)-
                         (Run==1 && !B.First(36) ? 50'000:0);
        assert(B.History().GarageDollars==Total);
        assert(B.History().Bond==(Run==3 ? Trust::Split:Run==4 ? Trust::Partners:Trust::InSync));
        Exact+=Total==GarageTarget;
        Mask|=Finish(B);
        Back(B,Market);
    }
    assert(Mask==1023);
    Tea+=Market.Extra(39);
    Refund+=Market.Extra(41);
    Bus+=Timetable==3;
    ++Rows;
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",Market.Choice[2],Market.Choice[35],Market.Choice[36],
        Market.Choice[37],Market.Choice[39],Market.Choice[41],Yard,Timetable,Free ? 0:50000,Finals-Previous,Mask);
}

void Kiosk(const Reading& Before,int Choice)
{
    auto B=Before;
    assert(B.Page==37 && B.Record(Choice,true));
    if (Choice==3) BreakLink(B,2,2);
    Recall(B,Choice==1 ? "термос":Choice==2 ? "возврата":"автобус");
    assert(B.Record(1,true));
    Check(B,Choice==1 ? 3:2);
    for (int Ask=1;Ask<=B.OptionsNow().Count();++Ask)
    {
        auto Shop=Again(B);
        assert(Shop.Record(Ask,true));
        if (Ask==3) BreakLink(Shop,37,2);
        Recall(Shop,Ask==3 ? "голос Каспера":Ask==1 ? "сама дала":"Рома");
        assert(Shop.Record(1,true));
        Check(Shop,Choice==2 ? 3:2);
        for (int Stage=1;Stage<=Shop.OptionsNow().Count();++Stage)
        {
            auto Show=Again(Shop);
            assert(Show.Record(Stage,true));
            if (Stage==3) BreakLink(Show,37,1);
            Recall(Show,Stage==3 ? "поддельный возврат":Stage==1 ? "пить чай":"мешапе");
            Show=Again(Show);
            for (int Yard:{1,2}) for (int BusPlan=1;BusPlan<=(Choice==3 && Yard==2 ? 3:2);++BusPlan)
                Follow(Show,Yard,BusPlan);
            Back(Show,Shop);
        }
        Back(Shop,B);
    }
    Back(B,Before);
}
}

int main()
{
    std::puts("past2,order35,show36,kiosk37,shop39,stage41,yard53,bus54,fee,finals,ending_mask");
    for (int Past:{1,2,3}) for (int Order:{1,2,3}) for (int Show:{1,2})
    {
        auto B=Start(Past,Order,Show);
        for (int Choice=1;Choice<=B.OptionsNow().Count();++Choice) Kiosk(B,Choice);
    }
    assert(Tea && Refund && Bus && Exact);
    std::fprintf(stderr,"WarmPaths: %d histories, %d tea, %d refund, %d bus, %d endings, %d at threshold, "
        "%d rejected, %d loads, %d undo checks, max %d bytes\n",Rows,Tea,Refund,Bus,Finals,Exact,Rejected,Loads,Undos,Longest);
}
