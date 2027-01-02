// №69–71. E подтверждает метку, которую игрок уже видел в HUD.
// Сравниваем каждый возможный первый ввод с тем же дублем без нажатия.
#include "PosadkaAirliftRun.h"
#include "PosadkaMidnightRun.h"
#include "PosadkaRelayRun.h"
#include <cstdio>
#include <initializer_list>

namespace
{
struct Frames
{
    int Total=0,Shown=0,Early=0,Late=0;
    void Sweep(int Hz,auto V,auto Accepted)
    {
        const double Dt=1.f/Hz;
        for (int I=0;I<3*Hz;++I)
        {
            const bool Lit=V.Window();
            auto Press=V;
            Press.Advance(Dt,0,true);
            const bool Hit=Accepted(Press);
            ++Total;
            Shown+=Lit;
            Early+=!Lit && Hit;
            Late+=Lit && !Hit;
            V.Advance(Dt,0,false);
        }
    }
    bool Report(int Chapter,int Hz,int Sweeps,int Correct) const
    {
        std::printf("%d,%d,%d,%d,%d,%d\n",Chapter,Hz,Total,Shown,Early,Late);
        return Total==3*Hz*Sweeps && Shown==(2*Hz/5+1)*Correct && !Early && !Late;
    }
};
}

int main()
{
    std::puts("chapter,hz,frames,shown,early,late");
    bool Ok=true;
    for (int Hz:{30,60,120})
    {
        Frames Yard,Garage,Gate;
        for (int Code:{1,2,3})
        {
            PosadkaAirlift::Take Ticket;
            Ticket.Code=Code;
            Ticket.Cut(PosadkaAirlift::Phase::Sweep);
            Yard.Sweep(Hz,Ticket,[](const auto& V){return V.Copy;});
            for (int Channel:{1,2,3})
            {
                PosadkaRelay::Take Radio;
                Radio.Code=Code;
                Radio.Tune(Channel,false);
                Gate.Sweep(Hz,Radio,[](const auto& V){return V.Locked;});
            }
        }
        PosadkaMidnight::Take Mic;
        Mic.Cut(PosadkaMidnight::Phase::Count);
        Garage.Sweep(Hz,Mic,[](const auto& V){return V.Sent==1;});
        Ok&=Yard.Report(69,Hz,3,3);
        Ok&=Garage.Report(70,Hz,1,1);
        Ok&=Gate.Report(71,Hz,9,3);
    }
    return Ok ? 0:1;
}
