// №30. Проверяем все комбинации долей на настоящем дубле с балкона.
// В дереве продолжений объединяем только побайтово одинаковые журналы.
#include "DelightsReview.h"
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaDelights;
using PosadkaChapters::Reading;
int Probes=0,Shows=0,Marked=0,Decisions=0,Loads=0,Rejected=0,Routes=0,Finals=0;
int Bus=0,Kitchen=0,Laundry=0,AllEnds=0,LaundryEnds=0,MaxBytes=0;

void Reload(Reading& R)
{
    Reading B;
    const auto S=R.Encode();
    MaxBytes=std::max(MaxBytes,int(S.size()));
    assert(S.size()<=128 && B.Decode(S) && B.Encode()==S && B.Page==R.Page && B.Choice==R.Choice);
    assert(B.DelightsPass==R.DelightsPass && B.StepsLate==R.StepsLate && B.StepsTogether==R.StepsTogether);
    assert(B.Laundry()==R.Laundry() && B.Friendship()==R.Friendship());
    R=B;
    ++Loads;
}

void Reject(Reading& R,const std::string& Broken)
{
    const auto Old=R.Encode();
    assert(!R.Decode(Broken) && R.Encode()==Old && R.DelightsPass==Old.starts_with("E30/"));
    ++Rejected;
}

// 0 — исходная история. В других партиях сохраняем именно сыгранный
// в History дубль №29 с тем же состоянием кисти и двумя стуками №28.
// 1 — сирена вместе с гудком, 2 — тихая дорога с уликой Михи,
// 3 — драка без адреса медсестры, 4 — повреждённая демка старого слота.
Reading Seed(int Variant,int Mix)
{
    const auto Tape=DelightsReview::History(Mix);
    if (!Variant) return Tape;
    Reading R;
    R.DemoDamaged=Variant==4;
    while (R.Page<30)
    {
        const int N=R.Page;
        int Pick=Tape.Choice[N];
        if (N==12) Pick=2;
        if (N==23) R.WestPass=Variant==1 ? 12:Variant==2 ? 15:0;
        if (Variant==2)
        {
            if (N==7 || N==8 || N==11 || N==19 || N==20 || N==24) Pick=3;
            if (N==18) Pick=2;
        }
        if (Variant>=3 && (N==4 || N==5 || N==25 || N==26 || N==27)) Pick=1;
        if (Variant==3 && N==26) Pick=2;
        if (N==27) R.ShiftHelp=Variant<=2;
        if (N==28 && Variant>=3) Pick=2;
        assert(R.Record(Pick,true));
        if (N==28) R.DawnEcho=Tape.DawnEcho;
    }
    R.StepsLate=Tape.StepsLate;
    R.StepsTogether=Tape.StepsTogether;
    assert(R.FireLead()==(Variant==2));
    Reload(R);
    return R;
}

void Until(Take& V,Phase Expected,int Hz)
{
    for (int N=0;N<11*Hz && V.Now!=Expected;++N) V.Advance(1./Hz);
    assert(V.Now==Expected);
}

Take Perform(const Reading& R,int Hz,unsigned Hits)
{
    Take V;
    V.Begin(R);
    const int Mix=R.Choice[29];
    unsigned I=0;
    // Те же привязки E из контрольной сцены, с выборочным пропуском.
    for (int T=0;T<14*120;T+=120/Hz)
    {
        auto K=DelightsReview::Keys(T,Mix);
        if (T>8*120 && K.Act) K.Act=bool(Hits&(1u<<I++));
        V.Advance(1./Hz,K);
    }
    assert(I==6 && V.Now==Phase::Answer && V.Tried==Hits && V.Hits==Hits);
    const bool Won=(Hits&32u) && std::popcount(Hits&31u)>=3;
    assert(V.Marked()==Won && V.Solo()==(Won && R.StepsTogether));
    ++Shows;
    Marked+=Won;
    Until(V,Phase::Choose,Hz);
    if (!V.Solo())
    {
        V.Advance(1./Hz,{false,3});
        assert(V.Now==Phase::Choose && !V.Choice);
    }
    return V;
}

