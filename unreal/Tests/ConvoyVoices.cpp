// Из unreal/. Проверяет все игровые дубли и выгружает лист диалогов.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include "ConvoyDub.h"

int main(int argc,char** argv)
{
    using namespace PosadkaConvoy::Dialogue;
    assert(argc==2);
    std::ofstream Sheet(argv[1]);
    Sheet<<"[\n";
    std::puts("key,speaker,offset_ms,samples_24k,peak_out,voice_delta_rms,saturated");
    int N=0;
    for (int I=0;I<=int(Event::Finish);++I)
    {
        const auto E=Event(I);
        const auto Bed=PosadkaSoundcheck::Foley::Sound(E),Mixed=Play(E);
        assert(Bed.size()==Mixed.size());
        if (E==Event::Signal) {assert(!Find(E) && Bed==Mixed);continue;}
        const auto& L=*Find(E);
        assert(L.When==E && (L.StartMs+L.LimitMs)*96<=int(Bed.size()));
        auto Take=Load(L);
        auto Original=Bed;
        assert(!Mix(Original,L,nullptr,Take.size()));
        for (size_t Size:{size_t(0),size_t(48*99),Take.size()-1,size_t(48*L.LimitMs+2)})
            assert(!Mix(Original,L,Take.data(),Size));
        assert(Original==Bed);
        Original.resize(96*L.StartMs+Take.size()*2-2);
        assert(!Mix(Original,L,Take.data(),Take.size()));
        int Peak=0,Clipped=0;
        const size_t First=96*L.StartMs;
        double Energy=0.;
        for (size_t J=0;J<Bed.size();++J)
        {
            const int D=Mixed[J]-Bed[J];
            if (J<First || J>=First+Take.size()*2) assert(!D);
            Energy+=double(D)*D;
            Peak=std::max(Peak,std::abs(int(Mixed[J])));
            if (std::abs(int(Mixed[J]))>=32767) ++Clipped;
        }
        const double Rms=std::sqrt(Energy/(2*Take.size()));
        assert(!Clipped && Rms>750. && Rms<9000.);
        std::printf("%s,%s,%d,%zu,%d,%.1f,%d\n",L.Key,L.Actor,L.StartMs,Take.size()/2,Peak,Rms,Clipped);
        if (N++) Sheet<<",\n";
        Sheet<<"  {\"key\": \""<<L.Key<<"\", \"speaker\": \""<<L.Actor
             <<"\", \"text\": \""<<L.Text<<"\", \"limit_ms\": "<<L.LimitMs<<"}";
    }
    Sheet<<"\n]\n";
    assert(N==7 && Sheet.good());
}
