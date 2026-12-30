// Из unreal/. StepsSound [0..11] отдаёт PCM16 LR, без аргументов — проверка и CSV.
#include "../Source/Posadka35/PosadkaStepsSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaSteps::Foley;
using Pcm=std::vector<int16_t>;

bool Load(PosadkaSound::Master& Song)
{
    std::ifstream File("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    std::vector<uint8_t> Bytes(Song.Bytes);
    if (!File.read(reinterpret_cast<char*>(Bytes.data()),Song.Bytes) || File.peek()!=EOF) return false;
    return Song.Load(Bytes.data(),Song.Bytes);
}

double Rms(const Pcm& A,int Ch,int Start,int Stop)
{
    double Energy=0.;
    for (int I=Start*48;I<Stop*48;++I)
        Energy+=double(A.at(2*I+Ch))*A.at(2*I+Ch);
    return std::sqrt(Energy/((Stop-Start)*48));
}

Pcm Difference(const Pcm& A,const Pcm& B)
{
    assert(A.size()==B.size());
    Pcm Delta(A.size());
    for (size_t I=0;I<A.size();++I)
    {
        const int D=int(A[I])-B[I];
        assert(std::abs(D)<32767);
        Delta[I]=int16_t(D);
    }
    return Delta;
}

void CheckMix(const Pcm& Voice,const Pcm& Clean,const Pcm& Duet)
{
    // Меняется только выбранный слой. Сухой дубль и запись без мастера
    // должны давать тот же рисунок подошв и те же два стука.
    const auto Count=Difference(Voice,Clean);
    assert(Count==Difference(Sound(Event::Voice),Sound(Event::Clean)));
    for (int At:{920,1680,2440,3200,3960,4720})
    {
        assert(!Rms(Count,0,At-140,At));
        assert(Rms(Count,0,At,At+83)>1120.);
        assert(Rms(Count,0,At,At+83)>Rms(Count,1,At,At+83));
    }
    const auto Reply=Difference(Duet,Voice);
    const auto Room=PosadkaDawn::Foley::Sound(PosadkaDawn::Foley::Event::Answer);
    for (size_t I=0;I<Room.size();++I) assert(std::abs(Reply[I]-1.16*Room[I])<=1.);
    for (int At:{180,460}) assert(Rms(Reply,1,At,At+48)>3.*Rms(Reply,1,At-48,At));
    assert(!Rms(Reply,0,1100,6000) && !Rms(Reply,1,1100,6000));
    assert(!Rms(Count,0,5100,6000) && !Rms(Count,1,5100,6000));
    assert(Rms(Clean,0,4200,5800)>800. && Rms(Clean,1,4200,5800)>800.);
    assert(!Rms(Sound(Event::Clean),0,1000,5800));
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Start","Left","Right","Slip","Help","Rail","Record","Voice","Clean","Duet","HelpLeft","HelpRight"};
    constexpr int Length[]={1800,1080,1080,810,1120,860,920,6000,6000,6000,1313,1313};
    constexpr int Count=sizeof(Names)/sizeof(*Names);
    static_assert(Count==int(Event::HelpRight)+1);
    PosadkaSound::Master Song;
    if (argc!=1)
    {
        if (argc==2)
            for (int I=0;I<Count;++I)
                if (std::string_view(argv[1])==std::to_string(I) || std::string_view(argv[1])==Names[I])
                {
                    if (I>=int(Event::Voice) && I<=int(Event::Duet) && !Load(Song)) return 3;
                    const auto Clip=Sound(Event(I),&Song);
                    return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
                }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    assert(Sound(Event::Clean,&Song)==Sound(Event::Clean));
    assert(Load(Song) && Song.Ready());
    std::vector<Pcm> Seen;
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,r02,steps,knocks");
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        const auto Clip=Sound(Cue,&Song);
        assert(Clip==Sound(Cue,&Song) && Clip.size()%96==0);
        const int Ms=int(Clip.size()/96);
        assert(Ms==Length[I]);
        assert(!Clip.front() && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        for (const auto& Earlier:Seen) assert(Clip!=Earlier);
        Seen.push_back(Clip);
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Ms),R=Rms(Clip,1,0,Ms);
        const bool Track=Cue>=Event::Voice && Cue<=Event::Duet;
        assert(Track==(Clip!=Sound(Cue)));
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d\n",I,Names[I],Ms,Clip.size()/2,Peak,L,R,
            Track,Track && Cue!=Event::Clean ? 6:0,Cue==Event::Duet ? 2:0);
        assert(L>=70. && R>=70. && Peak>1500 && Peak<25000);
        if (Cue==Event::Left || Cue==Event::Right || Cue==Event::HelpLeft || Cue==Event::HelpRight)
        {
            const int Ch=Cue==Event::Left || Cue==Event::HelpLeft ? 0:1;
            const bool Help=Cue==Event::HelpLeft || Cue==Event::HelpRight;
            const int First=Help ? 500:375,Last=Help ? 933:700;
            for (int At:{First,Last})
            {
                const int Side=At==First ? Ch:1-Ch;
                const double Force=Rms(Clip,Side,At,At+43);
                assert(Force>1160. && Force>1.24*Rms(Clip,1-Side,At,At+43));
                assert(Force>3.*Rms(Clip,Side,At-42,At));
            }
        }
        if (Cue==Event::Slip) assert(Rms(Clip,1,174,330)>900.);
        if (Cue==Event::Help) assert(L>R && Rms(Clip,0,155,314)>540.);
        if (Cue==Event::Rail) assert(R>L && Rms(Clip,1,27,72)>860.);
        if (Cue==Event::Record) assert(Rms(Clip,0,325,352)>Rms(Clip,0,285,324));
    }
    CheckMix(Seen[7],Seen[8],Seen[9]);
    for (unsigned Mask:{1u,10u,32u,63u})
    {
        assert(Sound(Event::Clean,&Song,Mask)==Seen[8]);
        const auto Layer=Difference(Sound(Event::Voice,&Song,Mask),Seen[8]);
        const auto Knocks=Difference(Seen[9],Seen[7]);
        assert(Difference(Sound(Event::Duet,&Song,Mask),Sound(Event::Voice,&Song,Mask))==Knocks);
        for (int Step=0;Step<6;++Step)
        {
            const int Hit=920+760*Step+(Mask & (1u<<Step) ? 165:0);
            assert(!Rms(Layer,0,Hit-115,Hit) && Rms(Layer,0,Hit,Hit+66)>900.);
        }
    }
    std::fprintf(stderr,"StepsSound: 9 effects, 3 x 6s from r02, six footfalls and two knocks verified\n");
}
