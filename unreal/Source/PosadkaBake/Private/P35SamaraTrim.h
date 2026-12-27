// Завершающие профили на наружных листах ВАЗ-2108, 2109 и 21099.
// Проекция на готовую штамповку учитывает неплоский низ двери.
#pragma once
#include "P35FactoryDetails.h"

namespace PosadkaBake::SamaraTrim
{
using Coachwork::FrontTrim::Finish;
inline constexpr Finish Seal{0x020304,.62f,.01f},Rubber{0x060708,.48f,.03f},
    Ridge{0x131518,.42f,.085f},Groove{0x010101,.77f,.01f};

struct Moulding
{
    const FRefinedSection& Skin;
    FRefinedSection& Trim;
    int Side;

    // Плавно закруглённый отбойник с двумя губами. Концы скругляются
    // внутри листа своей двери, положительный зазор в стыке сохраняется.
    bool Strip(double From,double To,bool Early,bool Bumper=false) const
    {
        const double Z=Bumper ? 46.4 : 43.8;
        const double Height=Bumper ? .73 : Early ? .61 : 2.23;
        const int Spans=int(std::ceil((To-From)/16.));
        struct Fillet {double H,D;Finish F;};
        constexpr Fillet Profile[]={{-1.,-.17,Seal},{-1.,.21,Seal},{-.94,.49,Rubber},
            {-.81,.72,Rubber},{-.64,.79,Rubber},{.43,.81,Rubber},
            {.52,.78,Rubber},{.56,.65,Groove},{.64,.65,Groove},{.69,.78,Ridge},
            {.83,.76,Ridge},{.95,.58,Rubber},{1.,.25,Seal},{1.,-.15,Seal}};
        for (int I=0;I<Spans;++I)
        {
            const double Start=std::lerp(From,To,double(I)/Spans);
            const double End=std::lerp(From,To,double(I+1)/Spans);
            const double Mid=(Start+End)*.5;
            const FactoryDetails::Patch Patch(Skin,Side,Mid,Z);
            FactoryDetails::Detail D{Trim,Patch,Side,Mid,Z};
            Vintage::Grid(Trim,24,int(std::size(Profile))-1,[&](double U,double V)
            {
                const auto& R=Profile[std::size_t(std::lround(V*(std::size(Profile)-1)))];
                const double X=std::lerp(Start,End,U);
                const double T=Coachwork::Step(0.,1.28,std::min(X-From,To-X));
                return D.Vertex(X-Mid,Height*R.H*(.76+.24*T),
                    std::lerp(-.18+.07*R.D,(Bumper ? .28 : Early ? .45 : 1.)*R.D,T),R.F);
            },Side>0);
            if (!D.Valid) return false;
        }
        return true;
    }

    bool Mask() const
    {
        // Стык короткого крыла с маской ранней трёхдверки.
        for (int J=0;J<3;++J)
        {
            const double Mid=62.45+7.25*J;
            const FactoryDetails::Patch Patch(Skin,Side,183.,Mid);
            FactoryDetails::Detail D{Trim,Patch,Side,183.,Mid};
            Vintage::Grid(Trim,8,18,[&](double U,double V)
            {
                const double H=7.25*(V-.5),W=2.*U-1.;
                return D.Vertex(.185*W-.089*(Mid+H-70.),H,.058-.19*std::pow(W,6.),Groove);
            },Side>0);
            if (!D.Valid) return false;
        }
        return true;
    }
};

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel>=0 && Panel!=2 && (Panel<8 || Panel>13)) return true;
    auto Find=[&](unsigned Material)
    {
        return std::size_t(std::find_if(Parts.begin(),Parts.end(),[&](const auto& S)
            {return S.Material==Material;})-Parts.begin());
    };
    const auto Sheet=Find(Id==13 ? 21 : 19),Trim=Find(1);
    if (Sheet>=Storage.size() || Trim>=Storage.size()) return false;
    if (Panel==2 || Panel<0)
    {
        for (auto& V:Storage[Sheet].Vertices)
        {
            if (Panel<0 && (V.Position[0]<155.f || V.Position[2]>61.1f ||
                V.Color[0]!=7 || V.Color[1]!=9 || V.Color[2]!=12 || V.Color[3])) continue;
            // Нижняя матовая юбка и более светлый защитный пояс.
            const bool Skirt=V.Position[2]<45.6f;
            V.Color[0]=Skirt ? 2 : 4;
            V.Color[1]=Skirt ? 3 : 5;
            V.Color[2]=Skirt ? 3 : 6;
        }
    }
    const double Middle=Id==12 ? -44.1 : Id==2 ? -21.2 : -17.42;
    for (int Side:{-1,1})
    {
        const Moulding M{Storage[Sheet],Storage[Trim],Side};
        const int Right=Side>0;
        if ((Panel<0 || Panel==2) && !M.Strip(167.4,Id==13 ? 199. : 202.2,false,true)) return false;
        if ((Panel<0 || Panel==8+Right) && Id==12 && !M.Mask()) return false;
        if ((Panel<0 || Panel==10+Right) && !M.Strip(Middle+1.05,81.3,Id==12)) return false;
        if ((Panel<0 || Panel==12+Right) && !M.Strip(Id==12 ? -80. : -78.7,Middle-1.05,Id==12)) return false;
    }
    Parts[Trim]=Storage[Trim].View(1);
    return true;
}
}
