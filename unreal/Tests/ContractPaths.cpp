// №49 «Без копии». Из unreal/ — c++ -std=c++20 -O2 -UNDEBUG -I Source/Posadka35 Tests/ContractPaths.cpp
// Штамп, звонок Каспера и выбор Утюга — три независимых факта журнала.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Counts
{
    int Paths=0,Hall=0,Requests=0,Box=0,Van=0,Finals=0,TwoYears=0,Car=0;
    unsigned Mask=0;
};
Counts Ways[3][2][3][3]; // №49, печать, прямо/объезд/звонок, решение №54
int Loads=0,Denied=0,Undos=0,Longest=0;

bool Has(const char* Words,Text Part){return Text(Words).find(Part)!=Text::npos;}

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.CoinTake==B.CoinTake && A.BothNamed==B.BothNamed && A.Waiver==B.Waiver);
    assert(A.BusCall()==B.BusCall() && A.HallOffer()==B.HallOffer() && A.OpenBox()==B.OpenBox());
    assert(A.Friendship()==B.Friendship() && A.OptionsNow().Count()==B.OptionsNow().Count());
    assert(Text(A.Recall())==B.Recall());
    const auto P=A.History(),Q=B.History();
    assert(P.Bond==Q.Bond && P.Record==Q.Record && P.GarageDollars==Q.GarageDollars);
}

Reading Reload(const Reading& B)
{
    Reading Restored;
    const auto Bytes=B.Encode();
    Longest=std::max(Longest,int(Bytes.size()));
    assert(Bytes.size()<=128 && Restored.Decode(Bytes));
    Same(B,Restored);
    ++Loads;
    return Restored;
}

std::string Replace(const Reading& B,int N,char Tag)
{
    assert(N>=0 && N<B.Page);
    auto Bytes=B.Encode();
    Bytes[Bytes.size()-1-B.Page+N]=Tag;
    return Bytes;
}

void Reject(Reading B,int N,char Tag)
{
    const auto Old=B;
    assert(!B.Decode(Replace(B,N,Tag)));
    Same(B,Old);++Denied;
}

void Back(Reading B,const Reading& To)
{
    while (B.Page>To.Page) {assert(B.Undo());++Undos;}
    Same(B,To);
}

// В старом журнале нет оттиска по умолчанию. M/N/O занимают один
// байт, даже если все префиксы и обе записи о концерте уже на месте.
void Legacy()
{
    const auto Long=std::string("111133133113211111211112133233332")+std::string(61,'1')+".";
    Reading B;
    for (char Family:Text("CA")) for (auto Version:{"1/","2/1/","3/0E/"})
    {
        auto Prefix=std::string("P35")+Family+Version;
        if (*Version=='3') Prefix="R/K/E30/B29/L20/D28/S26/"+Prefix;
        const auto Old=Prefix+(*Version=='3' ? Long:std::string(94,'1')+".");
        if (*Version=='3') assert(Old.size()==128);
        assert(B.Decode(Old) && B.Encode()==Old && !B.Waiver);
        Reject(B,49,'O');
        for (int Sign:{1,2,3})
        {
            auto Bytes=Old;
            Bytes[Prefix.size()+45]='H';
            Bytes[Prefix.size()+48]='L';
            Bytes[Prefix.size()+49]=char('M'+Sign-1);
            assert(B.Decode(Bytes) && B.Encode()==Bytes && B.Finished() && B.Result());
            assert(B.Waiver && B.CoinMix() && B.BothNamed && B.Choice[49]==Sign);
            B=Reload(B);
            for (int I=0;I<B.Page;++I) if (I!=49) Reject(B,I,Bytes[Prefix.size()+49]);
            for (char Tag:Text("04KLP")) Reject(B,49,Tag);
            if (Sign==3) Reject(B,48,'2');
            Bytes[Prefix.size()+49]=char('0'+Sign);
            assert(B.Decode(Bytes) && B.Encode()==Bytes && !B.Waiver && B.Choice[49]==Sign);
            assert(B.Decode(Old) && !B.Waiver && !B.BothNamed && !B.CoinTake);
        }
    }
}

Reading Step(const Reading& Base,int Pick)
{
    constexpr Text Roles="UTBTUT";
    assert(Base.Page>=49 && Base.Page<=54 && Cards[Base.Page].Role==Roles[Base.Page-49]);
    auto Next=Base;
    assert(Next.Record(Pick,true));
    const bool Enter=Base.OptionsNow().Count()==1;
    for (int Hz:{30,60,120})
    {
        Rehearsal R;R.Book=Base;R.Open=true;
        auto Press=[&](bool Right,int Key,bool Confirm,bool Undo=false){
            return R.Step(1./Hz,true,false,Undo,Confirm,false,Key,true,Right);
        };
        assert(!Press(false,Pick,Enter));
        assert(!Press(true,Base.OptionsNow().Count()+1,false));
        assert(R.Book.Page==Base.Page && R.Book.Choice==Base.Choice);
        assert(Press(true,Enter ? 0:Pick,Enter));
        assert(R.Book.Choice==Next.Choice && R.Book.Waiver==Next.Waiver);
        assert(Press(true,0,false,true));
        assert(R.Book.Page==Base.Page && R.Book.Choice==Base.Choice && R.Book.Waiver==Base.Waiver);
    }
    return Next;
}