// На каждом настоящем кадре пробуем E на копии. В интервале за 350–220 мс
// попытка уже потрачена, но свет ещё не включён. После запоздалого пятого
// шага до самого раннего нажатия шестого остаётся всего 25 мс.
void Edges(const Reading& R,int Hz)
{
    Take V;
    V.Begin(R);
    Until(V,Phase::Ready,Hz);
    V.Advance(1./Hz,{true});
    for (int Frame=1;Frame<6*Hz;++Frame)
    {
        Take Test=V;
        Test.Advance(1./Hz,{true});
        unsigned Tried=0,Hits=0;
        int Early=-1;
        for (int I=0;I<6;++I)
        {
            const int At=920+760*I+((R.StepsLate&(1u<<I)) ? 165:0);
            const int Delta=Frame*1000-At*Hz;
            if (Delta>=-350*Hz && Delta<220*Hz)
            {
                Tried|=1u<<I;
                if (Delta>=-220*Hz) Hits|=1u<<I;
                else Early=I;
            }
        }
        assert(Test.Tried==Tried && Test.Hits==Hits);
        if (Early>=0)
        {
            for (int I=0;I<Hz && !Test.Lit(Early);++I) Test.Advance(1./Hz);
            assert(Test.Lit(Early));
            Test.Advance(1./Hz,{true});
            assert(Test.Tried==Tried && !Test.Hits);
        }
        ++Probes;
        V.Advance(1./Hz);
    }
    assert(V.Now==Phase::Answer && !V.Tried);
}

void Replay(Take V,int Hz)
{
    assert(V.Hits==63);
    V.Advance(1./Hz,{true,3});
    assert(V.Now==Phase::Choose && !V.Choice);
    V.Advance(1./Hz,{true});
    assert(V.Now==Phase::Show && !V.Tried && !V.Hits && !V.Solo());
    Until(V,Phase::Choose,Hz);
    V.Advance(1./Hz,{false,1});
    Until(V,Phase::Review,Hz);
    assert(V.Review() && !V.Ticket());
}

Reading Commit(Reading R,Take V,int Hz,int Pick)
{
    V.Advance(1./Hz,{false,Pick});
    assert(V.Now==Phase::Pay && !V.Review());
    Until(V,Phase::Review,Hz);
    assert(V.Review() && V.Choice==Pick && V.Ticket()==(V.Marked() && Pick!=2));
    const auto Before=R.Encode();
    assert(R.Record(V.Choice,true));
    R.DelightsPass=V.Ticket();
    Reload(R);
    assert(R.Encode().starts_with("E30/")==V.Ticket());
    auto Back=R;
    assert(Back.Undo() && !Back.DelightsPass && Back.Encode()==Before);
    ++Decisions;
    return R;
}

void CheckSlot(Reading R)
{
    const auto S=R.Encode();
    if (!R.DelightsPass)
    {
        if (R.Choice[30]==2) Reject(R,"E30/"+S);
        return;
    }
    for (size_t I=0;I<S.size();++I) Reject(R,S.substr(0,I));
    for (const auto* Prefix:{"E30/","B29/","L01/","D28/","S26/","N28/11/"}) Reject(R,Prefix+S);
    auto Broken=S;
    Broken[Broken.size()-2]='2';
    Reject(R,Broken);
    Reject(R,S+std::string(1,'\0'));
    // Читка раньше открывала «соло» без выступления и по-прежнему
    // не передаёт билет в прачечную сама по себе.
    auto Old=R;
    assert(Old.Decode(S.substr(4)) && !Old.DelightsPass && Old.Choice==R.Choice);
    assert(Old.Undo() && Old.Record(R.Choice[30],false) && Old.Encode()==S.substr(4));
    if (R.Extra(30))
    {
        assert(S.starts_with("E30/B29/"));
        Reject(R,"E30/"+S.substr(8));
    }
}

