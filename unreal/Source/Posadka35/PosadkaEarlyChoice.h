#pragma once

namespace PosadkaChapters
{
// Treat the decision as one command. Conflicting edges are ignored for this
// frame only. Clocks, cancellation and movement still advance in the caller.
struct EarlyChoice
{
    int Pick=0;
    bool Use=false,Retry=false;
    constexpr EarlyChoice(bool First,bool Second,bool Third,bool Confirm,bool Replay=false,bool Blocked=false)
    {
        if (Blocked || int(First)+int(Second)+int(Third)+int(Confirm)+int(Replay)!=1) return;
        Use=Confirm;
        Retry=Replay;
        Pick=First ? 1:Second ? 2:Third ? 3:0;
    }
};
}
