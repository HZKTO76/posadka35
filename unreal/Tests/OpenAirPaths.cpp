// №48. Звон пятака и публичный ответ Царёва независимы. Проверяем
// договор Утюга, эфир с БПАН, поздние последствия и оба пути к развязке.
#include "PosadkaChapters.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaChapters;
using Text=std::string_view;
struct Counts
{
    int Shows=0,Paths=0,Pair=0,Hall=0,Requests=0,Van=0,Box=0,Lift=0,Phone=0,Drive=0,Finals=0;
    unsigned Mask=0;
};
Counts Ways[3][3][2]; // фургон, без пятака / без монтажа / с монтажом, имена в зале
int Loads=0,Denied=0,Undos=0,Longest=0;

void Same(const Reading& A,const Reading& B)
{
    assert(A.Page==B.Page && A.Choice==B.Choice && A.Encode()==B.Encode());
    assert(A.ShortCut==B.ShortCut && A.CoinTake==B.CoinTake && A.BothNamed==B.BothNamed);
    assert(A.CoinMix()==B.CoinMix() && A.HallOffer()==B.HallOffer() && A.OpenBox()==B.OpenBox());
    assert(A.CrewLift()==B.CrewLift() && A.Friendship()==B.Friendship());
    const auto P=A.History(),Q=B.History();
    assert(P.Record==Q.Record && P.Bond==Q.Bond && P.GarageDollars==Q.GarageDollars);
    assert(Text(A.Recall())==B.Recall() && A.OptionsNow().Count()==B.OptionsNow().Count());
}

Reading Reload(const Reading& A)
{
    Reading B;
    const auto Bytes=A.Encode();
    Longest=std::max(Longest,int(Bytes.size()));
    assert(Bytes.size()<=128 && B.Decode(Bytes));
    Same(A,B);++Loads;
    return B;
}

void Reject(Reading B,std::string Bytes)
{
    const auto Old=B;
    assert(!B.Decode(Bytes));
    Same(B,Old);++Denied;
}
void Reject(const Reading& A,int Page,char Tag)
{
    auto Bytes=A.Encode();
    Bytes[Bytes.size()-1-A.Page+Page]=Tag;
    Reject(A,Bytes);
}

void Back(Reading B,const Reading& To)
{
    while (B.Page>To.Page) {assert(B.Undo());++Undos;}
    Same(B,To);
}

void Legacy()
{
    // Все три версии с оттиском и без него. Полный старый журнал уже занимает
    // 128 байт. K/L заменяют старую цифру только в №48, не удлиняя журнал.
    const auto Choices=std::string("111133133113211111211112133233332")+std::string(61,'1')+".";
    Reading B;
    for (char Family:Text("CA")) for (const auto* Version:{"1/","2/1/","3/0E/"})
    {
        auto Prefix=std::string("P35")+Family+Version;
        if (*Version=='3') Prefix="R/K/E30/B29/L20/D28/S26/"+Prefix;
        const auto Old=Prefix+(*Version=='3' ? Choices:std::string(94,'1')+".");
        if (*Version=='3') assert(Old.size()==128);
        const auto Slot=Prefix.size();
        for (char Song:Text("12"))
        {
            auto Tape=Old;
            if (Song=='2') Tape[Slot+45]='H';
            Tape[Slot+48]=Song;
            assert(B.Decode(Tape) && B.Encode()==Tape && !B.BothNamed && B.CoinMix()==(Song=='2'));
            assert(B.Finished() && B.Result());
            Reject(B,49,'3');
            auto Live=Tape;
            const char Marker=Song=='2' ? 'L':'K';
            Live[Slot+48]=Marker;Live[Slot+49]='3';
            assert(B.Decode(Live) && B.Encode()==Live && B.Finished() && B.Result());
            assert(B.BothNamed && B.CoinMix()==(Song=='2') && B.Extra(49));
            B=Reload(B);
            for (int I=0;I<B.Page;++I) if (I!=48) Reject(B,I,Marker);
            for (char Ch:Text("0123JMN")) Reject(B,48,Ch);
            Reject(B,Live.substr(0,Live.size()-1)+"1.");
            if (Song=='1') Reject(B,48,'L');
            else Reject(B,45,'1');
            assert(B.Undo());
            assert(B.Decode(Tape) && B.Encode()==Tape && !B.BothNamed);
        }
    }
}

