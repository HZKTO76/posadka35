// Указатель по правой полосе от лесосклада до Базарной.
// Вне коридора показываем азимут на кафе и оставляем рекомендуемый путь на карте.
#pragma once
#include "PosadkaWindowRoad.h"
#include "PosadkaStreetGuide.h"

namespace PosadkaWindow::Road
{
using Hint=PosadkaStreetGuide::Hint<Node>;
inline Hint Guide(double X,double Y){return PosadkaStreetGuide::Guide(Route,X,Y);}
}
