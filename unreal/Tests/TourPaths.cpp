// №62. Полный старый журнал, возврат денег и развязка на мосту.
#include "PosadkaTourRun.h"
#include "PosadkaSuiteRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace PosadkaChapters;

static void Legacy()
{
    const auto Prefix=std::string("R/K/E30/B29/L20/D28/S26/P35A3/0E/");
    const auto Long=Prefix+"111133133113211111211112133233332"+std::string(61,'1')+".";
    const auto Slot=Prefix.size()+62;
    for (char Car:std::string_view("12XY")) for (char Choice:std::string_view("123abc"))
    for (char Pay:std::string_view("123"))
    {
        auto Text=Long;
        Text[Slot-1]=Car;Text[Slot]=Choice;Text[Slot+1]=Pay;
        const bool Full=Car=='X' || Car=='Y',Stub=Choice>='a';
        const int Pick=Choice-(Stub ? 'a':'1')+1;
        const bool Allowed=(Pick!=3 || Full) && (Pay!='3' || (Stub && Pick!=2));
        Reading R;
        assert(Text.size()==128 && R.Decode(Text)==Allowed);
        if (!Allowed) {assert(R.Page==0);continue;}
        assert(R.Encode()==Text && R.Result() && R.FullReel==Full && R.TicketStub==Stub);
        assert(R.Choice[62]==Pick && R.Extra(63)==(Pay=='3'));
        if (Stub) for (int I=0;I<94;++I)
        {
            if (I==62) continue;
            auto Bad=Text;
            Bad[Prefix.size()+I]=Choice;
            // В поздних главах те же байты кодируют другие поступки.
            // Полный журнал обязан сохранить и корешок, и новое решение.
            const bool Later=I==83 || (I==93 && Choice!='a') ||
                ((I==78 || I==82 || I==84 || I==85 || I==86 || I==90) && Choice!='c');
            if (Later)
            {
                Reading Other;
                assert(Other.Decode(Bad) && Other.Encode()==Bad);
                assert(Other.TicketStub && Other.Choice[62]==Pick && Other.FullReel==Full);
                assert(Other.Choice[I]==(I==93 ? Pick-1:Pick));
            }
            else assert(!R.Decode(Bad) && R.Encode()==Text);
        }
        while (R.Page>63) assert(R.Undo() && R.TicketStub==Stub);
        assert(R.Undo() && !R.TicketStub && R.FullReel==Full);
        const PosadkaTour::Order O{Full ? 7:3,Pick,Stub ? 1:2,true};
        const auto Saved=O.Save(R,"");
        assert(Saved.starts_with("T62/") && Saved.size()<=128);
        assert(R.Undo() && !R.FullReel && !R.TicketStub);
    }
}

static void Timing()
{
    using namespace PosadkaTour;
    const auto Sample=[](double At,double Dt)
    {
        Take V;V.Cut(Phase::Stamp);V.T=At;
        V.Advance(Dt,0,true);
        const auto First=V.Hit;
        while (V.Now==Phase::Stamp) V.Advance(Dt,0,true);
        assert((V.Slip==1)==First);
        return First;
    };
    const auto Lo=Take::Beat-Take::Window,Hi=Take::Beat+Take::Window;
    for (int Hz:{30,60,120})
    {
        const double Dt=1./Hz;
        assert(Sample(Lo,Dt) && Sample(Hi,Dt) && !Sample(Lo-.00001,Dt));
        assert(!Sample(Hi+.00001,Dt) && !Sample(Hi+Dt,Dt));
        const double Last=std::floor(Hi*Hz)*Dt;
        assert(Sample(Last,Dt) && !Sample(Last+Dt,Dt));
    }
    Take V;V.Cut(Phase::Stamp);
    for (double Bad:{-1.,0.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
    {
        V.Advance(Bad,1,true);assert(!V.Clock && !V.T && !V.Pressed);
    }
    for (int I=0;I<14;++I) V.Advance(.5,0,false);
    assert(V.Now==Phase::Lost && V.Slip==2);
}

int main()
{
    Timing();Legacy();
    std::puts("clip,pick,stamp,pay,trust_before,trust_final,violent,club,fund_usd,ending");
    for (int Clip:{1,2}) for (int Pick:{1,2,3}) for (bool Stub:{false,true})
    for (int Base:{-3,3}) for (bool Hurt:{false,true}) for (bool Club:{false,true})
    for (int Pay:{1,2,3})
    {
        if (Pay==3 && (!Stub || Pick==2)) continue;
        Reading B;
        while (B.Page<93)
        {
            const int I=B.Page;
            const bool No=I==45 || I==49 || (Base<0 && (I==12 || I==22 || I==24)) ||
                I==50 || I==91 || I==92 || (Hurt && I==26) || (Club && I==59);
            assert(B.Record(I==61 ? Clip:I==62 ? Pick:I==63 ? Pay:No ? 2:1,true));
            if (I==61) B.FullReel=true;
            if (I==62) B.TicketStub=Stub;
            if (I>=61 && I<=64) assert(B.Decode(B.Encode()));
        }
        const auto F=B.History();
        assert(B.Friendship()==Base+(Pay==3));
        const bool Apart=Base==-3 && Pay!=3,Sync=Base==3 && Pay==3;
        assert(F.Bond==(Apart ? Trust::Split:Sync ? Trust::InSync:Trust::Partners));
        assert(Choices(B.Captain(),F.Bond)[1]==(Apart ? Decision::CoverUtyug:Decision::Swim));
        const auto Before=B.Encode();
        assert(B.Record(2,true) && B.Decode(B.Encode()) && B.Result());
        const auto Id=B.Result()->Id;
        assert(Id==(Apart ? Ending::CoverUtyug:Hurt ? Ending::FailedSwim:
            F.GarageDollars>=GarageTarget && Sync ? Ending::TwoYearsLater:Ending::TakeBlame));
        assert(B.Undo() && B.Encode()==Before);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%lld,%d\n",Clip,Pick,int(Stub),Pay,Base,B.Friendship(),
            int(Hurt),int(Club),static_cast<long long>(F.GarageDollars),int(Id));
    }
}
