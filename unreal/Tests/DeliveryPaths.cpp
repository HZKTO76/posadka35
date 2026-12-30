// №35. Решения со стойками, показ во дворе и две площадки для эфира.
// Проверяем и старую книгу без префиксов, и все флаги до №32 включительно.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Rows=0,Routes=0,Finals=0,Denied=0,Reloads=0,Longest=0,Team=0;
int Air[3]{},Keys[3]{},Ends[3]{};

Reading Again(const Reading& B)
{
    const auto S=B.Encode();
    Longest=std::max(Longest,int(S.size()));
    Reading R;
    for (int I=0;I<2;++I)
    {
        assert(S.size()<=128 && R.Decode(S) && R.Choice==B.Choice && R.Page==B.Page);
        assert(R.Encode()==S && R.Relay32==B.Relay32);
        assert(std::string_view(R.Recall())==B.Recall());
        ++Reloads;
    }
    return R;
}

void Back(Reading V,const Reading& Before)
{
    while (V.Page>Before.Page) assert(V.Undo());
    assert(V.Choice==Before.Choice && V.Encode()==Before.Encode());
    assert(V.OptionsNow().Count()==Before.OptionsNow().Count());
}

void Options(Reading& B,int Count)
{
    const auto Saved=B.Encode();
    assert(B.OptionsNow().Count()==Count);
    for (int Bad:{-1,0,Count+1})
    {
        assert(!B.Record(Bad,true) && B.Encode()==Saved);
        std::string Invalid=Saved;
        Invalid.insert(Invalid.end()-1,char('0'+Bad));
        assert(!B.Decode(Invalid) && B.Encode()==Saved);
        ++Denied;
    }
}

Reading Start(bool Relay,int Guests)
{
    Reading B;
    while (B.Page<33)
    {
        const int N=B.Page;
        int Pick=1;
        if (N==4 || N==5 || N==25) Pick=3;
        if (N==12 || N==22 || N==32) Pick=2;
        if (Relay)
        {
            if (N==23) {B.WestPass=12;Pick=2;}
            if (N==27) {B.ShiftHelp=true;Pick=2;}
            if (N==26 || (N>=28 && N<=31)) Pick=3;
            if (N==29) B.DawnEcho=true;
            if (N==30) {B.StepsTogether=true;B.StepsLate=16;}
            if (N==31) B.DelightsPass=true;
            if (N==32) B.FairKey=true;
        }
        assert(B.Record(Pick,true));
    }
    B.Relay32=Relay;
    assert(B.HornExit() && B.Record(Guests,true) && B.Record(1,true));
    assert(Relay || B.Encode().starts_with("P35C1/"));
    Options(B,2+int(Relay && Guests==3));
    return Again(B);
}

int Finish(const Reading& B)
{
    assert(B.Page==82);
    auto V=B;
    while (V.Page<92)
        assert(V.Record(V.Choice[49]==2 && (V.Page==90 || V.Page==91) ? 2:1,true));
    int All=0;
    for (int Where:{1,2})
    {
        auto Place=V;
        assert(Place.Record(Where,true));
        for (int Last=1;Last<=Place.OptionsNow().Count();++Last)
        {
            auto Book=Place;
            assert(Book.Record(Last,true));
            auto Copy=Again(Book);
            const auto Result=Copy.Result();
            assert(Result && Book.Result() && Result->Id==Book.Result()->Id);
            assert(Provisional(Result->Id)==(B.Choice[49]==2));
            All|=1<<(int(Result->Id)-1);
            ++Finals;
            Back(Copy,B);
        }
    }
    return All;
}

