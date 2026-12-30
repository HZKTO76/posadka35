// BillSound [0..7] отдаёт один клип PCM16 LR. Без аргументов тест и CSV.
#include "../Source/Posadka35/PosadkaBillSound.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaBill::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& A,int Ch,int Start,int Stop)
{
    double Energy=0.;
    for (int I=Start*48;I<Stop*48;++I)
        Energy+=double(A.at(2*I+Ch))*A.at(2*I+Ch);
    return std::sqrt(Energy/((Stop-Start)*48));
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Entry","Shots","Brake","Bump","Gate","Door","Bag","Return"};
    constexpr int Length[]={2400,1950,1120,1480,1820,1270,1760,1350};
    constexpr int Count=sizeof(Names)/sizeof(*Names);
    static_assert(Count==int(Event::Return)+1);
    if (argc!=1)
    {
        if (argc==2)
            for (int I=0;I<Count;++I)
                if (std::string_view(argv[1])==std::to_string(I))
                {
                    const auto Clip=Sound(Event(I));
                    return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
                }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::vector<Pcm> Seen;
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r");
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        auto Clip=Sound(Cue);
        assert(Clip==Sound(Cue) && Clip.size()%96==0);
        const int Ms=int(Clip.size()/96);
        assert(Ms==Length[I]);
        assert(!Clip.front() && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        for (const auto& Earlier:Seen) assert(Clip!=Earlier);
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Ms),R=Rms(Clip,1,0,Ms);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f\n",I,Names[I],Ms,Clip.size()/2,Peak,L,R);
        assert(L>=80 && R>=80 && Peak>1500 && Peak<25000);
        if (Cue==Event::Entry)
        {
            assert(Rms(Clip,1,144,282)>1.5*Rms(Clip,1,389,420));
            assert(Rms(Clip,0,751,971)>Rms(Clip,1,751,971));
        }
        if (Cue==Event::Shots)
        {
            for (int At:{28,214,655}) assert(Rms(Clip,0,At,At+36)>810.);
            assert(L>1.25*R && Rms(Clip,0,700,734)>Rms(Clip,0,980,1020));
        }
        if (Cue==Event::Brake || Cue==Event::Bump)
        {
            assert((Peak>9100)==(Cue==Event::Bump));
            assert((Rms(Clip,0,1010,1110)>25.)==(Cue==Event::Bump));
        }
        if (Cue==Event::Gate)
        {
            assert(L>1.12*R);
            for (int At:{135,515,1125,1473}) assert(Rms(Clip,0,At,At+54)>700.);
        }
        if (Cue==Event::Door) assert(R>1.4*L);
        if (Cue==Event::Bag)
        {
            assert(Rms(Clip,0,100,240)>Rms(Clip,1,100,240));
            assert(Rms(Clip,1,520,680)>Rms(Clip,0,520,680));
            assert(Rms(Clip,0,952,980)>750.);
        }
        if (Cue==Event::Return)
        {
            // Две атаки через 290 мс с подавлением верхних частот за дверями.
            assert(Peak<3300 && Rms(Clip,1,0,240)==0.);
            const auto Bus=PosadkaBulletin::Foley::Sound(PosadkaBulletin::Foley::Event::Align);
            for (const int At:{241,531})
            {
                const auto Horn=Rms(Clip,1,At,At+85);
                assert(Horn>400. && Horn<.4*Rms(Bus,1,At+959,At+1044));
                assert(Horn>2.4*Rms(Clip,1,At-43,At));
            }
        }
        Seen.push_back(std::move(Clip));
    }
}
