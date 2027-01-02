// №44. Отдельно проверяем связку от ворот и запасной ключ от бокса.
// В stdout одна строка CSV на достижимое сочетание решений №44–45.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Counter
{
    int Paths=0,Lift=0,Beat=0,Passage=0,Finals=0;
    unsigned Outcomes=0;
};
Counter Ways[3][3];
int Loads=0,Rejected=0,Undos=0,Longest=0;

void Equal(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.JointCall==B.JointCall && A.ShortCut==B.ShortCut);
    assert(A.MayShareKey()==B.MayShareKey() && A.CrewLift()==B.CrewLift());
    assert(A.Friendship()==B.Friendship() && A.History().Record==B.History().Record);
    assert(A.History().GarageDollars==B.History().GarageDollars);
    assert(Text(A.Recall())==B.Recall());
}

Reading Reload(const Reading& A)
{
    const auto Bytes=A.Encode();
    Longest=std::max(Longest,int(Bytes.size()));
    Reading B;
    assert(Bytes.size()<=128 && B.Decode(Bytes));
    Equal(A,B);++Loads;
    return B;
}

void Reject(Reading& A,const std::string& Bytes)
{
    const auto Old=A;
    assert(!A.Decode(Bytes));
    Equal(A,Old);++Rejected;
}

void Undo(Reading B,const Reading& Before)
{
    while (B.Page>Before.Page) {assert(B.Undo());++Undos;}
    Equal(B,Before);
}

void Eligibility(const Reading& A,bool Third)
{
    assert(A.OptionsNow().Count()==2+int(Third));
    if (Third) return;
    auto B=A;
    assert(!B.Record(3,true));
    Equal(B,A);
    auto Bytes=A.Encode();
    Bytes.insert(Bytes.size()-1,"3");
    Reject(B,Bytes);
}

// Запретить вызов скрытой реплики, переход за чужого героя и изменение
// уже сделанного выбора при возврате из чтения в дорогу.
Reading Choose(const Reading& A,int Pick)
{
    Reading B=A;
    assert(B.Record(Pick,false));
    for (int Hz:{30,60,120})
    {
        Rehearsal R;R.Book=A;R.Open=true;
        const auto Press=[&](int Key,bool Role)
        {
            return R.Step(1./Hz,true,false,false,false,false,Key,false,Role);
        };
        if (Cards[A.Page].Role!='B') assert(!Press(Pick,false));
        if (A.OptionsNow().Count()==2) assert(!Press(3,true));
        Equal(A,R.Book);
        assert(Press(Pick,true));
        R.Close();
        Equal(B,R.Book);
    }
    B=Reload(B);Undo(B,A);
    return B;
}

void Compatibility()
{
    // Переполнение недопустимо даже с максимальным набором старых префиксов.
    const auto Old="R/K/E30/B29/L20/D28/S26/P35C3/0E/111133133113211111211112133233332"+std::string(61,'1')+".";
    assert(Old.size()==128);
    auto New=Old;
    const auto Offset=Old.size()-95;
    New[Offset+41]='D';New[Offset+43]='G';
    for (int I:{45,52,67,68,81}) New[Offset+I]='3';
    Reading B;
    for (const auto& Bytes:{Old,New,Old,New})
    {
        assert(B.Decode(Bytes) && B.Finished() && B.Encode()==Bytes && B.Result());
        assert(B.MayShareKey()==(Bytes==New) && B.CrewLift()==(Bytes==New));
        B=Reload(B);
    }
    // Уже сохранённый проход через бокс не должен пережить подмену ключа,
    // а запись стука не появляется при откате передачи ключа.
    for (int I:{41,42,44,45,51,52,67})
    {
        auto Broken=New;
        Broken[Offset+I]=I==41 ? '1':'2';
        Reject(B,Broken);
    }
    assert(!B.Extra(12));
    while (B.Page>44) {assert(B.Undo());++Undos;}
    assert(!B.MayShareKey() && !B.CrewLift() && B.ShortCut);
    B=Choose(B,2);
    Eligibility(B,false);
    B=Choose(B,1);
    assert(B.History().Record==Profile::Violent && !B.CrewLift());
    while (B.Page<67) assert(B.Record(1,true));
    Eligibility(B,false);
    assert(B.Record(1,true));
    Eligibility(B,false);
}

