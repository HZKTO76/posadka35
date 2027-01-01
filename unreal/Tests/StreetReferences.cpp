// Парные реплики при переключении, в том числе во время занятия на улице.
#include "../Source/Posadka35/PosadkaPastime.h"
#include "../Source/Posadka35/PosadkaExpression.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace PosadkaReunion;
struct Scene
{
    Place Near;
    int Beat;
    unsigned Draw;
    const char* Opening;
    const char* Reply;
    bool Utug=false;
};
constexpr Scene Catch{Place::Bridge,3,4,"Я наш колпак из Кубены выудил!","Рыба моей мечты! На тринадцать?"};
constexpr Scene Shelf{Place::Square,3,3,"На фанере для полки морда пса!","Дратути! Уши-то не отпили."};
constexpr Scene Station{Place::Station,0,0,"Часы в Читырке сошлись с вокзальными.","Вот это поворот! Там тоже встали?"};
constexpr Scene Garage{Place::Garage,5,8,"Утюг, тебе там нормально?","Норма-а-ально. У меня в кедах Кубена."};

constexpr Scene Ticket{Place::Station,0,0,"До поезда полминуты. Я — скорость!","Ты дату глянь. Билет на завтра.",true};
constexpr Scene Jack{Place::Garage,2,2,"Вжух! И у нас пневма.","Домкрат верни, волшебник.",true};
constexpr Scene Shop{Place::Shop,1,1,"Каспер взял две шаурмы. Одну нам.","Ничоси! Это точно наш Каспер?"};
constexpr Scene Club{Place::Club,4,8,"Бас на двойке, а багажник сам открылся.","Как тебе такое, Илон Маск?"};

bool IsLine(const Moment& M,const Scene& R)
{
    return M.Pair && M.Beat==R.Beat && M.Opening && M.Answer &&
        std::string_view(M.Opening)==R.Opening && std::string_view(M.Answer)==R.Reply;
}

void Wait(Life& L,Situation S,int Hz)
{
    S.Clear=S.Switched=false;
    for (int I=0;I<90*Hz;++I) L.Tick(1./Hz,S,0);
    assert(!L.Now().Active());
}

