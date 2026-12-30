// №25. Один набор команд для холста UE и контрольной раскадровки.
// Координаты в единицах HUD, цвета sRGB. Картинка эфира спроецирована
// на плоскость ЖК только на двух соосных планах.
#pragma once
#include "PosadkaBulletinStage.h"

namespace PosadkaBulletin
{
template<class Rect,class Text,class Photo>
void Display(const Take& N,float W,float H,Rect Bar,Text Print,Photo Image)
{
    if (!N.Active()) return;
    constexpr unsigned Paper=0xf2f6fa,Gold=0xffc976,Ice=0x70ede4,Dim=0xbad0e1,
        Ink=0x091320,Slate=0x233449,Live=0xb62e3d;
    const float X=W*.5f,Y=H*.5f;
    if (OnAir(N))
    {
        const auto Cam=Camera(N);
        const float B=std::min(W,H*2.39f)*float(52./((Screen.X-Cam.Eye.X)*std::tan(Cam.Fov*.008726646259972)));
        const float L=X-.5f*B,T=Y-.28125f*B;
        const auto Row=[&](const char* S,float U,float V,float Size,float Span,unsigned Color)
        { Print(S,L+B*U,T+B*V,B*Size,B*Span,Color); };
        Bar(L,T,B,B*.5625f,Ink);
        Bar(L,T,B*.23f,B*.082f,Live);
        Bar(L+.23f*B,T,B*.77f,B*.082f,Slate);
        Row("35   ЭФИР",.115f,.041f,.042f,.20f,Paper);
        Row("ХАРОВСК    /    СРОЧНЫЙ ВЫПУСК",.61f,.041f,.034f,.71f,Paper);
        if (N.Now==Phase::Lead)
        {
            Row("КАПИТАН ВИТЯ",.5f,.156f,.041f,.90f,Gold);
            Row("«Первыми стреляли",.5f,.269f,.079f,.92f,Paper);
            Row("из Читырки»",.5f,.364f,.079f,.92f,Paper);
            Bar(L,T+B*.466f,B,B*.0965f,Live);
            Row("Бойня у турцентра. Обвиняют двоих",.5f,.512f,.045f,.95f,Paper);
        }
        else
        {
            for (int I=0;I<2;++I)
            {
                const float U=I ? .731f:.269f;
                Bar(L+B*(U-.179f),T+B*.095f,B*.358f,B*.358f,Slate);
                Image(I,L+B*(U-.175f),T+B*.099f,B*.35f);
                Row(I ? "УТЮГ":"ЦАРЁВ",U,.507f,.061f,.41f,Paper);
            }
        }
        return;
    }
    const auto Row=[&](const char* S,float V,unsigned Color=0xf2f6fa,float Size=31.f)
    { Print(S,X,V,Size,1088.f,Color); };
    const auto Panel=[&](float High)
    {
        Bar(X-576,H-High-20,1152,High,Ink);
        Bar(X-576,H-High-20,6,High,Ice);
    };
    if (*Line(N))
    {
        Panel(70);
        Row(Line(N),H-55,Paper,37);
    }
    else if (N.Now==Phase::Desk)
    {
        Panel(202);
        Row(N.Matched ? "E   Ещё раз сверить время":N.Mark ? "E   Вернуться к записям":
            N.Bus ? (N.Replays ? "E   Пропустил машину. Ещё раз":"E   Отметить машину на повторе"):
            "E   Повторить эфир. Записи автобуса нет",H-191,Gold);
        Row("1   Сохранить для Ильи        2   Ответить по радио",H-144);
        Row(N.CanMix() ? "3   Свести анонимно с показаниями пассажира":
            !N.Witness ? "Нет согласия пассажира на публикацию":
            !N.Bus ? "Одних показаний пассажира мало":"Для сведения совмести два гудка",H-98,N.CanMix() ? Ice:Dim);
        Row("R   С начала            Backspace   Выйти без записи",H-51,Dim,25);
    }
    else if (N.Now==Phase::Replay || N.Now==Phase::Align)
    {
        const bool Sync=N.Now==Phase::Align;
        const float Start=X-408;
        const auto At=[&](double Sec){return Start+390.f*float(Sec);};
        Panel(Sync ? 260:160);
        const auto Track=[&](float V,double Shift,unsigned Color)
        {
            Bar(Start,V-12,936,24,Slate);
            for (double Sec:{Take::Horn,Take::Other})
                Bar(At(Sec+Shift)-6,V-18,12,36,Color);
        };
        if (!Sync)
        {
            Row(N.Mark ? "Метка принята":N.InWindow() ? "E   Сейчас! В кадре Читырка":"E   Отметь въезд Читырки в кадр",H-146,Gold,34);
            Track(H-95,0,Ice);
            Print("Эфир",X-493,H-95,26,125,Paper);
            Bar(At(Take::Arrival-.21),H-107,390.f*.45f,24,N.Mark ? Ice:Gold);
            Row("Широкий участок — машина. Две риски — гудки.",H-50,Dim,26);
        }
        else
        {
            Row("Совмести пары гудков на двух записях",H-244,Paper,34);
            Track(H-188,0,Ice);
            Track(H-133,N.Offset*Take::Sample,Gold);
            Print("Эфир",X-493,H-188,26,125,Ice);
            Print("Автобус",X-493,H-133,26,125,Gold);
            Row("A / D   Сдвиг на 80 мс          H   Послушать",H-85,Paper);
            Row("E   Сверить время",H-45,N.Offset ? Dim:Ice);
        }
        const float V=At(std::min(2.4,N.T));
        Bar(V-2,Sync ? H-210:H-117,4,Sync ? 99:44,Paper);
    }
    else if (N.Now==Phase::Proof)
    {
        Panel(118);
        Row("0,56 с   Выстрел                     0,96 с   Читырка",H-98,Paper,30);
        const float Start=X-405;
        Bar(Start,H-78,810,7,Slate);
        for (double Sec:{Take::Shot,Take::Arrival})
            Bar(Start+float(Sec)*540.f-4,H-83,8,17,N.T<Sec ? Dim:Gold);
        Bar(Start+float(std::min(1.5,N.T))*540.f-2,H-85,4,21,Paper);
        Row("Стреляли за 0,40 с до въезда машины в кадр",H-43,Ice,29);
    }
    else if (N.Now==Phase::Review)
    {
        Panel(124);
        Row(N.Choice==3 ? "Монтаж без имени пассажира":N.Choice==1 ? "Копия для Ильи":"Звонок на радио",H-109,Ice,35);
        Row("E   Подтвердить     R   Повторить     Backspace   Отмена",H-56);
    }
    else
    {
        Panel(86);
        Row("Гудки расходятся. Попробуй ещё раз.",H-63,Gold,34);
    }
}
}