Reading AtGate(int Home,bool Bell,bool PriorFight,bool Joint,int Mom,bool Edit)
{
    Reading B;
    while (B.Page<44)
    {
        const int N=B.Page;
        const int Pick=N==42 ? Mom:N==34 ? Home:N==26 && PriorFight ? 2:
            N==7 || N==8 || N==11 || N==19 || N==20 ? 3:N==12 ? (Bell ? 3:2):
            N==18 || N==22 || (N==24 && Bell) ? 2:1;
        assert(B.Record(Pick,true));
        if (N==41) B.JointCall=Joint;
        if (N==43) B.ShortCut=Edit;
    }
    assert(!B.Friendship() && !B.MayShareKey() && !B.CrewLift());
    assert(B.NeighbourWitness()==(Home==2) && B.Extra(34)==(Home==3));
    assert((B.History().Record==Profile::Violent)==PriorFight);
    Eligibility(B,Home!=1);
    return Reload(B);
}

void Finish(const Reading& A,const Reading& Gate,int Run,Counter& Row)
{
    auto B=A;
    const bool Split=Run==2;
    const bool Violent=Gate.Choice[26]==2 || B.Choice[44]==2;
    while (B.Page<FinaleIndex) assert(B.Record(Split && B.Page>=90 ? 2:1,true));
    B=Reload(B);
    const auto Facts=B.History();
    assert(Facts.Bond==(Split ? Trust::Split:Trust::InSync));
    assert((Facts.Record==Profile::Violent)==Violent);
    assert(Facts.GarageDollars==(Run==1 ? 1'550'000:GarageTarget));
    for (int Captain:{1,2})
    {
        auto C=B;
        assert(C.Record(Captain,true));
        const int Count=Captain==1 || Split ? 3:2;
        assert(C.OptionsNow().Count()==Count);
        for (int Last=1;Last<=Count;++Last)
        {
            auto D=C;
            assert(D.Record(Last,true));
            const int Id=Split ? 7+Last:Captain==1 ? Last:Last==1 ? 4:Violent ? 5:Run==1 ? 6:7;
            D=Reload(D);
            const auto Result=D.Result();
            assert(Result && int(Result->Id)==Id && Provisional(Result->Id)==Split);
            Row.Outcomes|=1u<<(Id-1);++Row.Finals;
            Undo(D,Gate);
        }
    }
}

void Exit(Reading B,const Reading& Gate,int Run)
{
    while (B.Page<81) assert(B.Record(Run==2 && B.Page==76 ? 2:1,true));
    const bool Open=B.Choice[45]!=2 && B.Extra(52);
    Eligibility(B,Open);
    const bool Shared=B.Extra(45);
    if (Open) assert(Text(B.OptionsNow().C).find(Shared ? "дежурному":"своим ключом")!=Text::npos);
    auto& Row=Ways[B.Choice[44]-1][B.Choice[45]-1];
    for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
    {
        const auto V=Choose(B,Pick);
        if (Pick==3) assert(Text(V.Recall()).find(Shared ? "Дежурный":"Царёв открыл")!=Text::npos);
        ++Row.Paths;
        Row.Lift+=V.Extra(67);
        Row.Beat+=V.Extra(68) && !V.Extra(12);
        Row.Passage+=Pick==3;
        Finish(V,Gate,Run,Row);
    }
}

