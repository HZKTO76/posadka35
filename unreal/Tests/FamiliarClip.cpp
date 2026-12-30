// Сверяем каждый звуковой переход с TickFamiliar. Изменение камеры,
// речевое сведение и микшер устройства сюда не входят.
#include "PosadkaFamiliarMix.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv)
{
    using namespace PosadkaFamiliar;
    assert(argc==3);
    PosadkaSound::Master Track;
    std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    std::vector<uint8_t> Source(Track.Bytes);
    assert(In.read(reinterpret_cast<char*>(Source.data()),Track.Bytes));
    assert(In.peek()==EOF && Track.Load(Source.data(),Track.Bytes));
    std::ifstream Csv(argv[1]);
    std::ofstream Raw(argv[2],std::ios::binary);
    std::string Row;
    assert(std::getline(Csv,Row));
    std::vector<int16_t> Clip;
    size_t Pos=0;
    int Changes=0,At=0;
    while (std::getline(Csv,Row))
    {
        std::replace(Row.begin(),Row.end(),',',' ');
        std::istringstream Line(Row);
        Call V;
        int Frame,Lead,PhaseIndex;
        std::string Key,S;
        bool Played;
        assert(Line>>Frame>>Key>>Lead>>Played>>PhaseIndex>>V.T>>V.First>>V.Pick>>V.Relay>>V.Late>>V.Retry>>S);
        assert(Frame==At++ && Lead==1+(Frame>=444));
        V.Now=Phase(PhaseIndex);
        Reading B;assert(B.Decode(S));
        if (Played)
        {
            Clip=Signal(V,B,&Track);
            assert(!Clip.empty());
            Pos=0;++Changes;
        }
        int16_t Part[1600]{};
        const auto Length=std::min<size_t>(1600,Clip.size()-Pos);
        if (Length) std::copy_n(Clip.data()+Pos,Length,Part);
        Pos+=Length;
        Raw.write(reinterpret_cast<const char*>(Part),sizeof(Part));
        if (B.Page==32 && Frame%5==0)
            std::cout<<PhaseIndex<<' '<<V.T<<' '<<V.First<<' '<<V.Pick<<' '<<V.Relay<<' '
                     <<V.Late<<' '<<V.Retry<<' '<<S<<'\n';
    }
    assert(At==960 && Changes==7 && Raw && Raw.tellp()==16*48000*4);
}
