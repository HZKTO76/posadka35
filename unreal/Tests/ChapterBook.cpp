// Generate the readable mission index from the same UTF-8 cards and choice
// labels as the HUD. Follow one route that unlocks all conditional prompts.
#include "PosadkaChapters.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace PosadkaChapters;
    constexpr const char* Titles[]={"Пролог","Глава 1. Два коротких","Глава 2. Ночь в «Старлете»",
        "Глава 3. Сколько стоит голос","Глава 4. Харовск, на бис","Глава 5. Одно свободное место","Финал"};
    std::cout << R"(# На двоих · Харовск

Царёв вернулся со службы без денег. Его лучший друг Утюг оставил Читырку у кофейни и передал ему одну просьбу. Когда они наконец снова садятся в одну машину, за ними уже тянется чужой долг.

[Как играть и что меняют решения](../Chapters.md)

**Спойлеры.** Сценарий интерактивной читки. Ниже показан маршрут, на котором открыты дополнительные действия. В другой партии состав ответов и некоторые реплики изменятся. «Оба» означает, что за рулём может быть любой напарник. Описания будущих сцен включают ещё не поставленные действия.
)";
    Reading R;
    int Previous=-1,ChoicesCount=0,Thirds=0;
    while (R.Page<=FinaleIndex)
    {
        const int N=R.Page;
        const auto& C=Cards[N];
        if (Previous!=C.Chapter) std::cout << "\n## " << Titles[C.Chapter] << "\n";
        Previous=C.Chapter;
        std::cout << "\n### ";
        if (C.Chapter>0 && C.Chapter<6) std::cout << N << ". ";
        std::cout << C.Name << "\n\n**" << (C.Role=='B' ? "Оба":C.Role=='T' ? "Царёв":"Утюг")
                  << "** · " << C.Location << "\n\n" << C.Action << " " << C.Beat << "\n";
        const auto O=R.OptionsNow();
        if (O.Count()>1)
        {
            if (N>0 && N<FinaleIndex) ++ChoicesCount;
            if (O.Count()==3) ++Thirds;
            std::cout << (R.BeatTest() ? "\n**По сигналу E** · ":"\n**Решение** · ") << O.A << " / " << O.B;
            if (O.C) std::cout << " / " << O.C;
            if (N==15) std::cout << " (остановись за автобусом)";
            else if (O.Spot) std::cout << " (до 45 м от точки «" << (N==0 ? "Кубена":O.Spot) << "»)";
            std::cout << "\n";
        }
        int Pick=O.Count()==3 ? 3:1;
        if (N==18 || N==23 || N==32 || N==40 || N==50 || N==53 || N==71) Pick=2;
        if (!R.Record(Pick,true)) return 1;
        if (N==86) R.RoofSignal=true; // В порыв ветра прижали люк и услышали команду.
        if (N==85) R.GraceTape=true; // На магнитофоне совпали метка и стрелка.
        if (N==39) R.ScaleMark=true; // Успешно сняли оттиск на весах.
    }
    assert(ChoicesCount==83 && Thirds==39);
    std::cout << "\n### " << Cards[R.Page].Name << "\n\n" << Cards[R.Page].Action << " "
              << Cards[R.Page].Beat << "\n";
    for (int Path=0;Path<3;++Path)
    {
        std::cout << "\n**" << (Path==0 ? "Сделка у башни":Path==1 ? "Оцепление на мосту":"Дуэт распался") << "**\n";
        for (auto D:Choices(Path==1 ? Vitya::Shoot:Vitya::Deal,Path==2 ? Trust::Split:Trust::Partners))
            std::cout << "\n- " << Prompt(D);
        std::cout << "\n";
    }
    std::cout << "\n## Эпилоги\n\n";
    for (int I=1;I<=10;++I)
    {
        const auto Id=static_cast<Ending>(I);
        const bool Adapted=Provisional(Id);
        std::cout << I << ". **" << Title(Id) << "**" << (Adapted ? " (предварительный вариант) — ":" — ")
                  << Epilogue({Id,false,Adapted}) << "\n";
    }
    std::cout << "\nВ исходах 4 и 5 при остатке от двух миллионов долларов общак пойдёт на Читырку. Канонический финал не установлен.\n";
    return std::cout.flush() ? 0:1;
}
