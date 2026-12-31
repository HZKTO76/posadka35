// №49–63. Измерения из ChapterTakes.sh с исходными дублями и мастером.
// Повторяем подмешивание в тишину, чтобы отделить голос от фона.
// Выводим только измерения, аудиофайлы не создаём.
#pragma once
#include "ChapterSync.h"
#include <cmath>
#include <iomanip>

namespace VoiceMix
{
using ChapterSync::Audio;
using ChapterSync::Text;
inline std::ofstream Log;
inline bool MusicMeasured=false,KnocksMeasured=false;

inline void Begin(PosadkaSound::Master& Song,const char* Input,const char* Output)
{
    std::ifstream File(Input,std::ios::binary);
    const std::vector<uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    assert(File && Bytes.size()==PosadkaSound::Master::Bytes);
    assert(Song.Load(Bytes.data(),int(Bytes.size())) && Song.Ready());
    Log.open(Output);
    assert(Log);
    Log<<"chapter,key,speaker,source,start_ms,voice_frames,peak,correlation,bed_db,music_db\n"
       <<std::fixed<<std::setprecision(5);
}

// Независимый список источников сцены. В №51 телефон Вики справа,
// контрольный динамик Виктории над пультом по центру.
inline Text Source(int Chapter,Text Key,Text Speaker)
{
    if (Key=="m48_both") return "playback";
    if (Chapter==51 && Speaker=="Victoria") return "monitor";
    if (Chapter==57 && Speaker=="Anton") return "hall";
    if ((Chapter==50 || Chapter==51) && Speaker=="Vika") return "phone";
    if ((Chapter==52 || Chapter==63) && Speaker=="Victoria") return "phone";
    if (Chapter==53 && Speaker=="Kasper") return "phone";
    if (Chapter==54 && (Speaker=="Kasper" || Speaker=="Vika" || Speaker=="Anton")) return "handsfree";
    if (Chapter==59 && Speaker=="Roma") return "handsfree";
    if ((Chapter==60 || Chapter==62) && Speaker=="Vika") return "handsfree";
    return "direct";
}

struct Level
{
    double Original=0.,Residual=0.;
    void Add(int Input,int Output)
    {
        Original+=double(Input)*Input;
        Residual+=double(Output)*Output;
    }
    double Db() const {return 10.*std::log10((1.+Residual)/(1.+Original));}
};

template<class Take,class Line>
void Check(int Chapter,Text Key,const Take& V,const Line& L,const std::vector<uint8_t>& Data,
           const Audio& Before,const Audio& Mixed)
{
    const auto Role=[&]{if constexpr (requires {L.Part.Role;}) return L.Part.Role; else return L.Part.Actor;}();
    const auto [Name,Limit]=ChapterSync::Identify(Role);
    const auto Route=Source(Chapter,Key,Name);
    const size_t Begin=96u*L.StartMs;
    Audio Voice(Before.size());
    assert(Overlay(Voice,L,Data.data(),Data.size()));
    if (Route!="direct" && Route!="hall")
    {
        // Сверяем обработку именно с нужным устройством и панорамой.
        // Обычная проверка изменения сигнала пропустила бы замену
        // студийного монитора телефонным фильтром или их перестановку.
        using PosadkaOpenAir::Dialogue::Link;
        const auto Via=Route=="phone" ? Link::Phone:Route=="monitor" ? Link::Monitor:
            Route=="playback" ? Link::Playback:Link::HandsFree;
        struct Pair {int Left,Right;};
        const auto [Left,Right]=Chapter==49 ? Pair{60,56}:Route=="monitor" ? Pair{59,59}:
            Chapter<=52 ? Pair{50,62}:Chapter==53 ? Pair{48,57}:Chapter==54 ? Pair{57,60}:
            Chapter<=60 ? Pair{55,59}:Chapter==62 ? Pair{60,57}:Pair{60,60};
        const PosadkaConvoy::Dialogue::Line Expected{{},Key.data(),Name.data(),"",L.StartMs,Limit,Left,Right};
        Audio Filtered(Voice.size());
        assert(PosadkaOpenAir::Dialogue::Transmit(Filtered,Expected,Data.data(),Data.size(),Via));
        assert(Voice==Filtered);
    }
    if (Key=="m60_knock")
    {
        assert(!Begin && std::equal(Before.begin(),Before.begin()+900*96,Mixed.begin()));
        KnocksMeasured=true;
    }

    // В №52 речь Царёва при осмотре сабвуфера звучит поверх музыки.
    // Вычитаем тот же проход без мастера до и после сведения.
    Audio Room,Quiet;
    if constexpr (std::is_same_v<Take,PosadkaAdvance::Take>)
    {
        if (Key=="m52_sub")
        {
            assert(!Begin && V.Item==1 && V.Now==PosadkaAdvance::Phase::Inspect);
            Room=PosadkaAdvance::Foley::Sound(V,nullptr);
            Quiet=Room;
            assert(Overlay(Quiet,L,Data.data(),Data.size()));
        }
    }

    int Peak=0;
    double In=0.,Out=0.,Both=0.;
    Level Bed,Music;
    for (size_t F=0;F<Data.size();++F)
    {
        const size_t I=Begin+2*F;
        for (size_t J:{0u,1u})
        {
            const int X=Mixed[I+J],Y=Voice[I+J];
            Peak=std::max(Peak,std::abs(X));
            if (std::abs(Y)<160) continue;
            const int Rest=X-Y;
            assert(std::abs(Rest)<=std::abs(int(Before[I+J])));
            Bed.Add(Before[I+J],Rest);
            if (!Room.empty()) Music.Add(int(Before[I+J])-Room[I+J],X-Quiet[I+J]);
        }
        // Сверяем каждый исходный отсчёт с той же позицией в 48 кГц.
        // Исключаем только две огибающие по 4 мс для стыка.
        if (F%2 || F<192 || F+192>=Data.size()) continue;
        const int Word=int(Data[F])+256*int(Data[F+1]);
        const double X=Word<32768 ? Word:Word-65536;
        const double Y=Voice[I]+int(Voice[I+1]);
        In+=X*X;Out+=Y*Y;Both+=X*Y;
    }
    const double Correlation=Both/std::sqrt(In*Out);
    assert(Peak>0 && Peak<32767);
    assert(Route=="direct" ? Correlation>.99999:Correlation>.1 && Correlation<.999);
    assert(Bed.Original>0. && Bed.Db()<-6.);
    Log<<Chapter<<','<<Key<<','<<Name<<','<<Route<<','<<L.StartMs<<','<<Data.size()<<','
       <<Peak<<','<<Correlation<<','<<Bed.Db()<<',';
    if (!Room.empty())
    {
        assert(Music.Original>0. && Music.Db()<-6.);
        MusicMeasured=true;
        Log<<Music.Db();
    }
    Log<<'\n';
}

inline void Finish()
{
    assert(KnocksMeasured && MusicMeasured);
    Log.close();
    assert(Log.good());
}
}
