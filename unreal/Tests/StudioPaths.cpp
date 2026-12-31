// №51 «Доля за работу». Публичное извинение, эфир, помощь соперникам и финал.
// Из unreal/ — c++ -std=c++20 -O2 -UNDEBUG -ISource/Posadka35 Tests/StudioPaths.cpp
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Counts
{
    int Paths=0,Box=0,Van=0,Hall=0,Lift=0,Gate=0,Finals=0,Reunion=0,Partners=0;
    unsigned Mask=0;
};
Counts Rows[3][3];
int Loads=0,Rejected=0,Undos=0;

bool Has(const char* Phrase,Text Word){return Phrase && Text(Phrase).find(Word)!=Text::npos;}

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.CrewCredit()==B.CrewCredit() && A.CrewLift()==B.CrewLift());
    assert(A.OpenBox()==B.OpenBox() && A.HallOffer()==B.HallOffer());
    assert(A.Friendship()==B.Friendship() && A.History().Bond==B.History().Bond);
    assert(A.OptionsNow().Count()==B.OptionsNow().Count() && Text(A.Recall())==B.Recall());
}

Reading Load(const Reading& A)
{
    Reading B;
    assert(A.Encode().size()<=128 && B.Decode(A.Encode()));
    Same(A,B);++Loads;
    return B;
}

std::string Change(const Reading& A,int Page,int Pick)
{
    assert(Page>=0 && Page<A.Page);
    auto Bytes=A.Encode();
    Bytes[Bytes.size()-1-A.Page+Page]=char('0'+Pick);
    return Bytes;
}

void Refuse(Reading B,int Page,int Pick)
{
    const auto Before=B;
    assert(!B.Decode(Change(B,Page,Pick)));
    Same(B,Before);++Rejected;
}

void Back(Reading A,const Reading& Before)
{
    while (A.Page>Before.Page) {assert(A.Undo());++Undos;}
    Same(A,Before);
}

Reading Select(const Reading& A,int Pick)
{
    auto B=A;
    assert(!B.Record(0,true) && !B.Record(A.OptionsNow().Count()+1,true));
    Same(A,B);
    assert(B.Record(Pick,true));
    B=Load(B);Back(B,A);
    return B;
}

// У одинаковых журналов меняем только №51. В одном Царёв назвал команду,
// в другом ещё и извинился. На мосту третья кнопка исчезает при −3 → −2.
void Compare(const Reading& Apology,int Score,Counts& Row)
{
    Reading Credit;
    assert(Credit.Decode(Change(Apology,51,1)) && Credit.Friendship()==Score-1);
    assert(Credit.CrewLift()==Apology.CrewLift() && Credit.OpenBox()==Apology.OpenBox());
    assert(Credit.History().GarageDollars==Apology.History().GarageDollars);
    assert(Credit.Result() && Apology.Result());
    if (Score==4 && Credit.History().Record==Profile::Clean)
    {
        assert(Credit.History().Bond==Trust::Partners && Apology.History().Bond==Trust::InSync);
        assert(Credit.Result()->Id==Ending::TakeBlame && Apology.Result()->Id==Ending::TwoYearsLater);
        ++Row.Reunion;
    }
    if (Score==-2)
    {
        assert(Credit.History().Bond==Trust::Split && Apology.History().Bond==Trust::Partners);
        assert(Credit.Result()->Id==Ending::CoverUtyug && !Provisional(Apology.Result()->Id));
        auto Apart=Credit;
        assert(Apart.Undo() && Apart.OptionsNow().Count()==3 && Apart.Record(3,true));
        assert(Apart.Result() && Apart.Result()->Id==Ending::GoSeparateWays);
        Refuse(Apart,51,3);
        ++Row.Partners;
    }
}

