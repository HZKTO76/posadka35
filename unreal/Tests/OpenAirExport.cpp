// №48. Экспорт реальных поз и действий в P35M / P35H. Вне UE.
#include "StarletCast.h"
#include "OpenAirReview.h"
#include "PosadkaOpenAirSet.h"
#include "PosadkaOpenAirLines.h"
#include <string_view>

int main(int argc,char** argv)
{
    if (argc!=7 && argc!=8) return 2;
    using namespace StarletReview;
    namespace X=PosadkaOpenAir;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"openair0.p35");
        Prop(X::Set::Stand(false),Out/"openair1.p35");
        Prop(X::Set::Stand(true),Out/"openair2.p35");
        Prop(X::Set::Coin(),Out/"openair3.p35");
        Prop(X::Set::Strap(),Out/"openair4.p35");
        PosadkaSound::Master Music;
        if (std::string_view(argv[6])!="-")
        {
            std::ifstream Song(argv[6],std::ios::binary);
            std::vector<uint8_t> Data(Music.Bytes);
            if (!Song.read(reinterpret_cast<char*>(Data.data()),Music.Bytes) || Song.peek()!=EOF ||
                !Music.Load(Data.data(),Music.Bytes)) return 3;
        }
        // Аргумент после мастера — каталог Voices/48. Сохраняем субтитры
        // и фон, если дубля нет, как в PosadkaOpenAirLines.cpp.
        const auto Voice=[&](auto& Bed,const X::Dialogue::Line& L)
        {
            if (argc!=8) return false;
            const auto File=fs::path(argv[7])/(std::string(L.Part.Key)+".pcm");
            std::ifstream Stream(File,std::ios::binary|std::ios::ate);
            const auto Bytes=std::streamoff(Stream.tellg());
            if (!Stream || Bytes<4800 || Bytes>48*X::Dialogue::Limit || Bytes%2) return false;
            std::vector<uint8_t> Raw(static_cast<size_t>(Bytes));
            Stream.seekg(0);
            return Stream.read(reinterpret_cast<char*>(Raw.data()),Bytes) &&
                X::Dialogue::Overlay(Bed,L,Raw.data(),Raw.size());
        };
        auto N=OpenAirReview::Start(Plan);
        const int Frames=36*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"openair.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,hits,deal,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Concert;
            if (Prev!=V.Now && (V.Audible() || V.Now==X::Phase::Review))
            {
                const auto Cue=X::Dialogue::Render(V,&Music,Voice);
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Hits,V.Deal,V.Who(),V.Line());
            OpenAirReview::Next(N,Plan,I,120);
        }
        assert(N.Concert.Ready() && N.Concert.Pick==(Plan==2 ? 1:2));
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=OpenAirReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
