// №90. По обе стороны склейки сохраняются направление взгляда и ось +X.
// Монтаж с телефона на крышку диска, затем с поднятых рук на часы.
#pragma once
#include "PosadkaPardonPose.h"

namespace PosadkaPardon
{
template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,8>{{
        {{-134.,-208.,221.},1.f,.63f,.32f,1540.f,483.f,false},
        {{-347.,36.,235.},.29f,.54f,1.f,1650.f,560.f,false},
        {{31.,-74.,176.},1.f,.76f,.51f,493.f,243.f,false},
        {{37.,128.,227.},1.f,.69f,.36f,678.f,312.f,false},
        {{-145.,-106.,194.},.054f,.17f,1.f,2230.f,414.f,false},
        {{-162.,198.,154.},1.f,.048f,.014f,1940.f,431.f,false},
        {{-246.,128.,219.},1.f,.64f,.32f,860.f,341.f,false},
        {{137.,-61.,212.},.36f,.55f,1.f,1941.f,486.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    const bool Room=Inside(V);
    if (I==4 || I==5)
    {
        if (Room || Arrest(V)<6.) return 0.f;
        const double K=std::sin(11.83*V.Clock)*(I==4 ? 1.:-1.);
        return float(.018+.964*Blend(K,.11,.85));
    }
    if (I==6) return Room ? float(.48+.52*Blend(Arrest(V),6.,6.93)):0.f;
    if (I==7) return Room ? 1.f:.09f;
    if (I==1) return Room ? .19f:1.f;
    if (!I) return Room ? .17f:1.f;
    if (I==2) return Room ? .61f:1.f;
    return Room ? .77f:1.f;
}
inline Shot Camera(const Take& V)
{
    const auto M=Where(V,Inside(V));
    const auto P=Handset(V);
    const auto A=Blend(Slot(V),0.,3.);
    // Прослушивание отрывка сбрасывает локальное время. В соседних
    // крупных планах не перезапускаем движение вперёд с каждым нажатием.
    const double Drift=.5-.5*std::cos(.68*V.Clock);
    const auto Lens=[&](int Cut,double Side)
    {
        return Shot{{M.X+88.-8.*A,M.Y+Side,158.+3.*A},{M.X+10.,M.Y,159.},55.,Cut};
    };
    const auto Read=[&](int Cut)
    {
        return Shot{{P.P.X-36.+4.*Drift,P.P.Y-11.,P.P.Z+16.},{P.P.X,P.P.Y,P.P.Z},43.,Cut};
    };
    const auto Slide=[&](int Cut)
    {
        const auto D=Disk(V);
        return Shot{{22.+3.*Drift,-33.,134.},{std::min(D.X+1.,61.),D.Y,Level+2.},48.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Call:
        switch (V.Part())
        {
        case 0:return Lens(940,-33.);
        case 1:return Read(941);
        case 2:return {{-125.+24.*A,-479.,180.},{-199.,-73.,119.},62.,942};
        case 3:return {{-114.-8.*A,-181.,141.},{-204.,-114.,147.},62.,943};
        case 4:return Lens(944,-41.);
        default:return {{-417.+11.*A,-233.,169.},{-31.,13.,148.},59.,945};
        }
    case Phase::Scan:return Read(946);
    case Phase::Clue:return V.Part() ? Lens(948,-19.):Read(947);
    case Phase::Choice:return Read(949);
    case Phase::Message:
        if (!V.Part()) return V.Pick==1 ? Lens(950,-33.):Read(951);
        if (V.Part()==1) return Lens(952,-42.);
        return {{-144.+6.*A,-231.,158.},{-214.,-112.,142.},63.,953};
    case Phase::Pass:return Slide(954);
    case Phase::Trap:
        if (V.Part()==0 && V.T<1.39) return Slide(955);
        if (V.Part()==0) return {{4.+8.*A,-31.,151.},{68.,18.,159.},59.,956};
        if (V.Part()==1) return {{57.,-84.+12.*A,155.},{6.,0.,154.},63.,957};
        if (V.Part()==2) return {{-76.-14.*A,-351.,162.},{-89.,17.,111.},74.,958};
        return {{56.,-13.+8.*A,159.},{7.,2.,159.},73.,959};
    case Phase::Switch:return {{30.,-223.,181.},{-29.,21.,133.},61.,960};
    case Phase::Raid:
        if (!V.Part()) return {{97.-24.*A,23.,172.},{-39.,70.,146.},66.,961};
        if (V.Part()==1)
        {
            if (V.T<4.68) return {{-118.-12.*A,204.,175.},{-258.,251.,172.},60.,962};
            return Lens(963,-32.);
        }
        if (V.Part()==2) return {{62.-18.*A,-1.,184.},{-169.,114.,136.},68.,964};
        return {{62.-17.*A,59.,165.},{-57.,88.,157.},63.,965};
    case Phase::Review:return {{117.,62.,168.},{-74.,89.,141.},66.,966};
    default:return {};
    }
}
}
