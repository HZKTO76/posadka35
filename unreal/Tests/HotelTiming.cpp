// Игра получает нажатие после показа индикатора. В каждом кадре проверяем
// копию сцены и даём исходному дублю идти дальше без нажатия.
#include "PosadkaSuiteRun.h"
#include "PosadkaTourRun.h"
#include "PosadkaSoloRun.h"
#include <cassert>
#include <cstdio>
#include <string_view>

struct Samples
{
    int Frames=0,Green=0,Early=0,Late=0;
    void Record(bool Shown,bool Accepted)
    {
        ++Frames;
        Green+=Shown;
        Early+=!Shown && Accepted;
        Late+=Shown && !Accepted;
    }
    void Print(int Hz,int Page,int Cue,bool Measure) const
    {
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",Hz,Page,Cue,Frames,Green,Early,Late);
        assert(Green>0 && Frames>Green);
        if (!Measure) assert(!Early && !Late);
    }
};

int main(int argc,char** argv)
{
    const bool Measure=argc==2 && std::string_view(argv[1])=="--measure";
    if (argc!=1 && !Measure) return 2;
    std::puts("hz,chapter,cue,frames,green,early,late");
    for (const int Hz:{30,60,120})
    {
        const float Dt=1.f/Hz;
        {
            using namespace PosadkaSuite;
            Take Room;
            Room.Pick=1;Room.Cut(Phase::Signal);Room.Advance(Dt,0,true);
            Samples Knock;
            for (int I=0;I<2*Hz && Room.Tapping;++I)
            {
                auto Press=Room;
                Press.Advance(Dt,0,true);
                Knock.Record(Room.OnBeat(),Press.Helped && Press.Now==Phase::Support);
                Room.Advance(Dt,0,false);
            }
            assert(!Room.Tapping && Room.Miss);
            Knock.Print(Hz,60,2,Measure);
        }
        {
            using namespace PosadkaTour;
            Take Ticket;
            Ticket.Cut(Phase::Stamp);
            Samples Stamp;
            for (int I=0;I<2*Hz && Ticket.Now==Phase::Stamp;++I)
            {
                auto Press=Ticket;
                Press.Advance(Dt,0,true);
                Stamp.Record(Ticket.OnBeat(),Press.Hit);
                Ticket.Advance(Dt,0,false);
            }
            assert(Ticket.Now==Phase::Lost);
            Stamp.Print(Hz,62,1,Measure);
        }
        {
            using namespace PosadkaSolo;
            Take Song;
            Song.Pick=3;Song.Cut(Phase::Live);
            for (int Beat=0;Beat<3;++Beat)
            {
                Samples Mic;
                assert(Song.Hits==Beat && Song.Now==Phase::Live);
                auto Trial=Song;
                for (int I=0;I<4*Hz && Trial.Now==Phase::Live;++I)
                {
                    auto Press=Trial;
                    Press.Advance(Dt,0,Beat!=1,Beat==1);
                    Mic.Record(Trial.Window(),Press.Hits==Beat+1);
                    Trial.Advance(Dt,0,false);
                }
                assert(Trial.Now==Phase::Miss);
                Mic.Print(Hz,63,Beat+1,Measure);
                while (Song.T+1.e-6<Take::Beat(Beat) && Song.Now==Phase::Live) Song.Advance(Dt,0,false);
                assert(Song.Window());
                Song.Advance(Dt,0,Beat!=1,Beat==1);
                assert(Song.Hits==Beat+1);
            }
            assert(Song.Shared);
        }
    }
}
