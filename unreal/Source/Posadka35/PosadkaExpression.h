// Эмоции обоих героев. Параметры относятся к одному экземпляру актёра.
// Время берём из сцены, поэтому перемотка не накапливает деформацию.
#pragma once
#include "PosadkaFacePatch.h"
#include "PosadkaSplitHair.h"
#include "PosadkaReunion.h"
#include <string_view>

namespace PosadkaFace
{
using PosadkaRig::Vec;
struct Cue
{
    float Smile=0,Tension=0,Brow=0,Squint=0,Jaw=0,Round=0,Glance=0,Pitch=0,Downturn=0;
    float DriverYaw=0,DriverPitch=0; // добавка к позе за рулём, градусы
    float DriverBrake=0; // ход правой руки от руля до ручника, 0..1
    float DriverLift=0; // поворот ручника и кисти вокруг общей оси, рад
    bool operator==(const Cue&) const=default;
    float Lids(float Blink) const {return Blink+(1-Blink)*Squint;}
};
inline float Ramp(float T,float A,float B)
{
    const float U=std::clamp((T-A)/(B-A),0.f,1.f);
    return U*U*(3.f-2.f*U);
}
inline float Beat(float T,float Start,float Peak,float Hold,float End)
{
    return Ramp(T,Start,Peak)*(1-Ramp(T,Hold,End));
}

// Кожа и волоски бровей перемещаются вместе. Отсечение ниже линии
// бровей оставляет ресницы и разрез глаз во власти штатного моргания.
inline void Brow(const PosadkaRig::Vertex& V,Vec& P,float Amount,bool Utug)
{
    if (Amount==0 || V.P.Y<1.665f || V.P.Y>1.704f || V.P.Z<.088f) return;
    const float X=std::abs(V.P.X+.001f);
    const float W=Beat(V.P.Y,1.665f,1.674f,1.686f,1.704f)*
        Beat(X,.002f,.014f,.041f,.061f)*Ramp(V.P.Z,.088f,.133f);
    const float Inner=1-Ramp(X,.017f,.046f);
    const float S=V.P.X<0.f ? -1.f:1.f;
    P.Z+=Amount*W*(Amount>0 ? (Utug ? .25f:.215f)+S*.039f:.11f+.17f*Inner);
    P.Y+=S*W*Inner*.092f*std::max(-Amount,0.f);
}

// Вместо равномерного открытия рта берём огибающую каждой гласной
// из произносимой строки. Это приближение для субтитров без фонограммы.
inline void Say(Cue& C,std::string_view Text,float T,float Duration)
{
    if (T<=0 || T>=Duration || Duration<.4f) return;
    struct Vowel { float At,Open,Round; };
    std::array<Vowel,48> Marks{};
    std::array<float,48> Closures{};
    float Cursor=0.f;
    std::size_t N=0,Closed=0;
    // Номер машины, время на чеке и номер вагона остаются цифрами
    // в уликах и субтитрах. Для артикуляции читаем их вслух, сохраняя
    // пунктуацию и общую длительность реплики. Все слова — срезы UTF-8.
    while (!Text.empty())
    {
        auto Word=Text.substr(0,std::max<size_t>(1,Text.find_first_of(" ,.!?")));
        Text.remove_prefix(Word.size());
        if (Word=="Х" || Word=="х") Word="ха";
        else if (Word=="713") Word="семьсот тринадцать";
        else if (Word=="00:12") Word="ноль двенадцать";
        else if (Word=="5872") Word="пятьдесят восемь, семьдесят два";
        for (size_t K=0;K<Word.size();++K)
        {
            auto Code=static_cast<unsigned char>(Word[K]);
            if (Code==0xd0 || Code==0xd1)
            {
                if (++K>=Word.size()) break;
                int Letter=((Code&31)<<6)|(Word[K]&63);
                if (Letter>=0x410 && Letter<=0x42f) Letter+=32;
                if (Letter==0x401) Letter=0x451;
                float Jaw=0.f,Round=0.f;
                switch (Letter)
                {
                case U'а': case U'я': Jaw=.86f; break;
                case U'у': case U'ю': Jaw=.37f; Round=.93f; break;
                case U'о': case U'ё': Jaw=.65f; Round=.59f; break;
                case U'ы': case U'и': Jaw=.32f; Round=-.53f; break;
                case U'е': case U'э': Jaw=.56f; Round=-.27f; break;
                }
                if ((Letter==U'п' || Letter==U'б' || Letter==U'м') && Closed<Closures.size())
                    Closures[Closed++]=Cursor+.32f;
                if (Jaw>0 && N<Marks.size()) Marks[N++]={Cursor+.62f,Jaw,Round};
                Cursor+=Jaw>0 ? 1.24f:.64f;
            }
            else if (Code==' ') Cursor+=.67f;
            else if (Code==',' || Code=='.' || Code=='!' || Code=='?') Cursor+=1.65f;
            else if (Code==0xe2 && Word.substr(K,3)=="…") Cursor+=2.38f;
        }
    }
    if (!N) return;
    const float Span=std::min(Duration-.32f,Cursor*.096f);
    float Total=0,Round=0,Peak=0;
    for (size_t I=0;I<N;++I)
    {
        const auto& V=Marks[I];
        const float At=.15f+V.At*Span/Cursor;
        const float W=Beat(T,At-.123f,At-.017f,At+.016f,At+.14f);
        C.Jaw=std::max(C.Jaw,W*V.Open);
        Peak=std::max(Peak,W);
        Round+=W*V.Round;
        Total+=W;
    }
    // Переход между соседними гласными без скачка ширины рта.
    if (Total>0) C.Round=Peak*Round/Total;
    for (size_t I=0;I<Closed;++I)
    {
        const float At=.15f+Closures[I]*Span/Cursor;
        const float Part=1-Beat(T,At-.066f,At-.014f,At+.013f,At+.081f);
        C.Jaw*=Part;
        C.Round*=Part;
    }
}

inline Cue Encounter(int Moment,bool First,float T,float Weight,bool Utug)
{
    Cue Result;
    if (Moment<0 || Weight<=0 || T<0.f || T>=6.f) return Result;
    const float U=T-(First ? 0.f:3.f);
    const float Turn=Beat(U,-.26f,.13f,1.44f,2.87f)*Weight;
    const float Listen=Beat(T,First ? 3.23f:.32f,First ? 3.52f:.54f,First ? 4.84f:1.67f,First ? 5.79f:2.62f)*Weight;
    const bool Warm=Moment==1 || Moment==2 || Moment==4;
    Result.Smile=Warm ? (.31f*Turn+.54f*Listen)*(Utug ? 1.f:.8f):0.f;
    Result.Tension=Warm ? 0.f:.23f*Turn+.15f*Listen;
    Result.Brow=(Warm ? .35f:-.31f)*Turn+.23f*Listen;
    Result.Squint=.10f*Listen;
    return Result;
}

// Жест мог начаться до Tab. Голос следует часам диалога, без Entry.
inline Cue Exchange(const PosadkaReunion::Moment& Shot,bool First,bool Utug)
{
    if (!Shot.Active() || (!Shot.Pair && (!First || Shot.Seconds>=3.))) return {};
    const float T=float(Shot.Seconds);
    Cue C=Encounter(Shot.Beat,First,T,1.f,Utug);
    if (Shot.DroppedCar)
    {
        // Серьёзный заход. Царёв на миг верит, что с машиной что-то
        // случилось. Утюг сдаётся только на второй половине ответа.
        const float Ask=Beat(T,.07f,.42f,1.15f,1.67f);
        const float Worry=Beat(T,1.38f,2.06f,2.86f,3.57f);
        const float Grin=Utug ? Beat(T,4.24f,4.79f,5.23f,5.95f)
                              : Beat(T,3.69f,4.32f,5.28f,5.93f);
        C.Smile=(Utug ? .76f:.50f)*Grin;
        C.Brow=(Utug ? .66f:-.32f)*Ask+(Utug ? -.35f:.59f)*Worry+.21f*Grin;
        C.Tension=(Utug ? .21f:.11f)*Ask+(Utug ? .31f:.42f)*Worry;
        C.Squint=(Utug ? .04f:.17f)*Ask+.21f*Grin;
    }
    else if (Shot.Detail==PosadkaReunion::Aside::StationClock)
    {
        // Утюг успевает проверить время, а затем с самым серьёзным видом
        // изображает удивление. До Царёва шутка доходит на последнем слове.
        const float Check=Beat(T,.16f,.72f,1.78f,2.85f);
        const float Surprise=Beat(T,2.58f,3.18f,3.65f,4.32f);
        const float Grin=Utug ? Beat(T,4.19f,4.63f,5.15f,5.91f)
                              : Beat(T,4.77f,5.29f,5.56f,5.97f);
        C.Smile=(Utug ? .35f:.62f)*Grin;
        C.Brow=(Utug ? -.25f:.26f)*Check+(Utug ? .73f:-.14f)*Surprise+.17f*Grin;
        C.Tension=(Utug ? .16f:.08f)*Check+.14f*Surprise;
        C.Squint=(Utug ? .19f:.04f)*Check+.23f*Grin;
    }
    else if (Shot.Detail==PosadkaReunion::Aside::ShopTreat)
    {
        // «Одну нам». Утюг удивляется, потом с сомнением щурится.
        const float Surprise=Beat(T,2.15f,2.86f,3.52f,4.12f);
        const float Check=Beat(T,3.74f,4.33f,5.04f,5.79f);
        C.Brow=Utug ? .86f*Surprise-.37f*Check:.28f*Beat(T,.19f,.47f,2.3f,2.93f);
        C.Smile=Utug ? .22f*Check:.57f*Beat(T,3.63f,4.65f,5.31f,5.94f);
        C.Tension=Utug ? .16f*Surprise:0.f;
        C.Squint=Utug ? .32f*Check:.23f*C.Smile;
    }
    else if (Shot.Detail==PosadkaReunion::Aside::SquareDog)
    {
        // За словами Царёва Утюг разглядывает «пса», здоровается и бережёт уши.
        const float Dust=Beat(T,.03f,.51f,1.29f,1.99f);
        const float Look=Beat(T,1.38f,1.95f,2.48f,3.17f);
        const float Hello=Beat(T,2.69f,3.23f,3.68f,4.18f);
        const float Ears=Beat(T,3.92f,4.36f,5.07f,5.66f);
        const float Grin=Beat(T,4.99f,5.37f,5.60f,5.96f);
        C.Brow=Utug ? -.32f*Look+.82f*Hello-.34f*Ears:-.24f*Dust+.3f*Hello;
        C.Squint=Utug ? .31f*Look+.32f*Ears:.31f*Dust+.21f*Grin;
        C.Smile=Utug ? .52f*Hello+.25f*Grin:.68f*Grin;
        C.Tension=Utug ? .15f*Ears:.11f*Dust;
    }
    else if (Shot.Detail==PosadkaReunion::Aside::BridgeCatch)
    {
        // Царёв стряхивает воду. Утюг восторженно встречает «улов»,
        // затем деловито уточняет размер диска. Друг смеётся с задержкой.
        const float Sleeve=Beat(T,.05f,.53f,1.29f,2.23f);
        const float Catch=Beat(T,2.51f,3.16f,3.63f,4.25f);
        const float Rim=Beat(T,4.08f,4.64f,5.09f,5.70f);
        const float Grin=Beat(T,Utug ? 5.09f:4.65f,5.38f,5.60f,5.96f);
        C.Brow=Utug ? .85f*Catch-.34f*Rim:-.21f*Sleeve+.33f*Catch;
        C.Squint=Utug ? .32f*Rim:.27f*Sleeve+.23f*Grin;
        C.Smile=Utug ? .31f*Catch+.22f*Grin:.68f*Grin;
        C.Tension=Utug ? .16f*Catch:.13f*Sleeve;
    }
    else if (Shot.Detail==PosadkaReunion::Aside::StationTicket)
    {
        // Утюг торопится. Царёв щурится, разбирая дату. Улыбка
        // появляется у обоих только на последнем слове ответа.
        const float Hurry=Beat(T,.03f,.39f,1.58f,2.44f);
        const float Read=Beat(T,1.29f,2.05f,2.92f,3.54f);
        const float Date=Beat(T,3.07f,3.96f,4.39f,5.21f);
        const float Grin=Beat(T,Utug ? 4.73f:4.42f,5.18f,5.53f,5.97f);
        C.Smile=(Utug ? .62f:.42f)*Grin;
        C.Brow=Utug ? .56f*Hurry+.74f*Date:-.32f*Read+.43f*Date;
        C.Squint=(Utug ? .12f*Hurry:.31f*Read)+.18f*Grin;
        C.Tension=Utug ? .38f*Hurry+.22f*Date:.12f*Read;
    }
    else if (Shot.Detail==PosadkaReunion::Aside::GarageJack)
    {
        // Утюг поднимает руку. Царёв щурится, прежде чем попросить инструмент.
        const float Lift=Beat(T,.08f,.51f,1.01f,1.65f);
        const float Look=Beat(T,.75f,1.68f,2.53f,3.19f);
        const float Ask=Beat(T,2.83f,3.23f,4.23f,4.87f);
        const float Laugh=Beat(T,4.46f,5.06f,5.44f,5.95f);
        C.Smile=Utug ? .39f*Look+.63f*Laugh:.35f*Laugh;
        C.Brow=Utug ? .67f*Lift-.24f*Ask:-.38f*Look+.47f*Ask;
        C.Squint=Utug ? .26f*Laugh:.33f*Look+.11f*Ask;
        C.Tension=Utug ? .18f*Ask:.18f*Look;
    }
    else if (Shot.Detail==PosadkaReunion::Aside::WetShoes)
    {
        // Утюг щурится от дождя, на затянутом ответе на секунду
        // выпрямляет брови и только потом признаётся, что промок.
        const float Cold=Beat(T,.06f,.42f,2.59f,3.32f);
        const float Brave=Beat(T,2.64f,3.12f,3.87f,4.34f);
        const float Admit=Beat(T,4.04f,4.58f,5.34f,5.96f);
        C.Smile=Utug ? .16f*Brave:.39f*Beat(T,4.71f,5.19f,5.4f,5.95f);
        C.Brow=Utug ? -.44f*Cold+.46f*Brave-.33f*Admit:.54f*Cold-.21f*Brave+.08f*Admit;
        C.Tension=Utug ? .41f*Cold+.34f*Admit:.23f*Cold+.12f*Brave;
        C.Squint=Utug ? .34f*Cold+.11f*Brave+.29f*Admit:.07f*Cold+.19f*Admit;
    }
    if (Shot.SpeakerUtug()==Utug && Shot.Words())
        Say(C,Shot.Words(),T-(Shot.Reply() ? 3.f:0.f),3.f);
    return C;
}

inline PosadkaRig::Section SplitBrow(PosadkaRig::Section& Hair,bool Utug)
{
    return SplitHair(Hair,[Utug](const auto& V)
    {
        Vec Shift{};
        Brow(V,Shift,1.f,Utug);
        // The phone insert also pulls the brow at the midline. Cover
        // both actors' eye centres plus the 9..48 mm PhoneClose band.
        const bool Phone=std::abs(V.P.X)<.056f && V.P.Y>=1.666f &&
            V.P.Y<=1.713f && V.P.Z>.104f;
        return Phone || Shift.Size2()>0;
    });
}
}
