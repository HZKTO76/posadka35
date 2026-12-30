// №38 «По чеку». Для каждого входа через Каспера проходим рынок,
// встречу, проверку у Халифакса, сцену и обе развилки конвоя.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Routes=0,Loads=0,Reverts=0,Refused=0,Outcomes=0,Bytes=0;
int Copy=0,Bell=0,Cash=0,Letters=0,Recording=0;
unsigned Inputs=0;

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.History().GarageDollars==B.History().GarageDollars && A.Friendship()==B.Friendship());
    assert(std::string_view(A.Recall())==B.Recall());
    auto U=A.OptionsNow(),V=B.OptionsNow();
    assert(U.Count()==V.Count());
    for (int I=1;I<=U.Count();++I) assert(std::string_view(U.Label(I))==V.Label(I));
}

Reading Restore(const Reading& B)
{
    Reading R;
    const auto S=B.Encode();
    assert(S.size()<=128 && R.Decode(S));
    Same(B,R);
    Bytes=std::max(Bytes,int(S.size()));
    ++Loads;
    return R;
}

// При подмене раннего решения поздний выбор может стать недоступным.
// В этом случае загрузка не затирает текущую попытку.
void Tamper(Reading& B,int N,int Pick)
{
    assert(N<=B.Page && (N==B.Page || B.Choice[N]!=Pick));
    const auto Previous=B;
    auto S=B.Encode();
    if (N==B.Page) S.insert(S.end()-1,char('0'+Pick));
    else S[S.size()-1-B.Page+N]=char('0'+Pick);
    assert(!B.Decode(S));
    Same(Previous,B);
    ++Refused;
}

void Back(Reading B,const Reading& Earlier)
{
    while (B.Page>Earlier.Page) assert(B.Undo());
    Same(B,Earlier);
    Same(Restore(B),Earlier);
    ++Reverts;
}

void Contains(std::string_view Text,std::string_view Fragment)
{
    assert(Text.find(Fragment)!=std::string_view::npos);
}

int Finish(const Reading& Market,int Run)
{
    Reading B=Market;
    while (B.Page<92)
    {
        const int N=B.Page;
        // В №54 фиксируем автобус с платой. Уровень общака «Спелись»
        // на мосту проверяется ровно на пороге и ниже него.
        const bool Angry=N==44 && Run==2;
        const bool Silent=(N==45 || N==49) && Run>=3;
        const bool Split=Run==3 && (N==66 || N==76 || N==90 || N==91);
        const int Pick=N==59 ? (Run==1 ? 2:3):Angry || Silent || Split ? 2:1;
        assert(B.Record(Pick,true));
    }
    B=Restore(B);
    const auto Facts=B.History();
    assert(Facts.GarageDollars==(Run==1 ? 1'550'000:GarageTarget));
    assert(Facts.Bond==(Run==3 ? Trust::Split:Run==4 ? Trust::Partners:Trust::InSync));
    assert(Facts.Record==(Run==2 ? Profile::Violent:Profile::Clean));
    assert(!B.Result());
    int Mask=0;
    for (int VityaChoice:{1,2})
    {
        auto Last=B;
        assert(Last.Record(VityaChoice,true));
        Last=Restore(Last);
        const int Count=Run==3 || VityaChoice==1 ? 3:2;
        assert(Last.OptionsNow().Count()==Count);
        for (int Pick=1;Pick<=Count;++Pick)
        {
            auto End=Last;
            assert(End.Record(Pick,true) && End.Finished());
            End=Restore(End);
            const auto Result=End.Result();
            assert(Result && Provisional(Result->Id)==(Run==3));
            const auto Expected=Run==3 ? 7+Pick:VityaChoice==1 ? Pick:Pick==1 ? 4:
                Run==2 ? 5:Run==0 ? 7:6;
            assert(int(Result->Id)==Expected);
            assert(Result->MoneyForCar==((Expected==4 || Expected==5) && Run!=1));
            Mask|=1<<(Expected-1);
            ++Outcomes;
            Back(End,Market);
        }
    }
    return Mask;
}

