// №39 «Бронза не звенит». Все сочетания №37–42 с обоими вариантами
// осмотра, тремя предысториями №2 и семью основными и тремя пробными исходами.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
int Loads=0,Refused=0,Reverts=0,Finals=0,Routes[2]{},Bytes=0,OnAir=0;
unsigned Inputs[2]{};

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.ScaleMark==B.ScaleMark && A.Encode()==B.Encode());
    assert(A.Friendship()==B.Friendship() && A.History().GarageDollars==B.History().GarageDollars);
    assert(std::string_view(A.Recall())==B.Recall());
    const auto U=A.OptionsNow(),V=B.OptionsNow();
    assert(U.Count()==V.Count());
    for (int I=1;I<=U.Count();++I) assert(std::string_view(U.Label(I))==V.Label(I));
}

Reading Reload(const Reading& B)
{
    const auto Text=B.Encode();
    Reading Copy;
    assert(Text.size()<=128 && Copy.Decode(Text));
    Same(Copy,B);
    ++Loads;
    Bytes=std::max(Bytes,int(Text.size()));
    return Copy;
}

void Reject(Reading& B,const std::string& Bad)
{
    const auto Previous=B;
    assert(!B.Decode(Bad));
    Same(B,Previous);
    ++Refused;
}

void Back(Reading B,const Reading& Before)
{
    while (B.Page>Before.Page) assert(B.Undo());
    Same(Reload(B),Before);
    ++Reverts;
}

std::string Version(std::string S,char Mark)
{
    const auto Pos=S.find("P35");
    assert(Pos!=S.npos);
    S[Pos+3]=Mark;
    return S;
}

void Legacy()
{
    // Предельный старый слот HomePaths с сиреной, сменой, совместными
    // шагами, ключом кассира и ответом Данку. Значения до №33 зафиксированы
    // отдельно от Encode. Далее везде первый вариант до конца игры.
    const auto Full="R/K/E30/B29/L20/D28/S26/P35C3/0E/111133133113211111211112133233332"+std::string(61,'1')+".";
    assert(Full.size()==128);
    Reading B;
    for (const auto& Text:{Full,Version(Full,'A')})
    {
        assert(B.Decode(Text) && B.Encode()==Text && B.Finished() && B.Result());
        assert(B.ScaleMark==(Text!=Full) && B.WestPass==12 && B.StepsLate==16 && B.Relay32);
        B=Reload(B);
        Reject(B,Text+".");Reject(B,"A39/"+Text);Reject(B,Version(Text,'Z'));
        Reject(B,"K/R/"+Text.substr(4));
        while (B.Page>40) assert(B.Undo());
        assert(B.ScaleMark==(Text!=Full) && B.Undo() && !B.ScaleMark && B.Page==39);
        Reject(B,Version(B.Encode(),'A'));
    }
    // Импорт каждого старого формата, отложенное появление признака,
    // повторное открытие старого слота поверх нового и испорченные заголовки.
    for (const std::string Prefix:{"P35C1/","P35C2/1/","P35C3/0H/","P35C3/1A/"})
    {
        const auto Before=Prefix+std::string(39,'1')+".";
        const auto Old=Prefix+std::string(40,'1')+".";
        assert(B.Decode(Before) && !B.ScaleMark && B.Encode()==Before);
        Reject(B,Version(Before,'A'));
        assert(B.Record(1,true) && B.Encode()==Old);
        B.ScaleMark=true;
        assert(B.Encode()==Version(Old,'A') && B.OptionsNow().Count()==2);
        B=Reload(B);
        assert(B.Decode(Old) && B.Encode()==Old && !B.ScaleMark && B.OptionsNow().Count()==1);
    }
    for (const std::string Bad:{"P35A0/","P35A4/","P35A2/0/","P35A3/0I/","P35A3/2A/","P35A1/P35C1/"})
        Reject(B,Bad+std::string(40,'1')+".");
}

void Endings(const Reading& Start)
{
    assert(Start.Page==43);
    const int Previous=Finals;
    unsigned Mask=0;
    for (int Run=0;Run<5;++Run)
    {
        Reading B=Start;
        while (B.Page<FinaleIndex)
        {
            const int N=B.Page;
            // Проверяем и более позднее следствие признания Утюга Маме.
            if (N==52) assert(B.OptionsNow().Count()==2+int(B.First(42)));
            const bool Angry=Run==2 && N==44;
            const bool Silent=Run>=3 && (N==45 || N==49);
            const bool Apart=Run==3 && (N==66 || N==76 || N==90 || N==91);
            assert(B.Record(N==59 ? (Run==1 ? 2:3):Angry || Silent || Apart ? 2:1,true));
        }
        B=Reload(B);
        const auto Facts=B.History();
        assert(!B.Result() && Facts.GarageDollars==(Run==1 ? 1'550'000:GarageTarget));
        assert(Facts.Record==(Run==2 ? Profile::Violent:Profile::Clean));
        assert(Facts.Bond==(Run==3 ? Trust::Split:Run==4 ? Trust::Partners:Trust::InSync));
        for (int Vitya:{1,2})
        {
            auto Last=B;
            assert(Last.Record(Vitya,true));
            const int Count=Run==3 || Vitya==1 ? 3:2;
            assert(Last.OptionsNow().Count()==Count);
            for (int Pick=1;Pick<=Count;++Pick)
            {
                auto End=Last;
                assert(End.Record(Pick,true) && End.Finished());
                End=Reload(End);
                const auto Result=End.Result();
                const int Id=Run==3 ? 7+Pick:Vitya==1 ? Pick:Pick==1 ? 4:Run==2 ? 5:Run==0 ? 7:6;
                assert(Result && int(Result->Id)==Id && Provisional(Result->Id)==(Run==3));
                assert(Result->MoneyForCar==((Id==4 || Id==5) && Run!=1));
                Mask|=1u<<(Id-1);
                ++Finals;
                Back(End,Start);
            }
        }
    }
    assert(Mask==0x3ff && Finals-Previous==26);
    Inputs[Start.ScaleMark]|=1u<<((Start.Choice[37]-1)*2+Start.Choice[38]-1);
    ++Routes[Start.ScaleMark];
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",Start.Choice[2],Start.Choice[37],
                Start.Choice[38],Start.Choice[39],int(Start.ScaleMark),Start.Choice[40],Start.Choice[41],
                Start.Choice[42],Finals-Previous,Mask);
}

