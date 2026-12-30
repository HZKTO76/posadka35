// Одна и та же партия для экспорта поз, камеры, звука и подписей.
// Отсчёт на общей сетке 120 Гц. Все фронты попадают также на 30 и 60 Гц.
#pragma once
#include <cstdlib>
#include "../Source/Posadka35/PosadkaBulletin.h"
namespace BulletinReview
{
inline PosadkaBulletin::Take Start()
{
    PosadkaChapters::Reading Book;
    while (Book.Page<25)
        if (!Book.Record((Book.Page==4 || Book.Page==5) ? 3:1,true)) std::abort();
    PosadkaBulletin::Take N;
    N.Begin(Book);
    return N;
}
inline PosadkaBulletin::Command Keys(int At)
{
    return {At==2568 ? 3:0,At==1692 || At==1740 || At==1788 ? -1:0,
        At==1104 || At==1216 || At==2084,false};
}
inline PosadkaBulletin::Take AtTick(int End)
{
    auto N=Start();
    for (int I=0;I<End;++I) N.Advance(1./120.,Keys(I));
    return N;
}
}
