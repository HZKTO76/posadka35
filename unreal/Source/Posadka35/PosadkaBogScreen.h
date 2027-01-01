// ЖК-панель. Отдельные неизменяемые секции вместо перезаписи вершин на каждом кадре.
#pragma once
#include "PosadkaBogStage.h"
#include "PosadkaBogSet.h"
#include "PosadkaBogDesk.h"
#include <string_view>

namespace PosadkaBog
{
namespace Display
{
using PosadkaStory::Handset::Finish;
constexpr Finish Blue{0x4c9bc2,.73f,0.f},White{0xe0fdff,.71f,0.f},Cyan{0x26eeb0,.66f,0.f},
    Red{0xff4431,.67f,0.f},Rule{0x12344b,.68f,0.f},Gold{0xffbb41,.71f,0.f};

inline void Bar(Mesh& M,double X,double Y,double Z,double W,double H,Finish F)
{
    const auto K=Mesh::Index(M.Vertices.size());
    M.Add({X,Y-W*.5,Z-H*.5},{-1.,0.,0.},F);
    M.Add({X,Y+W*.5,Z-H*.5},{-1.,0.,0.},F);
    M.Add({X,Y+W*.5,Z+H*.5},{-1.,0.,0.},F);
    M.Add({X,Y-W*.5,Z+H*.5},{-1.,0.,0.},F);
    M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K,K+2,K+3});
}

// Семь строк на символ, смежные пиксели объединены в полосы.
inline std::array<int,7> Glyph(char32_t C)
{
    switch (C)
    {
    case U'А':return {14,17,17,31,17,17,17};
    case U'Б':return {31,16,16,30,17,17,30};
    case U'В':return {30,17,17,30,17,17,30};
    case U'Г':return {31,16,16,16,16,16,16};
    case U'Д':return {7,9,9,9,9,31,17};
    case U'Е':return {31,16,16,30,16,16,31};
    case U'Ё':return {10,0,31,16,30,16,31};
    case U'З':return {14,17,1,6,1,17,14};
    case U'И':return {17,17,19,21,25,17,17};
    case U'К':return {17,18,20,24,20,18,17};
    case U'Л':return {15,9,9,9,9,9,17};
    case U'М':return {17,27,21,21,17,17,17};
    case U'Н':return {17,17,17,31,17,17,17};
    case U'О':return {14,17,17,17,17,17,14};
    case U'П':return {31,17,17,17,17,17,17};
    case U'Р':return {30,17,17,30,16,16,16};
    case U'С':return {14,17,16,16,16,17,14};
    case U'Т':return {31,4,4,4,4,4,4};
    case U'У':return {17,17,17,15,1,17,14};
    case U'Х':return {17,17,10,4,10,17,17};
    case U'Ц':return {18,18,18,18,18,31,1};
    case U'Ь':return {16,16,16,30,17,17,30};
    case U'Ю':return {18,21,21,29,21,21,18};
    case U'Я':return {15,17,17,15,5,9,17};
    case U'3':return {30,1,1,14,1,1,30};
    case U'5':return {31,16,16,30,1,1,30};
    case U'/':return {1,1,2,4,8,16,16};
    default:return {};
    }
}
inline void Caption(Mesh& M,double Y,double Z,double Pitch,std::u32string_view S,Finish F)
{
    for (char32_t C:S)
    {
        int Line=0;
        for (int Row:Glyph(C))
        {
            for (int I=0;I<5;)
            {
                if (!(Row&(16>>I))) {++I;continue;}
                const int A=I;
                while (I<5 && (Row&(16>>I))) ++I;
                Bar(M,25.91,Y+Pitch*(A+I-5)*.5,Z+Pitch*(3-Line),Pitch*(I-A),Pitch,F);
            }
            ++Line;
        }
        Y+=Pitch*6.5;
    }
}
}
inline Mesh Part(int J)
{
    if (J==Walls)
    {
        auto M=Room();
        Monitors(M);
        return M;
    }
    if (J==Studio) return Desk(false);
    if (J==Driver) return Cone();
    using namespace Display;
    Mesh M;
    if (J==Background)
    {
        Caption(M,-23.,127.,.39,U"БПАН / 35",Blue);
        for (double Z:{123.8,106.8}) Bar(M,25.97,0.,Z,49.,.11,Blue);
        for (int I=-4;I<=4;++I) Bar(M,25.97,6.*I,115.,.07,15.,Rule);
        for (int I=-20;I<=20;++I) Bar(M,25.95,1.2*I,122.6,.1,I%5 ? .36:.79,Blue);
        Bar(M,25.95,0.,115.,48.,.13,Blue);
    }
    if (J==Offline)
    {
        Bar(M,25.93,0.,115.,36.,6.,{0x050d14,.71f,0.f});
        Caption(M,-14.56,115.,.56,U"НЕТ ЛИНИИ",White);
    }
    if (J==Track)
    {
        Caption(M,14.,127.,.46,U"УТЮГ",White);
        int I=0;
        for (float Q:Foley::Peaks())
        {
            const double H=.26+12.6*std::sqrt(Q);
            Bar(M,25.91,.5*I++-23.75,115.,.39,H,Q>.72 ? Gold:Cyan);
        }
    }
    if (J==Needle)
    {
        Bar(M,25.84,0.,115.,.18,14.,White);
        Bar(M,25.84,0.,122.5,.92,.81,White);
    }
    if (J==Playing)
    {
        Bar(M,25.91,-23.,103.5,1.9,1.9,Red);
        Caption(M,-19.,103.5,.4,U"ЗАПИСЬ",White);
    }
    if (J==Stored) Caption(M,-23.,103.5,.38,U"БОКС",Cyan);
    if (J==Read || J==Sent)
    {
        const double Y=J==Read ? -12.85:2.7;
        Bar(M,25.91,Y,103.5,1.64,.34,Blue);
        for (double D:{-1.,1.}) for (int K=1;K<=3;++K)
            Bar(M,25.91,Y+.99-.34*K,103.5+D*.34*K,.34,.34,Blue);
    }
    if (J==Read) Caption(M,-10.25,103.5,.38,U"РОМА",White);
    if (J==Sent) Caption(M,6.1,103.5,.38,U"АДВОКАТ",Gold);
    return M;
}
}
