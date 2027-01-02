// №43. Монтаж из шиномонтажа, встречи с Дюшей и поиск Антона.
// Из unreal/ с -ISource/Posadka35. В stdout только сводка CSV.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Cases
{
    int Paths=0,Finals=0;
    unsigned Endings=0;
};
Cases Rows[2][3][3];
int Loads=0,Undos=0,Rejected=0,Longest=0;

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.ShortCut==B.ShortCut && A.JointCall==B.JointCall && A.MaskedVoices==B.MaskedVoices);
    assert(A.Friendship()==B.Friendship() && A.HonestWithMom()==B.HonestWithMom());
    assert(A.History().GarageDollars==B.History().GarageDollars && Text(A.Recall())==B.Recall());
    const auto U=A.OptionsNow(),V=B.OptionsNow();
    assert(U.Count()==V.Count());
    for (int I=1;I<=U.Count();++I) assert(Text(U.Label(I))==V.Label(I));
}

Reading Reload(const Reading& B)
{
    Reading R;
    const auto Save=B.Encode();
    assert(Save.size()<=128 && R.Decode(Save));
    Longest=std::max(Longest,int(Save.size()));
    if (R.Page>43)
    {
        assert(R.First(43));
        assert(Save[Save.size()-1-R.Page+43]==(B.ShortCut ? 'G':'1'));
    }
    else assert(!R.ShortCut);
    Same(B,R);++Loads;
    return R;
}

void Reject(Reading& B,std::string Save)
{
    const auto Old=B;
    assert(!B.Decode(Save));
    Same(B,Old);++Rejected;
}

void Rewind(Reading B,const Reading& Before)
{
    while (B.Page>Before.Page) {assert(B.Undo());++Undos;}
    Same(B,Before);
}

void Compatibility()
{
    // Полная старая книга со всеми префиксами. После новой книги тут же
    // читаем старую в тот же объект, чтобы проверить сброс монтажа.
    const auto Full="R/K/E30/B29/L20/D28/S26/P35C3/0E/111133133113211111211112133233332"+std::string(61,'1')+".";
    assert(Full.size()==128);
    Reading B;
    for (bool Mark:{false,true}) for (bool Hide:{false,true}) for (bool Joint:{false,true})
    {
        auto Old=Full;
        const auto Start=Old.size()-95;
        if (Mark) Old[Old.find("P35")+3]='A';
        if (Hide) Old[Start+40]='A';
        if (Joint) {Old[Start+41]='D';Old[Start+42]='3';}
        auto New=Old;
        New[Start+43]='G';New[Start+46]='3';New[Start+78]='3';
        for (const auto& S:{Old,New,Old})
        {
            assert(B.Decode(S) && B.Finished() && B.Result() && B.Encode()==S);
            assert(B.ScaleMark==Mark && B.MaskedVoices==Hide && B.JointCall==Joint && B.ShortCut==(S==New));
            assert(B.Extra(46)==B.ShortCut && B.Extra(78)==B.ShortCut);
            B=Reload(B);
        }
        for (unsigned I=0;I<94;++I) if (I!=43)
        {
            auto Bad=Old;Bad[Start+I]='G';Reject(B,Bad);
        }
        for (char C:{'0','2','3','A','F','H','g'})
        {
            auto Bad=Old;Bad[Start+43]=C;Reject(B,Bad);
        }
        auto Bad=New;Bad[Start+43]='1';Reject(B,Bad);
        Bad=New;Bad[Start+46]='2';Reject(B,Bad);
        Reject(B,New+".");
    }
    for (const std::string Header:{"P35C1/","P35C2/1/","P35C3/0H/","P35C3/1A/"})
    {
        const auto S=Header+std::string(43,'1')+"G.";
        assert(B.Decode(S) && B.ShortCut && B.Page==44 && B.Encode()==S);
        assert(B.Undo() && !B.ShortCut && B.Record(1,true));
        assert(B.Encode()==Header+std::string(44,'1')+".");
    }
}

// В журнале номер 43 остался на Enter. Обе новые реплики доступны
// с клавиатуры без дополнительной точки на карте, каждая только после своей улики.
Reading Reader(const Reading& Prior,int Pick)
{
    Rehearsal R;
    for (int Hz:{30,60,120})
    {
        R={};R.Book=Prior;R.Open=true;
        const auto Press=[&](bool Role,int K)
        {
            return R.Step(1./Hz,true,false,false,K==0,false,K,false,Role);
        };
        assert(!Press(false,Pick));
        if (Prior.Page==43) assert(!Press(true,1));
        else if (Prior.OptionsNow().Count()==2) assert(!Press(true,3));
        Same(R.Book,Prior);
        assert(Press(true,Pick));
        assert(R.Book.Choice[Prior.Page]==(Pick ? Pick:1));
    }
    auto B=Reload(R.Book);
    Rewind(B,Prior);
    return B;
}

Reading BeforeWall(int Home,bool Joint,int Mom)
{
    Reading B;
    while (B.Page<43)
    {
        const int N=B.Page;
        const int Pick=N==42 ? Mom:N==34 ? Home:
            N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
            N==12 || N==18 || N==22 ? 2:1;
        assert(B.Record(Pick,true));
        if (N==41) B.JointCall=Joint;
    }
    assert(B.Friendship()==0 && B.HonestWithMom()==(Mom!=2));
    assert(B.Extra(34)==(Home==3) && B.NeighbourWitness()==(Home==2));
    assert(!B.ShortCut && B.OptionsNow().Count()==1 && !B.BeatTest());
    return Reload(B);
}