// Выручка №59 составляет 2,1 млн. В №57 уезжаем без Антона, в №63
// отдаём билеты бесплатно. Последние 50 тысяч зависят только от №54.
void Finish(const Reading& At55,bool Funded,Counts& Row)
{
    const auto Cash=Funded ? 2'000'000:1'950'000;
    static_assert(GarageTarget==2'000'000);
    auto Bank=At55;
    while (Bank.Page<66)
    {
        const int N=Bank.Page;
        assert(Bank.Record(N==57 || N==63 ? 2:1,true));
        assert(Bank.History().GarageDollars==(N<59 ? 0:Cash));
    }
    Bank=Reload(Bank);
    Back(Bank,At55);
    for (int Fights:{0,2,4})
    {
        auto B=Bank;
        while (B.Page<FinaleIndex)
        {
            const int N=B.Page;
            const bool Quarrel=(Fights>=2 && (N==66 || N==76)) || (Fights==4 && (N==90 || N==91));
            assert(B.Record(Quarrel ? 2:1,true));
        }
        const int Score=At55.Friendship()+4-2*Fights;
        const bool Split=Score<=-3,Violent=B.Choice[44]==2;
        const auto Past=B.History();
        assert(Past.GarageDollars==Cash && B.Friendship()==Score);
        assert(Past.Bond==(Split ? Trust::Split:Score>=4 ? Trust::InSync:Trust::Partners));
        assert((Past.Record==Profile::Violent)==Violent);
        for (int Captain:{1,2})
        {
            auto C=B;
            assert(C.Record(Captain,true));
            const int Count=Split || Captain==1 ? 3:2;
            assert(!C.Result() && C.OptionsNow().Count()==Count);
            for (int Last=1;Last<=Count;++Last)
            {
                auto D=C;
                assert(D.Record(Last,true) && D.Finished());
                const int Id=Split ? 7+Last:Captain==1 ? Last:Last==1 ? 4:Violent ? 5:
                    Funded && Score>=4 ? 7:6;
                const auto R=Reload(D).Result();
                assert(R && int(R->Id)==Id && Provisional(R->Id)==Split);
                assert(R->MoneyForCar==((Id==4 || Id==5) && Funded));
                assert(R->Adapted==(Split || (Id==6 && Funded)));
                assert(!D.Record(1,true));
                Back(D,C);
                Row.Mask|=1u<<(Id-1);
                ++Row.Finals;Row.TwoYears+=Id==7;Row.Car+=R->MoneyForCar;
            }
        }
    }
}

void Bus(const Reading& At53,const Reading& At49)
{
    for (int Ride:{1,2})
    {
        const auto A=Reload(Step(At53,Ride));
        const bool Call=A.Choice[37]==3 && Ride==2;
        const bool Seal=A.Waiver;
        assert(A.BusCall()==Call && A.OptionsNow().Count()==2+(Call || Seal));
        assert(Has(A.Recall(),"печатью")==(!Call && Seal));
        if (Call || Seal) assert(Has(A.OptionsNow().C,Call ? "Каспера":"Вике"));
        for (int Pick=1;Pick<=A.OptionsNow().Count();++Pick)
        {
            const auto B=Reload(Step(A,Pick));
            const bool Funded=Pick==3 || (Ride==2 && Pick==2);
            assert(Has(B.Recall(),"50 тысяч")==!Funded);
            assert(Has(B.Recall(),"Печать подлинная")==(Pick==3 && !Call));
            if (!Call && !Seal) Reject(B,54,'3');
            if (Pick==3 && !Call) Reject(B,49,char('0'+B.Choice[49]));
            if (Pick==3 && Call && !Seal) Reject(B,37,'1');
            if (Pick==3 && Call && Seal)
            {
                Reading JustOne;
                assert(JustOne.Decode(Replace(B,37,'1')) && !JustOne.BusCall() && JustOne.Waiver);
                assert(Has(JustOne.Recall(),"Печать подлинная"));
                assert(JustOne.Decode(Replace(B,49,char('0'+B.Choice[49]))) && JustOne.BusCall() && !JustOne.Waiver);
                assert(!Has(JustOne.Recall(),"Печать подлинная"));
            }
            Back(B,At49);
            auto& Row=Ways[B.Choice[49]-1][Seal][Call ? 2:Ride-1][Pick-1];
            ++Row.Paths;
            if (B.Extra(52))
            {
                Row.Hall+=B.HallOffer();
                Row.Requests+=B.HallOffer() && !B.CoinMix();
                Row.Box+=B.HonestWithMom();
                Row.Van+=!B.HonestWithMom() && B.Extra(47);
            }
            Finish(B,Funded,Row);
        }
    }
}

