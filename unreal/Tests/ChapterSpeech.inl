// Вызываем звуковые методы игровых глав из ChapterSound.cpp с файловым
// адаптером и настоящими PCM. В каждой очереди сверяем фон до и после речи.
#include "ChapterCues.h"
#include <type_traits>

namespace
{
template<class T>
void Start(APosadkaMode& M,const T& V)
{
    if constexpr (std::is_same_v<T,PosadkaDuet::Take>)
    {
        M.Motel.Showcase=V; M.DuetSound(V.Sound());
    }
    else if constexpr (std::is_same_v<T,PosadkaMothersYard::Take>)
    {
        M.Motel.Visit=V; M.LetterSound(V.Sound());
    }
    else if constexpr (std::is_same_v<T,PosadkaWall::Take>)
    {
        M.Motel.Dub=V; M.WallSound(V.Sound());
    }
    else if constexpr (std::is_same_v<T,PosadkaLatch::Take>)
    {
        M.Motel.Knock=V;
        if (V.Now==PosadkaLatch::Phase::Replay)
            M.WallSound(V.Edited ? PosadkaWall::Event::Edit:PosadkaWall::Event::Full);
        else M.LatchSound(V.Sound(),V.Neighbour);
    }
    else if constexpr (std::is_same_v<T,PosadkaSpare::Take>)
    {
        M.Motel.Change=V; M.SpareSound(V.Sound(),V.Jammed);
    }
    else
    {
        M.Siding=V; M.SidingSound(ChapterCueTests::Event(V));
    }
}

template<class T>
std::vector<int16_t> RenderQueue(const T& V)
{
    APosadkaMode M;
    const int Previous=Device.Starts;
    Start(M,V);
    assert(Device.Starts==Previous+1 && !Device.bIsUISound && Device.Playing);
    std::vector<int16_t> Result;
    Result.swap(Device.Wave->Queued);
    Device.Stop();
    return Result;
}
}

int main(int argc,char** argv)
{
    assert(argc==2);
    const fs::path Voices=fs::canonical(argv[1]);
    Content=Voices.parent_path().parent_path();
    assert(Content/"PosadkaStory/Voices"==Voices);
    const auto Root=Content;
    // Сначала читаем из отсутствующего каталога, затем из поставки.
    int Events=0;
    std::set<std::string> Seen;
    std::map<std::string,int> Installed;
    ChapterCueTests::Visit([&](const auto& V)
    {
        const auto Lines=PosadkaChapterCues::Lines(V);
        std::string Signature=std::to_string(int(V.Now));
        for (const auto& L:Lines) Signature+="/"+std::string(L.Key);
        using T=std::decay_t<decltype(V)>;
        if constexpr (std::is_same_v<T,PosadkaSiding::Take>) Signature+="@"+std::to_string(int(ChapterCueTests::Event(V)));
        if (Lines.empty()) Signature+=std::string("/")+typeid(T).name();
        if (!Seen.insert(Signature).second) return;
        ++Events;
        Content=Root/"_empty";
        const auto Original=RenderQueue(V);
        Content=Root;
        const auto Bef=Reads;
        const auto With=RenderQueue(V);
        assert(With.size()==Original.size() && !With.empty());
        size_t Prev=0;
        for (const auto& L:Lines)
        {
            const auto Path=Voices/std::to_string(L.Chapter)/(std::string(L.Key)+".pcm");
            const bool Exists=fs::is_regular_file(Path);
            Installed[L.Key]=Exists;
            const int Prior=Bef.count(L.Key) ? Bef.at(L.Key):0;
            assert(Reads[L.Key]==Prior+int(Exists));
            const size_t First=L.StartMs*96;
            assert(Prev<=First && First+size_t(L.LimitMs)*96<=With.size());
            if (!Exists) continue;
            const size_t Last=First+2*fs::file_size(Path);
            assert(Last<=With.size());
            assert(std::equal(With.begin()+Prev,With.begin()+First,Original.begin()+Prev));
            assert(!std::equal(With.begin()+First,With.begin()+Last,Original.begin()+First));
            for (size_t I=First;I<Last;++I) if (With[I]!=Original[I]) assert(std::abs(int(With[I]))<32767);
            ++Played[L.Key];
            Prev=Last;
        }
        assert(std::equal(With.begin()+Prev,With.end(),Original.begin()+Prev));
    });
    assert(Installed.size()==148);
    int Found=0;
    std::cout<<"key,present,reads,mixed_slots\n";
    for (const auto& [Key,Present]:Installed)
    {
        Found+=Present;
        assert(Reads[Key]==Played[Key] && (Played[Key]>0)==bool(Present));
        std::cout<<Key<<','<<Present<<','<<Reads[Key]<<','<<Played[Key]<<'\n';
    }
    // Проверяем обе копии записи даже без поставленных реплик Вайпера и Дюши.
    const auto Before=Requests;
    APosadkaMode Journal;
    Journal.WallSound(PosadkaWall::Event::Edit);
    const int Lead=Requests["m43_protection"],Reply=Requests["m43_paid"];
    assert(Lead==Before.at("m43_protection")+1 && Reply==Before.at("m43_paid"));
    Journal.WallSound(PosadkaWall::Event::Full);
    assert(Requests["m43_protection"]==Lead+1 && Requests["m43_paid"]==Reply+1);
    UGameplayStatics::Paused=true;
    Journal.WallSound(PosadkaWall::Event::Full);
    assert(Requests["m43_protection"]==Lead+1 && Requests["m43_paid"]==Reply+1);
    std::cerr<<Events<<" events, "<<Found<<"/148 files, no changes outside recorded slots\n";
}
