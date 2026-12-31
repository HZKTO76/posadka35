// №47–48. Отдельно проверяем право послать Бпанчика, доставку второго
// микрофона и контакт с переезда. Сравниваем ветки из одного журнала.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Totals
{
    int Shows=0,Paths=0,Phone=0,Box=0,Van=0,Hall=0,Lift=0,Gate=0,Short=0;
};
int Loads=0,Denied=0,Undos=0,Finals=0;

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.ShortCut==B.ShortCut && A.CoinTake==B.CoinTake && A.CoinMix()==B.CoinMix());
    assert(A.Friendship()==B.Friendship() && A.History().GarageDollars==B.History().GarageDollars);
    assert(Text(A.Recall())==B.Recall() && A.OptionsNow().Count()==B.OptionsNow().Count());
}

Reading Reload(const Reading& A)
{
    Reading B;
    assert(A.Encode().size()<=128 && B.Decode(A.Encode()));
    Same(A,B);++Loads;
    return B;
}

void Back(Reading B,const Reading& A)
{
    while (B.Page>A.Page) {assert(B.Undo());++Undos;}
    Same(A,B);
}

void Reject(const Reading& A,int Page,char Digit)
{
    auto Bytes=A.Encode();
    Bytes[Bytes.size()-1-A.Page+Page]=Digit;
    auto B=A;
    assert(!B.Decode(Bytes));
    Same(A,B);++Denied;
}

Reading Road(int Parts,int Show,int Mom,int Key,bool Coin,bool Edit,int Tape,bool Fight=false)
{
    Reading B;
    while (B.Page<47)
    {
        const int N=B.Page;
        const int Pick=N==12 || N==22 || (N==44 && Fight) ? 2:N==33 && Parts==3 ? 3:
            N==35 ? Parts:N==36 ? Show:N==42 ? Mom:N==45 ? Key:N==46 ? Tape:1;
        assert(B.Record(Pick,true));
        if (N==32) B.Relay32=Parts==3;
        if (N==41) B.JointCall=Mom==3 || Key==3;
        if (N==43) B.ShortCut=Edit;
        if (N==45) B.CoinTake=Coin;
    }
    const bool Crew=Parts!=2 && Show==1;
    assert(B.OptionsNow().Count()==2+Crew && (Text(B.Recall()).find("переезда")!=Text::npos)==(Tape==3));
    if (Crew) assert(Text(B.OptionsNow().C).find("Бпанчика")!=Text::npos);
    else assert(!B.Record(3,true));
    return Reload(B);
}

Reading Concert(const Reading& A,int Route,int Song)
{
    auto B=A;
    assert(B.Record(Route,false));B=Reload(B);
    assert(B.Page==48 && B.OptionsNow().Count()==1+A.CoinTake);
    Back(B,A);
    if (Route==3) {Reject(B,35,'2');Reject(B,36,'2');}
    const auto O=B.OptionsNow();
    const Text Story=B.Recall();
    if (A.CoinTake)
    {
        assert((Story.find("Бпанчик")!=Text::npos)==(Route==3));
        assert(Text(O.A).find(Route==2 ? "зал":"два микрофона")!=Text::npos);
        assert(Text(O.B).find(Route==2 ? "хлопки":"Утюгом")!=Text::npos);
    }
    else assert(Story.find(Route==1 ? "запасной микрофон":Route==2 ? "зал":"Бпанчик")!=Text::npos);
    for (int Hz:{30,60,120})
    {
        Rehearsal Scene{B,true};
        const auto Press=[&](bool Role,int Pick,bool Enter)
        {
            return Scene.Step(1./Hz,true,false,false,Enter,false,Pick,false,Role);
        };
        assert(!Press(false,Song,!A.CoinTake));
        assert(!Press(true,A.CoinTake ? 3:2,false));
        Same(B,Scene.Book);
        assert(Press(true,A.CoinTake ? Song:0,!A.CoinTake));
        assert(Scene.Book.Page==49 && Scene.Book.CoinMix()==(Song==2));
        Back(Scene.Book,B);
    }
    auto C=B;
    assert(C.Record(Song,false));
    if (Song==2)
    {
        assert(Text(C.Recall()).find(Route==2 ? "хлопки":"на бис")!=Text::npos);
        Reject(C,45,char('0'+C.Choice[45]));
    }
    else if (!A.CoinTake) Reject(C,48,'2');
    assert(A.Friendship()==C.Friendship());
    return Reload(C);
}

