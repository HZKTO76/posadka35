// Run on Linux with Tests/ChapterWriteRace.sh. Each pair starts from an
// empty campaign, both expecting the right to commit their own prologue.
#include "ChapterJournal.inl"
#include <sys/wait.h>

int main(int argc,char** argv)
{
    assert(argc==2);
    constexpr const char* Choices[]={"P35C1/1.","P35C1/2."};
    for (int Run=0;Run<120;++Run)
    {
        FPaths::Root=(fs::path(argv[1])/std::to_string(Run)).string();
        assert(fs::create_directories(fs::path(*ChapterFile()).parent_path()));
        int Start[2],Ready[2];
        assert(pipe(Start)==0 && pipe(Ready)==0);
        pid_t Clients[2];
        for (int I:{0,1})
        {
            Clients[I]=fork();
            assert(Clients[I]>=0);
            if (!Clients[I])
            {
                close(Start[1]);
                close(Ready[0]);
                char Go;
                assert(write(Ready[1],"r",1)==1 && read(Start[0],&Go,1)==1);
                _exit(WriteChapterJournal(Choices[I],"")?0:1);
            }
        }
        close(Start[0]);
        close(Ready[1]);
        char Ack;
        assert(read(Ready[0],&Ack,1)==1 && read(Ready[0],&Ack,1)==1);
        close(Ready[0]);
        assert(write(Start[1],"go",2)==2);
        close(Start[1]);
        int Winners=0;
        std::string Expected;
        for (int I:{0,1})
        {
            int Status=0;
            assert(waitpid(Clients[I],&Status,0)==Clients[I] && WIFEXITED(Status));
            assert(WEXITSTATUS(Status)<=1);
            if (!WEXITSTATUS(Status)) {++Winners;Expected=Choices[I];}
        }
        std::string Actual;
        assert(Winners==1 && ReadChapters(Actual) && Actual==Expected);
        assert(!fs::exists(*(ChapterFile()+".tmp")));
    }
    const auto Child=fork();
    assert(Child>=0);
    if (!Child)
    {
        FChapterJournalLock Lock(*(ChapterFile()+".lock"));
        assert(Lock.Held());
        _exit(0); // Skip destructors, as on an abrupt process exit.
    }
    int Status=0;
    assert(waitpid(Child,&Status,0)==Child && WIFEXITED(Status) && WEXITSTATUS(Status)==0);
    FChapterJournalLock Recovered(*(ChapterFile()+".lock"));
    assert(Recovered.Held());
    std::puts("Chapter journal: 120 simultaneous saves, one winner per run, lock released on exit");
}
