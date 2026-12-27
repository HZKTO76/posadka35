// Промежуточные ракурсы внешнего тюнинга. Координаты совпадают с js/showroom.js и js/wheelview.js.
#pragma once

#include "PosadkaOrbit.h"

namespace PosadkaRail
{
using PosadkaOrbit::View;

struct Stop
{
    const char* Id;
    const char* Label;
    View Plan;
    int Next[4]; // Влево, вправо, вверх, вниз для правого борта.
};

enum Node { Home, Hood, Headlight, Bumper, Splitter, Canard, Fender, Mirror, Skirt,
            Quarter, RearCanard, RearBumper, Tail, Spoiler, Diffuser, Exhaust, FrontRim, RearRim,
            Kit, Sound, Trunk, Frame, Plate, Count };

inline constexpr Stop Stops[] = {
    {"home","Общий вид",PosadkaOrbit::Overview, {Headlight,Hood,Hood,Bumper}},
    {"hood","Капот",{0,.205,4.95,{0,.52,.2}}, {Headlight,Headlight,Kit,Bumper}},
    {"headlight","Фары",{-.52,.055,4.68,{0,.68,.3}}, {Fender,Bumper,Canard,Canard}},
    {"fbumper","Передний бампер",{0,.02,4.52,{0,.61,0}}, {Headlight,Headlight,Hood,Splitter}},
    {"splitter","Сплиттер",{0,.014,4.65,{0,.51,.1}}, {Canard,Canard,Bumper,Kit}},
    {"fcanard","Передние канарды",{-.561,.029,4.22,{0,.676,.69},.71}, {FrontRim,Splitter,Headlight,Headlight}},
    {"ffender","Передние крылья",{-.849,.219,4.94,{0,.665,.615},.83}, {Skirt,Headlight,Mirror,FrontRim}},
    {"mirror","Зеркала",{-1.15,.105,4.32,{.49,.795,.67}}, {Skirt,Headlight,FrontRim,Fender}},
    {"skirt","Пороги",{-1.643,.025,4.96,{0,.717,-.04},.66}, {RearRim,FrontRim,Quarter,Fender}},
    {"rfender","Задние крылья",{-2.16,.15,4.69,{0,.67,-.57}}, {Tail,Skirt,RearRim,RearRim}},
    {"rcanard","Задние канарды",{-2.58,.048,4.58,{0,.61,-.56},.71}, {RearBumper,RearRim,Tail,Exhaust}},
    {"rbumper","Задний бампер",{-PosadkaOrbit::Pi,.106,5.22,{0,.65,0}}, {RearCanard,RearCanard,Plate,Diffuser}},
    {"taillight","Задние фонари",{-2.61,.071,4.88,{0,.73,-.43}}, {Trunk,Quarter,Exhaust,RearCanard}},
    {"spoiler","Спойлер",{-PosadkaOrbit::Pi,.247,5.43,{0,.48,0}}, {Tail,Tail,Diffuser,Sound}},
    {"diffuser","Диффузор",{-PosadkaOrbit::Pi,.051,5.22,{0,.57,0}}, {Exhaust,Exhaust,RearBumper,Spoiler}},
    {"exhaust","Выхлоп",{.46-PosadkaOrbit::Pi,-.059,4.92,{0,.687,-.12}}, {Diffuser,RearRim,RearCanard,Tail}},
    {"rimf","Передние колёса",{-.81,.128,3.72,{.599,.615,1.075},.68}, {Skirt,Canard,Fender,Mirror}},
    {"rimr","Задние колёса",{.81-PosadkaOrbit::Pi,.128,3.72,{.599,.615,-.964},.68}, {RearCanard,Skirt,Quarter,Quarter}},
    {"kit","Комплекты",{0,.095,5.46,{0,.73,0}}, {Headlight,Headlight,Splitter,Hood}},
    {"sound","Аудиосистема",{-PosadkaOrbit::Pi,.234,5.43,{0,.49,0}}, {Tail,Tail,Spoiler,Trunk}},
    {"trunk","Крышка багажника",{-PosadkaOrbit::Pi,.15,5.22,{0,.585,0}}, {Tail,Tail,Sound,Frame}},
    {"plateFrame","Рамка номера",{-PosadkaOrbit::Pi,.113,5.22,{0,.632,0}}, {Tail,Tail,Trunk,Plate}},
    {"plateBg","Фон номера",{-PosadkaOrbit::Pi,.113,5.22,{0,.632,0}}, {Tail,Tail,Frame,RearBumper}}
};
static_assert(sizeof(Stops)/sizeof(Stops[0]) == Count);

inline View Plan(int Index, bool Flip=false)
{
    View V = Stops[Index].Plan;
    if (Flip) V.Yaw = -V.Yaw;
    return V;
}
}