// AirKind: 0 — без эфира, 1 — из бокса Мамы, 2 — из фургона.
// При наличии обеих площадок старый выбор номера 3 остаётся за боксом.
int Cross(const Reading& Offer,int AirKind,bool Key,int Run)
{
    auto B=Offer;
    const bool Broadcast=B.Extra(52);
    const int Source=Broadcast ? AirKind:0;
    assert(B.Page==53);
    if (Broadcast)
    {
        const auto Story=std::string_view(B.Recall());
        assert(Story.find(AirKind==2 ? "Открываю бокс":"Аванс собрали")!=Story.npos);
        ++Air[AirKind];
    }
    else ++Air[0];
    while (B.Page<81)
    {
        const int N=B.Page;
        // На одном маршруте промахиваемся в банке. Даже без стоек
        // новичок мог выйти на показ на машине брата и выручить у двери.
        if (N==57 && Run==1)
        {
            const auto Story=std::string_view(B.Recall());
            assert(Story.find(B.First(36) ? "Бпанчик":"сумок")!=Story.npos);
        }
        const bool Apart=Run==3 && (N==66 || N==76);
        assert(B.Record(N==59 ? (Run==1 ? 2:3):Apart || (Run==1 && N==56) ? 2:1,true));
    }
    const auto Money=Run==1 ? 1'550'000-(!B.First(36) ? 50'000:0):2'000'000;
    assert(B.History().GarageDollars==Money);
    B=Again(B);
    const bool Garage=Key && Broadcast;
    Options(B,2+int(Garage));
    int All=0;
    for (int Path=1;Path<=B.OptionsNow().Count();++Path)
    {
        auto After=B;
        assert(After.Record(Path,true));
        After=Again(After);
        if (Path==3)
        {
            const auto Story=std::string_view(After.Recall());
            assert(Garage && Source && Story.find("открыл бокс")!=Story.npos);
            ++Keys[Source];
        }
        const int Mask=Finish(After);
        Ends[Source]|=Mask;
        All|=Mask;
        ++Routes;
        Back(After,Offer);
    }
    return All;
}

void Follow(const Reading& Start35,int Order,int Show,int Mama,int Spare,int Sound,int Credits)
{
    const bool Crew=Order!=2 && Show==1;
    const int AirKind=Credits!=1 ? 0:Mama==1 ? 1:Sound==3 ? 2:0;
    const int From=Routes;
    int Mask=0;
    for (int Run:{0,1,2,3})
    {
        auto V=Start35;
        assert(V.Record(Order,true));
        const auto Stand=std::string_view(V.Recall());
        assert(Stand.find(Order==3 ? "Данка":Order==1 ? "твоих":"у забора")!=Stand.npos);
        assert(V.Record(Show,true));
        while (V.Page<47)
        {
            const int N=V.Page;
            assert(V.Record(N==42 ? Mama:N==44 && Run==2 ? 2:N==45 ? Spare:1,true));
        }
        V=Again(V);
        Options(V,2+int(Crew));
        if (Crew) assert(std::string_view(V.OptionsNow().C).find("Бпанчика")!=std::string_view::npos);
        assert(V.Record(Sound,true));
        assert((std::string_view(V.Recall()).find("Бпанчик")!=std::string_view::npos)==(Sound==3));
        while (V.Page<52) assert(V.Record(V.Page==51 ? Credits:V.Page==49 && Run==3 ? 2:1,true));
        V=Again(V);
        Options(V,2+int(AirKind!=0));
        if (AirKind)
        {
            const auto Label=std::string_view(V.OptionsNow().C);
            assert(Label.find(AirKind==2 ? "фургона":"Мамы")!=Label.npos);
        }
        else if (Credits==2) assert(std::string_view(V.Recall()).find("сняли свои дорожки")!=std::string_view::npos);
        for (int Payment=1;Payment<=V.OptionsNow().Count();++Payment)
        {
            auto Deal=V;assert(Deal.Record(Payment,true));
            Deal=Again(Deal);
            Mask|=Cross(Deal,AirKind,Spare==1,Run);
            Back(Deal,V);
        }
        Back(V,Start35);
    }
    assert(Mask==1023);
    Team+=int(Sound==3);
    ++Rows;
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",
        Start35.Relay32,Start35.Choice[33],Order,Show,Mama,Spare,Sound,Credits,AirKind,
        AirKind!=0 && Spare==1,Routes-From,Mask);
}
}

int main()
{
    std::puts("relay32,guests33,order35,show36,mama42,key45,sound47,credits51,source52,garage81,routes,ending_mask");
    for (bool Relay:{false,true}) for (int Guests:{1,2,3})
    {
        const auto B=Start(Relay,Guests);
        for (int Order=1;Order<=B.OptionsNow().Count();++Order)
        for (int Show:{1,2}) for (int Mama:{1,2}) for (int Spare:{1,2})
        for (int Sound=1;Sound<=(Order!=2 && Show==1 ? 3:2);++Sound)
        for (int Credits:{1,2}) Follow(B,Order,Show,Mama,Spare,Sound,Credits);
    }
    assert(Ends[0]==1023 && Ends[1]==1023 && Ends[2]==1023 && !Keys[0] && Keys[1] && Keys[2]);
    std::fprintf(stderr,"DeliveryPaths: %d histories, %d crew rescues, %d box / %d van broadcasts, "
        "%d box / %d van keys, %d paths, %d endings, masks %x/%x/%x, %d rejected, %d loads, max %d bytes\n",
        Rows,Team,Air[1],Air[2],Keys[1],Keys[2],Routes,Finals,Ends[0],Ends[1],Ends[2],Denied,Reloads,Longest);
}
