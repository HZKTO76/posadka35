// Disk tests use a fresh directory below the runner's private scratch root.
static void CheckChapterWrite(const fs::path& Root)
{
    const auto Previous=FPaths::Root;
    FPaths::Root=(Root/"chapter-write").string();
    const fs::path File(*ChapterFile()),Temp=File.string()+".tmp",Guard=File.string()+".lock";
    auto Read=[](const fs::path& Path)
    {
        std::ifstream Stream(Path,std::ios::binary);
        assert(Stream);
        return std::string{std::istreambuf_iterator<char>(Stream),{}};
    };
    assert(!fs::exists(File.parent_path()));
    {
        APosadkaMode Probe;
        Probe.bChapterProbe=true;
        Probe.BeginChapters();
        assert(Probe.Chapters.Book.Record(1,true));
        Probe.SaveChapters();
        assert(Probe.ChapterWarning.IsEmpty() && !fs::exists(File.parent_path()));
    }
    fs::create_directories(File.parent_path());
    {
        // A second handle must not truncate a writer's in-flight data.
        FChapterJournalLock Other(Guard);
        assert(Other.Held());
        std::ofstream(Temp)<<"in-flight";
        APosadkaMode Busy;
        Busy.BeginChapters();
        assert(Busy.Chapters.Book.Record(2,true));
        Busy.SaveChapters();
        assert(!Busy.ChapterWarning.IsEmpty() && Busy.ChapterDisk.empty());
        assert(!fs::exists(File) && Read(Temp)=="in-flight");
    }
    {
        APosadkaMode First;
        First.BeginChapters();
        assert(First.Chapters.Book.Record(1,true));
        First.SaveChapters();
        assert(First.ChapterWarning.IsEmpty() && !fs::exists(Temp));
        assert(Read(File)==First.ChapterDisk && First.ChapterDisk==First.Chapters.Book.Encode());
    }
    const auto Saved=Read(File);
    // The primary changed between the caller's first read and lock acquisition.
    assert(!WriteChapterJournal("P35C1/2.",{}));
    assert(Read(File)==Saved && !fs::exists(Temp));
    {
        APosadkaMode Fail;
        Fail.BeginChapters();
        assert(Fail.Chapters.Book.Page==1 && Fail.Chapters.Book.Record(1,true));
        IFileManager::Get().FailMove=true;
        Fail.SaveChapters();
        IFileManager::Get().FailMove=false;
        assert(!Fail.ChapterWarning.IsEmpty() && Fail.ChapterDisk==Saved && Read(File)==Saved);
        assert(Read(Temp)==Fail.Chapters.Book.Encode());
    }
    fs::rename(Temp,File.parent_path()/"orphan");
    fs::create_directory(Temp);
    {
        APosadkaMode Fail;
        Fail.BeginChapters();
        assert(Fail.Chapters.Book.Page==1 && Fail.Chapters.Book.Record(2,true));
        Fail.SaveChapters();
        assert(!Fail.ChapterWarning.IsEmpty() && Fail.ChapterDisk==Saved && Read(File)==Saved);
        assert(fs::is_directory(Temp));
    }
    fs::remove(Temp);
#ifndef _WIN32
    // Creating symlinks may need elevated privileges on Windows.
    for (bool Symbolic:{false,true})
    {
        if (Symbolic) fs::create_symlink(File.filename(),Temp);
        else fs::create_hard_link(File,Temp);
        assert(!WriteChapterJournal("P35C1/2.",Saved));
        assert(Read(File)==Saved && Read(Temp)==Saved);
        fs::remove(Temp);
    }
#endif
    {
        APosadkaMode Retry;
        Retry.BeginChapters();
        assert(Retry.Chapters.Book.Page==1 && Retry.Chapters.Book.Record(2,true));
        Retry.SaveChapters();
        assert(Retry.ChapterWarning.IsEmpty() && Read(File)==Retry.Chapters.Book.Encode());
        assert(Read(File)!=Saved && !fs::exists(Temp));
    }
    FPaths::Root=Previous;
    std::puts("Chapter journal: probe isolation, contention, stale writer, rename/write failures, linked paths and retry OK");
}
