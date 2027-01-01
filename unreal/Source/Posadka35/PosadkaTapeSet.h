// №93. Дека стоит на месте клавиатуры. Корпус и неподвижная обстановка
// в одной секции, две втулки, лампа и подписи на ЖК-панели включаются отдельно.
#pragma once
#include "PosadkaTapeStage.h"
#include "PosadkaBogScreen.h"

namespace PosadkaTape
{
inline Mesh Part(int J)
{
    if (J==Supply || J==Pickup) return Reel();
    if (J==Pilot) return Lamp();
    if (J==Studio)
    {
        auto M=Deck();
        namespace H=PosadkaBog::Hardware;
        H::Speaker(M,-56.);
        H::Speaker(M,56.);
        H::Display(M);
        H::Tea(M);
        H::Headset(M);
        return M;
    }
    using namespace PosadkaBog::Display;
    Mesh M;
    if (J==Monitor)
    {
        Caption(M,-22.,126.,.39,U"БПАН / 35",Blue);
        for (double Z:{123.45,106.7}) Bar(M,25.97,0.,Z,47.,.12,Blue);
        Caption(M,-15.6,119.05,.6,U"СТОРОНА Б",White);
    }
    if (J==Local) Caption(M,-19.5,111.55,.55,U"В БОКСЕ",Cyan);
    if (J==Tsarev) Caption(M,-19.5,111.55,.55,U"ЦАРЁВ",Gold);
    if (J==Utug) Caption(M,1.95,111.55,.55,U"/ УТЮГ",Gold);
    return M;
}
}
