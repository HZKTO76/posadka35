#pragma once

namespace PosadkaChapters
{
// Treat the decision as one command. Conflicting edges are ignored for this
// frame only. Clocks, cancellation and movement still advance in the caller.
struct EarlyChoice
{
    int Pick=0;
    bool Use=false;
    constexpr EarlyChoice(bool First,bool Second,bool Third,bool Confirm)
    {
        if (int(First)+int(Second)+int(Third)+int(Confirm)!=1) return;
        Use=Confirm;
        Pick=First ? 1:Second ? 2:Third ? 3:0;
    }
};
}
