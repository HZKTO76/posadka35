// №52. ./AdvanceSound [путь/к/r02.mp3] > advance-sound.csv
#include "../Source/Posadka35/PosadkaAdvanceSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>

namespace
{
using namespace PosadkaAdvance;
using namespace PosadkaAdvance::Foley;
using Pcm=std::vector<int16_t>;
constexpr int Ms=48;
constexpr const char* Names[]={"Idle","Entry","Bench","Inspect","Choose","Tune","Trial","Live","Answer","Review"};
constexpr int Seconds[]={0,6,0,4,0,0,4,6,6,4};
constexpr const char* Sources[]={"None","Box","Van","Hall","Coin"};
static_assert(std::size(Names)==std::size(Seconds) && std::size(Names)==int(Phase::Review)+1);
static_assert(StartMs==280 && EndMs==1900 && InPoint==9.5);

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*Ms;N<End*Ms;++N)
    {
        const double X=Clip.at(2*N+Ch);
        Sum+=X*X;
    }
    return std::sqrt(Sum/(Ms*double(End-Begin)));
}

int Peak(const Pcm& Clip)
{
    int Max=0;
    for (const auto X:Clip) Max=std::max(Max,std::abs(int(X)));
    return Max;
}

double Ring(const Pcm& Clip,int At,int Hz)
{
    double A=0.,B=0.;
    for (int I=0;I<34*Ms;++I)
    {
        const double Angle=PosadkaCafe::WindowSound::Tau*I*Hz/48000.;
        const double X=Clip.at(2*(At*Ms+I)+1);
        A+=std::sin(Angle)*X;
        B+=std::cos(Angle)*X;
    }
    return std::hypot(A,B)/(34*Ms);
}

void CheckKit(const Pcm& Clip)
{
    for (int At:{BigMs,SmallMs})
    {
        const int Main=At==BigMs ? 807:1519;
        const int Other=At==BigMs ? 1519:807;
        assert(Ring(Clip,At,Main)>8.*Ring(Clip,At,Other));
        assert(Rms(Clip,1,At,At+23)>Rms(Clip,0,At,At+23));
        assert(Rms(Clip,1,At,At+23)>6.*Rms(Clip,1,At-30,At));
    }
}

// Вычитаем шумы из результата. Музыка должна заканчиваться до
// реплики Виктории. Для сабвуфера сверяем фильтр с исходным r02.
double Stem(const Take& V,const PosadkaSound::Master& Music,const Pcm& Dry,const Pcm& Clip)
{
    constexpr int From=StartMs*Ms,To=EndMs*Ms;
    assert(std::equal(Dry.begin(),Dry.begin()+2*From,Clip.begin()));
    assert(std::equal(Dry.begin()+2*To,Dry.end(),Clip.begin()+2*To));
    if (!Music.Ready() || (V.Now!=Phase::Trial && V.Now!=Phase::Live &&
        !(V.Now==Phase::Inspect && V.Item==1)))
    {
        assert(Dry==Clip);
        return 0.;
    }
    Pcm Source((To-From)*2);
    Music.OnTheBet(Source.data(),To-From,InPoint);
    using PosadkaCafe::WindowSound::Soft;
    double Low=0.,High=0.,Bass=0.,Energy=0.;
    for (int I=0;I<To-From;++I)
    {
        const double Mid=.5*(Source[I*2]+Source[I*2+1]);
        Low+=.0031*(Mid-Low);
        High+=.019*(Mid-High);
        Bass+=.019*(High-Low-Bass);
        const double Fade=Soft(I,36*Ms)*Soft(To-From-1-I,83*Ms);
        for (int Ch:{0,1})
        {
            const int N=(From+I)*2+Ch;
            const int Value=int(Clip[N])-Dry[N];
            if (V.Now==Phase::Inspect && std::abs(Bass)<=2300.)
                assert(Value==std::lround(Fade*(Ch ? .91:1.27)*Bass));
            if (V.Now==Phase::Live)
                assert(Value==std::lround(Fade*(.71*Source[2*I+Ch]+.69*Bass)));
            Energy+=double(Value)*Value;
        }
    }
    const double Level=std::sqrt(Energy/Source.size());
    assert(Level>200.);
    return Level;
}

