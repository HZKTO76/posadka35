// Маски надписей гаража. Размеры глифов и кернинг в целых пикселях исходной сетки.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace PosadkaType
{
inline constexpr int Faces=6, MaxLength=18;
inline constexpr std::u32string_view Extra=U"Ёё«»№–—…₽£€•°×±©®™“”‘’→←↑↓★✓♥∞ІіЇїЄєҐґЎў";

inline const char* Label(int Style)
{
    constexpr const char* Names[]={"Плотный","Гоночный","Курсив","Тонкий","Печатный","Строгий"};
    return Style>=0 && Style<Faces ? Names[Style] : "";
}

inline constexpr bool Allowed(unsigned Codepoint)
{
    return (Codepoint>=32 && Codepoint<=126) || (Codepoint>=0x410 && Codepoint<=0x44f) ||
           Extra.find(char32_t(Codepoint))!=std::u32string_view::npos;
}

namespace Detail
{
struct Line
{
    std::array<unsigned,MaxLength> Codes{};
    int Count=0;
};

inline bool Decode(std::string_view Text,Line& Out)
{
    if (Text.empty() || Text.size()>3*MaxLength) return false;
    bool HasInk=false;
    for (std::size_t I=0;I<Text.size();)
    {
        if (Out.Count==MaxLength) return false;
        const auto First=static_cast<unsigned char>(Text[I++]);
        unsigned Code=First;
        if (First>=128)
        {
            // У поддерживаемых символов максимум три байта UTF-8.
            if (First<0xc2 || First>=0xf0) return false;
            const int More=First<0xe0 ? 1 : 2;
            Code&=More==1 ? 31u : 15u;
            for (int J=0;J<More;++J)
            {
                if (I==Text.size()) return false;
                const auto B=static_cast<unsigned char>(Text[I++]);
                if ((B&0xc0)!=0x80) return false;
                Code=Code*64+(B&63);
            }
            if (More==2 && Code<0x800) return false;
        }
        if (!Allowed(Code)) return false;
        Out.Codes[Out.Count++]=Code;
        HasInk|=Code!=32;
    }
    return HasInk;
}
}

inline bool Valid(std::string_view Text)
{
    Detail::Line Value;
    return Detail::Decode(Text,Value);
}

class Font
{
    struct Glyph
    {
        unsigned Code;
        int Left,Top,W,H,Advance;
        std::size_t Start,Bytes;
    };
    struct Pair { unsigned Key; int Delta; };
    struct Face { std::vector<Glyph> Glyphs; std::vector<Pair> Pairs; };
    struct Mark { const Glyph* Shape; int X; };
    struct Bounds
    {
        std::array<Mark,MaxLength> Marks{};
        int Count=0, X=0, Y=0, W=0, H=0;
    };
    std::array<Face,Faces> Styles;
    std::vector<std::uint8_t> Bytes;

    static unsigned Short(const std::uint8_t* P) { return unsigned(P[0])+(unsigned(P[1])<<8); }
    static unsigned Long(const std::uint8_t* P) { return Short(P)+(Short(P+2)<<16); }
    static int Signed(const std::uint8_t* P)
    {
        const int N=int(Short(P));
        return N<32768 ? N : N-65536;
    }

    // При загрузке проверяем все серии, при выводе распаковываем только нужные.
    static bool Unpack(const std::uint8_t* P,const Glyph& G,std::uint8_t* Output)
    {
        int N=0;
        for (std::size_t I=0;I<G.Bytes;)
        {
            const int Op=P[I++];
            const int Run=Op<128 ? Op+1 : Op<192 ? Op-127 : Op-191;
            if (N+Run>G.W*G.H) return false;
            if (Op>=192)
            {
                if (I+Run>G.Bytes) return false;
                if (Output) std::copy_n(P+I,Run,Output+N);
                I+=Run;
            }
            else if (Output) std::fill_n(Output+N,Run,Op<128 ? 0 : 255);
            N+=Run;
        }
        return N==G.W*G.H;
    }

    bool Parse(const std::uint8_t* Data,std::size_t Size)
    {
        constexpr unsigned Count=95+64+unsigned(Extra.size());
        if (!Data || Size<16 || Size>4*1024*1024 ||
            std::string_view(reinterpret_cast<const char*>(Data),4)!="P35L" ||
            Long(Data+4)!=1 || Long(Data+8)!=Faces || Long(Data+12)!=Count) return false;
        std::size_t Offset=16;
        for (auto& F : Styles)
        {
            if (Size-Offset<2) return false;
            const unsigned KernCount=Short(Data+Offset);
            Offset+=2;
            F.Glyphs.reserve(Count);
            for (unsigned I=0;I<Count;++I)
            {
                if (Size-Offset<16) return false;
                const auto* P=Data+Offset;
                Offset+=16;
                const Glyph G{Short(P),Signed(P+2),Signed(P+4),int(Short(P+6)),int(Short(P+8)),
                              int(Short(P+10)),Offset,Long(P+12)};
                if (!Allowed(G.Code) || (I && F.Glyphs.back().Code>=G.Code) ||
                    G.Advance<1 || G.Advance>512 || G.W>512 || G.H>512 ||
                    std::abs(G.Left)>512 || std::abs(G.Top)>512 || G.Bytes>Size-Offset ||
                    (G.Code==32 ? G.W || G.H || G.Bytes : !G.W || !G.H) ||
                    !Unpack(Data+Offset,G,nullptr)) return false;
                F.Glyphs.push_back(G);
                Offset+=G.Bytes;
            }
            if (KernCount>Count*Count || Size-Offset<KernCount*6u) return false;
            F.Pairs.reserve(KernCount);
            for (unsigned I=0;I<KernCount;++I)
            {
                const unsigned A=Short(Data+Offset), B=Short(Data+Offset+2), Key=(A<<16)|B;
                const int K=Signed(Data+Offset+4);
                if (!Allowed(A) || !Allowed(B) || std::abs(K)>256 || (I && F.Pairs.back().Key>=Key))
                    return false;
                F.Pairs.push_back({Key,K});
                Offset+=6;
            }
        }
        if (Offset!=Size) return false;
        Bytes.assign(Data,Data+Size);
        return true;
    }

    bool Layout(std::string_view Text,int Style,Bounds& B) const
    {
        Detail::Line Line;
        if (!Ready() || Style<0 || Style>=Faces || !Detail::Decode(Text,Line)) return false;
        const auto& F=Styles[Style];
        int Pen=0,Right=0,Bottom=0;
        for (int I=0;I<Line.Count;++I)
        {
            const unsigned Code=Line.Codes[I];
            if (I)
            {
                const unsigned Key=(Line.Codes[I-1]<<16)|Code;
                const auto K=std::lower_bound(F.Pairs.begin(),F.Pairs.end(),Key,
                    [](const Pair& P,unsigned V){ return P.Key<V; });
                if (K!=F.Pairs.end() && K->Key==Key) Pen+=K->Delta;
            }
            const auto G=std::lower_bound(F.Glyphs.begin(),F.Glyphs.end(),Code,
                [](const Glyph& Shape,unsigned V){ return Shape.Code<V; });
            if (G==F.Glyphs.end() || G->Code!=Code) return false;
            if (G->W)
            {
                const int X=Pen+G->Left;
                B.X=B.Count ? std::min(B.X,X) : X;
                B.Y=B.Count ? std::min(B.Y,G->Top) : G->Top;
                Right=B.Count ? std::max(Right,X+G->W) : X+G->W;
                Bottom=B.Count ? std::max(Bottom,G->Top+G->H) : G->Top+G->H;
                B.Marks[B.Count++]={&*G,X};
            }
            Pen+=G->Advance;
        }
        B.W=Right-B.X;
        B.H=Bottom-B.Y;
        return B.W>0 && B.H>0 && B.W*B.H<=4*1024*1024;
    }

    // При уменьшении усредняем всё пятно пикселя. При увеличении интерполируем
    // соседние значения покрытия. У каждой оси своя шкала, поля по 1/32 стороны.
    static void Scale(const std::uint8_t* Src,int N,int Stride,std::uint8_t* Dest,int M,int Pitch)
    {
        const double Step=double(N)*16./(15.*M);
        for (int I=0;I<M;++I)
        {
            const double Center=(I+.5-M/32.)*Step;
            if (Center<0 || Center>=N) continue;
            const double Size=std::max(1.,Step);
            const double Start=Center-.5*Size, End=Center+.5*Size;
            double Sum=0;
            for (int J=std::max(0,int(Start));J<N && J<End;++J)
                Sum+=Src[J*Stride]*(std::min(End,J+1.)-std::max(Start,double(J)));
            Dest[I*Pitch]=std::uint8_t(std::min(255.,Sum/Size+.5));
        }
    }

public:
    bool Load(const std::uint8_t* Data,std::size_t Size)
    {
        Font NewFont;
        if (!NewFont.Parse(Data,Size)) return false;
        *this=std::move(NewFont);
        return true;
    }
    bool Ready() const { return !Bytes.empty(); }
    double Aspect(std::string_view Text,int Style) const
    {
        Bounds B;
        return Layout(Text,Style,B) ? double(B.W)/B.H : 0.;
    }
    std::vector<std::uint8_t> Raster(std::string_view Text,int Style,int Width=512,int Height=512) const
    {
        Bounds B;
        if (Width<=0 || Height<=0 || Width>4096 || Height>4096 || Width*Height>4194304 ||
            !Layout(Text,Style,B)) return {};
        std::vector<std::uint8_t> Ink(B.W*B.H), Mask;
        for (int I=0;I<B.Count;++I)
        {
            const auto& M=B.Marks[I];
            const auto& G=*M.Shape;
            Mask.resize(G.W*G.H);
            if (!Unpack(Bytes.data()+G.Start,G,Mask.data())) return {};
            for (int Y=0;Y<G.H;++Y)
            {
                auto* Row=Ink.data()+(G.Top-B.Y+Y)*B.W+(M.X-B.X);
                for (int X=0;X<G.W;++X)
                {
                    const int A=Mask[Y*G.W+X];
                    Row[X]=std::uint8_t(A+((255-A)*Row[X]+127)/255);
                }
            }
        }
        std::vector<std::uint8_t> Temp(Width*B.H), Result(Width*Height);
        for (int Y=0;Y<B.H;++Y)
            Scale(Ink.data()+Y*B.W,B.W,1,Temp.data()+Y*Width,Width,1);
        for (int X=0;X<Width;++X)
            Scale(Temp.data()+X,B.H,Width,Result.data()+X,Height,Width);
        return Result;
    }
};
}