void Check(Life& L,const Scene& R,Situation S,int Hz)
{
    const auto& M=L.Now();
    assert(IsLine(M,R) && !M.DroppedCar && M.SpeakerUtug()==R.Utug && M.Words()==M.Opening);
    S.Switched=false;
    bool Asked=false,Answered=false;
    for (int I=0;I<6*Hz;++I)
    {
        assert(M.Active() && M.Reply()==(I>=3*Hz));
        assert(M.SpeakerUtug()==(R.Utug!=M.Reply()) && M.Words()==(M.Reply() ? M.Answer:M.Opening));
        const auto A=PosadkaFace::Exchange(M,true,R.Utug);
        const auto B=PosadkaFace::Exchange(M,false,!R.Utug);
        assert(!(M.Reply() ? A:B).Jaw);
        Asked|=A.Jaw>.25f;Answered|=B.Jaw>.25f;
        if (R.Near==Place::Bridge || R.Near==Place::Square)
        {
            assert(M.Detail==(R.Near==Place::Square ? Aside::SquareDog:Aside::BridgeCatch));
            if (I==2*Hz && R.Near==Place::Square) assert(B.Brow<-.3f && B.Squint>.3f && !B.Smile);
            if (I==Hz) assert(A.Squint>.25f && !B.Smile);
            if (I*2==7*Hz) assert(B.Brow>.80f && B.Smile>.28f && !A.Smile);
            if (I*5==24*Hz) assert(B.Squint>.30f && B.Brow<-.30f);
            if (I*2==Hz*11) assert(A.Smile>.65f && B.Smile>.19f);
        }
        else if (R.Utug && R.Near==Place::Station)
        {
            assert(M.Detail==Aside::StationTicket);
            if (I==Hz) assert(A.Tension>.35f && A.Brow>.5f);
            if (I*2==Hz*5) assert(B.Squint>.3f && B.Brow<-.3f);
            if (I==4*Hz) assert(!A.Smile && !B.Smile && A.Brow>.7f);
            if (I*5==26*Hz) assert(A.Smile>.6f && B.Smile>.4f);
        }
        else if (R.Utug)
        {
            assert(M.Detail==Aside::GarageJack);
            if (I==Hz) assert(A.Brow>.6f && !B.Smile);
            if (I==2*Hz) assert(A.Smile>.35f && B.Squint>.3f && !B.Smile);
            if (I*2==Hz*7) assert(B.Brow>.4f && !A.Smile);
            if (I*5==26*Hz) assert(A.Smile>.6f && B.Smile>.3f);
        }
        else if (R.Near==Place::Station)
        {
            if (I*2==Hz*7) assert(!A.Smile && !B.Smile && B.Brow>.7f);
            if (I*2==Hz*9) assert(!A.Smile && B.Smile>.2f);
            if (I*3==Hz*16) assert(A.Smile>.6f && B.Smile<.35f);
        }
        else if (R.Near==Place::Shop)
        {
            assert(M.Detail==Aside::ShopTreat);
            if (I==3*Hz) assert(!A.Smile && B.Brow>.8f);
            if (I*2==Hz*9) assert(A.Smile>.4f && B.Squint>.3f && B.Brow<0.f);
        }
        else if (R.Near==Place::Club)
        {
            assert(M.Detail==Aside::ClubBass);
            if (I==Hz) assert(A.Brow>.3f && B.Smile>.4f);
            if (I==4*Hz) assert(A.Smile>.4f && B.Brow>.3f);
        }
        else
        {
            if (I==Hz) assert(!A.Smile && B.Squint>.3f && A.Brow>.5f);
            if (I*2==Hz*7) assert(!A.Smile && B.Brow>.4f && B.Smile>0);
            if (I*2==Hz*9) assert(!A.Smile && !B.Smile && B.Tension>.3f);
        }
        L.Tick(1./Hz,S,0);
    }
    assert(!M.Active() && Asked && Answered);
    for (bool U:{false,true}) assert(PosadkaFace::Exchange(M,U==R.Utug,U)==PosadkaFace::Cue{});
    L.Leave();
    Wait(L,S,Hz);
    S.Switched=true;
    L.Tick(0.,S,0);
    assert(L.Now().Active() && L.Last()!=R.Beat);
    L.Interrupt();
    Wait(L,S,Hz);
    const Activity Again{S,R.Beat,1.};
    L.Tick(0.,S,0,&Again);
    const auto Plain=Choose(S,R.Beat);
    assert(M.Pair && !IsLine(M,R) && M.Beat==R.Beat);
    assert(std::string_view(M.Opening)==Plain.Opening && std::string_view(M.Answer)==Plain.Answer);
}

