// №79. Общие часы для опоры ноги, контакта с ручкой и фонограммы.
// Через 9 с после начала ответа меняется план и очередь звука.
#pragma once
namespace PosadkaHalt::Exit
{
inline constexpr int OutMs=4100,OutBeat=320,BackMs=8600,BackBeat=290;
inline constexpr int OutCount=12,BackCount=23;
inline constexpr int ReachMs=7560,GripMs=7980,ReleaseMs=8320,FreeMs=8860;
inline constexpr int ExtraMs=10*BackBeat;
inline constexpr int Land(bool Backward,int StepIndex)
{
    return Backward ? BackMs+BackBeat*StepIndex:OutMs+OutBeat*StepIndex;
}
}