void Finals(const Reading& B)
{
    assert(B.Page==42);
    const int Start=Outcomes;
    int Mask=0;
    for (int Run=0;Run<5;++Run) Mask|=Finish(B,Run);
    assert(Mask==0x3ff && Outcomes-Start==26);
    const int Offer=B.Choice[38],Clue=B.Choice[37];
    Inputs|=1u<<((Clue-1)*2+Offer-1);
    Copy+=Offer==2 && B.Choice[40]==2;
    Bell+=Offer==3 && B.Choice[40]==2;
    Cash+=B.Extra(41) && Clue==2;
    Letters+=B.Extra(41) && Clue!=2 && Offer==2;
    Recording+=B.Extra(41) && Offer==3;
    ++Routes;
    std::printf("%d,%d,%d,%d,%d,%d,%d,%x\n",B.Choice[2],Clue,Offer,
        B.Choice[39],B.Choice[40],B.Choice[41],Outcomes-Start,Mask);
}

void Market(Reading B)
{
    const int N=B.Page,Clue=B.Choice[37],Offer=B.Choice[38];
    const bool Pair=B.Choice[40]==2;
    // Возврат имеет приоритет над копией оценки даже после сверки
    // на №40. Это по-прежнему тот же выбор из старого журнала.
    int Count=0;
    const auto O=B.OptionsNow();
    switch (N)
    {
    case 37: Count=B.Choice[2]==2 ? 2:3;break;
    case 38:
        Count=Clue==3 ? 3:2;
        Contains(B.Recall(),Clue==1 ? "термос":Clue==2 ? "возврата":"автобус");
        if (Clue==3) Contains(O.C,"джингл");
        break;
    case 39:
        Count=Clue==1 ? 3:2;
        Contains(B.Recall(),Offer==1 ? "до шести":Offer==2 ? "копию оценки":"звон без бита");
        if (Clue==1) Contains(O.C,"термос");
        break;
    case 40:
        Count=Offer==1 ? 1:2;
        Contains(B.Recall(),B.First(39) ? "сама дала":B.Extra(39) ? "голос Каспера":"Рома");
        if (Offer==1) assert(!O.B);
        else Contains(O.B,Offer==2 ? "на копии":"чистый звон");
        break;
    case 41:
        Count=Clue==2 || Pair ? 3:2;
        if (Pair) Contains(B.Recall(),Offer==2 ? "серийный номер":"скрип двери");
        else assert(std::string_view(B.Recall()).empty());
        if (Count==3) Contains(O.C,Clue==2 ? "возврат":Offer==2 ? "печати":"дубли");
        break;
    case 42:
        Contains(B.Recall(),B.First(41) ? "пить чай":!B.Extra(41) ? "в мешапе":
            Clue==2 ? "поддельный возврат":Offer==2 ? "три одинаковые печати":"узнала звон");
        Finals(B);
        return;
    default: assert(false);
    }
    assert(O.Count()==Count);
    for (const int Bad:{0,Count+1})
    {
        const auto Prior=B;
        assert(!B.Record(Bad,true));
        Same(Prior,B);
        Tamper(B,N,Bad);
    }
    for (int Pick=1;Pick<=Count;++Pick)
    {
        auto Next=B;
        assert(Next.Record(Pick,true));
        Next=Restore(Next);
        if (N==37 && Pick==3) Tamper(Next,2,2);
        if (N==38 && Pick==3) Tamper(Next,37,1);
        if (N==39 && Pick==3) Tamper(Next,37,2);
        if (N==40 && Pick==2) Tamper(Next,38,1);
        if (N==41 && Pick==3)
        {
            if (Clue!=2) Tamper(Next,40,1);
            else if (!Pair) Tamper(Next,37,1);
        }
        Market(Next);
        Back(Next,B);
    }
}
}

int main()
{
    std::puts("past2,kiosk37,offer38,shop39,compare40,stage41,finals,ending_mask");
    for (int Past:{1,2,3})
    {
        Reading B;
        while (B.Page<37)
        {
            const int N=B.Page;
            if (Past==3 && N==22) B.WestPass=15;
            if (Past==3 && N==32) B.Relay32=true;
            assert(B.Record(N==2 ? Past:N==12 || N==22 ? 2:1,true));
        }
        Market(Restore(B));
    }
    // Чай 21 маршрут, отмена 18, место в команде ещё 24 при двух
    // из трёх решений №2. Все семь сочетаний №37 и №38 достижимы.
    assert(Inputs==127 && Routes==3*(21+18)+2*24 && Outcomes==Routes*26);
    assert(Copy && Bell && Cash && Letters && Recording);
    std::fprintf(stderr,"MarketPaths: %d histories, %d copies, %d bells, %d refunds, %d stamps, "
        "%d recordings, %d endings, %d refused, %d loads, %d undo checks, max %d bytes\n",
        Routes,Copy,Bell,Cash,Letters,Recording,Outcomes,Refused,Loads,Reverts,Bytes);
}
