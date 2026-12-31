// №42. Автономная проверка двух петель и решения Утюга.
// ./LetterPaths > letter-paths.csv. Ввод, ветки и запись без объектов UE.
#include "../Source/Posadka35/PosadkaLetterRun.h"
#include "../Source/Posadka35/PosadkaDuetRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaMothersYard;
using P=Phase;
using V=Voice;
using Text=std::string_view;
int Trials=0,Loads=0,Rejected=0,Longest=0,Resets=0,Letters=0,Missed=0,Helps=0;

Reading Book(int Home,bool Hidden,int Method,bool Pair)
{
    Reading B;
    while (B.Page<42)
    {
        const int N=B.Page;
        // Соседка у калитки в №20 даёт след фургона. В архиве есть
        // второй чек и копия, доступны все три способа выступления.
        const int Pick=N==34 ? Home:N==41 ? Method:
            N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
            N==12 || N==18 || N==22 || N==37 || N==38 || N==40 ? 2:1;
        assert(B.Record(Pick,true));
        if (N==40) B.MaskedVoices=Hidden;
        if (N==41) B.JointCall=Pair;
    }
    Reading Copy;
    assert(Copy.Decode(B.Encode()) && Copy.Encode()==B.Encode());
    assert(Copy.OptionsNow().Count()==2+int(Pair) && Copy.First(41)==(Method==1));
    assert(Copy.JointCall==Pair && Copy.Extra(34)==(Home==3) && Copy.MaskedVoices==Hidden);
    return Copy;
}

struct Plain
{
    bool Busy=false;
    bool Load(Text S,Reading& B)
    {
        if (!B.Decode(S)) return false;
        Busy=false;
        return true;
    }
};

Take Resume(const Reading& B,const Order& Saved)
{
    const auto Disk=Saved.Save(B,B.Encode());
    if (Saved.Active()) assert(Saved.Valid(B) && Disk=="Y42/"+std::to_string(Saved.Done)+
        std::to_string(Saved.Pick)+"/"+B.Encode());
    else assert(Disk==B.Encode());
    assert(Disk.size()<=128);
    Longest=std::max(Longest,int(Disk.size()));
    Reading R;
    Plain Old{true};
    PosadkaDuet::Order Concert{2,true,1};
    Order Read{1,2};
    assert(Read.Load(Disk,R,Concert,Old) && Read==Saved);
    assert(R.Encode()==B.Encode() && !Concert.Active() && !Old.Busy);
    Take T;
    T.Begin(R,Read);
    assert(T.Active() && !T.Ready() && T.Progress()==Saved && !T.Assist && !T.Hit);
    assert(!T.T && !T.Clock && !T.Pressed && T.Joint==B.JointCall && T.Fire==B.Extra(34));
    const P Start=Saved.Pick ? P::Talk:Saved.Done==2 ? P::Open:Saved.Done ? P::Pin:P::Arrival;
    assert(T.Now==Start);
    ++Loads;
    return T;
}

void Files(const Reading& B)
{
    const auto Base=B.Encode();
    auto Past=B,Next=B;
    assert(Past.Undo() && Next.Record(1,true));
    Reading R=B;
    PosadkaDuet::Order Prior{2,true,2};
    const auto Before=Prior;
    Plain Old{true};
    Order Saved{2,2};
    const auto Bad=[&](Text S)
    {
        assert(!Saved.Load(S,R,Prior,Old));
        assert((Saved==Order{2,2}) && R.Encode()==Base && Prior==Before && Old.Busy);
        ++Rejected;
    };
    const auto Record=Saved.Save(B,Base);
    for (size_t N=0;N<Record.size();++N) Bad(Text(Record).substr(0,N));
    Bad("Y42/20/"+Record);Bad("Y42/20/"+Past.Encode());Bad("Y42/20/"+Next.Encode());
    Bad("Y42/20/"+Prior.Save(Past,Base));Bad(Record+".");Bad("Y42/22-"+Base);
    Bad(Record+std::string(1,'\0'));Bad("Y42/112/"+Base);
    for (int D=-1;D<=10;++D) for (int Pick=-1;Pick<=10;++Pick)
    {
        const Order Code{Pick,D};
        const bool Valid=(D==1 && Pick==0) || (D==2 && Pick>=0 && Pick<=2+int(B.JointCall));
        assert(Code.Valid(B)==Valid && !Code.Valid(Past) && !Code.Valid(Next));
        if (Valid) Resume(B,Code);
        else
        {
            Bad(std::string("Y42/")+char('0'+D)+char('0'+Pick)+"/"+Base);
            assert(Code.Save(B,Base)==Base);
            Take Clean;
            Clean.Begin(B,Code);
            assert(Clean.Now==P::Arrival && !Clean.Progress().Active());
        }
    }
    Take Disabled;
    Disabled.Begin(Next,Saved);
    assert(!Disabled.Active() && !Disabled.Audible());
    assert(Saved.Load(Before.Save(Past,Base),R,Prior,Old) && Prior==Before);
    assert(!Saved.Active() && !Old.Busy && R.Encode()==Past.Encode());
    assert(Saved.Load(Base,R,Prior,Old) && !Saved.Active() && !Prior.Active() && R.Encode()==Base);
}

