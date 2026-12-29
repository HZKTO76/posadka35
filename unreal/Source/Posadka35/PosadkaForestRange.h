// Сантиметры UE. Выбираем целые группы деревьев одной плитки.
// Кусты и декор остаются в прежнем квадрате.
#pragma once

namespace PosadkaForestRange
{
inline constexpr double Enter=42800., Hold=45000., Half=13000., RootEnter=42400.;
inline constexpr int First=5, Count=6;
inline constexpr int Key(int Tile,int Species) { return Tile*Count+Species-First; }

inline constexpr bool InDetail(double Gap,bool Loaded)
{
    return Loaded ? Gap<=39000. : Gap<33000.;
}

// Прежний квадрат плюс расстояние до прямоугольника. Учитываем шаг
// стриминга 12 м, вынос камеры 6,09 м и выступы крон до 10,60 м
// и ещё 9 м между тиками режима и автомобиля.
inline constexpr bool Wanted(double DX,double DY,bool Loaded)
{
    const double X=(DX<0. ? -DX : DX)-Half;
    const double Y=(DY<0. ? -DY : DY)-Half;
    if(InDetail(X>Y ? X : Y,Loaded)) return true;
    const double Distance2=(X>0. ? X*X : 0.)+(Y>0. ? Y*Y : 0.);
    return Loaded ? Distance2<=Hold*Hold : Distance2<Enter*Enter;
}

// Только для внешнего кольца. От основания до края кроны не более
// 6,56 м. Достаточно попадания одного дерева, состав ISM не меняется.
inline constexpr bool RootWanted(double DX,double DY,bool Loaded)
{
    const double Distance2=DX*DX+DY*DY;
    return Loaded ? Distance2<=Hold*Hold : Distance2<RootEnter*RootEnter;
}
}