// Выбираем достижимые окончания с общаком ровно на пороге, без денег,
// после новой драки и после шести ссор. Старый слот сравнивается с E30/.
int Endings(Reading R)
{
    const bool SplitPossible=R.Choice[12]==2;
    const bool BarFight=R.Choice[26]==2;
    int Mask=0;
    while (R.Page<44) assert(R.Record(1,true));
    for (int Plan=0;Plan<4;++Plan)
    {
        auto B=R;
        while (B.Page<92)
        {
            const int P=B.Page;
            const bool Fall=Plan==3 && (P==45 || P==49 || P==66 || P==76 || P==90 || P==91);
            const int Pick=P==59 ? (Plan==1 ? 2:3):Fall || (Plan==2 && P==44) ? 2:1;
            assert(B.Record(Pick,true));
        }
        Reload(B);
        assert((B.History().GarageDollars==PosadkaChapters::GarageTarget)==(Plan!=1));
        const bool Split=SplitPossible && Plan==3;
        for (int Place:{1,2})
        {
            auto Site=B;
            assert(Site.Record(Place,true));
            const int Count=Place==1 || Split ? 3:2;
            assert(Site.OptionsNow().Count()==Count);
            for (int Choice=1;Choice<=Count;++Choice)
            {
                auto Out=Site;
                assert(Out.Record(Choice,true));
                const int Id=Split ? Choice+7:Place==1 ? Choice:Choice==1 ? 4:
                    BarFight || Plan==2 ? 5:Plan==1 || Plan==3 ? 6:7;
                assert(Out.Result() && int(Out.Result()->Id)==Id);
                Reload(Out);
                assert(Out.Result() && int(Out.Result()->Id)==Id);
                assert(PosadkaChapters::Provisional(Out.Result()->Id)==Split);
                Mask|=1<<(Id-1);
                ++Finals;
            }
        }
    }
    assert(Mask==((SplitPossible ? 0x380:0)|(BarFight ? 0x1f:0x7f)));
    AllEnds|=Mask;
    return Mask;
}

void Continue(const Reading& Before,const Reading& Start,int Variant,int Cases)
{
    CheckSlot(Start);
    const bool Ticket=Start.DelightsPass;
    const bool Rescue=Start.Choice[26]!=2 && (Start.Choice[30]!=2 || Start.Choice[27]==2);
    const bool Signal=Start.Choice[25]==3 && Start.Choice[29]!=2;
    assert(Start.OptionsNow().Count()==2+int(Rescue));
    int Leaves=0,ByBus=0,ByKitchen=0,ByLaundry=0,Mask=0;
    for (int Cashier=1;Cashier<=2+int(Rescue);++Cashier)
    {
        const bool Safe=Cashier!=2 && Start.Choice[29]!=2;
        const bool Siren=Safe && (Start.WestPass&5)==4;
        const int Options=1+int(Signal)+int(Ticket && Siren);
        for (int Send=1;Send<=Options;++Send)
        {
            Reading Hotel=Start;
            assert(Hotel.Record(Cashier,true) && Hotel.OptionsNow().Count()==Options);
            assert(Hotel.Record(Send,true));
            Reload(Hotel);
            const bool Horn=Signal && Send==2 && Safe;
            const bool Call=Ticket && Siren && Send==Options;
            const bool Rear=Call || (Ticket && !Horn && !Siren);
            assert(Hotel.HornExit()==Horn && Hotel.SoundCheck()==Siren && Hotel.Laundry()==Rear);
            const auto Menu=Hotel.OptionsNow();
            assert(Menu.Count()==2+int(Horn || Siren || Rear));
            if (Menu.C)
                assert(std::string_view(Menu.C).find(Horn ? "автобус":Rear ? "прачечную":"кухню")!=std::string_view::npos);
            if (Call) Reject(Hotel,Hotel.Encode().substr(4));
            else if (Ticket)
            {
                Reading Old;
                assert(Old.Decode(Hotel.Encode().substr(4)));
                assert(Old.HornExit()==Horn && Old.SoundCheck()==Siren && !Old.Laundry());
                assert(Old.OptionsNow().Count()==Menu.Count()-int(Rear));
                if (!Rear) assert(std::string_view(Old.OptionsNow().C)==Menu.C);
            }
            for (int Exit=1;Exit<=Menu.Count();++Exit)
            {
                auto Next=Hotel;
                assert(Next.Record(Exit,true));
                Reload(Next);
                if (Exit==3)
                {
                    assert(Horn || Siren || Rear);
                    if (Rear)
                    {
                        assert(std::string_view(Next.Recall()).find("Лера")!=std::string_view::npos);
                        Reject(Next,Next.Encode().substr(4));
                    }
                }
                assert(Next.OptionsNow().Count()==2+int(Variant==2));
                for (int Window=1;Window<=Next.OptionsNow().Count();++Window)
                for (int Stand:{1,2})
                {
                    auto R=Next;
                    assert(R.Record(Window,true) && R.OptionsNow().Count()==2 && R.Record(Stand,true));
                    Reload(R);
                    const int Reachable=Endings(R);
                    Mask|=Reachable;
                    if (Exit==3)
                    {
                        ByBus+=Horn;
                        ByKitchen+=Siren && !Horn && !Rear;
                        ByLaundry+=Rear;
                        if (Rear) LaundryEnds|=Reachable;
                    }
                    ++Leaves;
                    while (R.Page>31) assert(R.Undo());
                    assert(R.Encode()==Start.Encode());
                    assert(R.Undo() && !R.DelightsPass && R.Encode()==Before.Encode());
                    assert(R.Undo() && !R.StepsTogether && !R.StepsLate && R.Page==29);
                }
            }
        }
    }
    std::printf("%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Variant,Start.Choice[29],Start.StepsLate,
        Start.Choice[30],Ticket,Cases,Rescue,ByBus,ByKitchen,ByLaundry,Leaves,Mask);
    Bus+=ByBus; Kitchen+=ByKitchen; Laundry+=ByLaundry; Routes+=Leaves;
}
}

