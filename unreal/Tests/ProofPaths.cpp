// №40 «Эксперт на час». Матрица по двум независимым признакам №39 и №40.
// Сборка из unreal/ с -ISource/Posadka35. В stdout только CSV.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Loads=0,UndoChecks=0,Refused=0,Longest=0,Outcomes=0,Rows[2][2]{};
int Refund[2]{},ReadingDuo=0,Unlocked=0;
unsigned Methods[2]{};

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.ScaleMark==B.ScaleMark && A.MaskedVoices==B.MaskedVoices);
    assert(A.Friendship()==B.Friendship() && A.History().GarageDollars==B.History().GarageDollars);
    assert(std::string_view(A.Recall())==B.Recall());
    auto L=A.OptionsNow(),R=B.OptionsNow();
    assert(L.Count()==R.Count());
    for (int I=1;I<=L.Count();++I) assert(std::string_view(L.Label(I))==R.Label(I));
}

Reading Reload(const Reading& B)
{
    const auto Text=B.Encode();
    Reading R;
    assert(Text.size()<=128 && R.Decode(Text));
    Same(B,R);
    if (R.Page>40)
    {
        const auto At=Text.size()-1-R.Page+40;
        assert(Text[At]==(B.MaskedVoices ? 'A'-1:'0')+B.Choice[40]);
    }
    Longest=std::max(Longest,int(Text.size()));
    ++Loads;
    return R;
}

void Back(Reading B,const Reading& Previous)
{
    while (B.Page>Previous.Page) assert(B.Undo());
    Same(Reload(B),Previous);
    ++UndoChecks;
}

void Reject(Reading& B,const std::string& Text)
{
    const auto Before=B;
    assert(!B.Decode(Text));
    Same(Before,B);
    ++Refused;
}

void Legacy()
{
    // Реальный предельный слот из HomePaths, сохранённый в старом формате.
    const auto Full="R/K/E30/B29/L20/D28/S26/P35C3/0E/111133133113211111211112133233332"+std::string(61,'1')+".";
    assert(Full.size()==128);
    Reading R;
    for (auto Header:{'C','A'})
    {
        auto Old=Full;
        Old[Old.find("P35")+3]=Header;
        auto New=Old;
        New[New.size()-95+40]='A';
        for (const auto& Text:{Old,New,Old})
        {
            assert(R.Decode(Text) && R.Encode()==Text && R.Finished() && R.Result());
            assert(R.MaskedVoices==(Text==New) && R.ScaleMark==(Header=='A'));
            assert(R.WestPass==12 && R.StepsLate==16 && R.Relay32);
            R=Reload(R);
            Reject(R,Text+".");
            Reject(R,"D40/"+Text);
            while (R.Page>41) assert(R.Undo());
            assert(R.MaskedVoices==(Text==New) && R.ScaleMark==(Header=='A'));
            assert(R.Undo() && R.Page==40 && !R.MaskedVoices && R.ScaleMark==(Header=='A'));
            assert(R.Undo() && R.Page==39 && !R.ScaleMark);
        }
    }
    for (const std::string Header:{"P35C1/","P35C2/1/","P35C3/0H/","P35C3/1A/"})
    for (bool Mark:{false,true})
    {
        auto Prefix=Header;
        if (Mark) Prefix[3]='A';
        const auto Base=Prefix+std::string(40,'1');
        for (char C:{'1','A','1'})
        {
            const auto S=Base+C+"1.";
            assert(R.Decode(S) && R.Encode()==S && R.MaskedVoices==(C=='A') && R.ScaleMark==Mark);
            R=Reload(R);
        }
        // Метка допустима только в позиции №40 и только для открытого метода.
        std::string Bad=Base+"11.";
        for (int N:{0,37,38,39,41})
        {
            auto Changed=Bad;
            Changed[Prefix.size()+N]='A';
            Reject(R,Changed);
        }
        for (char C:{'@','D','a','0','4','C'}) Reject(R,Base+C+"1.");
        if (!Mark) Reject(R,Base+"B1.");
    }
}