void Sign(const Reading& At49)
{
    assert(At49.Page==49 && At49.OptionsNow().Count()==2+At49.BothNamed);
    for (int Pick=1;Pick<=At49.OptionsNow().Count();++Pick) for (bool Seal:{false,true})
    {
        auto A=Step(At49,Pick);
        assert(!A.Waiver); // Читка сама по себе не ставит печать.
        A.Waiver=Seal;
        A=Reload(A);
        assert(A.Encode()[A.Encode().size()-2]==char((Seal ? 'M'-1:'0')+Pick));
        assert(A.Friendship()==At49.Friendship()+(Pick==2 ? -1:1));
        assert(Has(A.Recall(),Pick==1 ? "между друзьями":Pick==2 ? "от Вики":"нас тут двое"));
        Back(A,At49);
        if (Pick==3) Reject(A,48,char('0'+A.Choice[48]));
        if (!At49.BothNamed) Reject(A,49,Seal ? 'O':'3');
        assert(A.OptionsNow().Count()==3);
        for (int Extra:{2,3})
        {
            const auto Branch=Step(A,Extra);
            assert(Branch.Choice[50]==Extra && Branch.Waiver==Seal);
            assert(Branch.Friendship()==A.Friendship()-(Extra==2));
        }
        // Старый журнал с 1 в №50 не содержит обещания эфира.
        const auto B=Step(A,1);
        const bool Show=At49.CoinMix() || Pick==3;
        const bool Mom=At49.Choice[42]==1,Truck=At49.Choice[47]==3;
        const bool Invited=Show && !Mom && !Truck;
        assert(Has(B.Recall(),"ДК")==Invited);
        for (int Credits:{1,2})
        {
            const auto C=Step(B,Credits);
            const bool Hall=Invited && Credits==1;
            const bool Air=Credits==1 && (Mom || Truck || Show);
            assert(C.HallOffer()==Hall && C.OptionsNow().Count()==2+Air);
            if (Air)
            {
                const Text Title=Hall ? (At49.CoinMix() ? "Сдачу":"заявкам"):Mom ? "бокса":"фургона";
                assert(Has(C.OptionsNow().C,Title));
            }
            for (int Advance=1;Advance<=C.OptionsNow().Count();++Advance)
            {
                const auto D=Step(C,Advance);
                assert(D.OpenBox()==(Advance==3 && (Mom || Truck)));
                if (!Air) Reject(D,52,'3');
                if (Advance==3 && Hall && !D.CoinMix()) Reject(D,49,Seal ? 'M':'1');
                Bus(D,At49);
            }
        }
    }
}
}

int main()
{
    Legacy();
    for (int Kasper:{1,2,3}) for (int Mom:{1,2}) for (int Fight:{1,2})
    for (int Key:{1,2}) for (int Van:{1,2,3}) for (int Mix:{0,1,2}) for (bool Public:{false,true})
    {
        Reading B;
        while (B.Page<49)
        {
            const int N=B.Page;
            const int Pick=N==12 || N==22 ? 2:N==37 ? Kasper:N==42 ? Mom:N==44 ? Fight:
                N==45 ? Key:N==47 ? Van:N==48 && Mix==2 ? 2:1;
            assert(B.Record(Pick,true));
            if (N==45) B.CoinTake=Mix>0;
            if (N==48) B.BothNamed=Public;
        }
        assert(B.Friendship()==(Key==1 ? 1:-1) && B.CoinMix()==(Mix==2));
        Sign(Reload(B));
    }
    std::puts("sign49,waiver,detour53,bus_call,pick54,cash,paths,hall,requests,box,van,finals,two_years,car,ending_mask");
    int Paths=0,Finals=0,Secrets=0;
    for (int I=0;I<3;++I) for (int Seal:{0,1}) for (int Ride:{0,1,2}) for (int J=0;J<3;++J)
    {
        const auto& R=Ways[I][Seal][Ride][J];
        if (J==2 && !Seal && Ride!=2) {assert(!R.Paths);continue;}
        const bool Funded=J==2 || (Ride!=0 && J==1);
        assert(R.Paths && R.Hall && R.Box && R.Van && bool(R.Requests)==(I==2));
        assert(R.Mask==(Funded ? 0x3ffu:0x3bfu));
        assert(bool(R.TwoYears)==Funded && bool(R.Car)==Funded);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",I+1,Seal,Ride!=0,Ride==2,J+1,
            Funded ? 2000000:1950000,R.Paths,R.Hall,R.Requests,R.Box,R.Van,R.Finals,R.TwoYears,R.Car,R.Mask);
        Paths+=R.Paths;Finals+=R.Finals;Secrets+=R.TwoYears;
    }
    assert(Longest==128);
    std::fprintf(stderr,"ContractPaths: %d paths, %d finals, %d two-years, %d loads, %d undos, %d rejected, max %d bytes\n",
        Paths,Finals,Secrets,Loads,Undos,Denied,Longest);
}
