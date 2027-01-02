// Визуальный отклик ладоней. Один шаг после каждого шага физики (120 Гц).
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaTransfer
{
struct Shift
{
    float Arc=.352f,Slide=0;
    bool operator==(const Shift&) const=default;
    Shift()=default;
    Shift(bool Right,float Column,bool Utug)
    {
        const bool Pull=Right==(Column>0);
        const float A=std::abs(Column),Offset=Utug ? .025f:0.f;
        const auto Stroke=[&](float From,float To)
        {
            const float T=std::clamp((A-Offset-From)/(To-From),0.f,1.f);
            return T*T*(3.f-2.f*T);
        };
        // Три подачи обода ладонями по очереди, без перекрещивания рук.
        const float First=Stroke(.16f,.70f);
        const float Next=Stroke(.70f,1.54f);
        const float Last=Stroke(1.54f,2.27f);
        Arc+=Pull ? 1.05f*First+.96f*Last-A:A-1.68f*Next;
        const auto Open=[](float T){return 4.f*T*(1.f-T);};
        Slide=Pull ? Open(First)+Open(Last):Open(Next);
    }
};

struct Frame
{
    Shift Hands[2];
    bool operator==(const Frame&) const=default;
    Frame()=default;
    Frame(float Column,bool Utug):Hands{{false,Column,Utug},{true,Column,Utug}} {}

    // Водитель принимает руль при неподвижной машине. Угол остаётся
    // прежним, но пальцы обеих рук уже замкнуты на ободе.
    static Frame AtRest(float Column,bool Utug)
    {
        Frame Result(Column,Utug);
        for (auto& Hand:Result.Hands) Hand.Slide=0.f;
        return Result;
    }
};

struct Feed
{
    Frame Current;
    float Last=0;
    bool Partner=false,Single=false,Returning=false;
    float LastBrake=0;

    // Match the grip of the seated driver even before the first physics step.
    void TakeWheel(double Steer,bool Utug)
    {
        *this={};
        Last=float(3.2*Steer);
        Partner=Utug;
        Current=Frame::AtRest(Last,Utug);
    }

    void SelectDriver(bool Utug)
    {
        if (Utug==Partner) return;
        Current=Frame::AtRest(Last,Utug);
        Partner=Utug;
        Single=Returning=false;
        LastBrake=0.f;
    }

    void Step(float Column,bool Utug,float Brake=0.f)
    {
        SelectDriver(Utug);
        const Frame Target(Column,Utug);
        LastBrake=Brake;
        // Правая уже раскрывает пальцы. При возврате ждём, пока она
        // снова сомкнётся на ободе. Гистерезис гасит короткие повторы.
        const bool WasSingle=Single;
        Single=Brake>=(WasSingle ? .045f:.105f);
        if (Single) Returning=false;
        else if (WasSingle) Returning=std::abs(Target.Hands[0].Arc-Current.Hands[0].Arc)>.005f;
        const Frame Previous(Last,Utug);
        for (int I=0;I<2;++I)
        {
            auto& H=Current.Hands[I];
            if (!I && Single)
            {
                // Остаёмся в текущей точке обода до предела досягаемости.
                // После проскальзывания берём новую точку без накопления
                // ошибки. При смене направления сразу ведём обод назад.
                const float Travel=Column-Last;
                const float Room=Travel>0.f ? 1.14f-H.Arc:H.Arc+.20f;
                const float Available=std::clamp(Room,0.f,.085f);
                const float Move=std::clamp(Travel,-Available,Available);
                H.Arc+=Move;
                const float Slip=std::min(1.f,20.f*std::abs(Travel-Move));
                H.Slide+=std::clamp(Slip-H.Slide,-.11f,.12f);
                continue;
            }
            const auto& T=Target.Hands[I];
            // Ограничиваем путь кисти по ободу, не трогая саму колонку.
            // При резкой смене курса прерываем взмах у ближайшей точки хвата.
            const float Delta=T.Arc-H.Arc;
            // На ровном ходе сохраняем угол относительно спицы. Сглаживаем
            // только накопленное отставание после ограничения скорости.
            const float Path=T.Arc-Previous.Hands[I].Arc;
            const float Follow=std::clamp(Path*.4f+Delta*.6f,std::min(0.f,Delta),std::max(0.f,Delta));
            if (!I && Returning)
            {
                // Правая уже приняла вес руля. Сначала ослабляем левый
                // хват, затем возвращаем ладонь даже на неподвижном ободе.
                H.Slide=std::min(1.f,H.Slide+.12f);
                const float Limit=.055f*std::min(1.f,H.Slide*1.6f);
                H.Arc+=std::clamp(Follow,-Limit,Limit);
                if (std::abs(T.Arc-H.Arc)<.001f)
                {
                    H.Arc=T.Arc;
                    Returning=false;
                }
                continue;
            }
            H.Arc=std::abs(Delta)<.0002f ? T.Arc:H.Arc+std::clamp(Follow,-.085f,.085f);
            // На неподвижном руле пальцы снова замыкаются.
            const float Moving=std::min(1.f,90.f*std::abs(Column-Last)+15.f*std::abs(Delta));
            const float Change=T.Slide*Moving-H.Slide;
            H.Slide=std::abs(Change)<.001f ? T.Slide*Moving:H.Slide+std::clamp(Change*.30f,-.085f,.12f);
        }
        Last=Column;
    }

    // В катсцене рука идёт к рычагу по часам кадра. Распределяем
    // её ход по фактически исполненным подшагам машины.
    void Batch(const float* Columns,int Steps,bool Utug,float Brake)
    {
        // Tab возможен до первого подшага и между двумя тиками физики.
        SelectDriver(Utug);
        const float Start=LastBrake;
        for (int I=0;I<Steps;++I)
            Step(Columns[I],Utug,I+1==Steps ? Brake:Start+(Brake-Start)*float(I+1)/Steps);
    }
};
}
