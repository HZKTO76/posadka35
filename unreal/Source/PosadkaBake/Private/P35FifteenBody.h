// ВАЗ-2115, рис. 54 руководства 2113–2115. Весь кузов, открываемые
// панели, стёкла и уплотнения опираются на одну карту сечений.
#pragma once
#include "P35TorpBody.h"

namespace PosadkaBake::FifteenBody
{
using Coachwork::V3;
using Coachwork::Step;
using Vintage::Point;
using Coachwork::FrontTrim::Match;

inline V3 Form(V3 P)
{
    const auto [X,Y,Z]=P;
    const double A=std::abs(Y);
    const double High=Step(91.,132.,Z);
    const double Face=Step(50.-High*14.,68.-High*13.,A);
    const double Back=Step(148.,204.,-X);
    const double Front=Step(151.,207.,X);
    // Сводим оси на 30 мм. Внутри каждой арки продольный сдвиг
    // постоянный, а вылет свесов меняется уже за колесом.
    const double Side=Step(56.,81.,Z);
    P.X+=1.5*(1.-2.*Step(-86.,95.,X));
    P.X+=Face*(4.45*Step(-72.,-20.,X)*(1.-Step(-20.,63.,X))-
        23.4*Step(38.,80.,-X)*(1.-Step(81.,126.,-X))*Side*(1.-.81*High)-
        10.55*Step(23.,91.,X)*(1.-Step(95.,146.,X))*(.55+.45*Side)*(1.-High));
    // Короткая неподвижная форточка и более прямой наклон стойки.
    // Верх задней двери уходит назад вместе с концом водостока.
    P.X-=High*(5.3*Step(39.,79.,-X)-1.9*Step(103.,139.,-X))*(1.-Step(140.,165.,-X));
    const double Local=X>0. ? 130.5 : -118.5;
    const double Radius=std::hypot(X-Local,Z-28.08);
    // У крыла остаётся узкий вертикальный участок под петли. За ним
    // внутренний и внешний кант арки идут по одной окружности.
    const double Arch=Step(46.,63.,A)*(1.-Step(36.,51.,Radius))*
        (X>0. ? Step(93.62,94.89,X) : Step(81.45,83.,-X));
    P.X=std::lerp(P.X,X+(X>0. ? -1.5 : 1.5),Arch);
    P.X-=Front*(1.-Arch)*(3.05+5.8*(1.-Step(34.,49.,A))*(1.-Step(34.,44.,Z)));
    P.X-=Back*(1.-Arch)*(2.85+7.25*Step(32.,74.,A)*Step(41.,67.,Z)*(1.-Step(88.,108.,Z)));
    P.Z-=Back*6.35*Step(37.,68.,Z)*(1.-Step(86.,106.,Z));
    // Вырез заднего колеса ниже переднего. Свободная кромка арки и
    // локер опускаются вместе, а проём двери и молдинг остаются на месте.
    if (X< -65. && X> -169. && Z>28.08 && Z<80.)
    {
        const double T=Z-28.08,R=std::hypot(P.X+117.,T);
        P.Z-=2.14*Step(51.,68.,A)*Step(0.,15.,T)*Step(27.,34.,R)*
             (1.-Step(37.6,46.,R))*T/37.4;
    }
    P.Z-=1.50*Step(97.,143.5,Z);
    P.Z+=1.72*Step(19.,64.,-X)*(1.-Step(94.,139.,-X))*Step(100.,129.,Z)*
         (1.-Step(136.,143.5,Z));
    // Узкая грань штамповки проходит ниже ручек через обе двери.
    const double Belt=75.50-.0165*P.X-2.94*Step(128.,170.,-P.X)+1.2*Step(83.,152.,P.X);
    const double Ridge=Step(69.,77.,A)*Step(-186.,-161.,P.X)*(1.-Step(152.,177.,P.X));
    P.Z+=(73.45-.004*P.X-Belt)*Ridge*Step(66.,Belt,Z)*(1.-Step(Belt,89.,Z));
    P.Y=Y*(1.-.051*Step(43.,68.,A))+std::copysign((98.5-101.4*.949)*Step(85.,101.4,A),Y);
    if (P.X< -74. && P.X> -190. && A>73.)
    {
        // Сохраняем кант над задним колесом круглым, даже там, где шов
        // двери заворачивает к арке. У плеча крыла убираем двойной блик.
        const double R=std::hypot(P.X+117.,P.Z-28.08);
        const double Shoulder=Step(74.,79.,std::abs(P.Y))*Step(33.,36.,R)*
            (1.-Step(42.,48.,R))*Step(31.,49.,P.Z)*(1.-Step(69.,74.,P.Z));
        const double Outer=80.22-2.05*Step(107.,163.,-P.X)+1.89*(1.-Step(36.4,43.7,R));
        P.Y=std::lerp(P.Y,std::copysign(Outer,Y),.80*Shoulder);
        const double Flute=Step(68.,74.,P.Z)*(1.-Step(76.,86.,P.Z))*Step(69.,76.,std::abs(P.Y));
        P.Z+=Flute*(.40*Step(115.,132.,-P.X)*(1.-Step(132.,145.,-P.X))-
            .67*Step(140.,154.,-P.X)*(1.-Step(154.,167.,-P.X))+
            1.69*Step(165.,184.,-P.X)*(1.-Step(184.,190.,-P.X)));
    }
    P.X=TorpBody::ApertureX(X,A,Z,P.X,true);
    return P;
}
}
