// Касса мастерской. Пока Active(), ввод принадлежит только окну, даже когда Pick() вернул None.
#pragma once

#include <initializer_list>
#include <string>

namespace PosadkaShop
{
enum class Choice { None, Yes, No };

struct Checkout
{
    bool Yes = false;

    bool Active() const { return State!=Phase::Closed; }
    bool Installing() const { return State==Phase::Fitting; }

    // Стоимость к оплате уже учитывает скидку. Все суммы в рублях.
    void Show(const std::string& Title, int Cash, int Cost, int Discount)
    {
        if (Installing()) return;
        Part=Title;
        Balance=Cash;
        Due=Cost;
        Saved=Discount;
        State=Phase::Offer;
        Yes=Enough();
    }

    void Cancel()
    {
        State=Phase::Closed;
        Yes=false;
        Elapsed=0;
    }

    void Install(const std::string& Title)
    {
        // Купленное ранее можно поставить сразу, без подтверждения цены.
        if (Installing() || (Active() && !Enough())) return;
        Part=Title;
        State=Phase::Fitting;
        Yes=false;
        Elapsed=0;
    }

    void Tick(double Dt)
    {
        if (!Installing() || !(Dt>0)) return;
        Elapsed+=Dt;
        if (Elapsed>=Duration-1.e-7) Cancel();
    }

    void Move()
    {
        if (State==Phase::Offer) Yes=Enough() && !Yes;
    }

    static std::string Rub(long long Value)
    {
        std::string S=std::to_string(Value);
        for (int I=int(S.size())-3; I>(Value<0 ? 1 : 0); I-=3) S.insert(I,1,' ');
        return S+" ₽";
    }

    Choice Pick(float W,float H,float X,float Y) const
    {
        if (State!=Phase::Offer || X<0 || Y<0 || X>=W || Y>=H) return Choice::None;
        for (Choice C : {Choice::Yes,Choice::No})
        {
            if (C==Choice::Yes && !Enough()) continue;
            const float V=ButtonTop(H,C);
            if (X>=ButtonX && X<ButtonX+ButtonW && Y>=V && Y<V+ButtonH) return C;
        }
        return Choice::None;
    }

    template<class PaintBox, class PaintText>
    void Draw(float W,float H,float X,float Y,PaintBox Box,PaintText Text) const
    {
        if (!Active()) return;
        constexpr unsigned White=0xf6f8fc, Ink=0x0c1621, Slate=0x253247, Soft=0xb8cbdb,
            Sky=0x21ccff, Gold=0xffdb55, Rule=0x657387, Coral=0xff9287;
        // Та же левая колонка, что у карточки детали. Машина остаётся на свету.
        const float T=Top(H), Mid=Left+Span*.5f;
        if (Installing())
        {
            const float V=T+224, Progress=float(Elapsed/Duration);
            Box(Left,V,Span,82,Ink,.95f);
            Text("УСТАНОВКА…",Mid,V+22,16,Sky,Span-36,true);
            Text(Part,Mid,V+51,22,White,Span-36,true);
            Box(Left,V+78,Span,4,Rule,.65f);
            if (Progress>0) Box(Left,V+78,Span*Progress,4,Sky,1);
            return;
        }

        Box(Left,T,Span,530,Slate,.92f);
        Box(Left,T,Span,30,Ink,.96f);
        Box(Left,T,4,30,Sky,1);
        Text("БОКС 35",Left+16,T+15,14,White,88,false);
        Text("ПОСАДКА 35",Mid,T+15,14,Soft,116,true);
        Text("ЗАКАЗ",Left+Span-43,T+15,14,Sky,66,true);
        Box(Left,T+30,Span,44,White,1);
        Text(Part,Mid,T+52,21,Ink,Span-28,true);
        Text(Enough() ? "Купить и установить?" : "Недостаточно средств",
             Mid,T+114,25,Enough() ? White : Coral,Span-28,true);

        const Choice Hover=Pick(W,H,X,Y);
        for (Choice C : {Choice::Yes,Choice::No})
        {
            const bool Positive=C==Choice::Yes;
            const bool Enabled=!Positive || Enough();
            const bool Selected=Positive==Yes && Enabled;
            const float V=ButtonTop(H,C);
            // Неподвижный указатель не скрывает выбор, сделанный стрелками.
            Box(ButtonX,V,ButtonW,ButtonH,Selected ? Sky : Ink,Enabled ? 1.f : .4f);
            if (C==Hover) Box(ButtonX,V,3,ButtonH,White,1);
            Text(Positive ? "ДА" : (Enough() ? "НЕТ" : "К ДЕТАЛЯМ"),Mid,V+ButtonH*.5f,19,
                 !Enabled ? Rule : (Selected ? Ink : White),ButtonW-20,true);
        }

        const auto Row=[&](const char* Name,float V,long long Amount,unsigned Tint,float Size=18.f)
        {
            Text(Name,Left+20,T+V,Size,Size>18 ? White : Soft,128,false);
            Text(Rub(Amount),Left+236,T+V,Size,Tint,164,true);
        };
        Box(Left+18,T+260,Span-36,1,Rule,.82f);
        Row("На счету",Saved>0 ? 288 : 308,Balance,White);
        if (Saved>0)
        {
            Row("Стоимость",324,Due+Saved,White);
            Row("Скидка",360,-Saved,Sky);
        }
        Row("К оплате",Saved>0 ? 402 : 383,Due,Gold,20);
        Box(Left+18,T+436,Span-36,68,Ink,.82f);
        Box(Left+18,T+436,4,68,Enough() ? Sky : Coral,1);
        Text(Enough() ? "Останется" : "Не хватает",Left+34,T+470,20,White,120,false);
        Text(Rub(Enough() ? Balance-Due : Due-Balance),Left+231,T+470,23,Enough() ? Gold : Coral,152,true);
        Box(Left,T+534,Span,56,Ink,.9f);
        Text(Enough() ? "Вверх / вниз    Выбор       Enter    Принять" : "Enter    Вернуться к деталям",
             Mid,T+550,15,White,Span-20,true);
        Text("Backspace    Назад",Mid,T+573,15,Soft,Span-20,true);
    }

private:
    enum class Phase { Closed, Offer, Fitting };
    Phase State=Phase::Closed;
    std::string Part;
    long long Balance=0, Due=0, Saved=0;
    double Elapsed=0;
    static constexpr double Duration=.48;
    static constexpr float Left=84, Span=340, ButtonW=214, ButtonH=44, ButtonX=Left+(Span-ButtonW)*.5f;
    static float Top(float H) { return (H-720)*.5f+76; }
    static float ButtonTop(float H,Choice C) { return Top(H)+(C==Choice::Yes ? 150 : 202); }
    bool Enough() const { return Due>=0 && Balance>=Due; }
};
}
