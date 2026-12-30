// Время встречи после повторной потери видимости и фаза занятия при Tab.
// c++ -std=c++20 -O2 Tests/SwitchWindow.cpp -o SwitchWindow
// Допускать нарушения только при сборе исходной телеметрии с --baseline.
#include "../Source/Posadka35/PosadkaReunion.h"
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace PosadkaReunion;

void Wait(Life& L,Situation S,int Hz,bool Visible,int Frames)
{
    S.Switched=false;
    S.Clear=Visible;
    for (int I=0;I<Frames;++I) L.Tick(1./Hz,S,0);
    if (L.Now().Active()) throw std::runtime_error("unexpected automatic switch");
}

struct Totals
{
    int Windows=0,Late=0,Gestures=0,Wrong=0,Repeated=0;
};

void Probe(int Hz,bool Utug,Totals& Count)
{
    const char* Name=Utug ? "utug":"tsarev";
    Situation S;
    S.Present=true;
    S.Gap=210.;
    S.Utug=Utug;
    S.Switched=true;
    Life Pending;
    Wait(Pending,S,Hz,false,90*Hz);
    // Tab в тот же момент, что и последний отсчёт. После повторной
    // разлуки право на сцену появляется снова только на 90-й секунде.
    const auto Window=[&](int Seen,int Hidden,bool Expected)
    {
        auto L=Pending;
        Wait(L,S,Hz,true,Seen);
        Wait(L,S,Hz,false,Hidden);
        auto Near=S;
        Near.Clear=true;
        L.Tick(0.,Near,0);
        const auto& Shot=L.Now();
        const bool Good=Shot.Active()==Expected && Shot.Pair==Expected;
        ++Count.Windows;
        Count.Late+=!Good;
        std::printf("%d,%s,window,%d,%d,1,-1,-1,0,%d,%d,%.6f,1,%d,0\n",
            Hz,Name,Seen,Hidden,int(Expected),Shot.Beat,Shot.Entry,int(!Good));
    };
    Window(30*Hz-1,0,true);
    Window(30*Hz,0,false);
    Window(30*Hz+1,0,false);
    Window(29*Hz,Hz-1,true);
    Window(29*Hz,Hz,false);
    Window(29*Hz,Hz+1,false);
    Window(29*Hz,89*Hz,false);
    Window(29*Hz,90*Hz-1,false);
    Window(29*Hz,90*Hz,true);

    for (int Beat=0;Beat<6;++Beat)
    {
        // Сперва встречаемся за другого героя. Предыдущая сценка
        // и последнее занятие ожидающего должны отличаться.
        auto Other=S;
        Other.Utug=!Utug;
        auto Ready=Pending;
        Ready.Tick(0.,Other,Beat==4 ? 0u:unsigned((Beat+1)%4));
        const int Prior=Ready.Last();
        if (!Ready.Now().Active() || Prior==Beat) throw std::runtime_error("invalid previous scene");
        Ready.Interrupt();
        Wait(Ready,Other,Hz,false,90*Hz);
        const double End=Beat>=4 ? 5.:3.;
        for (bool Pair:{false,true}) for (double Time:{1.5,End-1./Hz,End,End+1.5,End+10.})
        {
            auto Now=S;
            Now.Clear=Pair;
            Now.Rain=true;
            Activity Idle{Now,Beat,Time};
            const bool Live=Time<End;
            if (Idle.Playing()!=Live) throw std::runtime_error("activity boundary");
            const auto Type=Live ? "playing":"finished";
            int Wrong=0,Repeated=0;
            constexpr unsigned Draws=840;
            Moment First;
            for (unsigned Draw=0;Draw<Draws;++Draw)
            {
                auto L=Ready;
                L.Tick(0.,Now,Draw,&Idle);
                const auto& Shot=L.Now();
                if (!Draw) First=Shot;
                const bool Phase=Live ? (Shot.Beat==Beat && Shot.Entry==Time):
                    (Shot.Beat!=Beat && Shot.Entry==0.);
                const bool Words=Shot.Opening && *Shot.Opening && (Pair ? Shot.Answer && *Shot.Answer:!Shot.Answer);
                const bool Repeat=Shot.Beat==Prior;
                Repeated+=Repeat;
                Wrong+=!Shot.Active() || Shot.Beat>=6 || !Phase || !Words || Repeat ||
                    Shot.Utug!=Utug || Shot.Pair!=Pair || Shot.Seconds!=0. || Shot.Beat!=L.Last();
            }
            ++Count.Gestures;
            Count.Wrong+=Wrong>0;
            Count.Repeated+=Repeated;
            std::printf("%d,%s,%s,0,0,%d,%d,%d,%.6f,1,%d,%.6f,%u,%d,%d\n",
                Hz,Name,Type,int(Pair),Prior,Beat,Time,First.Beat,First.Entry,Draws,Wrong,Repeated);
        }
    }
}
}

int main(int argc,char** argv)
{
    const bool Baseline=argc==2 && std::string_view(argv[1])=="--baseline";
    if (argc!=1 && !Baseline) return 2;
    std::puts("hz,hero,test,seen_frames,hidden_frames,pair,previous,activity,elapsed_s,expected_active,"
              "first_beat,first_entry_s,draws,failed_draws,repeated_draws");
    Totals Count;
    for (int Hz:{30,60,120}) for (bool U:{false,true}) Probe(Hz,U,Count);
    std::fprintf(stderr,"Window failures %d/%d, activity failures %d/%d, repeated previous scene %d draws\n",
        Count.Late,Count.Windows,Count.Wrong,Count.Gestures,Count.Repeated);
    return !Baseline && (Count.Late || Count.Wrong || Count.Repeated) ? 1:0;
}