void Walk(Reading B)
{
    const int N=B.Page,Clue=B.Choice[37],Offer=B.Choice[38],Compare=B.Choice[40];
    const bool Trace=Compare==3 || (Offer==1 && Compare==2);
    const auto O=B.OptionsNow();
    const std::string_view Memo=B.Recall();
    int Count=0;
    switch (N)
    {
    case 37: Count=B.Choice[2]==2 ? 2:3;break;
    case 38: Count=Clue==3 ? 3:2;break;
    case 39:
        Count=Clue==1 ? 3:2;
        assert(!B.ScaleMark && Memo.find(Offer==1 ? "до шести":Offer==2 ? "копию":"звон")!=Memo.npos);
        Reject(B,Version(B.Encode(),'A'));
        break;
    case 40:
        Count=1+int(Offer!=1)+int(B.ScaleMark);
        assert(Memo.find(B.Extra(39) ? "Каспера":B.First(39) ? "Хозяйка":"Рома")!=Memo.npos);
        if (B.ScaleMark) assert(std::string_view(O.Label(Count)).find("оттиск")!=Memo.npos);
        if (Offer!=1) assert(std::string_view(O.B).find(Offer==2 ? "копии":"чистый звон")!=Memo.npos);
        break;
    case 41:
        Count=2+int(Clue==2 || Compare>1);
        if (Trace) assert(B.ScaleMark && Memo.find(Offer==1 ? "подложки":Offer==2 ? "кляксы":"скрип")!=Memo.npos);
        if (Count==3)
            assert(std::string_view(O.C).find(Clue==2 ? "возврат":Trace ? "оттиск":Offer==2 ? "печати":"дубли")!=Memo.npos);
        break;
    case 42:
        Count=2;
        if (B.Extra(41))
        {
            assert(Memo.find(Clue==2 ? "возврат":Trace ? "оттиск":Offer==2 ? "печати":"звон")!=Memo.npos);
            OnAir+=Trace && Clue!=2;
        }
        break;
    case 43:
        assert(Memo.find(B.First(42) ? "Я знаю":"письма")!=Memo.npos);
        Endings(B);
        return;
    default: assert(false);
    }
    assert(Cards[N].Role=="TBTUBU"[N-37] && O.Count()==Count);
    for (int Bad:{0,Count+1})
    {
        const auto Before=B;
        assert(!B.Record(Bad,true));Same(B,Before);
        auto S=B.Encode();
        S.insert(S.end()-1,char('0'+Bad));
        Reject(B,S);
    }
    for (int Pick=1;Pick<=Count;++Pick) for (int Mark=0;Mark<=(N==39 ? 1:0);++Mark)
    {
        auto Next=B;
        assert(Next.Record(Pick,true));
        if (N==39)
        {
            const auto Old=Next.Encode();
            Next.ScaleMark=Mark!=0;
            assert(Next.Encode()==(Mark ? Version(Old,'A'):Old));
        }
        Next=Reload(Next);
        // Изменение раннего условия не должно узаконить оставшуюся
        // в файле недоступную реплику или затереть текущий прогресс.
        const auto BreakLink=[&](int Page,int Value)
        {
            auto S=Next.Encode();
            S[S.size()-1-Next.Page+Page]=char('0'+Value);
            Reject(Next,S);
        };
        if (N==37 && Pick==3) BreakLink(2,2);
        if (N==38 && Pick==3) BreakLink(37,1);
        if (N==39 && Pick==3) BreakLink(37,2);
        if (N==40 && (Pick==3 || (Pick==2 && Offer==1))) Reject(Next,Version(Next.Encode(),'C'));
        if (N==40 && Pick==3) BreakLink(38,1);
        if (N==41 && Pick==3 && Clue!=2) BreakLink(40,1);
        if (N==41 && Pick==3 && Compare==1) BreakLink(37,1);
        Walk(Next);
        Back(Next,B);
    }
}
}

int main()
{
    Legacy();
    std::puts("past2,kiosk37,offer38,shop39,scale_mark,compare40,stage41,mother42,finals,ending_mask");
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
    assert(Inputs[0]==127 && Inputs[1]==127 && Routes[0]==330 && Routes[1]==582);
    assert(Finals==26*(Routes[0]+Routes[1]) && Bytes==128 && OnAir>0);
    std::fprintf(stderr,"AppraisalPaths: %d old and %d marked histories, %d public comparisons, %d endings, "
                 "%d rejected, %d loads, %d undo checks, max %d bytes\n",
                 Routes[0],Routes[1],OnAir,Finals,Refused,Loads,Reverts,Bytes);
}