void Play(const Scene& R,int Hz)
{
    Situation S{true,true,true,false,R.Utug,!R.Utug,!R.Utug,true,500.,R.Near};
    S.FreeCity=true;
    const bool Jacket=R.Near==Place::Bridge || R.Near==Place::Square;
    if (Jacket) S.Rain=S.Night=false;
    Life Primed;
    Wait(Primed,S,Hz);
    auto Direct=Primed;
    Direct.Tick(0.,S,R.Draw);
    const bool Train=R.Utug && R.Near==Place::Station;
    if (Jacket)
    {
        assert(Direct.Now().Detail==Aside::None);
        if (R.Near==Place::Square)
        {
            auto L=Primed;
            Activity Sleeve{S,3,.5};
            Sleeve.Start.ByCar=false;
            L.Tick(0.,S,0,&Sleeve);
            assert(!IsLine(L.Now(),R));
        }
        for (bool WetStart:{false,true}) for (bool Night:{false,true})
            for (double T:{.349,.35,1.95,1.951})
            {
                auto L=Primed;
                auto Meet=S;
                Meet.Night=Night;
                Activity Sleeve{Meet,3,T};
                Sleeve.Start.Rain=WetStart;
                L.Tick(0.,Meet,0,&Sleeve);
                assert(IsLine(L.Now(),R)==(!WetStart && T>=.35 && T<=1.95));
            }
    }
    else if (Train)
    {
        // Начало жеста в момент Tab не подходит. Проверяем обе границы
        // окна и сохранение старой встречи с Царёвым в ту же сессию.
        assert(Direct.Now().Beat==0 && Direct.Now().Detail==Aside::None);
        for (double Time:{.499,.5,2.,2.001})
        {
            auto L=Primed;
            const Activity Watch{S,0,Time};
            L.Tick(0.,S,0,&Watch);
            assert(IsLine(L.Now(),R)==(Time>=.5 && Time<=2.));
        }
        auto L=Primed;
        auto Partner=S;
        Partner.Utug=false;
        L.Tick(0.,Partner,0);
        assert(IsLine(L.Now(),Station));
        L.Leave();Wait(L,S,Hz);
        L.Tick(0.,S,0);
        assert(L.Last()!=0);
        L.Interrupt();Wait(L,S,Hz);
        const Activity Watch{S,0,1.};
        L.Tick(0.,S,0,&Watch);
        assert(IsLine(L.Now(),Ticket));
        Check(L,R,S,Hz);
    }
    else Check(Direct,R,S,Hz);

    // Действие началось за полсекунды до Tab. Условия проверяем и в момент встречи.
    for (int Case=0;Case<(Jacket ? 8:R.Utug ? 9:R.Near==Place::Club || R.Near==Place::Shop ? 7:6);++Case)
    {
        auto L=Primed;
        auto Wrong=S;
        switch (Case)
        {
        case 0:Wrong.Clear=false;break;
        case 1:Wrong.Gap+=.01;break;
        case 2:Wrong.Near=Place::Street;break;
        case 3:Wrong.Utug=!S.Utug;break;
        case 4:Wrong.Cancel=true;break;
        case 5:if (!R.Utug && R.Near==Place::Garage) Wrong.Rain=false;else Wrong.ByCar=false;break;
        case 6:Wrong.FreeCity=false;break;
        case 7:if (Jacket) Wrong.Rain=true;else Wrong.Night=true;break;
        case 8:Wrong.Rain=true;break;
        }
        Activity Prev{S,R.Beat,.5};
        Prev.Start.Utug=Wrong.Utug;
        L.Tick(0.,Wrong,0,&Prev);
        assert(!IsLine(L.Now(),R));
        if (Case<2) assert(!L.Now().Pair && !L.Now().Answer);
        if (Case==4) assert(!L.Now().Active());
        // Ни сорванное переключение, ни сольная реплика не расходуют парную.
        L.Leave();
        Wait(L,S,Hz);
        L.Tick(0.,S,R.Near==Place::Shop ? 3:1);
        L.Interrupt();
        Wait(L,S,Hz);
        Prev.Start=S;
        L.Tick(0.,S,0,&Prev);
        assert(IsLine(L.Now(),R));
    }

    Pastime P;
    P.Seed(875);
    Life WithActivity;
    auto Away=S;
    Away.Clear=Away.Switched=false;
    Away.Gap=1990.;
    int I=0;
    for (;I<600*Hz;++I)
    {
        WithActivity.Tick(1./Hz,Away,0);
        P.Wait(1./Hz,true,true,S.Utug,WithActivity.Last(),[&](){return Away;});
        const auto& A=P.LastAction();
        if (I+1>=90*Hz && A.Playing() && A.Elapsed>=.5-1.e-6 && A.Beat==R.Beat) break;
    }
    assert(I<600*Hz);
    const auto& Last=P.LastAction();
    WithActivity.Tick(0.,S,3,&Last);
    assert(WithActivity.Now().Entry==Last.Elapsed && std::abs(Last.Elapsed-.5)<1.e-6);
    Check(WithActivity,R,S,Hz);
    std::cout<<Hz<<','<<(R.Near==Place::Square ? "square-dog":Jacket ? "bridge-catch":Train ? "station-ticket":R.Utug ? "garage-jack":R.Near==Place::Shop ? "shop":R.Near==Place::Club ? "club":R.Near==Place::Garage ? "garage":"station")<<','<<R.Beat<<','<<R.Draw<<','
        <<(I+1.)/Hz<<','<<Last.Elapsed<<','<<std::quoted(R.Utug ? R.Reply:R.Opening)<<','<<std::quoted(R.Utug ? R.Opening:R.Reply)<<'\n';
}
}

int main()
{
    std::cout<<"hz,place,beat,draw,switch_s,entry_s,tsarev,utug\n";
    for (int Hz:{30,60,120})
    {
        Play(Station,Hz);
        Play(Catch,Hz);
        Play(Garage,Hz);
        Play(Club,Hz);
        Play(Shop,Hz);
        Play(Jack,Hz);
        Play(Ticket,Hz);
        Play(Shelf,Hz);
    }
}
