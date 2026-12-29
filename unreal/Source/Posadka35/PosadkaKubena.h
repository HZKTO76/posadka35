// Кубена, координаты относительно центра detail_73, сантиметры UE.
// Порог основной геометрии применяется к границам всей водной поверхности.
#pragma once

namespace PosadkaKubena
{
inline constexpr int Tile=73;
inline constexpr double X0=-56000., X1=54000., Y0=-88000., Y1=82000.;
// X0…Y1 нужны для исходной UV. После обрезки загружаем по границам
// фактической поверхности, проверяем их при компиляции P35Kubena.h.
inline constexpr double Left=-56000.,Right=34539.,Bottom=-57509.,Top=72223.;
inline constexpr bool Wanted(double DX,double DY,bool Loaded)
{
    const double X=DX<Left ? Left-DX : DX-Right;
    const double Y=DY<Bottom ? Bottom-DY : DY-Top;
    const double Gap=X>Y ? X : Y;
    return Loaded ? Gap<=82000. : Gap<76000.;
}
}