void Limits()
{
    // Самая длинная старая запись из сценариев №41 к моменту приезда.
    const auto Full="R/K/E30/B29/L20/D28/S26/P35A3/0E/111133133113211111211112133233332"+
        std::string(7,'1')+"AD.";
    Reading B;
    assert(B.Decode(Full) && B.Page==42 && B.ScaleMark && B.JointCall && B.MaskedVoices);
    const auto T=Resume(B,{3,2});
    assert(T.Sound()==Event::Read && T.Progress().Save(B,{}).size()==83);
    for (const auto PhaseId:{P::Lift,P::Pin})
    {
        Take Q;
        Q.Begin(B,{});
        Q.Cut(PhaseId);
        Q.Done=PhaseId==P::Pin;
        for (int Offset:{-250010,-250000,349990,350000})
        {
            Q.T=Q.CueTime()+Offset*.000001;
            const bool Valid=Offset>=-250000 && Offset<350000;
            assert(Q.Window()==Valid);
            auto Trial=Q;
            Trial.Advance(1./60,0,true);
            assert(Trial.Hit==Valid && Trial.Now==(Valid ? PhaseId:P::Miss));
        }
    }
}

// Позиции до ввода. Левую границу включаем, на правой уже промах.
// При 30 Гц край может лежать посередине кадра.
int FirstFrame(int Ms,int Hz){return (Ms*Hz+999)/1000;}
struct Replay
{
    int Hz;
    Take T;
    void Step(bool E=false,int Key=0){T.Advance(float(1./Hz),Key,E);}
    void Wait(int Frames)
    {
        assert(Frames>=0);
        for (int I=0;I<Frames;++I) Step();
    }
    void Until(int Count,P From,P To)
    {
        Wait(Count-1);
        assert(T.Now==From);
        Step();
        assert(T.Now==To && !T.T);
    }
    void Miss(int At,bool Early,bool Help)
    {
        const auto Start=T.Now;
        const auto Save=T.Progress();
        Wait(At-1);
        assert(T.Window()!=Early);
        Step(Early);
        assert(T.Now==P::Miss && T.Sound()==Event::Miss && !T.Window() && T.Progress()==Save);
        assert(T.Speaker()==V::Mother);
        ++Missed;
        Wait(3*Hz);
        assert(T.Now==P::Miss);
        Step(!Help,Help ? 2:0);
        assert(T.Now==Start && T.Assist==Help && !T.Hit && !T.Pressed && T.Progress()==Save);
    }
    int Strike(int Index,int Style)
    {
        const auto Start=Index ? P::Pin:P::Lift;
        assert(T.Now==Start && T.Done==Index && !T.Hit && !T.T);
        const int Cue=Index ? 2100:1500;
        assert(Foley::CueMs(T.Sound())==Cue && T.Audible());
        const int Left=FirstFrame(Cue-250,Hz),Right=FirstFrame(Cue+350,Hz);
        const bool Help=Style>=3;
        if (Style && !T.Assist) Miss(Style%2 ? Left:Right,Style%2!=0,Help);
        assert(T.Assist==Help);
        const int Frame=Help ? (Style==3 ? 15*Hz:0):Style==1 ? Left:Style==2 ? Right-1:Cue*Hz/1000;
        for (int I=0;I<Frame;++I)
        {
            assert(T.Window()==(Help || (I>=Left && I<Right)));
            Step();
        }
        assert(T.Window());
        Step(true);
        assert(T.Hit && !T.Window() && T.Done==Index && std::abs(T.Pressed-Frame/double(Hz))<1.e-5);
        // Нажатие в соседнем кадре не должно завершить и вторую петлю.
        const auto When=T.Pressed;
        Step(true);
        assert(T.Pressed==When && T.Hit && T.Done==Index);
        const int End=Help ? Frame+FirstFrame(750,Hz):FirstFrame(Cue+1100,Hz);
        Until(End-Frame-2,Start,Index ? P::Open:P::Pin);
        assert(T.Done==Index+1 && !T.Hit && !T.Pressed && T.Window()==(Help && !Index));
        Helps+=Help;
        return Frame;
    }
    void Tea()
    {
        assert(T.Now==P::Open && T.Sound()==Event::Open && T.Speaker()==V::Tsarev);
        Until(32*Hz/10,P::Open,P::Ask);
        assert(T.Speaker()==V::Mother && T.Sound()==Event::Ask);
        Until(36*Hz/10,P::Ask,P::Choose);
        assert(!T.Pick && !T.Audible());
        Step(true,T.Methods+1);
        assert(T.Now==P::Choose && !T.Pick);
    }
    void Talk(int Pick)
    {
        const int Parts=Pick==3 ? 4:3;
        assert(T.Now==P::Talk && T.Sound()==(Pick==1 ? Event::Truth:Pick==2 ? Event::Shift:Event::Read));
        for (int I=0;I<Parts;++I)
        {
            const auto Who=Pick==3 ? (!I ? V::Tsarev:I==3 ? V::Mother:V::Utug):I==1 ? V::Mother:V::Utug;
            assert(T.Part()==I && T.Speaker()==Who && *T.Line() && *T.Who());
            Wait(2*Hz);
        }
        assert(T.Now==P::Key && T.Speaker()==V::Mother && T.Sound()==Event::Key);
        assert(Text(T.Line()).find("Вайпер")!=Text::npos);
        Wait(2*Hz);
        assert((T.Speaker()==V::Tsarev)==(T.Fire && Pick==3));
        assert((Text(T.Line()).find("035")!=Text::npos)==(T.Fire && Pick==3));
        Wait(2*Hz);
        assert(T.Now==P::Leave && T.Speaker()==V::Utug && T.Sound()==Event::Leave);
        Until(32*Hz/10,P::Leave,P::Review);
        assert(T.Pick==Pick && !T.Audible());
        Wait(8*Hz/10-1);
        assert(!T.Ready());
        Step();
        assert(T.Ready());
    }
};

