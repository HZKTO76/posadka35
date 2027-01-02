// №45. Запасной ключ и отдельный дубль пятака. Проверяем читку после живой сцены,
// четыре источника аванса (включая продажу или залог), проход через бокс и исходы.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Counts
{
    int Paths=0,Hall=0,Box=0,Van=0,Lift=0,Drive=0,Finals=0;
    unsigned Mask=0;
};
Counts Ways[3][3]; // без записи, без монтажа, с монтажом
int Loads=0,Rejected=0,Undos=0,Longest=0;

void Equal(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.CoinTake==B.CoinTake && A.CoinMix()==B.CoinMix() && A.HallOffer()==B.HallOffer());
    assert(A.OpenBox()==B.OpenBox() && A.MayShareKey()==B.MayShareKey() && A.CrewLift()==B.CrewLift());
    assert(A.ShortCut==B.ShortCut && A.JointCall==B.JointCall);
    assert(A.History().Record==B.History().Record && A.History().GarageDollars==B.History().GarageDollars);
    assert(A.Friendship()==B.Friendship() && Text(A.Recall())==B.Recall());
}

Reading Reload(const Reading& A)
{
    Reading B;
    const auto Bytes=A.Encode();
    Longest=std::max(Longest,int(Bytes.size()));
    assert(Bytes.size()<=128 && B.Decode(Bytes));
    Equal(A,B);++Loads;
    return B;
}

void Reject(Reading& B,std::string Bytes,int Page,char Change)
{
    const auto Old=B;
    Bytes[Bytes.size()-1-Old.Page+Page]=Change;
    assert(!B.Decode(Bytes));
    Equal(Old,B);++Rejected;
}

void Back(Reading B,const Reading& Old)
{
    while (B.Page>Old.Page) {assert(B.Undo());++Undos;}
    Equal(B,Old);
}

void Compatibility()
{
    const auto Old="R/K/E30/B29/L20/D28/S26/P35C3/0E/111133133113211111211112133233332"+std::string(61,'1')+".";
    assert(Old.size()==128);
    const auto Start=Old.size()-95;
    Reading B;
    for (int Key:{1,2,3})
    {
        auto Live=Old;
        Live[Start+41]='D';Live[Start+43]='G';
        Live[Start+45]=char('H'+Key-1);Live[Start+48]='2';Live[Start+52]='3';
        if (Key!=2) Live[Start+81]='3';
        assert(B.Decode(Live) && B.Encode()==Live && B.Choice[45]==Key && B.CoinMix());
        assert(B.ShortCut && B.JointCall && B.OpenBox() && B.Finished() && B.Result());
        B=Reload(B);
        for (int N=0;N<B.Page;++N) if (N!=45) Reject(B,Live,N,Live[Start+45]);
        for (char Ch:Text("0GKL123")) Reject(B,Live,45,Ch);
        Reject(B,Live,48,'3');
        if (Key==3) Reject(B,Live,41,'1');
        if (Key==1) Reject(B,Live,45,'I');
        assert(B.Decode(Old) && B.Encode()==Old && !B.CoinTake && !B.CoinMix());
        assert(B.Finished() && B.Result() && !B.OpenBox() && !B.ShortCut && !B.JointCall);
        Reject(B,Old,45,'J');
        Reject(B,Old,48,'2');
    }
}

Reading Choose(const Reading& Before,int Pick)
{
    Reading After=Before;
    assert(After.Record(Pick,false));
    const bool Single=Before.OptionsNow().Count()==1;
    for (int Hz:{30,60,120})
    {
        Rehearsal Game;Game.Book=Before;Game.Open=true;
        const auto Press=[&](int Key,bool RightHero)
        {
            return Game.Step(1./Hz,true,false,false,Single && Key==1,false,Key,false,RightHero);
        };
        if (Cards[Before.Page].Role!='B') assert(!Press(Pick,false));
        if (Before.OptionsNow().Count()<3) assert(!Press(3,true));
        Equal(Before,Game.Book);
        assert(Press(Pick,true));
        Game.Close();
        Equal(After,Game.Book);
    }
    Back(After,Before);
    return Reload(After);
}

Reading Yard(int Mom,int Gate,bool Edit,bool Prior)
{
    Reading B;
    while (B.Page<45)
    {
        const int N=B.Page;
        const int Pick=N==26 && Prior ? 2:N==42 ? Mom:N==44 ? Gate:N==7 || N==8 || N==11 || N==19 || N==20 || N==34 ? 3:
            N==12 || N==18 || N==22 ? 2:1;
        assert(B.Record(Pick,true));
        if (N==41) B.JointCall=true;
        if (N==43) B.ShortCut=Edit;
    }
    assert(!B.Friendship() && B.OptionsNow().Count()==2+int(Mom!=2 && Gate!=2));
    return Reload(B);
}

void Finish(Reading B,const Reading& YardStart,int Run,Counts& Row)
{
    const bool Split=Run==2;
    const bool Violence=YardStart.Choice[26]==2 || YardStart.Choice[44]==2;
    while (B.Page<FinaleIndex) assert(B.Record(Split && B.Page>=90 ? 2:1,true));
    const auto Past=B.History();
    assert(Past.Bond==(Split ? Trust::Split:Trust::InSync));
    assert((Past.Record==Profile::Violent)==Violence);
    assert(Past.GarageDollars==(Run==1 ? 1'550'000:GarageTarget));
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
            D=Reload(D);
            const auto Result=D.Result();
            const int Id=Split ? 7+Last:Captain==1 ? Last:Last==1 ? 4:Violence ? 5:Run==1 ? 6:7;
            assert(Result && int(Result->Id)==Id && Provisional(Result->Id)==Split);
            Row.Mask|=1u<<(Id-1);++Row.Finals;
            Back(D,YardStart);
        }
    }
}

