// №13–14. Время только от игрового тика. Журнал меняется после подтверждения.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaRow
{
struct Take
{
    int Pick=1;
    bool Refusal=false,Hit=false,Friend=false;
    double T=0.;
    const char* Opening() const {return "У Читырки два ключа. Оба стёрты до металла.";}
    const char* Bridge() const {return "Если свет погаснет в зале…";}
    bool Answers() const {return Pick==1 && (Refusal || Hit);}
    const char* Reply() const
    {
        if (Refusal) return "Я просил не выкладывать. Допой сам.";
        if (!Hit) return "Погодите. Я без колонки. Слышно там, у входа?";
        if (Pick==3) return "Слышно вплоть до переезда!";
        if (Pick==2) return "Мне и фар у дома хватит.";
        return "Я по стуку друга узнаю.";
    }
    bool Window() const {return !Hit && !Refusal && T>=5.9-1.e-6 && T<7.1-1.e-6;}
    int Result() const {return Hit || Refusal ? Pick:2;}
    bool Advance(double Dt,bool Press)
    {
        if (!(Dt>0.) || !std::isfinite(Dt) || T>=12.) return false;
        const bool Ready=Window();
        const double Old=T;
        T+=std::min(Dt,.10);
        if (Press && (Ready || Window())) Hit=true;
        if (T>=12.-1.e-6) T=12.;
        return Hit && Old<7.1-1.e-6 && T>=7.1-1.e-6;
    }
};

enum class Part { Street, Menu, Stage, Phone, Review };
struct Visit
{
    Part Now=Part::Street;
    Take Scene;
    bool NoStage=false;
    bool Open() const {return Now!=Part::Street;}
    bool Live() const {return Now==Part::Stage;}
    void Start(bool Phone,int Pick,bool Published,bool Friend)
    {
        Now=Phone ? Part::Phone:Part::Stage;
        Scene={Pick,!Phone && Pick==1 && Published,false,Friend,0.};
        NoStage=false;
    }
    bool Connect(double Dt,bool Press)
    {
        // На записи из зала слышен Батя. Царёв может передать на второй
        // канал только кусок разговора с незнакомцем, не называя сумму.
        auto& S=Scene;
        if (!(Dt>0.) || !std::isfinite(Dt) || S.T>=10.) return false;
        const auto Window=[&](){return S.T>=5.5-1.e-6 && S.T<6.7-1.e-6;};
        const bool Ready=Window();
        S.T+=std::min(Dt,.1);
        if (S.Pick==3 && Press && (Window() || Ready)) S.Hit=true;
        if (S.T>=10.-1.e-6) S.T=10.;
        return S.T==10.;
    }
    int Outcome(bool Phone) const
    {
        if (Phone) return Scene.Pick==3 && !Scene.Hit ? 2:Scene.Pick;
        return Scene.Result();
    }
};
}
