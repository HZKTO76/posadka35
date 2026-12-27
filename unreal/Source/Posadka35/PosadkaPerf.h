// Каталог мастерской «Сарая». Порядок соответствует PERF и HAND из js/tune.js.
// Позиции заняты и в сохранении версии 3. Проверка — tools/test/unreal-performance.mjs.
#pragma once

#include <array>
#include <algorithm>
#include <cmath>

namespace PosadkaPerf
{
struct Part
{
    const char* Id;
    const char* Title;
    double Gain;
};
struct Control
{
    const char* Id;
    const char* Title;
    const char* Left;
    const char* Right;
    int Requires;
    double Mix;
};
inline constexpr Part Parts[]={
    {"air","Воздушный фильтр",.05},
    {"cool","Интеркулер и охлаждение",.06},
    {"intake","Впускной коллектор",.06},
    {"fuel","Топливная система",.07},
    {"boost","Наддув",.24},
    {"ecu","Электрика и ЭБУ",.10},
    {"block","Блок цилиндров",.06},
    {"cam","Распредвал",.08},
    {"head","Головка блока",.07},
    {"header","Выпускной коллектор",.05},
    {"exh","Выхлопная система",.06},
    {"clutch","Сцепление",0},
    {"nitro","Закись азота",0},
    {"susp","Подвеска",0},
    {"diff","Дифференциал",0},
    {"tyres","Шины",0},
    {"brakes","Тормоза",0},
    {"hbrake","Ручник",0},
    {"sway","Стабилизаторы",0}
};
inline constexpr Control Sliders[]={
    {"master","Дрифт или грип","Дрифт","Грип",-1,0},
    {"pf","Давление спереди","Низкое","Высокое",15,.5},
    {"pr","Давление сзади","Низкое","Высокое",15,-.8},
    {"resp","Отклик руля","Плавный","Резкий",-1,-.7},
    {"range","Угол руля","Узкий","Широкий",-1,-.8},
    {"bds","Срыв торможением","Мешать","Помогать",-1,-.9},
    {"stab","Стабилизация заноса","Слабая","Сильная",-1,-.2},
    {"launch","Лаунч-контроль","Выключен","Включён",-1,.8},
    {"diff","Дифференциал","Открыт","Заблокирован",14,-.7},
    {"df","Прижим","Меньше","Больше",-1,.8},
    {"brk","Сила тормозов","Мягкие","Сильные",16,-.3},
    {"bias","Баланс тормозов","Назад","Вперёд",16,.5},
    {"trac","Держак шин","Скользкие","Цепкие",15,.9},
    {"hb","Сила ручника","Слабый","Сильный",17,-.5},
    {"spring","Жёсткость пружин","Мягкие","Жёсткие",13,.5},
    {"sway","Стабилизаторы","Мягкие","Жёсткие",18,.4},
    {"nos","Закись","Дольше","Мощнее",12,0}
};
inline const char* Name(int I) { return Parts[I].Title; }
inline const char* Tuning(int I) { return Sliders[I].Title; }
inline const char* Low(int I) { return Sliders[I].Left; }
inline const char* High(int I) { return Sliders[I].Right; }
inline int Need(int I) { return Sliders[I].Requires; }

inline const char* Stage(int I,int L)
{
    constexpr const char* Rows[][4]={
        {"Сток","Спорт","Про","Элита"},
        {"Без наддува","Компрессор","Турбина","Две турбины"},
        {"Нет","Один баллон","Два баллона","Мокрая система"},
        {"Дворовая резина","Спортивная","Полуслик","Слик"},
        {"Штатный трос","Подтянутый","Гидроручник","Вертикальный гидроручник"}
    };
    return Rows[I==4 ? 1 : I==12 ? 2 : I==15 ? 3 : I==17 ? 4 : 0][L];
}

struct Build
{
    std::array<int,19> Level{};
    std::array<int,17> Tune{};

    bool operator==(const Build&) const = default;
    bool Valid() const
    {
        for (int L : Level) if (L<0 || L>3) return false;
        for (int V : Tune) if (V< -10 || V>10) return false;
        return true;
    }
    bool Unlocked(int I) const { return Need(I)<0 || Level[Need(I)]>0; }
    double H(int I) const { return Unlocked(I) ? .1*Tune[I] : 0.; }
    double Power() const
    {
        constexpr double Scale[]={0.,.30,.62,1.};
        double Value=1.;
        for (int I=0; I<11; ++I) Value+=Parts[I].Gain*Scale[Level[I]];
        return Value;
    }
    void Adjust(int I,int Value)
    {
        if (!Unlocked(I)) return;
        Tune[I]=std::clamp(Value,-10,10);
        if (!I)
            for (int J=1; J<int(Tune.size()); ++J)
                if (Sliders[J].Mix) Tune[J]=int(std::lround(Sliders[J].Mix*Tune[0]));
    }
};

struct Stats
{
    double Horsepower=0, Sprint=0, Braking=0, Top=0;
};
}
