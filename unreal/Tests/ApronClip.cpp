// №73. План 1, фон без голосов, включая предоставленный игровой мастер r02.
#include "PosadkaApronSound.h"
#include "StarletCast.h"
#include "ApronReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string_view>

int main(int argc,char** argv)
{
    using namespace PosadkaApron;
    static_assert(std::endian::native==std::endian::little);
    const bool Reaction=argc==3 && std::string_view(argv[2])=="--reaction";
    if (argc!=2 && !Reaction) return 2;
    PosadkaSound::Master Music;
    std::ifstream File(argv[1],std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    if (!File || Bytes.size()!=Music.Bytes || !Music.Load(Bytes.data(),int(Bytes.size())) || !Music.Ready()) return 3;
    const auto Write=[&](double At,Phase Expected,int Millis)
    {
        const auto V=ApronReview::At(1,At).Apron;
        assert(V.Now==Expected && !V.Audible());
        const auto End=ApronReview::At(1,At+.001*Millis-1./120.).Apron;
        assert(End.Now==Expected);
        if (Reaction && Expected==Phase::Call)
            assert(V.Part()==1 && End.Part()==3 && End.Audible());
        else
            assert(End.Part()==V.Part() && !End.Audible());
        if (Expected==Phase::Cut) assert(std::abs(V.RunoutSeconds-1.2)<1.e-6);
        const auto Samples=Foley::Sound(V,&Music);
        assert((Samples!=Foley::Sound(V))==(V.Now==Phase::Signal || V.Now==Phase::Cut));
        const auto Offset=size_t(std::lround(V.T*48000))*2;
        const size_t Count=size_t(Millis)*48*2;
        assert(Offset+Count<=Samples.size());
        int Peak=0;
        for (size_t I=Offset;I<Offset+Count;++I) Peak=std::max(Peak,std::abs(int(Samples[I])));
        assert(Peak>0 && Peak<32767);
        if (std::fwrite(Samples.data()+Offset,sizeof(int16_t),Count,stdout)!=Count) std::abort();
    };
    Write(8.,Phase::Signal,1200);
    Write(9.2,Phase::Cut,1200);
    if (Reaction)
        Write(21.6,Phase::Call,7200);
    else
    {
        Write(18.,Phase::Turn,1200);
        Write(21.6,Phase::Call,1500);
        Write(38.85,Phase::After,1500);
    }
    return std::fflush(stdout)!=0;
}
