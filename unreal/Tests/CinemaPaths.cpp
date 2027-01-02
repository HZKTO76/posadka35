// №64. Старые журналы, решение Ромы и развязки после просмотра диска.
#include "PosadkaCinemaRun.h"
#include "PosadkaSoloRun.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaChapters;
using namespace PosadkaCinema;
constexpr std::string_view Concert="123def";

struct Previous
{
    bool Load(std::string_view Text,Reading& B){return B.Decode(Text);}
};

void Reload(Reading& B)
{
    const auto Text=B.Encode();
    Reading R;
    assert(Text.size()<=128 && R.Decode(Text) && R.Encode()==Text);
    assert(R.Page==B.Page && R.Choice==B.Choice && R.SharedMic==B.SharedMic && R.ScaleMark==B.ScaleMark);
    assert(R.History().GarageDollars==B.History().GarageDollars && R.Friendship()==B.Friendship());
    assert(std::string_view(R.Recall())==B.Recall());
    B=R;
}

// Два состояния кассы до концерта. В первой версии у Читырки остались
// деньги от сбора БПАН. Во второй партнёры оплатили прокат из запаса.
Reading Arrive(char Code,bool Mark,bool Reserve,bool Fight,bool Close)
{
    Reading B;
    const int Pick=Code-(Code>='d' ? 'd':'1')+1;
    while (B.Page<64)
    {
        const int I=B.Page;
        const bool Second=I==45 || I==49 || I==50 || (I==26 && Fight) ||
            (!Close && (I==12 || I==22 || I==24)) || (Reserve && (I==53 || I==54 || I==61));
        assert(B.Record(I==59 && !Reserve ? 3:I==63 ? Pick:Second ? 2:1,true));
        if (I==39) B.ScaleMark=Mark;
        if (I==62) B.TicketStub=true;
        if (I==63) B.SharedMic=Code>='d';
    }
    assert(B.Encode().ends_with(std::string(1,Code)+"."));
    assert(B.Friendship()==(Close ? 1:-5)+(Pick==3));
    assert(B.History().GarageDollars==(Reserve ? 2'000'000:1'900'000)+(Pick==1 ? 100'000:0));
    Reload(B);
    return B;
}

struct Coverage
{
    int Paths=0,Trials=0;
    std::array<int,11> Counts{};
};

int ResolveAll(Reading B,int Score,int Cash,bool Fight,Coverage& Seen)
{
    const bool Apart=Score<=-3,Sync=Score>=4,Funded=Cash>=2'000'000;
    const auto Past=B.History();
    assert(B.Page==92 && B.Friendship()==Score && Past.GarageDollars==Cash);
    assert(Past.Bond==(Apart ? Trust::Split:Sync ? Trust::InSync:Trust::Partners));
    assert(Past.Record==(Fight ? Profile::Violent:Profile::Clean));
    const int Swim=Fight ? 5:Funded && Sync ? 7:6;
    const std::array<int,3> Split{8,9,10},Tower{1,2,3},Bridge{4,Swim,0};
    const auto Before=B.Encode();
    for (int Deal:{1,2})
    {
        assert(B.Record(Deal,true) && !B.Result());
        const auto& Expected=Apart ? Split:Deal==1 ? Tower:Bridge;
        const auto Menu=B.Encode();
        assert(B.OptionsNow().Count()==(Expected[2] ? 3:2));
        for (int Last:{1,2,3})
        {
            const int Id=Expected[Last-1];
            assert(B.Record(Last,true)==bool(Id));
            if (Id)
            {
                Reload(B);
                assert(B.Finished() && B.Result() && int(B.Result()->Id)==Id);
                assert(Provisional(B.Result()->Id)==Apart);
                assert(B.Result()->MoneyForCar==(Funded && (Id==4 || Id==5)));
                assert(B.Result()->Adapted==(Apart || (Funded && Id==6)));
                ++Seen.Counts[Id];++Seen.Trials;
                assert(B.Undo());
            }
            assert(!B.Result() && B.Encode()==Menu);
        }
        assert(B.Undo() && B.Encode()==Before);
    }
    ++Seen.Paths;
    return Apart ? 9:Swim;
}

constexpr std::string_view Copies="1ghi";

void Paths()
{
    Coverage Seen;
    std::puts("code63,mark,copy64,roma65,tell66,call82,violent,trust64,trust66,trust_final,fund_usd,bridge_2");
    for (char Code:Concert) for (bool Mark:{false,true}) for (bool Reserve:{false,true})
    for (bool Fight:{false,true}) for (bool Close:{false,true})
    {
        auto B=Arrive(Code,Mark,Reserve,Fight,Close);
        const int Trust64=B.Friendship(),Cash=int(B.History().GarageDollars);
        const auto Start=B.Encode();
        assert(B.OptionsNow().Count()==1 && !B.Record(2,true));
        for (int Copy=0;Copy<4;++Copy)
        {
            assert(B.Record(1,true));
            B.CinemaCopy=Copy;
            Reload(B);
            assert(B.Page==65 && B.First(64) && B.CinemaCopy==Copy);
            const auto AtRoma=Start.substr(0,Start.size()-1)+Copies[Copy]+".";
            assert(B.Encode()==AtRoma && B.Friendship()==Trust64 && B.History().GarageDollars==Cash);
            constexpr std::string_view Notices[]={"","один смех","весь дубль","обе дорожки"};
            const std::string_view Notice=B.Recall();
            assert(Notice.empty()==!Copy && Notice.find(Notices[Copy])!=Notice.npos);
            assert(B.OptionsNow().Count()==2+int(Copy==3));
            if (Copy!=3) assert(!B.Record(3,true) && B.Encode()==AtRoma);
            for (int Roma=1;Roma<=B.OptionsNow().Count();++Roma)
            {
                assert(B.Record(Roma,true));
                Reload(B);
                const int Trust66=Trust64+int(Roma==3);
                const auto Response=Roma==3 ? "с метками":Roma==1 ? "голос Гоши":"единственная копия";
                assert(std::string_view(B.Recall()).find(Response)!=std::string_view::npos);
                assert(B.Friendship()==Trust66 && B.History().GarageDollars==Cash);
                for (int Tell:{1,2}) for (int Call:{1,2})
                {
                    auto R=B;
                    while (R.Page<92)
                    {
                        const int I=R.Page;
                        assert(R.Record(I==66 ? Tell:I==82 ? Call:I==91 ? 2:1,true));
                        if (I==82)
                        {
                            Reload(R);
                            const std::string_view Line=R.Recall();
                            if (Call==2) assert(Line.find("Телефон отключили у окна")!=Line.npos);
                            else if (Roma==3) assert(Line.find("один и тот же вдох")!=Line.npos);
                            else assert(Line.find("голос за дверью")!=Line.npos);
                        }
                    }
                    const int Score=Trust66+(Tell==1 ? 2:0);
                    const int Bridge=ResolveAll(R,Score,Cash,Fight,Seen);
                    std::printf("%c,%d,%c,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Code,int(Mark),Copies[Copy],
                        Roma,Tell,Call,int(Fight),Trust64,Trust66,Score,Cash,Bridge);
                }
                assert(B.Undo() && B.Encode()==AtRoma && B.Friendship()==Trust64 && B.CinemaCopy==Copy);
            }
            assert(B.Undo() && B.Encode()==Start && !B.CinemaCopy && B.ScaleMark==Mark);
        }
    }
    assert(Seen.Paths==3456 && Seen.Trials==18656);
    for (int I=1;I<=10;++I) assert(Seen.Counts[I]>0);
}

// Все биты сохранения. Неизвестный или невозможный этап не вытесняет
// ни журнал игрока, ни данные незавершённого выступления.
void Checkpoints(const Reading& Book)
{
    Previous Older;
    for (int Seen=0;Seen<4;++Seen) for (int Clean=0;Clean<4;++Clean)
    for (int Missed=0;Missed<4;++Missed) for (int Pick=0;Pick<4;++Pick) for (bool Friend:{false,true})
    {
        const Order O{Seen,Clean,Friend,Pick,Missed};
        const bool Allowed=(Seen || Missed) && !(Clean&~Seen) && !(Seen&Missed) &&
            (!Pick || Seen==3) && (Pick!=3 || Clean==3);
        const auto Text=std::string("C64/")+char('0'+Seen)+char('0'+Clean)+char('0'+Friend)+
            char('0'+Pick)+char('0'+Missed)+"/"+Book.Encode();
        assert(Text.size()==108 && O.Valid(Book)==Allowed && O.Save(Book,"prior")==(Allowed ? Text:"prior"));
        const Order Prior{1,0,true};
        const PosadkaSolo::Order ConcertOrder{2,true,true};
        auto Next=Prior;
        auto Solo=ConcertOrder;
        Reading R;
        assert(Next.Load(Text,R,Solo,Older)==Allowed);
        if (!Allowed) {assert(R.Page==0 && Next==Prior && Solo==ConcertOrder);continue;}
        assert(R.Encode()==Book.Encode() && Next==O && !Solo.Active());
        for (bool Lead:{false,true})
        {
            Take V;
            V.Begin(R,Next,Lead);
            assert(V.Active() && V.Friend==Friend && V.Progress()==O);
            assert(V.Now==(Pick ? Phase::Export:Phase::Desk));
        }
    }

    auto PreviousPage=Book;
    assert(PreviousPage.Undo());
    const PosadkaSolo::Order Saved{1,true,true};
    Order O{1,1,true};
    PosadkaSolo::Order Solo;
    Reading R;
    assert(O.Load(Saved.Save(PreviousPage,""),R,Solo,Older) && !O.Active());
    assert(Solo==Saved && R.Encode()==PreviousPage.Encode());
}

void Journal()
{
    const std::string Prefix="R/K/E30/B29/L20/D28/S26/P35A3/0E/";
    const auto Full=Prefix+"111133133113211111211112133233332"+std::string(61,'1')+".";
    const auto Slot=Prefix.size()+64;
    for (char Code:Concert) for (int Copy=0;Copy<4;++Copy) for (char Roma:std::string_view("123"))
    {
        auto Text=Full;
        Text[Slot-2]='a';Text[Slot-1]=Code;Text[Slot]=Copies[Copy];Text[Slot+1]=Roma;
        const bool Allowed=Roma!='3' || Copy==3;
        Reading R;
        assert(Text.size()==128 && R.Decode(Text)==Allowed);
        if (!Allowed) {assert(!R.Page);continue;}
        assert(R.Encode()==Text && R.Result() && R.CinemaCopy==Copy && R.First(64));
        if (Copy && Code=='f' && Roma=='1') for (int I=0;I<94;++I)
        {
            if (I==64) continue;
            auto Bad=Text;
            Bad[Prefix.size()+I]=Copies[Copy];
            // В №80 те же g и h означают целую записку и разную
            // передачу диска. В этом профиле третий выбор там закрыт.
            if (I==80 && Copy!=3)
            {
                Reading Later;
                assert(Later.Decode(Bad) && Later.Encode()==Bad);
                assert(Later.CinemaCopy==Copy && Later.Choice[I]==Copy && Later.LetterIntact);
            }
            else assert(!R.Decode(Bad) && R.Encode()==Text);
        }
        while (R.Page>65) assert(R.Undo() && R.CinemaCopy==Copy);
        assert(R.Undo() && !R.CinemaCopy && R.SharedMic==(Code>='d') && R.ScaleMark);
        if (Copy==3 && Code=='f' && Roma=='3') Checkpoints(R);
        assert(R.Undo() && !R.SharedMic && R.TicketStub);
    }
}

void Dialogue(Take& V,int Hz,int Lines)
{
    const auto Stage=V.Now;
    const auto Pending=V.Progress();
    const int Frames=12*Hz/5;
    assert(V.Parts()==Lines);
    for (int I=0;I<Lines*Frames;++I)
    {
        assert(V.Now==Stage && V.Part()==I/Frames && V.Audible());
        assert(!V.Ready() && !V.Window() && V.Progress()==Pending);
        V.Advance(1./Hz,0,false);
    }
    assert(!V.Audible() && V.Progress()==Pending);
    assert(V.Now==(Stage==Phase::Export ? Phase::Review:Phase::Desk));
}

void Edges(Take V,int Hz)
{
    const double Dt=1./Hz;
    const double Beat=V.Friend ? 3.6:1.2;
    const double Lo=Beat-.22,Hi=Beat+.22;
    const auto Before=V.Progress();
    V.Advance(Dt,0,true);
    assert(V.Now==Phase::Play && V.Beat()==Beat && !V.T);
    const double Start=V.Clock;
    for (double Bad:{0.,-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        V.Advance(Bad,0,true);
    assert(!V.T && !V.Pressed && V.Clock==Start);
    // At — время уже показанного кадра. Обе границы включены.
    for (double At:{Lo-Dt,Lo-.00001,Lo,Beat,Hi,Hi+.00001,Hi+Dt})
    {
        Take W=V;
        while (W.T+Dt<At) W.Advance(Dt,0,false);
        W.Advance(At-W.T,0,false);
        const bool Hit=Lo<=At && At<=Hi;
        assert(W.Window()==Hit);
        W.Advance(Dt,0,true);
        assert(W.Pressed && W.Hit==Hit && !W.Window());
        assert(Hit ? std::abs(W.Lock-At-Dt)<1.e-6:W.Lock==-1.);
        for (int F=0;F<5*Hz && W.Now==Phase::Play;++F)
        {
            assert(W.Progress()==Before && W.Hit==Hit);
            W.Advance(Dt,0,true);
        }
        assert(W.Now==(Hit ? Phase::Found:Phase::Miss));
        assert(W.Seen==(Hit ? W.Bit():0) && W.Clean==W.Seen && W.Missed==(Hit ? 0:W.Bit()));
    }
}

enum class Input {Skip,Tab,Chord,Help,Manual};

void Replay(Take& V,int Hz,Input Action)
{
    const auto Before=V.Progress();
    const bool Auto=Action==Input::Help,Good=Auto || Action==Input::Manual;
    const double Dt=1./Hz;
    V.Advance(Dt,Auto ? 1:0,!Auto);
    assert(V.Now==Phase::Play && V.Assist==Auto && !V.Pressed && !V.Hit && !V.T);
    for (int I=1;I<=24*Hz/5;++I)
    {
        const bool Cue=I==(V.Friend ? 18:6)*Hz/5;
        const bool Heard=V.Friend ? bool(Before.Seen&1):V.Hit;
        const bool Mayor=Heard && I>12*Hz/5 && I<=39*Hz/10;
        assert(V.Now==Phase::Play && V.Progress()==Before);
        assert(V.Audible()==Mayor && V.Say().Actor==(Mayor ? Voice::Mayor:Voice::None));
        V.Advance(Dt,0,Cue && (Action==Input::Manual || Action==Input::Chord),
            Cue && (Action==Input::Tab || Action==Input::Chord));
        if (Cue) assert(V.Pressed==(Action!=Input::Skip) && V.Hit==Good);
    }
    assert(V.Now==(Good ? Phase::Found:Phase::Miss) && V.Friend==Before.Friend);
    if (Good) assert(std::abs(V.Lock-V.Beat())<1.e-6);
    assert(V.Seen==(Before.Seen|(Good ? V.Bit():0)));
    assert(V.Clean==(Before.Clean|(Action==Input::Manual ? V.Bit():0)));
    assert(V.Missed==((Before.Missed|V.Bit())&~V.Seen));
    Dialogue(V,Hz,Good ? 2:1);
}

void Exports(Take& V,int Hz)
{
    const auto Before=V.Progress();
    const double Dt=1./Hz;
    for (int Pick:{1,2,3})
    {
        V.Advance(Dt,Pick,false);
        if (Pick==3 && V.Clean!=3) {assert(V.Now==Phase::Desk && V.Progress()==Before);continue;}
        assert(V.Now==Phase::Export && !V.Ready() && V.Pick==Pick);
        Dialogue(V,Hz,3);
        assert(V.Ready() && V.Pick==Pick);
        V.Advance(Dt,0,true,true);
        assert(V.Ready() && V.Pick==Pick);
        V.Advance(Dt,0,false,true);
        assert(V.Now==Phase::Desk && V.Progress()==Before);
    }
}

void Timing()
{
    for (const auto& Line:Sheet) assert(std::string_view(Line.Text).find("Гош")==std::string_view::npos);
    for (int Hz:{30,60,120}) for (bool Driver:{false,true}) for (char Code:Concert)
    {
        const auto B=Arrive(Code,Driver,false,false,false);
        const double Dt=1./Hz;
        Take V;
        V.Begin(B,{},Driver);
        assert(V.Now==Phase::Entry && V.Friend==Driver && V.Shared==(Code!='1' && Code!='2'));
        constexpr std::string_view Intro[]={"m64_tickets","m64_wire","m64_console","m64_fund","m64_hum","m64_console"};
        assert(V.Say().Id==Intro[Concert.find(Code)]);
        Dialogue(V,Hz,3);
        if (Code=='1') Edges(V,Hz);
        V.Advance(Dt,1,false);
        V.Advance(Dt,0,true,true);
        assert(V.Now==Phase::Desk && V.Friend==Driver);
        Replay(V,Hz,Input::Skip);
        V.Advance(Dt,0,false,true);
        assert(V.Friend!=Driver);
        Replay(V,Hz,Input::Tab);
        assert(V.Missed==3 && !V.Seen);
        Replay(V,Hz,Input::Help);
        V.Advance(Dt,0,false,true);
        Replay(V,Hz,Input::Help);
        assert(!V.Missed && V.Seen==3 && !V.Clean);
        Exports(V,Hz);
        Replay(V,Hz,Input::Manual);
        assert(V.Clean==(Driver ? 2:1));
        Exports(V,Hz);
        V.Advance(Dt,0,false,true);
        Replay(V,Hz,Input::Manual);
        Replay(V,Hz,Input::Chord);
        assert(V.Clean==3 && V.Seen==3 && !V.Missed);
        Exports(V,Hz);
    }
}
}

int main()
{
    Journal();
    Timing();
    Paths();
}