void Endings(const Reading& B,int Score,Counts& Row)
{
    assert(B.Page==FinaleIndex);
    const bool Split=Score<=-3,Hurt=B.Choice[44]==2;
    const auto FactsNow=B.History();
    assert(B.Friendship()==Score && FactsNow.GarageDollars==GarageTarget);
    assert(FactsNow.Bond==(Split ? Trust::Split:Score>=4 ? Trust::InSync:Trust::Partners));
    assert(FactsNow.Record==(Hurt ? Profile::Violent:Profile::Clean));
    for (int Captain:{1,2})
    {
        auto C=B;
        assert(C.Record(Captain,true) && !C.Result());
        const int Count=Captain==1 || Split ? 3:2;
        assert(C.OptionsNow().Count()==Count && !C.Record(Count+1,true));
        for (int Last=1;Last<=Count;++Last)
        {
            auto D=C;
            assert(D.Record(Last,true) && D.Finished());
            D=Load(D);
            const auto Result=D.Result();
            const int Id=Split ? Last+7:Captain==1 ? Last:Last==1 ? 4:Hurt ? 5:Score>=4 ? 7:6;
            assert(Result && int(Result->Id)==Id && Provisional(Result->Id)==Split);
            assert(Result->MoneyForCar==(Id==4 || Id==5));
            assert(Result->Adapted==(Id==6 || Split));
            ++Row.Finals;Row.Mask|=1u<<(Id-1);
            if (D.Extra(51) && Captain==2 && Last==2) Compare(D,Score,Row);
            Back(D,C);
        }
    }
}

// «Подъёмник» требует оставленного дежурному ключа, титров и инструмента.
// Старый сигнал №12 важнее записи ворот, даже когда обе возможности открыты.
void Garage(const Reading& At53,Counts& Row)
{
    const bool Lift=At53.Choice[45]==3 && At53.Choice[51]!=2 && At53.Choice[52]!=2;
    auto B=At53;
    while (B.Page<67)
    {
        const int N=B.Page;
        assert(B.Record(N==53 || N==54 || N==57 || N==63 ? 2:1,true));
    }
    B=Load(B);
    assert(B.CrewLift()==Lift && B.OptionsNow().Count()==2+Lift);
    assert(Has(B.Recall(),"Подъёмник")==Lift && Has(B.OptionsNow().C,"соперников")==Lift);
    if (B.Extra(45) && !Lift) assert(Has(B.Recall(),B.Choice[51]==2 ? "титров":"залоге"));
    Row.Lift+=Lift;
    for (int Pick=1;Pick<=2+Lift;++Pick)
    {
        const auto C=Select(B,Pick);
        const bool Gate=Pick==3 && !B.Extra(12);
        assert(C.OptionsNow().Count()==2+(Pick==3 || B.Extra(12)));
        assert(Has(C.OptionsNow().C,"воротам")==Gate);
        if (!Lift) Refuse(C,67,3);
        if (Pick==3)
        {
            Refuse(C,45,1);Refuse(C,52,2);
            if (B.Choice[52]!=3) Refuse(C,51,2);
            const auto D=Select(C,3);
            assert(Has(D.Recall(),Gate ? "ворота":"бубенца"));
            if (Gate) Refuse(D,67,1);
            Row.Gate+=Gate;
            Back(D,At53);
        }
    }
    // Счёт на №66 уже поднялся на единицу. Меняем только последние три ссоры.
    for (int Conflicts=0;Conflicts<=3;++Conflicts)
    {
        auto D=B;
        while (D.Page<FinaleIndex)
        {
            const int N=D.Page;
            const bool Fight=(N==76 && Conflicts>=1) || (N==90 && Conflicts>=2) || (N==91 && Conflicts==3);
            const bool Help=Lift && (N==67 || N==68);
            assert(D.Record(Help ? 3:Fight ? 2:1,true));
        }
        Endings(D,At53.Friendship()+4-2*Conflicts,Row);
    }
}

