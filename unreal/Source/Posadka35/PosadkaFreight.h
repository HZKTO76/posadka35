// №3 «Чужой бас». Движение груза относительно пола, размеры в метрах.
// Единственный источник ускорения — штатные шаги автомобиля в 120 Гц.
#pragma once
#include "PosadkaCafe.h"

namespace PosadkaFreight
{
struct Box
{
    double LastX=0,LastY=0,X=0,Y=0,U=0,V=0;
    bool Sampling=false,Loose=false;
    static constexpr double Stop=.13;
    double Shift() const {return std::hypot(X,Y);}
    void Step(double VX,double VY,double Yaw,double Dt)
    {
        if (Loose) return;
        if (!(Dt>0 && Dt<=.02) || !std::isfinite(VX) || !std::isfinite(VY) || !std::isfinite(Yaw))
        {
            Sampling=false;
            return;
        }
        if (Sampling)
        {
            // Инерция в осях кузова. Стропа тянет обратно, обивка гасит скольжение.
            const double C=std::cos(Yaw),S=std::sin(Yaw);
            const double DX=LastX-VX,DY=LastY-VY;
            U+=DX*C+DY*S-(18.*X+2.6*U)*Dt;
            V+=DY*C-DX*S-(18.*Y+2.6*V)*Dt;
            const double Speed=std::hypot(U,V);
            const double Drag=Speed>0 ? std::max(0.,1.-.39*9.81*Dt/Speed):0.;
            U*=Drag; V*=Drag;
            X+=U*Dt; Y+=V*Dt;
            const double L=Shift();
            if (L>=Stop)
            {
                X*=Stop/L; Y*=Stop/L;
                U=V=0;
                Loose=true;
            }
        }
        Sampling=true;
        LastX=VX; LastY=VY;
    }
};

struct Trip
{
    enum class Leg { Idle,Half,Pump,Done };
    Leg Next=Leg::Idle;
    int Route=0;
    bool Offer=false,Bumped=false,Reported=false;
    Box Crate;
    double Talk=0.;
    bool Moving() const {return Next==Leg::Half || Next==Leg::Pump;}
    void Begin(int Path)
    {
        *this={};
        Next=Leg::Half;
        Route=Path;
    }
    const char* Point() const
    {
        if (Next==Leg::Half) return Route==1 ? "дк":"стадион";
        if (Next==Leg::Pump) return "азс";
        return "привокзал";
    }
    const char* Name() const
    {
        if (Next==Leg::Half) return Route==1 ? "ДК · главная дорога":"Стадион · объезд";
        return Next==Leg::Pump ? "АЗС · сдать груз":"Привокзальная площадь";
    }
    struct Line
    {
        const char* Caption="";
        double At=0,Duration=0; // артикуляция у водителя только в его репликах
    };
    Line Dialogue() const
    {
        if (!Moving()) return {};
        if (Crate.Loose) return {"Саня    Тормози! Ящик на флешке. Ремень слетел."};
        if (Next==Leg::Half)
        {
            if (Talk<4.5) return {"Саня    Дюша велел за рейс отдать тебе квитанцию."};
            if (Talk<9.) return {"Царёв    Когда Утюг выйдет, первым делом заберём Читырку.",4.5,4.5};
            if (Talk<13.) return {Route==1 ? "Саня    У ДК сбрось газ. Там колея.":
                "Саня    На стадионе ещё гоняют? Мы там первый бас слушали."};
        }
        else
        {
            if (Talk<4.2) return {"Царёв    Ты хоть скажи, что там. Я слышу, как оно ходит.",0.,4.2};
            if (Talk<8.8) return {"Саня    Кокаин. Мне сказали, ты в курсе."};
            if (Talk<13.5) return {"Царёв    За такую цену я бы пешком до дома дошёл.",8.8,4.7};
            if (Talk<18.) return {Bumped ? "Саня    У меня там последний дубль был. И копии нет.":
                "Саня    На флешке демка. Если пропаду, включи погромче."};
        }
        return {};
    }
    const char* Voice() const {return Dialogue().Caption;}
    // Переходим через промежуточную зону на ходу. Завершение только после остановки.
    bool Update(PosadkaChapters::Reading& Book,double Dt,double M,bool Stopped,bool Press)
    {
        if (!Moving() || Book.Page!=3) return false;
        if (Crate.Loose)
        {
            const bool First=!Reported;
            Reported=Bumped=true;
            if (!Stopped || !Press) return First;
            Crate={}; Reported=false;
            return true;
        }
        if (Dt>0. && std::isfinite(Dt)) Talk+=std::min(.1,Dt);
        if (!(M>=0. && M<=45.)) return false;
        if (Next==Leg::Half)
        {
            Next=Leg::Pump; Talk=0.;
            return true;
        }
        if (!Stopped || !Press || !Book.Record(Route,false)) return false;
        Book.DemoDamaged=Bumped;
        Next=Leg::Done; Crate={};
        return true;
    }
    std::string Save(const PosadkaChapters::Reading& Book,const PosadkaCafe::Trip& Cafe) const
    {
        if (Next==Leg::Idle) return Cafe.Save(Book);
        std::string Out="F1/";
        Out+=char('0'+Route);
        Out+=char('0'+int(Next));
        Out+=Crate.Loose ? '2':Bumped ? '1':'0';
        return Out+"/"+Book.Encode();
    }
    bool Load(std::string_view S,PosadkaChapters::Reading& Book,PosadkaCafe::Trip& Cafe)
    {
        if (!S.starts_with("F1/"))
        {
            if (!Cafe.Load(S,Book)) return false;
            *this={};
            return true;
        }
        if (S.size()<7 || S[6]!='/' || S[3]<'1' || S[3]>'2' || S[4]<'1' || S[4]>'3' ||
            S[5]<'0' || S[5]>'2') return false;
        PosadkaChapters::Reading Trial;
        if (!Trial.Decode(S.substr(7))) return false;
        const bool Done=S[4]=='3';
        if (Done ? (Trial.Page!=4 || Trial.Choice[3]!=S[3]-'0' || S[5]=='2' ||
                     Trial.DemoDamaged!=(S[5]=='1')):Trial.Page!=3) return false;
        Book=Trial;
        Cafe={}; *this={};
        Route=S[3]-'0';
        Next=static_cast<Leg>(S[4]-'0');
        Bumped=S[5]!='0';
        Reported=Crate.Loose=S[5]=='2';
        if (Crate.Loose) Crate.X=Box::Stop;
        return true;
    }
};
}