Pcm Inspect(Take V,Phase P,const PosadkaSound::Master& Music)
{
    PosadkaSound::Master Empty;
    V.Cut(P);
    const int Index=int(P),Length=Seconds[Index]*1000;
    const auto Dry=Sound(V);
    const auto Clip=Sound(V,&Music);
    assert(Clip.size()==size_t(Length)*96 && V.Audible()==!Clip.empty());
    assert(Clip==Sound(V,&Music) && Dry==Sound(V,&Empty) && Clip.size()==Dry.size());
    if (!V.Audible()) return Clip;
    const int Max=Peak(Clip);
    const double Left=Rms(Clip,0,0,Length),Right=Rms(Clip,1,0,Length);
    const double Track=Stem(V,Music,Dry,Clip);
    std::printf("%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f\n",int(Music.Ready()),Names[Index],
        Sources[int(V.Source)],int(V.Solo),int(V.Sorry),V.Item,V.Pick,V.Gain,V.Need(),Length,Max,Left,Right,Track);
    assert(Max>2400 && Max<30000 && Left>120. && Right>120. && Left!=Right);
    for (int Ch:{0,1}) assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Length-5,Length));
    if (P==Phase::Inspect && V.Item==2) CheckKit(Clip);
    if (P==Phase::Answer)
        assert(Rms(Clip,0,StampMs,StampMs+24)>6.*Rms(Clip,0,StampMs-30,StampMs));
    if (P==Phase::Trial || P==Phase::Live)
        assert(Ring(Clip,112,1000)>1000.);
    return Clip;
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    PosadkaSound::Master Music;
    if (argc==2)
    {
        std::ifstream File(argv[1],std::ios::binary);
        std::vector<uint8_t> Bytes(PosadkaSound::Master::Bytes);
        if (!File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()) || File.peek()!=EOF ||
            !Music.Load(Bytes.data(),int(Bytes.size()))) return 1;
    }
    std::puts("master,event,source,solo,sorry,item,pick,gain,need,duration_ms,peak,rms_l,rms_r,stem_rms");
    Take V;
    for (auto P:{Phase::Idle,Phase::Bench,Phase::Choose,Phase::Tune}) Inspect(V,P,Music);
    std::set<Pcm> Entries,Live;
    for (int Prev:{1,2,3})
    {
        V.Solo=Prev==2;V.Sorry=Prev==3;
        Entries.insert(Inspect(V,Phase::Entry,Music));
    }
    assert(Entries.size()==3);
    V.Sorry=false;
    for (int Item:{1,2})
    {
        V.Item=Item;
        Inspect(V,Phase::Inspect,Music);
    }
    for (int Pick:{1,2})
    {
        V.Pick=Pick;
        Inspect(V,Phase::Answer,Music);
        Inspect(V,Phase::Review,Music);
    }
    V.Pick=3;
    for (auto F:{Feed::Box,Feed::Van,Feed::Hall,Feed::Coin})
    {
        V.Source=F;
        double Previous=0.;
        for (int Gain:{1,2,3})
        {
            V.Gain=Gain;
            const auto Clip=Inspect(V,Phase::Trial,Music);
            const double Level=Rms(Clip,0,StartMs,EndMs);
            assert(Level>Previous);
            Previous=Level;
            if (Gain>V.Need()) assert(Peak(Clip)<12000);
        }
        V.Gain=V.Need();
        Live.insert(Inspect(V,Phase::Live,Music));
        Inspect(V,Phase::Review,Music);
    }
    assert(Live.size()==4);
}
