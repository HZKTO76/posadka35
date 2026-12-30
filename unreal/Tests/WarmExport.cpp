// Три варианта показа с одинаковой сеткой ввода. Экспорт в P35M и WALK.
#include "StarletCast.h"
#include "WarmReview.h"
#include "PosadkaWarmSet.h"
#include "PosadkaWarmKasper.h"
#include "PosadkaWarmProps.h"
#include "PosadkaWarmSound.h"
#include <algorithm>

int main(int argc,char** argv)
{
    if (argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaWarm;
    const fs::path Out=argv[4];
    const int Plan=std::atoi(argv[5]);
    const double T=std::atof(argv[6]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"warm0.p35");
        int Id=1;
        for (const auto& P:X::Props::Objects())
            Prop(P,Out/("warm"+std::to_string(Id++)+".p35"));
        PosadkaSound::Master Song;
        std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
        std::vector<uint8_t> Source(Song.Bytes);
        assert(In.read(reinterpret_cast<char*>(Source.data()),Song.Bytes));
        assert(In.peek()==EOF && Song.Load(Source.data(),Song.Bytes));
        auto N=WarmReview::Start(Plan);
        const int Frames=24*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"warm.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Warm;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound(),&Song);
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Who(),V.Line());
            WarmReview::Next(N,Plan,I,120);
        }
        assert(N.Warm.Ready() && N.Warm.Pick==Plan);
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=WarmReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    PosadkaRig::Model Guest;
    Load(Guest,fs::path(argv[3])/"runtime/kasper_melange.rig");
    assert(PosadkaKasper::FitTongue(Guest));
    Bones B{};
    const auto E=X::Kasper(Guest,N.Warm,B.data());
    std::ofstream File(Out/"kasper.bin",std::ios::binary);
    File.exceptions(std::ios::failbit | std::ios::badbit);
    File.write("WALK",4);
    for (int L=0;L<PosadkaRig::LayerCount;++L)
    {
        const auto& Part=Guest.Parts[L];
        using PosadkaRig::Vec;
        PosadkaRig::Skin(Part,B.data(),E.Closed,[&](size_t I,Vec P,Vec Normal,Vec)
        {
            E.Shape(L,Part.Rest[I],P);
            const float Vertex[]={P.X,P.Y,P.Z,Normal.X,Normal.Y,Normal.Z};
            File.write(reinterpret_cast<const char*>(Vertex),sizeof(Vertex));
        });
    }
    Frame(N);
}
