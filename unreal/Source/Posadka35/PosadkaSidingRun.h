// №46. Сначала слушаем копию Утюга в наушнике, затем Царёв решает,
// что услышит Дюша у открытого окна. Исходный дубль с карты отдельно.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaSidingRoad.h"
#include <algorithm>
#include <cmath>

namespace PosadkaSiding
{
using PosadkaChapters::Reading;
namespace Foley {enum class Event;}
using Foley::Event;
enum class Phase {Idle,Call,Hold,Choose,Preview,Play,Answer,Review};
inline double Distance(double X,double Y){return std::hypot(Road::Stop.X-X,Road::Stop.Y-Y);}
struct Order
{
    bool Here=false;
    int Pick=0;
    bool Active() const {return Here;}
    bool Valid(const Reading& B) const
    {
        return Here && B.Page==46 && Pick>=0 && Pick<=B.OptionsNow().Count();
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("J46/")+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("J46/"))
        {
            Reading R;
            if (S.size()<7 || S[5]!='/' || !R.Decode(S.substr(6))) return false;
            Next={true,S[4]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};
struct Take : Order
{
    Phase Now=Phase::Idle;
    double T=0.;
    bool Edited=false,Fight=false,Trusted=false,Shared=false;
    bool Original=false,Compare=false,Withhold=false;
    // Сразу сохраняем запрет на ответ, даже если игрок выйдет на полуслове Вайпера.
    Order Progress() const {return Withhold ? Order{true,2}:static_cast<const Order&>(*this);}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.8;}
    bool Tape() const {return Now==Phase::Preview || Now==Phase::Play;}
    bool Muted() const {return Now==Phase::Preview ? Edited && !Original:Pick==3;}
    bool CanStop() const {return Now==Phase::Play && !Withhold && T+1.e-6<2.;}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=46) return;
        Edited=B.ShortCut;Fight=B.Choice[44]==2;Trusted=B.First(45);Shared=B.Extra(45);
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(!Here ? Phase::Call:!Pick ? Phase::Choose:Pick==2 ? Phase::Answer:Phase::Play);
    }
    int Part() const {return std::min(2,int((T+1.e-6)*.5));}
    const char* Who() const
    {
        const int I=Part();
        if (Tape()) return !I ? "ВАЙПЕР":Muted() ? "ПАУЗА":"ДЮША";
        if (Now==Phase::Call) return !I ? "УТЮГ":I==1 ? "ДЮША":"ЦАРЁВ";
        if (Now==Phase::Hold) return I ? "УТЮГ":"ДЮША";
        if (Now==Phase::Answer) return I==1 ? (Pick==3 ? "УТЮГ":"ЦАРЁВ"):"ДЮША";
        return "ЦАРЁВ";
    }
    const char* Line() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Call:return !I ? (Trusted ? "Ключ убрал? Вон Дюша идёт.":Shared ?
            "Дежурный звонил. Дюша идёт.":"Бардачок прикрой. Идёт."):
            I==1 ? (Fight ? "Вайпер с фингалом. Вы чего?":"Ну как там Мама, открылась?"):"Сядь ближе. Тут такое дело…";
        case Phase::Hold:return I ? (Edited ? "У меня копия, у тебя целиком.":"В наушнике всё слышно."):"Погоди, пропущу товарняк.";
        case Phase::Choose:return "Что дать Дюше послушать?";
        case Phase::Play:case Phase::Preview:return !I ? "С неё за охрану. Потом ворота открою.":
            Muted() ? "Ответ вырезан из копии.":"Вайпер, я за свой бокс уже отдал.";
        case Phase::Answer:
            if (Pick==1) return !I ? "Сотри мой голос, Царёв.":I==1 ? "Вот карта. Стирай сам.":"Антон ждёт вас у лесосклада.";
            if (Pick==2) return !I ? "Ладно. Есть у вас звукач?":I==1 ? "БПАН своих подтянет.":"Везите звук Антону на лесосклад.";
            return !I ? "«Я за свой бокс уже отдал».":I==1 ? "Сам вспомнил?":"Звукач всё слышал. Лови номер.";
        case Phase::Review:return Pick==1 ? "Карта у Дюши. Едем к Антону.":Pick==2 ?
            "Дюша ждёт звукача БПАН.":"Есть номер свидетеля. Дальше к Антону.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Choose)
        {
            if (Key>=1 && Key<=2+Edited) {Pick=Key;Cut(Key==2 ? Phase::Answer:Phase::Play);return;}
            if (!Key && E) {Cut(Phase::Preview);return;}
        }
        if (Now==Phase::Preview && Edited && Key==1) Compare=!Compare;
        if (CanStop() && Key==2) Withhold=true;
        if (Now==Phase::Review && Key==1) {Pick=0;Cut(Phase::Choose);return;}
        T+=std::min(.1,Dt);
        const double At=T+1.e-6;
        if (Now==Phase::Call && At>=6.) Cut(Phase::Hold);
        else if (Now==Phase::Preview && Compare && At>=4.)
        {
            Compare=false;Original=!Original;Cut(Phase::Preview);
        }
        else if ((Now==Phase::Hold || Now==Phase::Preview) && At>=4.)
        {
            Here=true;Original=false;Cut(Phase::Choose);
        }
        else if (Withhold && At>=2.) {Pick=2;Withhold=false;Cut(Phase::Answer);}
        else if (Now==Phase::Play && At>=4.) Cut(Phase::Answer);
        else if (Now==Phase::Answer && At>=6.) Cut(Phase::Review);
    }
};
}
