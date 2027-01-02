// №50. Ответ в «Рубеже», титры, эфир, пороги дружбы и развязки.
// Из unreal/ — c++ -std=c++20 -O2 -I Source/Posadka35 Tests/WindowPaths.cpp
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Counts
{
    int Paths=0,Hall=0,Promise=0,Box=0,Van=0,Finals=0,Lost=0,Split=0;
    unsigned Mask=0;
};
Counts Ways[3][3][2]; // подписант, решение №50, оттиск
int Loads=0,Rejected=0,Undos=0,Longest=0;

bool Has(const char* S,Text Token){return Text(S).find(Token)!=Text::npos;}

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.Waiver==B.Waiver && A.BothNamed==B.BothNamed && A.CoinTake==B.CoinTake);
    assert(A.HallOffer()==B.HallOffer() && A.OpenBox()==B.OpenBox() && A.Friendship()==B.Friendship());
    assert(A.History().GarageDollars==B.History().GarageDollars && Text(A.Recall())==B.Recall());
}

Reading Again(const Reading& B)
{
    const auto Bytes=B.Encode();
    Longest=std::max(Longest,int(Bytes.size()));
    Reading R;
    assert(Bytes.size()<=128 && R.Decode(Bytes));
    Same(R,B);
    ++Loads;
    return R;
}

std::string Replace(const Reading& A,int N,int Pick)
{
    auto Bytes=A.Encode();
    Bytes[Bytes.size()-1-A.Page+N]=char('0'+Pick);
    return Bytes;
}

void Reject(Reading B,int N,int Pick)
{
    const auto Old=B;
    assert(!B.Decode(Replace(B,N,Pick)));
    Same(Old,B);++Rejected;
}

void Back(Reading R,const Reading& To)
{
    while (R.Page>To.Page) {assert(R.Undo());++Undos;}
    Same(R,To);
}

// Старые журналы содержат цифру 1. Никакого вычета за вопрос о деньгах
// в них нет, обещание эфира задним числом тоже не появляется.
void Legacy()
{
    const auto Full=std::string("111133133113211111211112133233332")+std::string(61,'1')+".";
    for (char Family:Text("CA")) for (auto Version:{"1/","2/1/","3/0E/"})
    {
        auto Prefix=std::string("P35")+Family+Version;
        if (*Version=='3') Prefix="R/K/E30/B29/L20/D28/S26/"+Prefix;
        auto Old=Prefix+(*Version=='3' ? Full:std::string(94,'1')+".");
        Old[Prefix.size()+42]='2';
        Reading B;
        assert(B.Decode(Old) && B.Encode()==Old && B.First(50) && !B.HallOffer());
        const int Before=B.Friendship();
        for (int Answer:{1,2,3})
        {
            Reading R;
            assert(R.Decode(Replace(B,50,Answer)) && R.Finished() && R.Result());
            assert(R.Friendship()==Before-(Answer==2) && R.HallOffer()==(Answer==3));
            assert(Again(R).Encode().size()==Old.size());
            Reject(R,50,0);Reject(R,50,4);
        }
    }
}

Reading Pick(const Reading& B,int Choice)
{
    assert(B.Page>=49 && B.Page<=52 && Cards[B.Page].Role==Text("UTBT")[B.Page-49]);
    auto Next=B;
    assert(Next.Record(Choice,true));
    for (int Hz:{30,60,120})
    {
        Rehearsal Game;Game.Book=B;Game.Open=true;
        auto Key=[&](int Press,bool Right,bool Undo=false){
            return Game.Step(1./Hz,true,false,Undo,false,false,Press,false,Right);
        };
        assert(!Key(Choice,false) && !Key(B.OptionsNow().Count()+1,true));
        Same(B,Game.Book);
        assert(Key(Choice,true));Same(Next,Game.Book);
        assert(Key(0,true,true));Same(B,Game.Book);
    }
    return Again(Next);
}

void Finals(const Reading& At53,Counts& Row)
{
    // Держим одинаковый бюджет ровно на пороге. На №66/76/90/91
    // варьируем число ссор. Счёт за №50 не зависит от решения №49.
    for (int Conflicts=0;Conflicts<=4;++Conflicts)
    {
        auto B=At53;
        int Remaining=Conflicts;
        while (B.Page<FinaleIndex)
        {
            const int N=B.Page;
            const bool Fight=Remaining>0 && (N==66 || N==76 || N==90 || N==91);
            Remaining-=Fight;
            assert(B.Record(Fight || N==53 || N==54 || N==57 || N==63 ? 2:1,true));
        }
        const int Score=At53.Friendship()+4-2*Conflicts;
        const bool Split=Score<=-3,Violent=B.Choice[44]==2;
        const auto Past=B.History();
        assert(B.Friendship()==Score && Past.GarageDollars==GarageTarget);
        assert(Past.Bond==(Split ? Trust::Split:Score>=4 ? Trust::InSync:Trust::Partners));
        for (int Captain:{1,2})
        {
            auto C=B;
            assert(C.Record(Captain,true) && !C.Result());
            const int Count=Captain==1 || Split ? 3:2;
            assert(C.OptionsNow().Count()==Count);
            for (int Last=1;Last<=Count;++Last)
            {
                auto D=C;
                assert(D.Record(Last,true) && D.Finished());
                const auto Done=Again(D).Result();
                const int Id=Split ? 7+Last:Captain==1 ? Last:Last==1 ? 4:Violent ? 5:Score>=4 ? 7:6;
                assert(Done && int(Done->Id)==Id && Provisional(Done->Id)==Split);
                assert(Done->MoneyForCar==(Id==4 || Id==5));
                ++Row.Finals;Row.Mask|=1u<<(Id-1);
                if (D.Choice[50]==2 && Captain==2)
                {
                    if (Score==3 && !Violent && Last==2)
                    {
                        Reading Neutral;
                        assert(Id==6 && Neutral.Decode(Replace(D,50,1)));
                        assert(Neutral.Result() && Neutral.Result()->Id==Ending::TwoYearsLater);
                        ++Row.Lost;
                    }
                    // Третье решение на мосту доступно только после распада.
                    if (Score==-3 && Last==3) {Reject(D,50,1);++Row.Split;}
                }
                Back(D,C);
            }
        }
    }
}