void Routes(Reading B,const Reading& YardStart,int Run,Counts& Row)
{
    const bool Hall=B.Extra(52) && B.Choice[42]==2 && !B.Extra(47);
    const bool Box=B.Extra(52) && B.Choice[42]!=2;
    const bool Van=B.Extra(52) && B.Choice[42]==2 && B.Extra(47);
    ++Row.Paths;Row.Hall+=Hall;Row.Box+=Box;Row.Van+=Van;
    assert(B.OpenBox()==(Box || Van));
    if (Hall)
    {
        assert(Text(B.Recall()).find("закрыт")!=Text::npos);
        for (const int N:{48,51}) Reject(B,B.Encode(),N,N==48 ? '1':'2');
    }
    if (Van) assert(Text(B.Recall()).find("фургона")!=Text::npos);
    while (B.Page<67)
        assert(B.Record(B.Page==59 ? (Run==1 ? 2:3):B.Page==66 && Run==2 ? 2:1,true));
    const bool Lift=B.Extra(45) && B.First(51) && B.Choice[52]!=2;
    assert(B.CrewLift()==Lift && B.OptionsNow().Count()==2+int(Lift));
    Row.Lift+=Lift;
    while (B.Page<81)
        assert(B.Record(B.Page==67 && Lift ? 3:B.Page==76 && Run==2 ? 2:1,true));
    const bool Passage=(Box || Van) && B.Choice[45]!=2;
    assert(B.OptionsNow().Count()==2+int(Passage));
    if (Hall) assert(Text(B.Recall()).find("закрыт")!=Text::npos);
    Row.Drive+=Passage;
    assert(B.Record(Passage ? 3:1,true));
    if (!Passage) Reject(B,B.Encode(),81,'3');
    Finish(B,YardStart,Run,Row);
}

void Concert(const Reading& Stage,const Reading& YardStart,int Pick)
{
    const bool Mix=Pick==2;
    auto& Row=Ways[Stage.Choice[45]-1][Mix ? 2:int(Stage.CoinTake)];
    assert(Stage.OptionsNow().Count()==1+int(Stage.CoinTake));
    auto After=Choose(Stage,Pick);
    assert(After.CoinMix()==Mix && After.Friendship()==Stage.Friendship());
    if (Mix) assert(Text(After.Recall()).find(Stage.Choice[47]==2 ? "хлопки":"на бис")!=Text::npos);
    for (int Run:{0,1,2})
    {
        auto B=After;
        assert(B.Record(Run==2 ? 2:1,true) && B.Record(1,true));
        for (int Name:{1,2})
        {
            const auto C=Choose(B,Name);
            const bool Hall=Mix && Name==1 && C.Choice[42]==2 && !C.Extra(47);
            const bool Offer=Name==1 && (C.Choice[42]!=2 || C.Extra(47) || Mix);
            assert(C.HallOffer()==Hall && C.OptionsNow().Count()==2+int(Offer));
            if (Offer) assert((Text(C.OptionsNow().C).find("ДК")!=Text::npos)==Hall);
            for (int Cash=1;Cash<=C.OptionsNow().Count();++Cash)
                Routes(Choose(C,Cash),YardStart,Run,Row);
        }
    }
}

void Play(const Reading& Start,int Key,bool Take)
{
    auto B=Choose(Start,Key);
    assert(!B.CoinTake && B.Friendship()==(Key==2 ? -1:1));
    B.CoinTake=Take; // Запись доступна только при игре во дворе.
    B=Reload(B);
    Back(B,Start);
    assert(B.OptionsNow().Count()==2+int(Start.ShortCut));
    for (int Tape=1;Tape<=B.OptionsNow().Count();++Tape)
    {
        const auto C=Choose(B,Tape);
        assert(C.CoinTake==Take && C.OptionsNow().Count()==3);
        for (int Sound:{1,2,3})
        {
            const auto Stage=Choose(C,Sound);
            if (Take) assert(Text(Stage.Recall()).find(Sound==3 ? "пятаком":"пятака")!=Text::npos);
            for (int Pick=1;Pick<=1+int(Take);++Pick) Concert(Stage,Start,Pick);
        }
    }
}
}

int main()
{
    Compatibility();
    for (int Mom:{1,2,3}) for (int Gate:{1,2,3}) for (bool Edit:{false,true}) for (bool Prior:{false,true})
    {
        const auto Start=Yard(Mom,Gate,Edit,Prior);
        for (int Key=1;Key<=Start.OptionsNow().Count();++Key)
            for (bool Take:{false,true}) Play(Start,Key,Take);
    }
    std::puts("key45,take45,mix48,paths53,hall52,box52,van52,lift67,drive81,finals,ending_mask");
    int Paths=0,Hall=0,Finals=0;
    for (int K=0;K<3;++K) for (int I=0;I<3;++I)
    {
        const auto& R=Ways[K][I];
        assert(R.Paths && R.Mask==0x3ffu);
        assert(bool(R.Hall)==(I==2 && K!=2) && bool(R.Lift)==(K==2) && bool(R.Drive)==(K!=1));
        assert(R.Paths==Ways[K][0].Paths+R.Hall && R.Drive==Ways[K][0].Drive);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",K+1,I!=0,I==2,R.Paths,R.Hall,R.Box,R.Van,R.Lift,R.Drive,R.Finals,R.Mask);
        Paths+=R.Paths;Hall+=R.Hall;Finals+=R.Finals;
    }
    assert(Longest==128);
    std::fprintf(stderr,"SparePaths: %d paths, %d hall broadcasts, %d finals, %d loads, %d undo, %d rejected, max %d bytes\n",
        Paths,Hall,Finals,Loads,Undos,Rejected,Longest);
}