void Finish(Reading B,const Reading& Start,int Run,Cases& Row)
{
    while (B.Page<FinaleIndex) assert(B.Record(Run==2 && B.Page>=90 ? 2:1,true));
    B=Reload(B);
    const bool Fight=B.Choice[44]==2,Split=Run==2;
    assert((B.History().Bond==Trust::Split)==Split);
    assert((B.History().Record==Profile::Violent)==Fight);
    assert(B.History().GarageDollars==(Run==1 ? 1'550'000:GarageTarget));
    for (int Captain:{1,2})
    {
        auto F=B;
        assert(F.Record(Captain,true));
        const int Count=Split || Captain==1 ? 3:2;
        assert(F.OptionsNow().Count()==Count);
        for (int Decision=1;Decision<=Count;++Decision)
        {
            auto End=F;
            assert(End.Record(Decision,true));
            End=Reload(End);
            const int Id=Split ? 7+Decision:Captain==1 ? Decision:Decision==1 ? 4:Fight ? 5:Run==1 ? 6:7;
            const auto Reply=End.Result();
            assert(Reply && int(Reply->Id)==Id && Provisional(Reply->Id)==Split);
            Row.Endings|=1u<<(Id-1);++Row.Finals;
            Rewind(End,Start);
        }
    }
}

void Search(const Reading& B,const Reading& Start,int Run)
{
    assert(B.Page==78);
    const bool Contact=B.Choice[46]==3;
    const auto Options=B.OptionsNow();
    assert(Options.Count()==2+int(Contact));
    assert((Text(B.Recall()).find("памяти Сани")!=Text::npos)==Contact);
    if (Contact) assert(Text(Options.C).find("переезда")!=Text::npos);
    for (int Pick=1;Pick<=Options.Count();++Pick)
    {
        auto Found=Reader(B,Pick);
        const Text At=Found.Recall();
        const bool NoDebt=Pick==3 || (Pick==1 && B.First(77));
        assert((At.find("просит")!=Text::npos || At.find("должны")!=Text::npos)==!NoDebt);
        assert((At.find("стук колёс")!=Text::npos)==(Pick==3));
        auto& Row=Rows[B.ShortCut][B.Choice[46]-1][Pick-1];
        for (int Doctor:{1,2})
        {
            auto Last=Found;
            assert(Last.Record(Doctor,true));
            assert(Text(Last.Recall()).find(Doctor==1 ? "Врач":"держал")!=Text::npos);
            ++Row.Paths;
            Finish(Last,Start,Run,Row);
        }
    }
}

void Deal(const Reading& B,const Reading& Start)
{
    assert(B.Page==46 && B.OptionsNow().Count()==2+int(B.ShortCut));
    if (B.ShortCut) assert(Text(B.OptionsNow().C).find("Вайпера")!=Text::npos);
    if (B.Extra(44)) assert(Text(B.Recall()).find(B.NeighbourWitness() ? "вмятину":B.ShortCut ? "пожара":"голос")!=Text::npos);
    for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
    {
        const auto DealMade=Reader(B,Pick);
        assert(Text(DealMade.Recall()).find(Pick==3 ? "я за свой бокс":Pick==2 ? "звукорежиссёра":"стереть")!=Text::npos);
        for (int Run:{0,1,2}) for (int Warn:{1,2})
        {
            auto V=DealMade;
            while (V.Page<78)
            {
                const int N=V.Page;
                if (N==52) assert(V.OptionsNow().Count()==2+int(V.HonestWithMom()));
                const bool Apart=Run==2 && (N==49 || N==66 || N==76);
                assert(V.Record(N==77 ? Warn:N==59 ? (Run==1 ? 2:3):Apart ? 2:1,true));
            }
            Search(Reload(V),Start,Run);
        }
    }
}

void Wall(const Reading& B)
{
    for (bool Edited:{false,true})
    {
        auto V=B;
        if (Edited) {assert(V.Record(1,true));V.ShortCut=true;}
        else V=Reader(B,0);
        V=Reload(V);
        const int Count=2+int(B.Extra(34) || B.NeighbourWitness());
        assert(V.Page==44 && V.ShortCut==Edited && V.OptionsNow().Count()==Count);
        if (B.Extra(34)) assert(Text(V.Recall()).find("035")!=Text::npos);
        if (Count==3) assert(Text(V.OptionsNow().C).find(B.Extra(34) ? "пожара":"соседку")!=Text::npos);
        for (int Pick=1;Pick<=Count;++Pick) for (int Key:{1,2})
        {
            auto Car=V;
            assert(Car.Record(Pick,true) && Car.Record(Key,true));
            Deal(Reload(Car),B);
        }
    }
}
}

int main()
{
    Compatibility();
    for (int Home:{1,2,3}) for (bool Joint:{false,true})
        for (int Mom=1;Mom<=2+int(Joint);++Mom) Wall(BeforeWall(Home,Joint,Mom));

    std::puts("edited43,play46,search78,paths_to_80,finals,ending_mask");
    int CasesRun=0,Paths=0,Finals=0;
    for (int Cut:{0,1}) for (int D=0;D<3;++D) for (int S=0;S<3;++S)
    {
        const auto& Row=Rows[Cut][D][S];
        if (!Row.Paths) continue;
        assert(Row.Endings==0x3ff && Row.Paths==960 && Row.Finals==5120);
        std::printf("%d,%d,%d,%d,%d,%x\n",Cut,D+1,S+1,Row.Paths,Row.Finals,Row.Endings);
        ++CasesRun;Paths+=Row.Paths;Finals+=Row.Finals;
    }
    assert(CasesRun==11 && Longest==128);
    std::fprintf(stderr,"WallPaths: %d paths, %d endings, %d loads, %d undo, %d rejected, max %d bytes\n",
        Paths,Finals,Loads,Undos,Rejected,Longest);
}
