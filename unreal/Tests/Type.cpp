// ./Type [fonts.p35font] [--sheet styles.pgm]
#include "../Source/Posadka35/PosadkaType.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace PosadkaType;
using Mask=std::vector<std::uint8_t>;

static std::string Character(unsigned Cp)
{
    if (Cp<128) return {char(Cp)};
    if (Cp<2048) return {char(192|(Cp>>6)),char(128|(Cp&63))};
    return {char(224|(Cp>>12)),char(128|((Cp>>6)&63)),char(128|(Cp&63))};
}

static void Strings()
{
    static_assert(Faces==6 && MaxLength==18);
    for (auto T:{"Харовск 35","Ёжик — №1","«Царёв»","  A  5   ","№№№№№№№№№№№№№№№№№№","123456789012345678"})
        assert(Valid(T));
    for (auto T:{"","      ","А\nБ","А\tБ","№№№№№№№№№№№№№№№№№№№","1234567890123456789","🛞",
                 "\x80","\xc0\xaf","\xe0\x81\x81","\xed\xa0\x80","\xd0","\xe2\x82","\xd0!","\xff","\x7f"})
        assert(!Valid(T));
    assert(!Valid(std::string_view("A\0Б",4)));
    for (unsigned C=32;C<127;++C) assert(Allowed(C));
    for (unsigned C=0x410;C<=0x44f;++C) assert(Allowed(C));
    assert(Allowed(U'Ё') && Allowed(U'ё') && Allowed(U'№') && Allowed(U'—'));
    assert(!Allowed(0) && !Allowed(0xd800) && !Allowed(0x110000));
}

static void FontChecks(Font& F,const Mask& Bytes)
{
    assert(!F.Ready() && F.Raster("Тест",1).empty());
    assert(!F.Load(nullptr,Bytes.size()));
    assert(!F.Load(Bytes.data(),Bytes.size()-1));
    assert(!F.Ready());
    {
        auto Own=Bytes;
        assert(F.Load(Own.data(),Own.size()));
        std::fill(Own.begin(),Own.end(),0);
    }
    const auto Expected=F.Raster("Ёж — 35",0);
    assert(F.Ready() && Expected.size()==512*512);
    for (int Index:{0,4,8,12,18,26,34,40,46})
    {
        auto Bad=Bytes;
        Bad[Index]^=128;
        assert(!F.Load(Bad.data(),Bad.size()));
    }
    auto ExtraByte=Bytes;
    ExtraByte.push_back(0);
    assert(!F.Load(ExtraByte.data(),ExtraByte.size()));
    assert(F.Raster("Ёж — 35",0)==Expected);
    for (auto Bad:{""," ","\n","1234567890123456789"})
        assert(!F.Aspect(Bad,0) && F.Raster(Bad,0).empty());
    for (int I:{-1,Faces})
        assert(!*Label(I) && !F.Aspect("A",I) && F.Raster("A",I).empty());
    assert(F.Raster("0",0,0,128).empty());
    assert(F.Raster("0",0,512,-1).empty());
    assert(F.Raster("0",0,32767,32767).empty());
}

static void Glyphs(const Font& F)
{
    int Count=0;
    for (unsigned Cp=32;Cp<=0xffff;++Cp)
    {
        if (!Allowed(Cp)) continue;
        ++Count;
        if (Cp==32) continue;
        const auto Code=Character(Cp);
        for (int Style=0;Style<Faces;++Style)
        {
            assert(Valid(Code) && F.Aspect(Code,Style)>0.);
            const auto A=F.Raster(Code,Style,72,48);
            assert(A.size()==72*48 && *std::max_element(A.begin(),A.end())>60);
        }
    }
    assert(Count==199);
    std::array<Mask,Faces> Samples;
    for (int I=0;I<Faces;++I)
    {
        const double Ratio=F.Aspect("ХАРОВСК 35",I);
        auto& Sample=Samples[I];
        Sample=F.Raster("ХАРОВСК 35",I);
        assert(Ratio>5. && Ratio<10. && Sample.size()==512*512);
        assert(F.Aspect("А А",I)>F.Aspect("АА",I));
        assert(F.Raster("Ёё",I)!=F.Raster("Ее",I));
        assert(F.Raster("  Низко  ",I)==F.Raster("Низко",I));
        for (int J=0;J<I;++J) assert(Samples[J]!=Sample);
        int AA=0;
        for (int Y=0;Y<512;++Y) for (int X=0;X<512;++X)
        {
            const auto Value=Sample[Y*512+X];
            if (X<16 || X>=496 || Y<16 || Y>=496) assert(!Value);
            if (Value && Value!=255) ++AA;
        }
        assert(AA>1000);
        // Без stroke_filled в первых двух стилях остаётся только полый контур.
        if (I<2) assert(std::count_if(Sample.begin(),Sample.end(),[](int A){return A>=240;})>90000);
        std::cout<<Label(I)<<" aspect="<<Ratio<<" antialias="<<AA<<"\n";
    }
}

// Тот же Raster, что в редакторе, с восстановленными пропорциями слоя.
static void Sheet(const Font& F,const char* Path)
{
    constexpr int W=1520,H=672;
    Mask Pixels(W*H,19);
    for (int I=0;I<Faces;++I)
    {
        const auto Place=[&](int X,int Width,std::string_view Text,int Size)
        {
            const auto Aspect=F.Aspect(Text,I);
            const int N=std::min(Width,int(std::round(Aspect*Size))), M=int(std::round(N/Aspect));
            const auto A=F.Raster(Text,I,N,M);
            for (int Y=0;Y<M;++Y) for (int J=0;J<N;++J)
                Pixels[(I*112+(112-M)/2+Y)*W+X+J]=std::uint8_t(19+A[Y*N+J]*226/255);
        };
        Place(16,190,Label(I),32);
        Place(224,650,"ХАРОВСК 35",75);
        Place(901,600,"«Ёлка» — №1 ★",72);
    }
    std::ofstream Out(Path,std::ios::binary);
    Out<<"P5\n"<<W<<" "<<H<<"\n255\n";
    Out.write(reinterpret_cast<const char*>(Pixels.data()),std::streamsize(Pixels.size()));
    Out.close();
    assert(Out);
}

int main(int Argc,char** Argv)
{
    assert(Argc<=2 || (Argc==4 && std::string_view(Argv[2])=="--sheet"));
    std::ifstream In(Argc>=2 ? Argv[1] : "unreal/Content/PosadkaData/runtime/fonts.p35font",std::ios::binary);
    const Mask Raw((std::istreambuf_iterator<char>(In)),{});
    assert(!Raw.empty() && Raw.size()<=4*1024*1024);
    Font F;
    Strings();
    FontChecks(F,Raw);
    Glyphs(F);
    if (Argc==4) Sheet(F,Argv[3]);
    std::cout<<"P35L OK, "<<Raw.size()<<" bytes, "<<Faces<<" faces, 199 glyphs per face\n";
}
