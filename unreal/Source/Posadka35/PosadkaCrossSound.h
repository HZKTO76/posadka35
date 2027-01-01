// №93. За оцеплением. Собственные шумы двух площадок, стерео 48 кГц.
// Сигналы строятся по номеру сцены, без фонограмм, музыки и речи.
#pragma once
#include "PosadkaCafeStart.h"
#include "PosadkaTermsSound.h"

namespace PosadkaCross::Foley
{
inline constexpr int SpanMs(int Id)
{
    switch (Id)
    {
    case 16:case 17:return 9000;
    case 18:case 19:case 22:case 23:return 6000;
    case 20:case 21:return 3000;
    default:return 0;
    }
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;

// Патруль за заграждением слева. Два рабочих хода за оборот.
// По мере прогрева обороты слегка плавают, щиток слышен при вспышке.
struct Idle
{
    PosadkaCafe::IgnitionNoise::Resonance Pipe{77.,.026},Mount{53.,.032},Shield{324.,.006};
    Air Load,Intake;
    double Phase=.47,Pressure=0.;
    double Next(int I)
    {
        const double Rpm=804.+1770.*Load.Band(Noise(I-7348),.000036,.00019);
        Phase+=Rpm/(30.*Rate);
        double Fire=0.;
        if (Phase>=1.)
        {
            Phase-=1.;
            Pressure=Fire=392.+52.*Noise(I+71154);
        }
        Pressure*=.995;
        return Pipe.Step(Fire)+.66*Mount.Step(Fire)+.28*Shield.Step(Fire)
            +Pressure*Intake.Band(Noise(I+41279),.029,.32);
    }
};

// Общий низ от двигателя. У моста к нему добавляется вода справа под
// пролётом, у входа слышны мокрые шины вдоль фасада и вытяжка тамбура.
inline Pcm Outside(int Id)
{
    const int Span=SpanMs(Id);
    if (!Span) return {};
    const bool Bridge=Id%2!=0,Loop=Id>=18 && Id<=21;
    const int Extra=Loop ? 412:0,Count=(Span+Extra)*Ms;
    Pcm Out(Count*2);
    Air Gale[2],Wind[2],Foam[2],Flow[2],Tyres,Fan;
    Idle Engine;
    double Prev[2]{};
    const int Seed=Id*152317;
    for (int I=0;I<Count;I+=4)
    {
        double Motor=0.;
        for (int J=0;J<4;++J) Motor+=.25*Engine.Next(Seed+I+J);
        const double Fade=Loop ? 1.:Soft(I-5*Ms,86*Ms)*Soft(Count-5*Ms-I,367*Ms);
        const double Across=Soft(I-513*Ms,4270*Ms);
        const double Near=Id==16 ? Soft(I-719*Ms,1660*Ms)*Soft(5020*Ms-I,2270*Ms):0.;
        const double Street=Bridge ? 0.:(639.+1830.*Near)*Tyres.Band(Noise(Seed-I),.022,.31);
        const double Duct=Bridge ? 0.:654.*Fan.Band(Noise(Seed+I+1519),.004,.059);
        for (int Ch:{0,1})
        {
            const int K=Seed+I+Ch*392119;
            const double Gust=Gale[Ch].Band(Noise(K+25734),.00008,.00067);
            const double Hiss=Wind[Ch].Band(Noise(K+90312),.005,.134);
            const double Airflow=(Bridge ? 1060.:582.)*(.69+24.*std::abs(Gust))*Hiss;
            double Local=0.;
            if (Bridge)
            {
                const double Wave=Flow[Ch].Band(Noise(K-4211),.00017,.0021);
                const double Spray=Foam[Ch].Band(Noise(K+5573),.069,.57);
                Local=(Ch ? 478.:235.)*(.67+19.*std::abs(Wave))*Spray;
            }
            else Local=Street*(Ch ? .51+.49*Across:1.-.49*Across)+(Ch ? Duct:.37*Duct);
            const double Now=Fade*(Airflow+Local+Motor*(Ch ? .51:.86));
            for (int J=0;J<4;++J)
                Out[2*(I+J)+Ch]=Add(0,Prev[Ch]+(Now-Prev[Ch])*(J*.25));
            Prev[Ch]=Now;
        }
    }
    // Стык внутри непрерывной волны. Хвост плавно переходит в уже
    // разогнавшийся мотор перед началом петли. Мощность шумов сохраняется.
    if (Loop)
    {
        for (int I=0;I<Extra*Ms;++I)
        {
            const double W=Soft(I-92*Ms,(Extra-126)*Ms);
            const double Norm=1./std::hypot(1.-W,W);
            for (int Ch:{0,1})
            {
                const int J=2*(Span*Ms+I)+Ch;
                Out[J]=Add(0,Norm*((1.-W)*Out[J]+W*Out[2*I+Ch]));
            }
        }
        Out.erase(Out.begin(),Out.begin()+2*Extra*Ms);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(int Id)
{
    using Detail::Outside;
    using PosadkaTerms::Foley::Detail::Cloth;
    using PosadkaBend::Foley::Detail::Strike;
    switch (Id)
    {
    case 18:{static const auto A=Outside(18);return A;}
    case 19:{static const auto A=Outside(19);return A;}
    case 20:{static const auto A=Outside(20);return A;}
    case 21:{static const auto A=Outside(21);return A;}
    default:break;
    }
    auto Out=Outside(Id);
    if (Id==16 || Id==17)
    {
        // На первом общем плане у башни срабатывает доводчик.
        // На мосту в порыве ветра отзывается незатянутый хомут перил.
        if (Id==16)
        {
            Strike(Out,324,.32,103.,.36,.065);
            Strike(Out,365,.29,731.,.17,.017);
        }
        else
        {
            Strike(Out,751,.78,473.,.18,.062);
            Strike(Out,808,.76,904.,.095,.031);
        }
        Cloth(Out,138,514,-.39,.68);
        Cloth(Out,3070,873,.18,.59);
        Cloth(Out,5480,637,.31,.44);
    }
    if (Id==22 || Id==23)
    {
        // Одинаковая огибающая для всех исходов. На третьей секунде
        // начинаются движения рук и поворот к оцеплению.
        Cloth(Out,182,719,-.18,.52);
        Cloth(Out,2772,853,.36,.84);
        Cloth(Out,3335,757,-.48,.62);
    }
    return Out;
}
}
