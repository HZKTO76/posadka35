// city_4 MI70, triangles [136,198). UE world metres.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once

namespace PosadkaWalk
{
// Only the strip from (-20,-679) to (-130,-686), 2.40 m wide.
// Compare the root, not the grass blades. No padding into adjacent soil.
inline constexpr bool Inside(double X,double Y)
{
    if(X < -131. || X > -19. || Y < -688. || Y > -677.) return false;
    constexpr double A=-110., B=-7., Len2=A*A+B*B;
    const double DX=X+20., DY=Y+679.;
    const double Along=A*DX+B*DY, Across=A*DY-B*DX;
    return Along>=0. && Along<=Len2 && Across*Across<=1.2*1.2*Len2;
}
}