int main()
{
    std::puts("history,mix29,late,pick30,pass30,hit_masks_per_hz,both31,bus,kitchen,laundry,paths35,ending_mask");
    for (int Variant=0;Variant<5;++Variant)
    for (int Mix:{1,2,3})
    {
        Reading R=Seed(Variant,Mix);
        Reject(R,"E30/"+R.Encode());
        Reading Saved[4][2];
        for (int Hz:{30,60,120})
        {
            Edges(R,Hz);
            int Count[4][2]{};
            for (unsigned Hits=0;Hits<64;++Hits)
            {
                const auto V=Perform(R,Hz,Hits);
                if (Hits==63) Replay(V,Hz);
                for (int Pick=1;Pick<=2+int(V.Solo());++Pick)
                {
                    const auto After=Commit(R,V,Hz,Pick);
                    const int Pass=After.DelightsPass;
                    if (Hz==30 && !Count[Pick][Pass]) Saved[Pick][Pass]=After;
                    else assert(After.Encode()==Saved[Pick][Pass].Encode());
                    ++Count[Pick][Pass];
                }
            }
            // Шестой удар обязателен, с ним ещё 3, 4 или 5 из первых пяти.
            assert(Count[1][0]==48 && Count[1][1]==16 && Count[2][0]==64 && !Count[2][1]);
            assert(!Count[3][0] && Count[3][1]==(R.StepsTogether ? 16:0));
            if (Hz==120)
                for (int Pick:{1,2,3}) for (int Pass:{0,1})
                    if (Count[Pick][Pass]) Continue(R,Saved[Pick][Pass],Variant,Count[Pick][Pass]);
        }
    }
    std::fprintf(stderr,"Delights journal: largest verified slot %d/128 bytes\n",MaxBytes);
    assert(Bus && Kitchen && Laundry && AllEnds==0x3ff && LaundryEnds==AllEnds);
    std::fprintf(stderr,"DelightsPaths: %d frame probes, %d shows, %d marked, %d decisions, %d paths through 35, "
        "%d bus, %d kitchen, %d laundry, %d endings (7+3), %d loads, %d rejected saves\n",
        Probes,Shows,Marked,Decisions,Routes,Bus,Kitchen,Laundry,Finals,Loads,Rejected);
}
