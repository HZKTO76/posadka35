#pragma once

namespace PosadkaChapters
{
// Discrete controls for synchronising the recording or selecting a receipt.
// Continuous driving and trolley steering stay in the corresponding mode.
struct CounterKeys
{
    bool Left=false,Right=false,Listen=false,Tab=false;
};

// Treat the decision as one command. Conflicting edges are ignored for this
// frame only. Clocks, cancellation and movement still advance in the caller.
struct EarlyChoice
{
    int Pick=0,Shift=0;
    bool Use=false,Retry=false,Listen=false,Transfer=false,Conflict=false;
    // При входе в сцену E+R не должно провалиться в общий возврат машины на старт.
    bool EntryConflict=false;
    constexpr EarlyChoice(bool First,bool Second,bool Third,bool Confirm,bool Replay=false,bool Blocked=false,
                          CounterKeys Keys={})
    {
        EntryConflict=Confirm && Replay;
        const int Count=int(First)+int(Second)+int(Third)+int(Confirm)+int(Replay)+
            int(Keys.Left)+int(Keys.Right)+int(Keys.Listen)+int(Keys.Tab);
        Conflict=Count+int(Blocked)>1;
        if (Blocked || Count!=1) return;
        Transfer=Keys.Tab;
        Shift=int(Keys.Right)-int(Keys.Left);
        Listen=Keys.Listen;
        Use=Confirm;
        Retry=Replay;
        Pick=First ? 1:Second ? 2:Third ? 3:0;
    }
};
}