void Studio(const Reading& A)
{
    const int Answer=A.Choice[50];
    const bool Hurt=Answer==2,Mom=A.Choice[42]!=2,Van=A.Extra(47);
    assert(A.Page==51 && A.OptionsNow().Count()==2+Hurt);
    assert(Has(A.OptionsNow().C,"извиниться")==Hurt && Has(A.Recall(),"При ней")==Hurt);
    for (int Pick=1;Pick<=2+Hurt;++Pick)
    {
        auto& Row=Rows[Answer-1][Pick-1];
        const auto B=Select(A,Pick);
        assert(B.Friendship()==A.Friendship()+(Pick==3) && B.CrewCredit()==(Pick!=2));
        assert(Has(B.Recall(),"Теперь верю")==bool(Pick==3));
        assert(Has(B.Recall(),"Остался голос Царёва")==bool(Pick==2));
        if (Pick==3) {Refuse(B,50,1);Refuse(B,50,3);}
        if (!Hurt) Refuse(B,51,3);
        Refuse(B,51,0);Refuse(B,51,4);
        const bool Hall=Pick!=2 && !Mom && !Van && (A.CoinMix() || A.Extra(49) || Answer==3);
        const bool Air=Pick!=2 && (Mom || Van || Hall);
        assert(B.HallOffer()==Hall && B.OptionsNow().Count()==2+Air);
        if (Air) assert(Has(B.OptionsNow().C,Mom ? "бокса":Van ? "фургона":A.CoinMix() ? "Сдачу":"заявкам"));
        for (int Source=1;Source<=2+Air;++Source)
        {
            const auto C=Select(B,Source);
            ++Row.Paths;
            assert(C.OpenBox()==(Source==3 && (Mom || Van)));
            if (Source==3)
            {
                Refuse(C,51,2);
                Row.Box+=Mom;Row.Van+=!Mom && Van;Row.Hall+=Hall;
            }
            if (!Air) Refuse(C,52,3);
            Back(C,A);
            Garage(C,Row);
        }
    }
}
}

int main()
{
    for (int Mom:{1,2,3}) for (int Fight:{1,2}) for (int Key:{1,2,3})
    for (int Van:{1,3}) for (bool Coin:{false,true}) for (int Sign:{1,2,3}) for (int Bell:{2,3})
    {
        if (Key==3 && (Mom==2 || Fight==2)) continue;
        Reading B;
        while (B.Page<50)
        {
            const int N=B.Page;
            assert(B.Record(N==12 ? Bell:N==22 ? 2:N==42 ? Mom:N==44 ? Fight:N==45 ? Key:
                N==47 ? Van:N==48 && Coin ? 2:N==49 ? Sign:1,true));
            if (N==41) B.JointCall=true;
            if (N==45) B.CoinTake=Coin;
            if (N==48) B.BothNamed=true;
        }
        for (int Answer:{1,2,3})
        {
            const auto A=Select(B,Answer);
            assert(A.Friendship()==B.Friendship()-(Answer==2));
            Studio(A);
        }
    }
    // Извинение меняет доверие. Во всём, что касается гаража,
    // оно даёт ровно те же возможности, что и обычные титры.
    const auto& Plain=Rows[1][0];
    const auto& Sorry=Rows[1][2];
    assert(Sorry.Paths==Plain.Paths && Sorry.Box==Plain.Box && Sorry.Van==Plain.Van);
    assert(Sorry.Hall==Plain.Hall && Sorry.Lift==Plain.Lift && Sorry.Gate==Plain.Gate);
    assert(Plain.Finals-Sorry.Finals==Sorry.Partners);
    std::puts("answer50,credit51,paths53,box,van,hall,lift67,gate68,finals,reunion_3_to_4,partners_minus3_to_minus2,ending_mask");
    for (int I=0;I<3;++I) for (int J=0;J<3;++J)
    {
        const auto& R=Rows[I][J];
        if (J==2 && I!=1) {assert(!R.Paths);continue;}
        assert(R.Paths && R.Mask==0x3ffu);
        if (J==1) assert(!R.Box && !R.Van && !R.Hall && !R.Lift && !R.Gate);
        else assert(R.Box && R.Van && R.Hall && R.Lift && R.Gate);
        assert(bool(R.Reunion)==(J==2) && bool(R.Partners)==(J==2));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",I+1,J+1,R.Paths,R.Box,R.Van,
            R.Hall,R.Lift,R.Gate,R.Finals,R.Reunion,R.Partners,R.Mask);
    }
    std::fprintf(stderr,"StudioPaths: %d loads, %d undo, %d rejected\n",Loads,Undos,Rejected);
}
