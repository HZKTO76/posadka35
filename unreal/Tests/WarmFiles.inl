// Принимаем только файлы, которые загрузчик игры действительно поставил в очередь.
int main(int argc,char** argv)
{
    assert(argc==3);
    Content=fs::canonical(argv[1]);
    const std::string_view Mode=argv[2];
    const bool Damaged=Mode=="damaged";
    using namespace PosadkaWarm;
    APosadkaMode M;
    auto& V=M.Motel.Warm;
    int Valid=0;
    if (Mode=="synthetic") std::puts("source,key,speaker,start_ms,limit_ms,loaded");
    for (const auto& First:Dialogue::Lines)
    {
        if (&First!=Dialogue::Select(First.Scene,First.Draft)) continue;
        V.Cut(First.Scene);
        V.Draft=First.Draft;
        const auto EventId=V.Sound();
        const auto Bed=Foley::Sound(EventId,&M.StoryMaster);
        const int Old=Device.Starts;
        M.WarmSound(EventId);
        const bool Empty=Damaged && V.Now==Phase::Ponder;
        assert(Device.Starts==Old+int(!Empty) && Device.Playing==!Empty);
        if (!Empty) assert(!Device.bIsUISound && Device.Wave->Queued.size()==size_t(std::lround(96000.*V.Duration(V.Now))));
        size_t At=0;
        for (int I=0;const auto* L=Dialogue::Select(V.Now,V.Draft,I);++I)
        {
            const bool Expected=!(Damaged && (V.Now==Phase::Unbox || Empty));
            const size_t Begin=L->StartMs*96,End=Begin+L->LimitMs*96;
            assert(At<=Begin);
            bool Heard=false;
            if (!Empty)
            {
                const auto& Queue=Device.Wave->Queued;
                assert(End<=Queue.size());
                for (size_t K=At;K<End;++K)
                {
                    if (Queue[K]==(Bed.empty() ? 0:Bed.at(K))) continue;
                    assert(K>=Begin);
                    Heard=true;
                }
            }
            std::printf("%s,%s,%s,%d,%d,%d\n",argv[2],L->Key,L->Role==Voice::Tsarev ? "Tsarev":"Utug",
                        L->StartMs,L->LimitMs,int(Heard));
            assert(Requests[L->Key]==1 && Expected==Heard);
            if (Heard) {assert(Reads[L->Key]==1);++Valid;}
            At=End;
        }
        if (!Empty) for (size_t K=At;K<Device.Wave->Queued.size();++K)
            assert(Device.Wave->Queued[K]==(Bed.empty() ? 0:Bed.at(K)));
        M.StopWarmSound();
        assert(!Device.Playing && !M.WarmNotice.IsValid());
    }
    assert(Requests.size()==9 && Valid==(Damaged ? 6:9));
}
