// №52. За пределами дорожного коридора стрелка указывает на боксы БПАН.
#pragma once
#include "PosadkaAdvanceRoad.h"
#include "PosadkaStreetGuide.h"

namespace PosadkaAdvance::Road
{
using Hint=PosadkaStreetGuide::Hint<Node>;
inline Hint Guide(double X,double Y){return PosadkaStreetGuide::Guide(Route,X,Y);}
}
