// «На спор». Проверяем настоящее продвижение часов, включая нули на стыках.
#include "../Source/Posadka35/PosadkaKeysLines.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 2;
    using namespace PosadkaStory;
    std::puts("hz,step,kept,sampled,key,frame,start_s,skip_samples,voice_ms,margin_ms");
    unsigned Late=0;
    for (int Hz:{30,60,120}) for (bool Float:{false,true})
    for (auto Mix:{Job::Kept,Job::Broken}) for (bool Ring:{false,true})
    {
        const double Dt=Float ? double(1.f/Hz):1./Hz;
        Encore R;
        Keys::Cursor Track;
        R.Start(Hero::Tsarev,Mix,false);
        int Count=0,Frame=0;
        const int Starts[]={0,32,64,140},Ends[]={32,64,94,160};
        while (R.Open())
        {
            const auto At=Keys::Select({}, {},R,{},false,false);
            if (Track.Change(At) && At.Part)
            {
                assert(Count<4);
                const auto& Part=*At.Part;
                assert(std::string_view(Part.Speaker)==Name(R.Speaker()));
                std::ifstream File(std::filesystem::path(Argv[1])/(std::string(Part.Key)+".pcm"),std::ios::binary);
                const std::vector<uint8_t> Data(std::istreambuf_iterator<char>(File),{});
                const auto Queue=Keys::Render(At,Data.data(),Data.size());
                const auto Skip=size_t(At.Elapsed*Keys::Rate);
                const int Expected=Starts[Count]*Hz/10;
                const double Span=(Ends[Count]-Starts[Count])*100.;
                assert(!Queue.empty() && Queue.size()==2*(Data.size()-Skip));
                const double Duration=1000.*Data.size()/Keys::Rate;
                assert(Span>=Duration);
                Late+=Frame!=Expected || Skip!=0;
                std::printf("%d,%s,%d,%d,%s,%d,%.8f,%zu,%.3f,%.3f\n",
                    Hz,Float ? "float":"double",Mix==Job::Kept,Ring,Part.Key,Frame,R.Time,Skip,Duration,Span-Duration);
                ++Count;
            }
            assert(!Track.Change(At));
            if (Frame>=94*Hz/10 && Frame<140*Hz/10 && At.Part) ++Late;
            if (Frame==10*Hz) assert(R.Sampled==Ring);
            R.Advance(Dt,Ring && R.Window(),false,false);
            ++Frame;
        }
        assert(Frame==16*Hz && Count==4);
    }
    if (Late) std::fprintf(stderr,"Off-grid events: %u\n",Late);
    return Late ? 1:0;
}
