// №91. Допросная и соседняя камера. Врезки на трубу с обеих сторон стены.
#pragma once
#include "PosadkaDeskPose.h"

namespace PosadkaDesk
{
template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,8>{{
        {{84.,36.,112.},1.f,.65f,.32f,128.f,157.f,false},
        {{34.,-22.,183.},1.f,.79f,.59f,204.f,194.f,false},
        {{-49.,42.,159.},.24f,.67f,1.f,348.f,221.f,false},
        {{158.,-41.,189.},.43f,.61f,1.f,508.f,173.f,false},
        {{77.,-118.,126.},.63f,.76f,1.f,61.f,185.f,false},
        {{-27.,112.,191.},.52f,.69f,1.f,427.f,211.f,false},
        {{65.,184.,131.},.97f,.54f,.19f,235.f,192.f,false},
        {{-127.,-79.,160.},1.f,.63f,.24f,589.f,224.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==5 || I==6) return CellView(V) ? 1.f:0.f;
    if (CellView(V)) return 0.f;
    if (I==7) return V.Now==Phase::Exit ? float(.16+.82*Peak(V.T,6.21,6.96,8.16,8.6)):.16f;
    if (I==0) return float(.992+.008*std::sin(16.37*V.Clock));
    return 1.f;
}
inline Shot Camera(const Take& V)
{
    const auto U=Fade(Slot(V),0.,3.);
    const auto Close=[&](int I)
    {
        const double Look=LeafContact(V)+CheckCall(V)+(V.Now==Phase::Copy ? 1.:0.);
        return Shot{{94.-8.*U,-39.,122.+3.*U},{13.,0.,119.-6.*Look},57.,I};
    };
    const auto Owner=[&](int I)
    {
        return Shot{{33.+3.*U,-53.,124.},{108.,0.,123.},55.,I};
    };
    const auto Prisoner=[&](int I)
    {
        return Shot{{-46.+7.*U,111.,128.},{11.,163.,123.},57.,I};
    };
    const auto KnockView=[](int I)
    {
        return Shot{{-23.,112.,120.},{28.,130.,98.},58.,I};
    };
    // С торца трубы за пальцами видна эмаль. Съёмку из-за спины
    // Утюга закрывали воротник и плечо ещё до первого удара.
    const auto ReplyView=[](int I)
    {
        return Shot{{78.,19.,107.},{30.,46.,95.1},55.,I};
    };
    const auto Read=[](int I)
    {
        return Shot{{29.,-34.,103.},{51.,-31.,74.98},45.,I};
    };
    const auto PageView=[](int I)
    {
        return Shot{{49.5,0.,142.},{52.5,0.,74.},65.,I};
    };
    const auto Two=[](int I)
    {
        return Shot{{59.,-203.,132.},{62.,0.,102.},60.,I};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (CellView(V)) return V.Part()==4 ? Prisoner(975):KnockView(971);
        switch (V.Part())
        {
        case 0:return Two(970);
        case 1:return Close(972);
        case 2:return Owner(973);
        case 3:return {{111.-12.*U,-76.,119.},{11.,0.,114.},61.,974};
        default:return Owner(976);
        }
    case Phase::Choice:
        if (CellView(V)) return KnockView(977);
        if (V.Reply.Active()) return ReplyView(978);
        return {{83.,-169.,151.},{41.,-1.,102.},62.,979};
    case Phase::Copy:
        if (V.Part()==0) return Read(980);
        return V.Part()==1 ? Close(981):Owner(982);
    case Phase::Answer:
        if (CellView(V)) return Prisoner(986);
        if (V.Part()==0 && V.Pick==1 && !V.Matched && V.T<.7)
            return ReplyView(983);
        if (V.Pick==3 && V.T>7.05 && V.T<9.81)
            return {{20.,-28.,119.},{61.,8.,79.},62.,987};
        if (V.Part()==0) return Close(984);
        if (V.Part()==1) return Owner(985);
        if (V.Part()==2) return V.Pick==2 ? Owner(988):Read(989);
        return V.Pick==3 ? Owner(990):Close(991);
    case Phase::Paper:return PageView(992);
    case Phase::Exit:
        if (!V.Part()) return {{-6.+12.*U,-122.,139.},{97.,5.,102.},63.,993};
        if (V.Part()==1) return Prisoner(994);
        return U<.55 ? Close(995):Shot{{103.,-17.,144.},{-63.,-55.,115.},69.,996};
    case Phase::Review:return Two(997);
    default:return {};
    }
}
}