unsigned ResolveAll(const Reading& Start)
{
    unsigned Mask=0;
    const int Before=Outcomes;
    // Плата за автобус фиксирована. При выборе сбора БПАН после расходов
    // и возврата денег в общаке ровно два миллиона.
    for (int Run=0;Run<5;++Run)
    {
        auto B=Start;
        while (B.Page<FinaleIndex)
        {
            const int N=B.Page;
            if (N==52) assert(B.OptionsNow().Count()==2+int(B.First(42)));
            const bool Fight=N==44 && Run==2;
            const bool Hide=Run>=3 && (N==45 || N==49);
            const bool Split=Run==3 && (N==66 || N==76 || N==90 || N==91);
            assert(B.Record(N==59 ? (Run==1 ? 2:3):Fight || Hide || Split ? 2:1,true));
        }
        B=Reload(B);
        assert(!B.Result() && B.History().GarageDollars==(Run==1 ? 1'550'000:GarageTarget));
        assert(B.History().Bond==(Run==3 ? Trust::Split:Run==4 ? Trust::Partners:Trust::InSync));
        assert(B.History().Record==(Run==2 ? Profile::Violent:Profile::Clean));
        for (int Where:{1,2})
        {
            auto Last=B;
            assert(Last.Record(Where,true));
            const int Count=Run==3 || Where==1 ? 3:2;
            assert(Last.OptionsNow().Count()==Count);
            for (int Pick=1;Pick<=Count;++Pick)
            {
                auto End=Last;
                assert(End.Record(Pick,true) && End.Finished());
                End=Reload(End);
                const auto Result=End.Result();
                const int Id=Run==3 ? 7+Pick:Where==1 ? Pick:Pick==1 ? 4:Run==2 ? 5:Run==0 ? 7:6;
                assert(Result && int(Result->Id)==Id && Provisional(Result->Id)==(Run==3));
                assert(Result->MoneyForCar==((Id==4 || Id==5) && Run!=1));
                Mask|=1u<<(Id-1);
                ++Outcomes;
                Back(End,Start);
            }
        }
    }
    assert(Mask==0x3ff && Outcomes-Before==26);
    return Mask;
}