// Читка не должна выдавать Царёву публичный дубль. Утюг решает за кого
// подписываться уже в следующей миссии. Роли в обеих общих сценах свободны.
Reading Choose(const Reading& B,int Pick)
{
    constexpr Text Roles="UTBTUTBTU";
    assert(B.Page>=45 && B.Page<=53);
    const char Role=Roles[B.Page-45];
    assert(Cards[B.Page].Role==Role);
    auto Next=B;
    assert(Next.Record(Pick,false));
    const bool Enter=B.OptionsNow().Count()==1;
    for (int Hz:{30,60,120})
    {
        Rehearsal Game;Game.Book=B;Game.Open=true;
        const auto Press=[&](char Hero,int Key,bool Confirm)
        {
            return Game.Step(1./Hz,true,false,false,Confirm,false,Key,false,Role=='B' || Role==Hero);
        };
        if (Role!='B') assert(!Press(Role=='U' ? 'T':'U',Pick,Enter));
        assert(!Press(Role,B.OptionsNow().Count()+1,false));
        Same(B,Game.Book);
        assert(Press(Role=='B' ? 'T':Role,Enter ? 0:Pick,Enter));Same(Next,Game.Book);
        if (Role=='B')
        {
            Game.Book=B;
            assert(Press('U',Pick,Enter));Same(Next,Game.Book);
        }
    }
    Back(Next,B);
    return Reload(Next);
}

Reading Yard(int Mom,int Gate,bool Edit,bool Crew)
{
    Reading B;
    while (B.Page<45)
    {
        const int N=B.Page;
        const int Pick=N==42 ? Mom:N==44 ? Gate:N==35 && !Crew ? 2:
            N==7 || N==8 || N==11 || N==19 || N==20 || N==34 || N==37 ? 3:
            N==12 || N==18 || N==22 ? 2:1;
        assert(B.Record(Pick,true));
        if (N==41) B.JointCall=true;
        if (N==43) B.ShortCut=Edit;
    }
    assert(B.Friendship()==0 && B.OptionsNow().Count()==2+(Mom!=2 && Gate!=2));
    return Reload(B);
}

