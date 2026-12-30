// №33. Звонок Данка → спасение → две части дороги → глава 3.
// Маска финалов охватывает все развязки на проверенных маршрутах.
#include "DelightsReview.h"
#include "../Source/Posadka35/PosadkaCheckoutRun.h"
#include "../Source/Posadka35/PosadkaFair.h"
#include <cstdio>

namespace
{
using namespace PosadkaCheckout;
using E=Foley::Event;
int Calls=0,Trips=0,Slots=0,LongestTrip=0,Rejected=0;
int Returns=0,Loans=0,Finals=0,LongestBook=0;
int Seen[7]{},Signals=0,Helped=0;

struct Old
{
    bool Load(std::string_view S,Reading& B) const {return B.Decode(S);}
};

Reading Reload(const Reading& B)
{
    Reading R;
    const auto S=B.Encode();
    assert(S.size()<=128 && R.Decode(S) && R.Encode()==S && R.Choice==B.Choice && R.Relay32==B.Relay32);
    LongestBook=std::max(LongestBook,int(S.size()));
    return R;
}

// При отмене поездки читка и сохранённый рейс №31 по-прежнему загружаются.
void Before(const Reading& B)
{
    assert(B.Page==31);
    PosadkaFair::Trip F;
    F.Pilot=2;F.Route=1;F.Cut(PosadkaFair::Phase::Run);
    const auto S=F.Save(B,B.Encode());
    Journey J{3,true};
    assert(J.Save(B,S)==S && S.starts_with("F31/"));
    Reading R;
    Old First;
    PosadkaDawn::Take Dawn;
    F={};
    assert(J.Load(S,R,F,Dawn,First) && F.Active() && F.Route==1 && F.Pilot==2 && !J.Active());
    assert(R.Encode()==B.Encode() && !J.Met);
}

// Из X33 ничего нельзя зачислить досрочно. Ошибка обязана сохранить последнюю
// удачную загрузку целиком, включая флаг встречи и решения друзей.
Journey Resume(const Reading& B,Journey J)
{
    auto D=B;
    const auto S=J.Save(B,"");
    assert(S.size()<=128 && S.starts_with("X33/") && S.substr(7)==B.Encode());
    LongestTrip=std::max(LongestTrip,int(S.size()));
    ++Slots;
    Reading R;
    Journey Copy;
    PosadkaFair::Trip F;
    F.Pilot=1;F.Cut(PosadkaFair::Phase::Out);
    PosadkaDawn::Take Dawn;Dawn.Route=2;
    Old First;
    assert(Copy.Load(S,R,F,Dawn,First) && R.Encode()==B.Encode());
    assert(!F.Active() && !F.Pilot && !Dawn.Route && Copy.Choice==J.Choice && Copy.Met==J.Met);
    assert(Copy.Meeting()==(J.Choice>1 && !J.Met) && R.Page==33 && !R.Choice[33]);
    const auto Point=Copy.Meeting() ? PosadkaDawn::Road::Lift:PosadkaDawn::Road::Start;
    assert(Copy.Range(Point.X,Point.Y)<1.e-6);
    const auto Bad=[&](std::string_view Broken)
    {
        assert(!Copy.Load(Broken,R,F,Dawn,First));
        assert(Copy.Save(R,"")==S && !F.Active() && !Dawn.Route);
        ++Rejected;
    };
    for (size_t I=0;I<S.size();++I) Bad(S.substr(0,I));
    for (int I=0;I<7;++I)
    {
        auto Other=S;
        Other[I]='?';
        Bad(Other);
    }
    Bad(S+".");
    Bad(S.substr(0,7)+S);
    Bad("X33/11/"+B.Encode());
    Bad("X33/00/"+B.Encode());
    Bad("X33/40/"+B.Encode());
    if (B.OptionsNow().Count()==2)
    {
        Bad("X33/30/"+B.Encode());
        Bad("X33/31/"+B.Encode());
    }
    assert(D.Undo());Bad(S.substr(0,7)+D.Encode());
    D=B;assert(D.Record(J.Choice,true));Bad(S.substr(0,7)+D.Encode());
    auto Again=Copy;
    assert(Again.Load(B.Encode(),R,F,Dawn,First) && !Again.Active() && !Again.Met);
    assert(Again.Save(R,R.Encode())==B.Encode());
    return Copy;
}

// Независимая проверка окна по кадрам, включая повтор после раннего ввода.
// При закрытой калитке без помощи нельзя выбрать третий выход.
void Play(const Reading& B,Exit Way,int Pick,int Hz)
{
    constexpr E Signal[]={E::Front,E::Front,E::Bus,E::Laundry,E::Wheels,E::Kitchen,E::Ramp};
    constexpr int Center[]={1250,1250,1550,1800,1700,1400,1300};
    const int Index=Pick==3 ? int(Way):0;
    Take V;V.Begin(B);
    const auto Tick=[&](int N=0,bool Press=false){V.Advance(1.f/Hz,B,N,Press);};
    const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Tick();};
    const auto Tap=[&](int Time)
    {
        const int Start=((Time-220)*Hz+999)/1000,Stop=((Time+220)*Hz+999)/1000;
        assert(V.Timed() && std::abs(1000.*V.Cue()-Time)<1.e-7);
        Wait(Start-1);assert(!V.Lit());Tick();assert(V.Lit());
        if (Hz==120) Wait(Stop-1-Start);
        assert(V.Lit());Tick(0,true);
    };
    assert(V.Route==Way && V.Now==Phase::Alarm);
    Wait(26*Hz/10);
    assert(V.Now==Phase::Shutter && V.Sound()==E::Shutter);
    Tap(1350);
    assert(V.Now==Phase::Decide && !V.CanChoose());
    Wait(3*Hz/10);
    assert(V.CanChoose());
    Tick(B.OptionsNow().Count()+1);assert(V.CanChoose() && !V.Choice);
    Tick(Pick);
    assert(V.Now==Phase::Signal && V.Sound()==Signal[Index] && V.Choice==Pick);
    if (Hz==60)
    {
        Tick(0,true);
        assert(V.Now==Phase::Miss);
        Tick(1);assert(V.CanChoose() && !V.Choice);
        Tick(Pick);assert(V.Sound()==Signal[Index]);
    }
    Tap(Center[Index]);
    assert(V.Now==Phase::Clear && V.Sound()==E::Clear);
    Wait(23*Hz/10);
    assert(V.Now==Phase::Drive && V.Choice==Pick && !V.Local());
    Signals|=1<<Index;
    ++Trips;
}