void Walk(Reading B)
{
    const int N=B.Page,Clue=B.Choice[37],Offer=B.Choice[38],Compare=B.Choice[40];
    const bool Masked=B.MaskedVoices,Trace=Compare==3 || (Compare==2 && Offer==1);
    const auto O=B.OptionsNow();
    const std::string_view Memo=B.Recall();
    int Count=0;
    switch (N)
    {
    case 37: Count=B.Choice[2]==2 ? 2:3;break;
    case 38: Count=Clue==3 ? 3:2;break;
    case 39:
        Count=Clue==1 ? 3:2;
        assert(!Masked && !B.ScaleMark);
        assert(Memo.find(Offer==1 ? "до шести":Offer==2 ? "копию":"звон")!=Memo.npos);
        break;
    case 40:
        Count=1+int(Offer!=1)+int(B.ScaleMark);
        assert(!Masked && Memo.find(B.Extra(39) ? "Каспера":B.First(39) ? "Хозяйка":"Рома")!=Memo.npos);
        if (B.ScaleMark) assert(std::string_view(O.Label(Count)).find("оттиск")!=Memo.npos);
        if (Offer!=1) assert(std::string_view(O.B).find(Offer==2 ? "копии":"чистый звон")!=Memo.npos);
        break;
    case 41:
        Count=2+int(Clue==2 || Masked || Compare>1);
        assert(!Trace || B.ScaleMark);
        if (Masked) assert(Memo.find("убрал голоса")!=Memo.npos && Memo.find("скрип двери")!=Memo.npos);
        else if (Trace) assert(Memo.find(Offer==1 ? "подложки":Offer==2 ? "кляксы":"скрип")!=Memo.npos);
        else if (Compare==2) assert(Memo.find(Offer==2 ? "серийный номер":"звон")!=Memo.npos);
        else assert(Memo.empty());
        if (Count==3)
        {
            const auto Label=Clue==2 ? "возврат":Masked ? "показания вдвоём":Trace ? "оттиск":
                Offer==2 ? "печати":"дубли";
            assert(O.C && std::string_view(O.C).find(Label)!=Memo.npos);
            if (Clue==2 && Masked) assert(std::string_view(O.C).find("без имён")!=Memo.npos);
        }
        break;
    case 42:
        Count=2;
        if (B.Extra(41))
        {
            const auto Result=Clue==2 ? "поддельный возврат":Masked ? "читал за троих":Trace ?
                "оттиск":Offer==2 ? "печати":"звон";
            assert(Memo.find(Result)!=Memo.npos);
            if (Clue==2 && Masked) assert(Memo.find("без имён")!=Memo.npos);
        }
        else assert(Memo.find(B.First(41) ? "пить чай":Masked ? "один Халифакс":"в мешапе")!=Memo.npos);
        break;
    case 43:
    {
        assert(Memo.find(B.First(42) ? "Я знаю":"письма")!=Memo.npos);
        const auto Mask=ResolveAll(B);
        ++Rows[B.ScaleMark][Masked];
        Methods[Masked]|=1u<<(Compare-1);
        Refund[Masked]+=B.Extra(41) && Clue==2;
        ReadingDuo+=B.Extra(41) && Clue!=2 && Masked;
        Unlocked+=B.Extra(41) && Clue!=2 && Masked && Compare==1;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",B.Choice[2],Clue,Offer,B.Choice[39],
                    B.ScaleMark,Compare,Masked,B.Choice[41],B.Choice[42],Mask);
        return;
    }
    default: assert(false);
    }
    assert(Cards[N].Role=="TBTUBU"[N-37] && O.Count()==Count);
    for (int Bad:{0,Count+1})
    {
        const auto Before=B;
        assert(!B.Record(Bad,true));
        Same(B,Before);
        auto S=B.Encode();
        S.insert(S.end()-1,char('0'+Bad));
        Reject(B,S);
        if (N==40 && Bad) {S[S.size()-2]=char('A'+Bad-1);Reject(B,S);}
    }
    for (int Pick=1;Pick<=Count;++Pick) for (int Flag=0;Flag<=int(N==39 || N==40);++Flag)
    {
        auto Next=B;
        assert(Next.Record(Pick,true));
        if (N==39) Next.ScaleMark=Flag!=0;
        if (N==40) Next.MaskedVoices=Flag!=0;
        Next=Reload(Next);
        if (N==40 && (Pick==3 || (Pick==2 && Offer==1)))
        {
            auto Old=Next.Encode();
            Old[Old.find("P35")+3]='C';
            Reject(Next,Old);
        }
        // Удаляем единственное основание для третьего варианта. Для
        // возврата приоритет сохраняется, если право на него осталось.
        if (N==41 && Pick==3)
        {
            auto Old=Next.Encode();
            Old[Old.size()-3]='1';
            if (Clue==2)
            {
                Reading R;
                assert(R.Decode(Old) && !R.MaskedVoices && R.First(40));
                assert(std::string_view(R.Recall()).find("поддельный возврат")!=Memo.npos);
            }
            else Reject(Next,Old);
        }
        Walk(Next);
        Back(Next,B);
    }
}
}

int main()
{
    Legacy();
    std::puts("past2,kiosk37,offer38,shop39,scale_mark,compare40,masked,stage41,mother42,ending_mask");
    for (int Past:{1,2,3})
    {
        Reading B;
        while (B.Page<37)
        {
            const int N=B.Page;
            if (Past==2 && N==4) B.DemoDamaged=true;
            if (Past==3 && N==22) B.WestPass=15;
            if (Past==3 && N==32) B.Relay32=true;
            assert(B.Record(N==2 ? Past:N==12 || N==22 ? 2:1,true));
        }
        Walk(Reload(B));
    }
    assert(Methods[0]==7 && Methods[1]==7 && Longest==128);
    assert(Rows[0][0]==330 && Rows[1][0]==582 && Rows[0][1]==390 && Rows[1][1]==642);
    assert(Outcomes==26*1944 && Refund[0]==96 && Refund[1]==96 && ReadingDuo==248 && Unlocked==120);
    std::fprintf(stderr,"ProofPaths: %d histories, %d anonymous, %d duo readings (%d unlocked), "
        "%d refunds, %d outcomes, %d rejected, %d loads, %d undo checks, max %d bytes\n",
        Rows[0][0]+Rows[1][0]+Rows[0][1]+Rows[1][1],Rows[0][1]+Rows[1][1],ReadingDuo,Unlocked,
        Refund[0]+Refund[1],Outcomes,Refused,Loads,UndoChecks,Longest);
}
