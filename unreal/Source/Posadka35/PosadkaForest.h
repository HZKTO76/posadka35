// Одна и та же позиция для ISM и таблицы опада в материале грунта.
// Вход и результат в сантиметрах мира, до вычитания центра плитки.
#pragma once
#include "PosadkaNorthPlants.h"
#include "PosadkaNorthCanopy.h"
#include "PosadkaTreeYard.h"
#include "PosadkaTreeFence.h"
#include "PosadkaShrubFence.h"
#include "PosadkaPitch.h"
#include "PosadkaTreeWalk.h"
#include "PosadkaTreeSquare.h"
#include "PosadkaTreeBank.h"

namespace PosadkaForest
{
inline bool Align(bool North,int Species,double& X,double& Y,double& Z)
{
    if(North)
    {
        if(PosadkaNorthRoad::PlantOnRoad(X,Y)) return false;
        if(Species>=8 && Species<=10 && !PosadkaNorthRoad::PlaceSpruce(Species,X,Y,Z))
            PosadkaNorthRoad::PlaceEdgeSpruce(Species,X,Y,Z);
    }
    if(Species==0 || Species==1)
        PosadkaShrubFence::Place(Species,X,Y,Z);
    else if(Species>=5 && Species<=10 && !PosadkaTreePlacement::Place(Species,X,Y,Z) &&
       !PosadkaTreeYard::Place(Species,X,Y,Z))
        PosadkaTreeFence::Place(Species,X,Y,Z);
    return true;
}

// Keep the source transforms available for comparing the previous stage.
inline bool ClearPitch(bool North,int Species,double& X,double& Y,double& Z)
{
    return Align(North,Species,X,Y,Z) && !PosadkaPitch::Inside(.01*X,.01*Y);
}

inline bool ClearWalk(bool North,int Species,double& X,double& Y,double& Z)
{
    if(!ClearPitch(North,Species,X,Y,Z)) return false;
    if(Species==6 || (Species>=8 && Species<=10))
        PosadkaTreeWalk::Place(Species,X,Y,Z);
    return true;
}

inline bool ClearSquare(bool North,int Species,double& X,double& Y,double& Z)
{
    if(!ClearWalk(North,Species,X,Y,Z)) return false;
    if(Species>=5 && Species<=10)
        PosadkaTreeSquare::Place(Species,X,Y,Z);
    return true;
}

inline bool Place(bool North,int Species,double& X,double& Y,double& Z)
{
    if(!ClearSquare(North,Species,X,Y,Z)) return false;
    if(Species==0 || Species==1 || (Species>=5 && Species<=11))
        PosadkaTreeBank::Place(Species,X,Y,Z);
    return true;
}
}