void Meet(Reading B,const Reading& Gate,int Run)
{
    while (B.Page<67)
    {
        const int N=B.Page;
        assert(B.Record(N==59 ? (Run==1 ? 2:3):N==66 && Run==2 ? 2:1,true));
    }
    const bool Lift=B.Extra(45) && B.First(51) && B.Choice[52]!=2;
    Eligibility(B,Lift);
    assert(B.CrewLift()==Lift);
    if (B.Extra(45)) assert(Text(B.Recall()).find(Lift ? "Подъёмник":!B.First(51) ? "титров":"залоге")!=Text::npos);
    for (int Repair=1;Repair<=B.OptionsNow().Count();++Repair)
    {
        const auto C=Choose(B,Repair);
        const bool Bell=C.Extra(12);
        Eligibility(C,Bell || Repair==3);
        if (C.OptionsNow().C) assert(Text(C.OptionsNow().C).find(Bell ? "звон":"два стука")!=Text::npos);
        for (int Mix=1;Mix<=C.OptionsNow().Count();++Mix)
        {
            const auto D=Choose(C,Mix);
            if (Mix==3) assert(Text(D.Recall()).find(Bell ? "бубенца":"ворота")!=Text::npos);
            Exit(D,Gate,Run);
        }
    }
}

void Credits(Reading B,const Reading& Gate,int Run)
{
    while (B.Page<51) assert(B.Record(B.Page==49 && Run==2 ? 2:1,true));
    assert((Text(B.Recall()).find("Дежурный")!=Text::npos)==B.Extra(45));
    for (int Name:{1,2})
    {
        const auto C=Choose(B,Name);
        Eligibility(C,Name==1 && B.HonestWithMom());
        for (int Cash=1;Cash<=C.OptionsNow().Count();++Cash) Meet(Choose(C,Cash),Gate,Run);
    }
}

void Spare(const Reading& Gate)
{
    for (int Way=1;Way<=Gate.OptionsNow().Count();++Way)
    {
        const auto B=Choose(Gate,Way);
        const bool Share=Gate.JointCall && Gate.Choice[42]!=2 && Way!=2;
        Eligibility(B,Share);
        assert(Share==B.MayShareKey() && Share==(Text(B.Recall()).find("дежурит")!=Text::npos));
        assert((Text(B.Recall()).find("драки")!=Text::npos)==(Way==2));
        assert(Text(B.Recall()).find("отдал связку")==Text::npos && Text(B.Recall()).find("Связка у Мамы")==Text::npos);
        if (Way!=2) assert(Text(B.Recall()).find("связку")!=Text::npos || Text(B.Recall()).find("Связка у Утюга")!=Text::npos);
        for (int Key=1;Key<=B.OptionsNow().Count();++Key)
        {
            const auto C=Choose(B,Key);
            assert(C.Friendship()==(Key==2 ? -1:1));
            assert(C.ShortCut==Gate.ShortCut && C.OptionsNow().Count()==2+int(Gate.ShortCut));
            for (int Run:{0,1,2}) Credits(C,Gate,Run);
        }
    }
}
}

int main()
{
    Compatibility();
    for (int Home:{1,2,3}) for (bool Bell:{false,true}) for (bool Prior:{false,true})
        for (bool Joint:{false,true}) for (int Mom=1;Mom<=2+int(Joint);++Mom)
            for (bool Edit:{false,true}) Spare(AtGate(Home,Bell,Prior,Joint,Mom,Edit));
    std::puts("gate44,spare45,paths_to_82,lift67,knock68,garage81,finals,ending_mask");
    int Paths=0,Finals=0,Lifts=0,Beats=0,Open=0;
    for (int I=0;I<3;++I) for (int K=0;K<3;++K)
    {
        const auto& R=Ways[I][K];
        if (I==1 && K==2) {assert(!R.Paths);continue;}
        assert(R.Paths>0 && R.Outcomes==(I==1 ? 0x39fu:0x3ffu));
        assert(bool(R.Lift)==(K==2) && bool(R.Beat)==(K==2) && bool(R.Passage)==(K!=1));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%x\n",I+1,K+1,R.Paths,R.Lift,R.Beat,R.Passage,R.Finals,R.Outcomes);
        Paths+=R.Paths;Finals+=R.Finals;Lifts+=R.Lift;Beats+=R.Beat;Open+=R.Passage;
    }
    assert(Longest==128);
    std::fprintf(stderr,"LatchPaths: %d paths, %d lifts, %d knocks, %d passages, %d finals, %d loads, %d undo, %d rejected, max %d bytes\n",
        Paths,Lifts,Beats,Open,Finals,Loads,Undos,Rejected,Longest);
}