int Finish(Reading B)
{
    int Mask=0;
    for (int Run:{0,1,2,3})
    {
        auto V=B;
        while (V.Page<92)
        {
            const int N=V.Page;
            const bool Apart=Run==3 && (N==45 || N==49 || N==66 || N==76 || N==90 || N==91);
            assert(V.Record(N==59 ? (Run==1 ? 2:3):Apart || (Run==2 && N==44) ? 2:1,true));
        }
        for (int Site:{1,2})
        {
            auto C=V;
            assert(C.Record(Site,true));
            for (int I=1;I<=C.OptionsNow().Count();++I)
            {
                auto F=C;
                assert(F.Record(I,true));
                const auto End=Reload(F).Result();
                assert(End && F.Result() && End->Id==F.Result()->Id);
                Mask|=1<<(int(End->Id)-1);
                ++Finals;
            }
        }
    }
    return Mask;
}

int Home(const Reading& B,int Pick)
{
    auto J=Resume(B,{Pick,false});
    if (J.Meeting())
    {
        J.Met=true;
        J=Resume(B,J);
    }
    auto Next=B;
    assert(!J.Meeting() && Next.Record(J.Choice,true) && Next.Page==34);
    assert(J.Save(Next,Next.Encode())==Next.Encode());
    assert(Next.OptionsNow().Count()==2+int(Next.FireLead()));
    int Mask=0;
    for (int Return=1;Return<=Next.OptionsNow().Count();++Return)
    {
        auto Shop=Reload(Next);
        assert(Shop.Record(Return,true));
        const bool Help=B.Relay32 && Pick==3;
        assert(Shop.OptionsNow().Count()==2+int(Help));
        if (!Help) assert(!Shop.Record(3,true));
        for (int Item=1;Item<=Shop.OptionsNow().Count();++Item)
        {
            auto R=Shop;
            assert(R.Record(Item,true));R=Reload(R);
            assert(R.Page==36 && R.OptionsNow().Count()==2);
            const int Outcomes=Finish(R);
            if (Item==3)
            {
                assert(std::string_view(R.Recall()).find("Данка")!=std::string_view::npos);
                ++Loans;
                Helped|=Outcomes;
            }
            ++Returns;
            Mask|=Outcomes;
            while (R.Page>33) assert(R.Undo());
            assert(R.Encode()==B.Encode());
        }
    }
    return Mask;
}
}

