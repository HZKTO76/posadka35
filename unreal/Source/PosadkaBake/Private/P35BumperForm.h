// Боковые завороты штатных бамперов, в сантиметрах. Общая карта
// перемещений для облицовки, нижнего фартука и резинового молдинга.
#pragma once
#include "P35Coachwork.h"
#include "../../Posadka35/PosadkaLineup.h"
#include "../../Posadka35/PosadkaTicoProfile.h"

namespace PosadkaBake::BumperForm
{
using Coachwork::V3;
using Coachwork::Step;

struct Die
{
    double Tip;                 // торец оболочки по модулю X
    double Seat;                // неподвижная кромка за аркой
    double Top,Bottom;          // верхний фальц и нижний край
    double Half;                // полуширина в зоне заворота
    double Sweep,Return;        // продольный отвод угла и поперечный подворот
    double Join=0.,Slope=0.;    // сопряжение параболы с четвертью эллипса
    bool Cap=false;
};

inline Die Profile(int Id,bool Front)
{
    if (PosadkaLineup::Offroad(Id))
    {
        // На Ниве алюминиевый швеллер прямой. Формуем только торцевой
        // башмак, за последним миллиметром горизонтальной накладки.
        const double Extension=Id==9 ? 25. : 0.;
        return {187.+Extension,175.+Extension,Front ? 66. : 64.,Front ? 53. : 51.,
                83.3,1.05,.89,0.,0.,true};
    }
    if (Id==0 || PosadkaLineup::ClassicStyle(Id))
        return {Id==21 ? (Front ? 203. : 201.) : (Front ? 214. : 211.),
                Front ? 181. : 177.,55.,37.,Id==0 ? 88. : 85.,1.08,.72};
    if (PosadkaLineup::Samara(Id))
        return Front ? Die{206.4,169.,59.,29.,79.7,1.85,1.22,70.,3.08/70.}
                     : Die{Id==13 ? 213. : 193.,159.,52.,32.,80.3,1.78,1.18,70.,2.24/70.};
    if (PosadkaLineup::Samara2(Id))
    {
        if (Front) return {214.4,169.,50.,20.,82.5,1.93,1.33,64.,12.7/64.};
        return Id==15 ? Die{218.,157.,53.,25.,82.5,1.88,1.41,64.,11.5/64.}
                      : Die{197.,157.,60.,25.,82.5,1.75,1.34,64.,10.6/64.};
    }
    if (Id==PosadkaLineup::Priora)
        return Front ? Die{215.,170.,53.,21.,83.8,1.66,1.33}
                     : Die{218.,158.,53.,20.,84.,1.94,1.48};
    if (PosadkaLineup::TenFamily(Id))
    {
        if (Front) return {211.3,171.,51.,22.,84.,1.91,1.49,61.,11.6/61.};
        const bool Wagon=Id==PosadkaLineup::Eleven;
        return {Wagon ? 215. : Id==PosadkaLineup::Twelve ? 203.5 : 213.,
                159.,Wagon ? 43. : 52.,23.,84.,1.78,1.45,61.,14.4/61.};
    }
    if (Id==PosadkaLineup::Kalina)
        return Front ? Die{202.,169.,56.,21.,83.,1.24,1.37}
                     : Die{201.,158.,60.,21.,83.,1.83,1.48};
    if (Id==PosadkaLineup::Matiz)
        return Front ? Die{174.7,138.,54.,22.,74.5,1.28,1.26}
                     : Die{175.,159.,58.,23.,74.5,1.72,1.26};
    if (Id==PosadkaLineup::Tico)
        return Front ? Die{167.,139.,53.,21.,70.3,1.95,1.32}
                     : Die{167.,140.,51.,23.,70.4,1.64,1.19};
    if (Id==PosadkaLineup::Lanos)
        return Front ? Die{203.7,158.,50.,21.,84.,1.63,1.27}
                     : Die{202.,171.,55.,24.,84.,1.59,1.20};
    // Кабриолет и два патрульных седана с собственными широкими торцами.
    if (Id==8) return {Front ? 204. : 200.,Front ? 169. : 157.,Front ? 49. : 54.,
                       19.,Front ? 85. : 87.,1.69,1.28};
    const double Drop=Id==19 ? 3. : 0.;
    return {Front ? 221. : 215.,Front ? 172. : 160.,(Front ? 49. : 54.)-Drop,
            18.-Drop,88.,1.85,1.26};
}

// Встроенные противотуманные фары и фонари имеют собственные посадочные
// плоскости. Стягиваем деформацию к нулю до края кармана, включая рамку.
inline double Clear(int Id,bool Front,double Y,double Z)
{
    if (Front)
    {
        if (Id==PosadkaLineup::Kalina)
            return Step(5.8,13.,std::hypot(Y-64.4,Z-33.));
        if (Id==PosadkaLineup::Matiz)
            return Step(4.,10.,std::hypot(Y-49.5,Z-30.4));
        if (Id==PosadkaLineup::Lanos)
            return Step(1.04,2.,std::hypot((Y-53.)/10.,(Z-29.)/7.));
        if (PosadkaLineup::TenFamily(Id)) return Step(48.8,55.,Y);
    }
    else if (Id==PosadkaLineup::Tico) return Step(44.,50.,Y);
    return 1.;
}

// X положителен у обоих торцов, Y отсчитывается от оси симметрии.
// Верхний фальц, полка номера и окончание у колеса имеют нулевую
// производную перемещения. Низ плавно уходит под пояс отбойной полосы.
inline V3 Offset(const Die& D,int Id,bool Front,double X,double Y,double Z)
{
    const double Start=D.Cap ? 72.6 : D.Half*.53;
    if (Y<=Start || X<=D.Seat || Z>=D.Top || Z<=D.Bottom-6.) return {};
    const double Height=(Z-D.Bottom)/(D.Top-D.Bottom);
    const double Crown=Step(1.,.64,Height)*Step(D.Bottom-6.,D.Bottom,Z);
    const double Opening=Step(D.Seat,std::min(D.Seat+17.,D.Tip-4.),X);
    double Reach=Crown*Opening*Clear(Id,Front,Y,Z);
    if (!Front && Id==PosadkaLineup::Tico)
    {
        // У SX между торцом и аркой всего 5 см. На дуге подкрылка
        // боковой заворот должен сохранить исходный радиус и касательную.
        const double R=std::hypot(X+PosadkaTicoProfile::RH,Z-PosadkaTicoProfile::AZ);
        Reach*=Step(PosadkaTicoProfile::Opening,PosadkaTicoProfile::Opening+5.,R);
    }
    if (Reach==0.) return {};
    const double W=std::clamp((Y-Start)/(D.Half-Start),0.,1.);
    const double Shoulder=W*W*(3.-2.*W);
    const double Apron=Step(.59,.02,Height);
    const double Radius=Step(D.Cap ? D.Tip-11. : D.Tip-32.,D.Tip-2.,X);
    const double Drop=Step(.35,1.,W);
    // До стыка наружный лист имеет уклон, в начале дуги у исходной
    // сетки касательная горизонтальна. Восстанавливаем уклон на первых
    // 8 см дуги с плавным спадом до нуля в сторону боковой стенки.
    double Tangent=0.;
    if (D.Join>0. && Y>D.Join && Y<D.Join+8.)
    {
        const double L=Y-D.Join,T=1.-L/8.;
        Tangent=D.Slope*L*T*T*T;
    }
    const double DX=D.Sweep*Shoulder*(.84+.51*Apron)*(.45+.55*Radius)+Tangent;
    // На 2114/2115 и 2112 наружная касательная задаёт ширину бампера
    // под аркой. Скругляем заворот до этой касательной без сужения кузова.
    const bool FixedWidth=PosadkaLineup::Samara2(Id) || (!Front && Id==PosadkaLineup::Twelve);
    const double Flank=FixedWidth ? Step(D.Half,D.Half-2.,Y) : 1.;
    const double DY=D.Return*Drop*Radius*(.74+.42*Apron)*Flank;
    return {-Reach*DX,-Reach*DY,0.};
}

inline void Form(const Die& D,int Id,bool Front,FVertex& V)
{
    const double SX=Front ? 1. : -1.,SY=V.Position[1]<0.f ? -1. : 1.;
    const double X=SX*V.Position[0],Y=SY*V.Position[1],Z=V.Position[2];
    const auto Delta=Offset(D,Id,Front,X,Y,Z);
    if (Delta.X==0. && Delta.Y==0.) return;
    constexpr double H=.008;
    const auto DX=Offset(D,Id,Front,X+H,Y,Z)-Offset(D,Id,Front,X-H,Y,Z);
    const auto DY=Offset(D,Id,Front,X,Y+H,Z)-Offset(D,Id,Front,X,Y-H,Z);
    const auto DZ=Offset(D,Id,Front,X,Y,Z+H)-Offset(D,Id,Front,X,Y,Z-H);
    const V3 I{2.*H+DX.X,DX.Y,0.},J{DY.X,2.*H+DY.Y,0.},K{DZ.X,DZ.Y,2.*H};
    // Кофакторы Якобиана переводят нормаль вместе с рёбрами фаски.
    const auto A=J.Cross(K),B=K.Cross(I),C=I.Cross(J);
    const V3 N{SX*V.Normal[0],SY*V.Normal[1],V.Normal[2]};
    const double U=A.X*N.X+B.X*N.Y+C.X*N.Z;
    const double W=A.Y*N.X+B.Y*N.Y+C.Y*N.Z;
    const double P=A.Z*N.X+B.Z*N.Y+C.Z*N.Z;
    const double Length=std::sqrt(U*U+W*W+P*P);
    if (Length<1.e-12) return;
    V.Position[0]=float(SX*(X+Delta.X));
    V.Position[1]=float(SY*(Y+Delta.Y));
    V.Normal[0]=float(SX*U/Length);
    V.Normal[1]=float(SY*W/Length);
    V.Normal[2]=float(P/Length);
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<0 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size()) return false;
    if (Panel!=-1 && Panel!=2 && Panel!=3) return true;
    const auto Nose=Profile(Id,true),Tail=Profile(Id,false);
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto M=Parts[K].Material;
        if (M!=1 && M!=0 && M!=17 && (M<19 || M>23)) continue;
        for (auto& V:Storage[K].Vertices)
        {
            const bool Front=V.Position[0]>0.f;
            if (Front ? Panel==3 : Panel==2) continue;
            Form(Front ? Nose : Tail,Id,Front,V);
        }
    }
    return true;
}
}
