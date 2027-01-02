// «Старые счёты». Кто знает о плане Антона к моменту решения о показе?
#include "PosadkaScoreRun.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string_view>

// Проверяем каждое возможное нажатие в проходе лампы, включая край окна.
static void Sweep(int Hz)
{
    using namespace PosadkaScore;
    Take V;
    V.Cut(Phase::Sweep);
    const double Dt=1./Hz;
    int Lit=0;
    for (int Frame=0;Frame<24*Hz/5;++Frame)
    {
        assert(V.Now==Phase::Sweep && !V.Pressed);
        const bool Shown=std::abs(Frame-2.4*Hz)<=.25*Hz+1.e-6;
        Lit+=Shown;
        assert(V.Window()==Shown);
        auto Press=V;
        Press.Advance(Dt,0,true);
        assert(Press.Pressed && Press.Hit==Shown);
        V.Advance(Dt,0,false);
    }
    assert(V.Now==Phase::Miss && Lit==2*(Hz/4)+1);
}

int main()
{
    for (int Hz:{30,60,120}) Sweep(Hz);
    using PosadkaChapters::Reading;
    std::set<std::string_view> InBay,OnAir;
    std::puts("fund59,tell66,warn69,move70,trust_delta,fee_usd");
    for (int Fund:{1,2,3}) for (int Tell:{1,2})
    for (int Warn:{1,2}) for (int Move:{1,2})
    {
        Reading B;
        while (B.Page<66) assert(B.Record(B.Page==59 ? Fund:1,true));
        const int Old=B.Friendship();
        assert(B.Record(Tell,true) && B.Friendship()==Old+(Tell==1 ? 1:-1));
        assert(B.Record(1,true) && B.Record(2,true) && B.Page==69);
        const auto Before=B.Encode();
        const auto Cash=B.History().GarageDollars;
        assert(B.Record(Warn,true) && B.Decode(B.Encode()));
        const auto AtShow=B.Encode();
        const std::string_view Msg=B.Recall();
        InBay.insert(Msg);
        assert(Msg.find(Tell==1 ? (Warn==1 ? "громкую":"ладонью"):
            (Warn==1 ? "экраном вниз":"черновиках"))!=Msg.npos);
        assert(B.OptionsNow().Count()==2);
        assert(std::string_view(B.OptionsNow().A)==(Fund==1 ?
            (Warn==1 ? "Бпанчик оплатит аренду ДК":"Перенести в ДК за 50 тысяч"):"Открыть клуб для сходки"));
        assert(B.Record(Move,true) && B.Decode(B.Encode()) && B.Page==71);
        const auto Fee=Cash-B.History().GarageDollars;
        assert(Fee==(Fund==1 && Warn==2 && Move==1 ? 50'000:0));
        const std::string_view Call=B.Recall();
        OnAir.insert(Call);
        assert(Call.find(Tell==1 ? (Move==1 ? "левый канал":"на трибуне"):
            (Move==1 ? "афишу":"толпа"))!=Call.npos);
        for (int Ask:{1,2})
        {
            auto End=B;
            assert(End.Record(Ask,true) && End.Page==72 && End.Undo());
            assert(End.Encode()==B.Encode() && Call==End.Recall());
        }
        assert(B.Undo() && B.Encode()==AtShow && B.History().GarageDollars==Cash && B.Recall()==Msg);
        assert(B.Undo() && B.Encode()==Before && B.Record(3-Warn,true) && B.Recall()!=Msg);
        std::printf("%d,%d,%d,%d,%d,%lld\n",Fund,Tell,Warn,Move,B.Friendship()-Old,
            static_cast<long long>(Fee));
    }
    assert(InBay.size()==4 && OnAir.size()==4);
}