void Endings(const Reading& Base,Counts& Row)
{
    // Варьируем четыре решения о доверии и два баланса. 2 млн включены.
    for (int Run:{0,1,2,3})
    {
        auto B=Base;
        while (B.Page<FinaleIndex)
        {
            const int N=B.Page;
            const bool Dispute=(Run==2 && (N==66 || N==76 || N==90 || N==91)) || (Run==3 && N==66);
            const bool Special=(N==67 && B.CrewLift()) || (N==68 && B.Extra(67)) ||
                (N==78 && B.Extra(46)) || (N==81 && B.OpenBox() && B.Choice[45]!=2);
            assert(B.Record(Special || N==59 ? 3:Dispute || (Run==1 && N==61) ? 2:1,true));
        }
        const int TrustScore=Base.Friendship()+(Run==2 ? -4:Run==3 ? 2:4);
        const auto Bond=TrustScore>=4 ? Trust::InSync:TrustScore<=-3 ? Trust::Split:Trust::Partners;
        const bool Violent=B.Choice[44]==2,Split=Bond==Trust::Split;
        const auto Money=GarageTarget-(Run==1 ? 100'000:0);
        const auto Past=B.History();
        assert(B.Friendship()==TrustScore && Past.Bond==Bond && Past.GarageDollars==Money);
        assert((Past.Record==Profile::Violent)==Violent);
        for (int Captain:{1,2})
        {
            auto C=B;
            assert(C.Record(Captain,true));
            const int LastCount=Captain==1 || Split ? 3:2;
            assert(C.OptionsNow().Count()==LastCount);
            for (int Last=1;Last<=LastCount;++Last)
            {
                auto D=C;
                assert(D.Record(Last,true));
                const int Id=Split ? 7+Last:Captain==1 ? Last:Last==1 ? 4:Violent ? 5:
                    Run!=1 && Bond==Trust::InSync ? 7:6;
                const auto Result=Reload(D).Result();
                assert(Result && int(Result->Id)==Id && Provisional(Result->Id)==Split);
                assert(Result->MoneyForCar==((Id==4 || Id==5) && Run!=1));
                Row.Mask|=1u<<(Id-1);++Row.Finals;
            }
        }
    }
}

void Future(const Reading& Base,const Reading& Stage,Counts& Row)
{
    const bool Pair=Base.Extra(49),Hall=Base.Extra(52) && Base.HallOffer();
    const bool Van=Base.Extra(52) && Base.Choice[42]==2 && Base.Extra(47);
    const bool Box=Base.Extra(52) && Base.Choice[42]!=2;
    const bool Lift=Base.Extra(45) && Base.First(51) && Base.Choice[52]!=2;
    const bool Gate=(Box || Van) && Base.Choice[45]!=2;
    const bool Phone=Base.Extra(46);
    ++Row.Paths;Row.Pair+=Pair;Row.Hall+=Hall;Row.Requests+=Hall && !Base.CoinMix();
    Row.Box+=Box;Row.Van+=Van;Row.Lift+=Lift;Row.Drive+=Gate;Row.Phone+=Phone;
    assert(Base.OpenBox()==(Box || Van) && Base.CrewLift()==Lift);
    // Приглашение на концерт по заявкам не заменяет ключ от бокса.
    if (Hall && !Base.CoinMix()) Reject(Base,49,'1');
    if (Hall && !Pair) Reject(Base,48,Base.BothNamed ? 'K':'1');
    const int Options=2+int(Base.Choice[53]==2);
    assert(Base.OptionsNow().Count()==Options);
    for (int Pick=1;Pick<=Options;++Pick)
    {
        auto B=Base;
        assert(B.Record(Pick,true));
        const bool Saved=Pick==3 || (Pick==2 && B.Choice[53]==2);
        assert((Text(B.Recall()).find("50 тысяч")==Text::npos)==Saved);
        while (B.Page<67) assert(B.Record(B.Page==59 ? 3:1,true));
        assert(B.History().GarageDollars==GarageTarget+50'000*Saved);
        assert(B.OptionsNow().Count()==2+Lift);
        assert(B.Record(Lift ? 3:1,true) && B.OptionsNow().Count()==2+Lift);
        assert(B.Record(Lift ? 3:1,true));
        while (B.Page<78) assert(B.Record(1,true));
        assert(B.OptionsNow().Count()==2+Phone && B.Record(Phone ? 3:1,true));
        assert(B.Record(1,true) && B.Record(1,true));
        assert(B.OptionsNow().Count()==2+Gate);
        if (Hall) assert(Text(B.Recall()).find("закрыт")!=Text::npos);
        assert(B.Record(Gate ? 3:1,true));
        if (!Gate) Reject(B,81,'3');
        Back(Reload(B),Stage);
    }
    Endings(Base,Row);
}

void Contract(const Reading& Show,const Reading& Stage,Counts& Row)
{
    ++Row.Shows;
    assert(Show.OptionsNow().Count()==2+Show.BothNamed);
    if (Show.BothNamed)
    {
        assert(Text(Show.OptionsNow().C).find("две подписи")!=Text::npos);
        assert(Text(Show.Recall()).find(Show.CoinMix() ? "назвал обоих":"Я и Утюг")!=Text::npos);
    }
    for (int Sign=1;Sign<=2+Show.BothNamed;++Sign)
    {
        const auto A=Choose(Show,Sign);
        assert(A.Friendship()==Show.Friendship()+(Sign==2 ? -1:1));
        if (Sign==3)
        {
            assert(Text(A.Recall()).find("двое")!=Text::npos);
            Reject(A,48,char('0'+A.Choice[48]));
        }
        else if (!Show.BothNamed) Reject(A,49,'3');
        const auto B=Choose(A,1);
        const bool Requests=Sign==3 || Show.CoinMix();
        const bool Invite=Requests && Show.Choice[42]==2 && !Show.Extra(47);
        assert((Text(B.Recall()).find("ДК")!=Text::npos)==Invite);
        for (int Credit:{1,2})
        {
            const auto C=Choose(B,Credit);
            const bool Hall=Invite && Credit==1;
            const bool Air=Credit==1 && (Show.Choice[42]!=2 || Show.Extra(47) || Requests);
            assert(C.HallOffer()==Hall && C.OptionsNow().Count()==2+Air);
            if (Air)
            {
                const Text Label=C.OptionsNow().C;
                assert(Label.find(Hall ? (Show.CoinMix() ? "Сдачу":"заявкам"):
                    Show.Choice[42]==2 ? "фургона":"бокса")!=Text::npos);
            }
            for (int Cash=1;Cash<=2+Air;++Cash)
            {
                const auto D=Choose(C,Cash);
                if (Cash==3 && Hall)
                    assert(Text(D.Recall()).find(Show.CoinMix() ? "Сдача":"Заказов")!=Text::npos);
                if (!Air) Reject(D,52,'3');
                for (int Ride:{1,2}) Future(Choose(D,Ride),Stage,Row);
            }
        }
    }
}

void Concert(const Reading& Stage)
{
    assert(Stage.Page==48 && !Stage.BothNamed && Stage.OptionsNow().Count()==1+Stage.CoinTake);
    for (int Song=1;Song<=1+Stage.CoinTake;++Song)
    {
        const auto Read=Choose(Stage,Song);
        assert(!Read.BothNamed && Read.CoinMix()==(Song==2) && Read.Friendship()==Stage.Friendship());
        for (bool Public:{false,true})
        {
            auto Show=Read;
            Show.BothNamed=Public;
            const auto Bytes=Show.Encode();
            assert(Bytes.size()==Read.Encode().size() && Bytes[Bytes.size()-2]==(Public ? 'K'-1:'0')+Song);
            Show=Reload(Show);
            Back(Show,Stage);
            if (!Stage.CoinTake) Reject(Show,48,Public ? 'L':'2');
            if (Song==2) Reject(Show,45,char('0'+Stage.Choice[45]));
            Contract(Show,Stage,Ways[Stage.Choice[47]-1][Song==2 ? 2:int(Stage.CoinTake)][Public]);
        }
    }
}
}

int main()
{
    Legacy();
    for (int Mom:{1,2,3}) for (int Gate:{1,2,3}) for (bool Edit:{false,true}) for (bool Crew:{false,true})
    {
        const auto Start=Yard(Mom,Gate,Edit,Crew);
        for (int Key=1;Key<=Start.OptionsNow().Count();++Key) for (bool Coin:{false,true})
        {
            auto A=Choose(Start,Key);
            A.CoinTake=Coin;A=Reload(A);
            for (int Tape=1;Tape<=2+Edit;++Tape)
            {
                const auto B=Choose(A,Tape);
                assert(B.OptionsNow().Count()==2+Crew);
                for (int Van=1;Van<=2+Crew;++Van) Concert(Choose(B,Van));
            }
        }
    }
    std::puts("van47,take45,mix48,named48,shows49,paths54,pair49,hall52,requests52,van52,box52,lift67,phone78,gate81,finals,ending_mask");
    int Shows=0,Paths=0,Requests=0,Finals=0;
    for (int I=0;I<3;++I) for (int J=0;J<3;++J) for (int K=0;K<2;++K)
    {
        const auto& R=Ways[I][J][K];
        assert(R.Shows && R.Paths && R.Mask==0x3ffu && R.Phone*5==R.Paths);
        assert(bool(R.Pair)==bool(K) && bool(R.Requests)==(K && J!=2 && I!=2));
        assert(bool(R.Hall)==((J==2 || K) && I!=2) && bool(R.Van)==(I==2));
        assert(R.Box && R.Lift && R.Drive);
        const auto& Old=Ways[I][J][0];
        assert(R.Paths-R.Pair==Old.Paths && R.Shows==Old.Shows);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%x\n",
            I+1,J!=0,J==2,K,R.Shows,R.Paths,R.Pair,R.Hall,R.Requests,R.Van,R.Box,R.Lift,R.Phone,R.Drive,R.Finals,R.Mask);
        Shows+=R.Shows;Paths+=R.Paths;Requests+=R.Requests;Finals+=R.Finals;
    }
    assert(Longest==128);
    std::fprintf(stderr,"OpenAirPaths: %d shows, %d paths, %d requests, %d finals, %d loads, %d undo, %d rejected, max %d bytes\n",
        Shows,Paths,Requests,Finals,Loads,Undos,Denied,Longest);
}