void Window(const Reading& At49)
{
    for (int Deal=1;Deal<=2+At49.BothNamed;++Deal) for (bool Seal:{false,true})
    {
        auto A=Pick(At49,Deal);
        A.Waiver=Seal;
        A=Again(A);
        assert(A.OptionsNow().Count()==3 && Has(A.OptionsNow().C,"эфир"));
        assert(A.Friendship()==At49.Friendship()+(Deal==2 ? -1:1));
        if (Deal==3) Reject(A,48,A.Choice[48]);
        for (int Answer:{1,2,3})
        {
            auto& Row=Ways[Deal-1][Answer-1][Seal];
            const auto B=Pick(A,Answer);
            assert(B.Waiver==Seal && B.Friendship()==A.Friendship()-(Answer==2));
            assert(Has(B.Recall(),"При ней спросил")==bool(Answer==2));
            assert(Has(B.Recall(),"ждёт прямой эфир")==bool(Answer==3));
            Back(B,A);
            const bool Mom=B.Choice[42]!=2,Truck=B.Extra(47);
            const bool Earlier=B.CoinMix() || Deal==3;
            for (int Credits:{1,2})
            {
                const auto C=Pick(B,Credits);
                const bool Hall=Credits==1 && !Mom && !Truck && (Earlier || Answer==3);
                const bool Air=Credits==1 && (Mom || Truck || Hall);
                assert(C.HallOffer()==Hall && C.OptionsNow().Count()==2+Air);
                if (Air) assert(Has(C.OptionsNow().C,Mom ? "бокса":Truck ? "фургона":C.CoinMix() ? "Сдачу":"заявкам"));
                if (Hall && Answer==3) assert(Has(C.Recall(),"гонорар"));
                for (int Source=1;Source<=2+Air;++Source)
                {
                    const auto D=Pick(C,Source);
                    assert(D.OpenBox()==(Source==3 && (Mom || Truck)));
                    if (!Air) Reject(D,52,3);
                    if (Source==3)
                    {
                        Reject(D,51,2);
                        Row.Box+=Mom;Row.Van+=!Mom && Truck;Row.Hall+=Hall;
                        if (Hall && !Earlier)
                        {
                            assert(Answer==3);++Row.Promise;
                            Reject(D,50,1);Reject(D,50,2);
                        }
                    }
                    ++Row.Paths;
                    Back(D,A);Back(D,At49);
                    Finals(D,Row);
                }
            }
        }
    }
}
}

int main()
{
    Legacy();
    for (int Mom:{1,2}) for (int Van:{1,2,3}) for (int Fight:{1,2}) for (int Key:{1,2})
    for (int Trust12:{1,2}) for (int Song:{0,1,2}) for (bool Public:{false,true})
    {
        Reading B;
        while (B.Page<49)
        {
            const int N=B.Page;
            assert(B.Record(N==12 ? Trust12:N==22 ? 2:N==42 ? Mom:N==44 ? Fight:N==45 ? Key:
                N==47 ? Van:N==48 && Song==2 ? 2:1,true));
            if (N==45) B.CoinTake=Song>0;
            if (N==48) B.BothNamed=Public;
        }
        assert(B.CoinMix()==(Song==2));
        Window(Again(B));
    }
    std::puts("deal49,answer50,waiver,paths53,hall,promise_only,box,van,finals,lost_reunion,split_bridge,ending_mask");
    int Paths=0,FinalCount=0,Promise=0,Lost=0,Split=0;
    for (int I=0;I<3;++I) for (int J=0;J<3;++J) for (int K=0;K<2;++K)
    {
        const auto& R=Ways[I][J][K];
        assert(R.Paths && R.Hall && R.Box && R.Van && R.Mask==0x3ffu);
        assert(bool(R.Promise)==(J==2 && I!=2));
        assert(bool(R.Lost)==(J==1) && bool(R.Split)==(J==1));
        assert(R.Paths==Ways[I][J][0].Paths && R.Finals==Ways[I][J][0].Finals);
        Paths+=R.Paths;FinalCount+=R.Finals;Promise+=R.Promise;Lost+=R.Lost;Split+=R.Split;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",I+1,J+1,K,R.Paths,R.Hall,R.Promise,
            R.Box,R.Van,R.Finals,R.Lost,R.Split,R.Mask);
    }
    assert(Longest==128);
    std::fprintf(stderr,"WindowPaths: %d paths, %d promise only, %d finals, %d lost reunion, %d bridge split, "
        "%d loads, %d undo, %d rejected, max %d bytes\n",Paths,Promise,FinalCount,Lost,Split,Loads,Undos,Rejected,Longest);
}
