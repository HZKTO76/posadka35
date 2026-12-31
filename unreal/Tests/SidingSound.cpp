// №46. Анализ стерео PCM до вывода в UE. ./SidingSound > siding-sound.csv
#include "../Source/Posadka35/PosadkaSidingSound.h"
#include "../Source/Posadka35/PosadkaWallSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaSiding::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& S,int From,int To,int Ear=-1)
{
    double Sum=0.;
    for (int I=From*48;I<To*48;++I)
        for (int Ch:{0,1}) if (Ear<0 || Ch==Ear)
        {
            const double X=S.at(2*I+Ch);
            Sum+=X*X;
        }
    return std::sqrt(Sum/((To-From)*(Ear<0 ? 96:48)));
}

int Attack(const Pcm& S,int At)
{
    for (int I=(At-10)*96;I<(At+40)*96;++I)
        if (std::abs(int(S.at(I)))>3000) return I/2;
    return -1;
}

void CheckAxles(const Pcm& S,int At,int Ear)
{
    const int A=Attack(S,At),B=Attack(S,At+200);
    for (int T:{At,At+200})
    {
        const int Frame=Attack(S,T);
        assert(Frame>=T*48 && Frame<(T+1)*48);
        for (int Hz:{30,60,120}) assert(Frame/(48000/Hz)==T*Hz/1000);
        assert(Rms(S,T,T+95,Ear)>1.15*Rms(S,T,T+95,1-Ear));
    }
    assert(std::abs(B-A-9600)<10);
}
}

int main()
{
    constexpr const char* Names[]={"Call","Hold","Card","Keep","Number"};
    constexpr int Length[]={6000,4000,6000,6000,6000};
    constexpr int Count=int(Event::Number)+1;
    static_assert(std::size(Names)==Count && std::size(Length)==Count);
    assert(Sound(Event(-1)).empty() && Sound(Event(int(Event::Gap)+1)).empty());
    const auto Call=Sound(Event::Call),Hold=Sound(Event::Hold);
    CheckAxles(Call,3000,0);
    CheckAxles(Hold,300,1);
    assert(Rms(Call,210,700,0)>1.31*Rms(Call,210,700,1));
    assert(Rms(Call,1500,1596)>Rms(Call,920,1016));
    assert(Rms(Hold,300,396)>1.20*Rms(Hold,500,596));
    assert(Rms(Hold,820,1450)>1.8*Rms(Hold,2850,3680));

    const auto Card=Sound(Event::Card),Keep=Sound(Event::Keep),Phone=Sound(Event::Number);
    // Выход из слота у Царёва справа, передача в окно налево.
    assert(Rms(Card,1200,1296,1)>1.21*Rms(Card,1200,1296,0));
    assert(Rms(Card,3500,3596,0)>1.23*Rms(Card,3500,3596,1));
    for (int At:{1200,3500})
    {
        const int Frame=Attack(Card,At);
        assert(Frame>=At*48 && Frame<(At+1)*48 && Attack(Keep,At)==-1);
        assert(Rms(Card,At,At+96)>2.3*Rms(Keep,At,At+96));
    }
    assert(Rms(Keep,1410,1680)>3.*Rms(Keep,3300,3700));
    for (int At:{4900,5300})
    {
        assert(Rms(Phone,At+40,At+172)>5.*Rms(Phone,5150,5260));
        assert(Rms(Phone,At+40,At+172,1)>1.19*Rms(Phone,At+40,At+172,0));
    }

    // Сравнение за весь фрагмент с обеими версиями №43, которые
    // слушает игрок. Измеряем уровень PCM, без мастеринга устройства.
    namespace W=PosadkaWall::Foley;
    const auto Intro=Sound(Event::Lead),Answer=Sound(Event::Reply),Pause=Sound(Event::Gap);
    const auto Original=W::Sound(W::Event::Full),Cut=W::Sound(W::Event::Edit);
    for (const auto* S:{&Intro,&Answer,&Pause})
        assert(S->size()==192000 && S->front()==0 && !S->back());
    assert(std::equal(Intro.begin()+768,Intro.end()-768,Cut.begin()+768));
    assert(!std::equal(Intro.begin()+768,Intro.end()-768,Original.begin()+768));
    assert(std::equal(Answer.begin()+768,Answer.end()-768,Original.begin()+1461*96+768));
    assert(std::equal(Pause.begin()+768,Pause.end()-768,Cut.begin()+1461*96+768));
    assert(Rms(Answer,159,520)>2.*Rms(Pause,159,520));
    const double Full=Rms(W::Sound(W::Event::Full),0,4000),Edit=Rms(W::Sound(W::Event::Edit),0,4000);
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,vs_wall_full_db,vs_wall_edit_db,first_joint_frame,second_joint_frame");
    for (int I=0;I<Count;++I)
    {
        const auto E=Event(I);
        const auto S=Sound(E);
        const int Ms=Length[I];
        assert(S.size()==size_t(Ms*96) && S==Sound(E));
        int Peak=0,Stereo=0;
        for (int J=0;J<Ms*96;++J)
        {
            Peak=std::max(Peak,std::abs(int(S[J])));
            if (J%2) Stereo+=S[J]!=S[J-1];
        }
        assert(Peak>3700 && Peak<12000 && Stereo>Ms*24);
        assert(!Rms(S,0,5) && !Rms(S,Ms-5,Ms));
        const double Avg=Rms(S,0,Ms);
        const double ToFull=20.*std::log10(Avg/Full),ToEdit=20.*std::log10(Avg/Edit);
        assert(std::abs(ToFull)<2.4 && std::abs(ToEdit)<2.4);
        std::printf("%d,%s,%d,%d,%d,%.2f,%.2f,%.3f,%.3f,",I,Names[I],Ms,Ms*48,Peak,
            Rms(S,0,Ms,0),Rms(S,0,Ms,1),ToFull,ToEdit);
        if (E==Event::Call || E==Event::Hold)
        {
            const int At=E==Event::Call ? 3000:300;
            std::printf("%d,%d\n",Attack(S,At),Attack(S,At+200));
        }
        else std::puts(",");
    }
}
