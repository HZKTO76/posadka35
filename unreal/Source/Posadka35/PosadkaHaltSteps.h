// №79. Общие часы для опоры ноги, контакта с ручкой и фонограммы.
// Через 9 с после начала ответа меняется план и очередь звука.
#pragma once
namespace PosadkaHalt::Exit
{
inline constexpr int OutMs=4100,OutBeat=320,BackMs=8600,BackBeat=290;
inline constexpr int OutCount=12,BackCount=13;
inline constexpr int GripMs=8160,ReleaseMs=8320;
inline constexpr int Land(bool Backward,int StepIndex)
{
    return Backward ? BackMs+BackBeat*StepIndex:OutMs+OutBeat*StepIndex;
}
}