void Run(const Reading& B,int Pick,int Style,int Hz)
{
    Replay Game{Hz,Resume(B,{})};
    auto& T=Game.T;
    assert(T.Sound()==Event::Arrival && T.Speaker()==V::Tsarev);
    assert((Text(T.Line()).find("Обещал")!=Text::npos)==B.JointCall);
    for (double Dt:{0.,-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        T.Advance(Dt,2,true);
    assert(!T.T && !T.Clock);
    Game.Wait(2*Hz);
    assert(T.Speaker()==V::Utug && (Text(T.Line()).find("чай")!=Text::npos)==B.First(41));
    Game.Wait(2*Hz);
    const int A=Game.Strike(0,Style);
    // Прерывание между петлями. Помощь не хранится на диске.
    if (Style!=3) T=Resume(B,T.Progress());
    const int C=Game.Strike(1,Style);
    T=Resume(B,T.Progress());
    Game.Tea();
    assert((*T.Method(3)!=0)==B.JointCall && T.Methods==2+int(B.JointCall));
    const int Other=1+Pick%T.Methods;
    Game.Step(false,Other);
    Game.Talk(Other);
    Game.Step(false,1);
    ++Resets;
    assert(T.Now==P::Choose && !T.Pick && T.Done==2);
    Game.Step(false,Pick);
    const auto Saved=T.Progress();
    Game.Wait(Hz);
    T=Resume(B,Saved);
    Game.Talk(Pick);
    auto Next=B;
    assert(Next.Record(T.Pick,true) && Next.Page==43 && Next.HonestWithMom()==(Pick!=2));
    Reading End;
    assert(End.Decode(Next.Encode()) && End.Encode()==Next.Encode());
    assert(End.Undo() && End.Encode()==B.Encode() && End.JointCall==B.JointCall);
    Letters+=Pick==3;
    ++Trials;
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%zu,%d\n",Hz,int(B.Choice[34]),int(B.MaskedVoices),
        int(B.Choice[41]),int(B.JointCall),Pick,Style,A,C,Saved.Save(B,{}).size(),int(Next.HonestWithMom()));
}
}

int main()
{
    Limits();
    std::puts("hz,home34,masked,method41,joint41,mother42,style,lift_frame,pin_frame,slot_bytes,honest");
    for (int Home:{1,2,3}) for (bool Hidden:{false,true}) for (int Method:{1,2,3}) for (bool Pair:{false,true})
    {
        const auto B=Book(Home,Hidden,Method,Pair);
        Files(B);
        for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
            for (int Style=0;Style<5;++Style) for (int Hz:{30,60,120}) Run(B,Pick,Style,Hz);
    }
    assert(Trials==1350 && Letters==270 && Resets==Trials && Helps==1080 && Missed==1890);
    std::fprintf(stderr,"LetterPaths: %d takes, %d readings, %d retries, %d misses, %d assisted taps, "
        "%d loads, %d rejected, max %d bytes\n",Trials,Letters,Resets,Missed,Helps,Loads,Rejected,Longest);
}
