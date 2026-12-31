// №59. Состояния для сравнения звука, голоса, загрузчика и субтитров.
#pragma once
#include "../Source/Posadka35/PosadkaFundLines.h"

template<class Visit>
inline void FundTakes(Visit Run)
{
    using namespace PosadkaFund;
    Take V;
    Run("Idle",V);
    V.Cut(Phase::Entry);
    for (int Yard:{0,1,2})
    {
        V.Yard=Yard;
        Run("Entry",V);
    }
    V.Cut(Phase::Bench);
    Run("Bench",V);
    V.Cut(Phase::Inspect);
    V.Item=2;
    Run("Inspect",V);
    V.Item=1;
    for (int Mask=0;Mask<8;++Mask)
    {
        V.LeftAnton=(Mask&4)!=0;
        V.BagLost=(Mask&2)!=0;
        V.BusPaid=(Mask&1)!=0;
        Run("Inspect",V);
    }
    V.Seen=3;V.Cut(Phase::Choose);
    Run("Choose",V);
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;
        V.Rally=Pick==3;
        V.BusPaid=V.BagLost=V.LeftAnton=false;
        V.Cut(Phase::Answer);
        Run("Answer",V);
        V.Cut(Phase::Review);
        Run("Review",V);
        if (Pick==1)
        {
            V.LeftAnton=true; // Ровно 2 млн.
            Run("Review",V);
            V.BusPaid=true; // Не хватает 50 тыс.
            Run("Review",V);
        }
    }
}