int main()
{
    std::puts("mix,west,radio,lera,fair,key,relay,call,exit,choices33,loans35,finals");
    for (int Mix:{2,3}) for (int West:{0,12,15}) for (int Radio:{1,3}) for (int Lera:{0,1})
    for (int Fair:{1,2,3}) for (int Key:{0,1}) for (int Relay:{0,1})
    {
        if (Key && Fair==2) continue;
        auto B=DelightsReview::History(Mix);
        if (Radio==1) {B.Choice[25]=1;B.Choice[28]=1;}
        if (West==15) B.Choice[12]=2;
        if (West==12)
        {
            // Эта группа принесла голос с пожара. В №34 есть ещё один ответ.
            for (int I:{7,8,11,19,20}) B.Choice[I]=3;
            B.Choice[18]=2;
        }
        B.WestPass=West;
        assert(B.Record(Mix==3 ? 3:1,true));B.DelightsPass=bool(Lera);
        Before(B);
        assert(B.Record(Fair,true));B.FairKey=bool(Key);
        B=Reload(B);
        const bool Horn=Radio==3 && Mix==3;
        const bool Studio=Key || (West==12 && Fair!=2 && Mix==3);
        const int Count=1+int(Horn)+int(Studio && Lera);
        assert(B.OptionsNow().Count()==Count);
        for (int I=1;I<=Count;++I)
        {
            PosadkaFamiliar::Call V;V.Relay=bool(Relay);
            const auto H=Reload(V.Preview(B,I));
            const bool Bus=Horn && I==2 && Fair!=2;
            const bool Side=Lera && (!Studio || I==2+int(Horn)) && !Bus;
            const Exit Way=Bus ? Exit::Bus:Side ? Exit::Laundry:Key ? Exit::Wheels:
                Studio ? Exit::Kitchen:Relay ? Exit::Ramp:Horn && I==2 ? Exit::Locked:Exit::Front;
            const int Choices=Way==Exit::Front || Way==Exit::Locked ? 2:3;
            assert(H.Page==33 && H.OptionsNow().Count()==Choices && H.Relay32==bool(Relay));
            const int Held=Loans;
            int Outcomes=0;
            for (int Pick=1;Pick<=Choices;++Pick)
            {
                for (int Hz:{30,60,120}) Play(H,Way,Pick,Hz);
                Outcomes|=Home(H,Pick);
            }
            Seen[int(Way)]|=Outcomes;
            ++Calls;
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Mix,West,Radio,Lera,Fair,Key,Relay,I,
                int(Way),Choices,Loans-Held,Outcomes);
        }
    }
    int Exits=0,All=0;
    for (int I=0;I<7;++I)
    {
        if (Seen[I]) Exits|=1<<I;
        All|=Seen[I];
    }
    std::fprintf(stderr,"CheckoutPaths: %d calls, %d takes, %d road loads, %d rejected, %d continuations, "
        "%d loans, %d finals, masks %x/%x/%x/%x, max %d X33 / %d book bytes\n",
        Calls,Trips,Slots,Rejected,Returns,Loans,Finals,Exits,Signals,All,Helped,LongestTrip,LongestBook);
    assert(Exits==127 && Signals==125 && All==1023 && Helped==1023);
}