void Future(const Reading& Song,int Credits,Totals& Row)
{
    auto A=Song;
    assert(A.Record(1,true) && A.Record(1,true) && A.Record(Credits,true));
    const bool Crew=A.Choice[47]==3,Named=Credits==1;
    const bool Box=Named && A.Choice[42]!=2;
    const bool Van=Named && !Box && Crew;
    const bool Hall=Named && !Box && !Van && A.Choice[48]==2;
    const bool Air=Box || Van || Hall;
    assert(A.OptionsNow().Count()==2+Air);
    if (Air) assert(Text(A.OptionsNow().C).find(Box ? "бокса":Van ? "фургона":"ДК")!=Text::npos);
    for (int Cash=1;Cash<=2+Air;++Cash)
    {
        auto B=A;
        assert(B.Record(Cash,true));B=Reload(B);
        const bool Broadcast=Cash==3,Open=Broadcast && (Box || Van);
        assert(B.OpenBox()==Open);
        Row.Box+=Broadcast && Box;Row.Van+=Broadcast && Van;Row.Hall+=Broadcast && Hall;
        // Бпанчик помогает у банковской двери даже на машине брата.
        // Это не даёт права на фургон в №47. Одна потерянная сумка меняет порог.
        while (B.Page<67) assert(B.Record(B.Page==56 ? 2:B.Page==59 ? 3:1,true));
        const bool Lost=B.Choice[36]==2;
        assert(B.History().GarageDollars==GarageTarget-(Lost ? 50'000:0));
        Row.Short+=Lost;
        const bool Lift=B.Choice[45]==3 && Named && Cash!=2;
        assert(B.OptionsNow().Count()==2+Lift);
        Row.Lift+=Lift;
        while (B.Page<78) assert(B.Record(B.Page==67 && Lift ? 3:1,true));
        const bool Phone=B.Choice[46]==3;
        assert(B.OptionsNow().Count()==2+Phone);
        Row.Phone+=Phone;
        assert(B.Record(Phone ? 3:1,true));
        if (Phone) assert(Text(B.Recall()).find("Звукач")!=Text::npos);
        assert(B.Record(1,true) && B.Record(1,true));
        const bool Gate=Open && B.Choice[45]!=2;
        assert(B.OptionsNow().Count()==2+Gate);
        Row.Gate+=Gate;
        assert(B.Record(Gate ? 3:1,true));B=Reload(B);
        if (Gate && Van) Reject(B,47,'1'); // с эфиром из ДК бокс останется закрыт
        if (Phone) Reject(B,46,'1');
        Back(B,Song);++Row.Paths;
    }
}

// По одному представителю на тип исхода для каждого комплекта стоек,
// показа и выступления. Не перемножаем все истории с каждой развязкой.
unsigned Endings(int Parts,int Show,int Route,bool Coin,int Song)
{
    unsigned Mask=0;
    for (int Run:{0,1,2,3})
    {
        const bool Split=Run==3;
        const auto A=Road(Parts,Show,1,1,Coin,false,1,Run==2);
        auto B=A;
        assert(B.Record(Route,true) && B.Record(Song,true));
        while (B.Page<FinaleIndex)
        {
            const int N=B.Page;
            const bool Apart=Split && (N==49 || N==66 || N==76 || N==90 || N==91);
            assert(B.Record(Apart || (N==59 && Run==1) ? 2:N==59 ? 3:1,true));
        }
        assert(B.History().Bond==(Split ? Trust::Split:Trust::InSync));
        for (int Captain:{1,2})
        {
            auto C=B;
            assert(C.Record(Captain,true));
            for (int Last=1;Last<=C.OptionsNow().Count();++Last)
            {
                auto D=C;
                assert(D.Record(Last,true));D=Reload(D);
                const auto Outcome=D.Result();
                assert(Outcome && Provisional(Outcome->Id)==Split);
                Mask|=1u<<(int(Outcome->Id)-1);++Finals;
                Back(D,A);
            }
        }
    }
    assert(Mask==0x3ffu);
    return Mask;
}

void Legacy()
{
    // До первого живого дубля у эстрады записывали 1 при любом решении на трассе.
    for (char Route:Text("123"))
    {
        const auto Old="P35C1/"+std::string(47,'1')+Route;
        Reading B;
        assert(B.Decode(Old+".") && B.Page==48 && !B.CoinTake && !B.CoinMix());
        assert(B.OptionsNow().Count()==1 && B.Encode()==Old+".");
        assert(B.Record(1,true) && B.Encode()==Old+"1.");
        Reject(B,48,'2');Reject(B,47,'4');
        assert(B.Undo() && B.Encode()==Old+".");
        assert(B.Undo() && B.Page==47 && B.Encode()=="P35C1/"+std::string(47,'1')+".");
        assert(B.Record(Route-'0',true) && B.Encode()==Old+".");
    }
}
}

int main()
{
    Legacy();
    int Shows=0,Paths=0;
    std::puts("parts35,show36,van47,mics48,coin45,song48,shows49,paths82,box52,van52,hall52,lift67,engineer78,gate81,under2m,endings_hex");
    for (int Parts:{1,2,3}) for (int Show:{1,2})
        for (int Route=1;Route<=2+(Parts!=2 && Show==1);++Route)
            for (bool Coin:{false,true}) for (int Song=1;Song<=1+Coin;++Song)
    {
        Totals Row;
        for (int Mom:{1,2,3}) for (int Key=1;Key<=2+(Mom!=2);++Key)
            for (bool Edit:{false,true}) for (int Tape=1;Tape<=2+Edit;++Tape)
        {
            const auto A=Road(Parts,Show,Mom,Key,Coin,Edit,Tape);
            const auto C=Concert(A,Route,Song);
            Future(C,1,Row);Future(C,2,Row);
            ++Row.Shows;
        }
        const auto Mask=Endings(Parts,Show,Route,Coin,Song);
        assert(Row.Shows==40 && Row.Box==30 && Row.Van==10*(Route==3));
        assert(Row.Hall==10*(Route!=3 && Song==2) && Row.Phone*5==Row.Paths);
        assert(Row.Gate==20+Row.Van/2 && Row.Lift==20 && Row.Short==(Show==2 ? Row.Paths:0));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",
            Parts,Show,Route,Route==2 ? 1:2,Coin,Song,Row.Shows,Row.Paths,Row.Box,Row.Van,Row.Hall,Row.Lift,Row.Phone,Row.Gate,Row.Short,Mask);
        Shows+=Row.Shows;Paths+=Row.Paths;
    }
    std::fprintf(stderr,"SoundcheckPaths: %d shows, %d paths, %d finals, %d loads, %d undo, %d rejected\n",
        Shows,Paths,Finals,Loads,Undos,Denied);
}
