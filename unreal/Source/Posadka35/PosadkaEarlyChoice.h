#pragma once

namespace PosadkaChapters
{
// Discrete controls for synchronising the recording or selecting a receipt.
// Continuous driving and trolley steering stay in the corresponding mode.
struct CounterKeys
{
    bool Left=false,Right=false,Listen=false;
};

// Treat the decision as one command. Conflicting edges are ignored for this
// frame only. Clocks, cancellation and movement still advance in the caller.
struct EarlyChoice
{
    int Pick=0,Shift=0;
    bool Use=false,Retry=false,Listen=false;
    // При входе в сцену E+R не должно провалиться в общий возврат машины на старт.
    bool EntryConflict=false;
    constexpr EarlyChoice(bool First,bool Second,bool Third,bool Confirm,bool Replay=false,bool Blocked=false,
                          CounterKeys Keys={})
    {
        EntryConflict=Confirm && Replay;
        if (Blocked || int(First)+int(Second)+int(Third)+int(Confirm)+int(Replay)+
            int(Keys.Left)+int(Keys.Right)+int(Keys.Listen)!=1) return;
        Shift=int(Keys.Right)-int(Keys.Left);
        Listen=Keys.Listen;
        Use=Confirm;
        Retry=Replay;
        Pick=First ? 1:Second ? 2:Third ? 3:0;
    }
};
}
