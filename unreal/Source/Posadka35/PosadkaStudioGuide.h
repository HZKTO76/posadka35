// №51. За пределами дорожного коридора стрелка указывает на ДК.
#pragma once
#include "PosadkaStudioRoad.h"
#include "PosadkaStreetGuide.h"

namespace PosadkaStudio::Road
{
using Hint=PosadkaStreetGuide::Hint<Node>;
inline Hint Guide(double X,double Y){return PosadkaStreetGuide::Guide(Route,X,Y);}
}
