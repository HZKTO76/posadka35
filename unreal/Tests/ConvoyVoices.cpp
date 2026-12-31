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
    assert(argc==3);
    std::ofstream Next(argv[2]);
    Next<<"[\n";
    int Count=0;
    for (const auto& L:Session)
    {
        if (Count++) Next<<",\n";
        Next<<"  {\"key\": \""<<L.Key<<"\", \"speaker\": \""<<L.Actor
            <<"\", \"text\": \""<<L.Text<<"\", \"limit_ms\": "<<L.LimitMs<<"}";
        const auto* Base=Find(L.When);
        assert(Base);
        if (&L==Intro(L.When)) assert(L.StartMs+L.LimitMs<=Base->StartMs);
        else assert(L.StartMs==Base->StartMs && L.LimitMs==Base->LimitMs);
        const auto Take=Load(L);
        if (!Take.empty())
        {
            auto Dest=PosadkaSoundcheck::Foley::Sound(L.When);
            assert(Mix(Dest,L,Take.data(),Take.size()));
        }
    }
    Next<<"\n]\n";
    assert(Count==10 && Next.good());
    for (int Driver:{1,2}) for (bool Known:{true,false})
    {
        for (const auto& L:Lines)
        {
            const auto E=L.When;
            const auto* Alt=Reply(E,Driver,Known);
            if (E==Event::Swap) assert(Alt==&Session[Driver-1]);
            if (E==Event::Breakdown) assert(bool(Alt)==Known);
            bool Used=false;
            int Seen=0;
            // Короткий импульс в памяти проверяет адресата и точку входа без синтеза.
            const auto Check=Render(E,Driver,Known,Used,[&](auto& Out,const Line& Part)
            {
                ++Seen;
                std::vector<uint8_t> Test(4800);
                Test[501]=16;
                return Mix(Out,Part,Test.data(),Test.size());
            });
            assert(Used==bool(Alt) && Seen==1+int(Intro(E)!=nullptr));
            const auto Bed=PosadkaSoundcheck::Foley::Sound(E);
            assert(Check.size()==Bed.size() && Check!=Bed);
            const auto Empty=Render(E,Driver,Known,Used,[](auto&,const Line&){return false;});
            assert(!Used && Empty==Bed);
            const auto Fallback=Render(E,Driver,Known,Used,[](auto& Out,const Line& Part)
            {
                if (Part.Key[0]=='m') return false;
                const auto Take=Load(Part);
                return Mix(Out,Part,Take.data(),Take.size());
            });
            assert(!Used && Fallback!=Bed);
            // Частичная поставка. Для обоих водителей проверяем настоящие
            // файлы, включая реплику до ответа и запасной архивный дубль.
            auto Expected=Fallback;
            bool Replaced=false;
            if (Alt)
            {
                const auto Take=Load(*Alt);
                if (!Take.empty())
                {
                    Expected=Bed;
                    assert(Mix(Expected,*Alt,Take.data(),Take.size()));
                    Replaced=true;
                }
            }
            if (const auto* Short=Intro(E))
            {
                const auto Take=Load(*Short);
                if (!Take.empty()) assert(Mix(Expected,*Short,Take.data(),Take.size()));
            }
            const auto Actual=Play(E,Driver,Known,Used);
            assert(Used==Replaced && Actual==Expected);
            for (const auto Sample:Actual) assert(std::abs(int(Sample))<32767);
        }
    }
    std::ofstream Sheet(argv[1]);
    Sheet<<"[\n";
    std::puts("key,speaker,offset_ms,samples_24k,peak_out,voice_delta_rms,saturated");
    int N=0;
    for (int I=0;I<=int(Event::Finish);++I)
    {
        const auto E=Event(I);
        // CSV описывает именно семь архивных записей. Не мерить по их
        // границам новый, иногда более длинный ответ или вступление по рации.
        const auto Bed=PosadkaSoundcheck::Foley::Sound(E);
        bool Used=false;
        const auto Mixed=Render(E,1,false,Used,[](auto& Out,const Line& Part)
        {
            if (Part.Key[0]=='m') return false;
            const auto Take=Load(Part);
            return Mix(Out,Part,Take.data(),Take.size());
        });
        assert(!Used);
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
