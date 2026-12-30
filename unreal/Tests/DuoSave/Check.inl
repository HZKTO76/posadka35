using namespace PosadkaStory;
using Bytes=std::array<uint8_t,8>;

// Fixed v1 checkpoint from before FreeRoam. Do not encode this with the code under test.
// At Square, Tsarev leads, Utyug drove at the station, Film/Together/Caught are set.
constexpr Bytes Legacy{'P','3','5',1,6,39,0,34};

void put(const fs::path& path,const Bytes& bytes)
{
    fs::create_directories(path.parent_path());
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    out.close();
    assert(out);
}
Bytes get(const fs::path& path)
{
    Bytes bytes{};
    assert(fs::file_size(path)==bytes.size());
    std::ifstream in(path,std::ios::binary);
    assert(in.read(reinterpret_cast<char*>(bytes.data()),bytes.size()));
    return bytes;
}
void selectSlot(APosadkaMode& mode,bool freeRoam)
{
    mode.bFreeDuo=freeRoam;
    FCommandLine::Flags=freeRoam ? Options{} : Options{"PosadkaStory"};
}
void restart(APosadkaMode& mode,bool freeRoam,Hero lead)
{
    selectSlot(mode,freeRoam);
    const auto before=mode.Story.Encode();
    mode.Model.Begun=false;
    mode.RestoreLead();
    assert(mode.bLeadPending && !mode.bStoryRehearsal && mode.StoryWarning.empty());
    assert(before==mode.Story.Encode() && mode.StoryDisk==Bytes{});
    mode.Model.Begun=true;
    mode.RestoreLead();
    assert(!mode.bLeadPending);
    assert(!mode.bStoryRehearsal && mode.StoryWarning.empty());
    assert(mode.Story.Lead==lead && mode.Model.HasRole(lead==Hero::Utyug));
    assert(mode.Story.Encode()==mode.StoryDisk);
    if (freeRoam) assert(mode.Story.Place==Stop::Start);
    else
    {
        assert(mode.Story.Place==Stop::Square && mode.Story.StationDriver==Hero::Utyug);
        assert(mode.Story.Film && mode.Story.Together && mode.Story.Caught);
    }
}
void switchLead(APosadkaMode& mode)
{
    assert(mode.Story.Swap(0.,true,true));
    mode.RecordLead();
    assert(!mode.bStoryRehearsal && mode.bStoryPrimary && mode.Story.Encode()==mode.StoryDisk);
}

// Each slot starts with a valid primary and a distinct, valid backup.
void checkFailures(bool freeRoam,const fs::path& file)
{
    const fs::path backup=file.string()+".bak";
    const Bytes old=get(file),prior=get(backup);
    assert(old!=prior);
    const Hero lead=freeRoam ? Hero::Tsarev : Hero::Utyug;
    for (auto flag:{"PosadkaSmoke","StoryRehearsal","wrong slot"})
    {
        APosadkaMode mode;
        restart(mode,freeRoam,lead);
        assert(mode.Story.Swap(0.,true,true));
        if (std::string(flag)=="wrong slot") mode.bFreeDuo=!freeRoam;
        else FCommandLine::Flags.insert(flag);
        assert(!mode.ReadStory() && !mode.SaveStory());
        assert(get(file)==old && get(backup)==prior);
    }

    // Change the valid primary after another session has loaded it.
    APosadkaMode stale;
    restart(stale,freeRoam,lead);
    put(file,prior);
    stale.RecordLead();
    assert(stale.bStoryRehearsal && !stale.StoryWarning.empty());
    assert(get(file)==prior && get(backup)==prior);
    put(file,old);
    assert(stale.Story.Swap(0.,true,true));
    stale.RecordLead(); // blocked for the remainder of this session
    assert(get(file)==old && get(backup)==prior);

    auto& files=IFileManager::Get();
    for (bool copy:{true,false})
    {
        APosadkaMode fail;
        restart(fail,freeRoam,lead);
        files.FailCopy=copy;
        files.FailMove=!copy;
        assert(fail.Story.Swap(0.,true,true) && !fail.SaveStory());
        assert(get(file)==old && get(backup)==(copy ? prior : old));
        assert(fail.StoryDisk==old);
        files.FailCopy=files.FailMove=false;
    }

    // A valid .bak must survive the first save after a checksum failure.
    Bytes damaged=old;
    damaged[7]^=1;
    put(file,damaged);
    APosadkaMode recovered;
    restart(recovered,freeRoam,lead);
    assert(!recovered.bStoryPrimary);
    put(file,old); // same checkpoint, primary suddenly valid: reject stale state
    assert(!recovered.SaveStory());
    put(file,damaged);
    switchLead(recovered);
    assert(get(file)==prior && get(backup)==old);
    APosadkaMode again;
    restart(again,freeRoam,Campaign::Other(lead));
    assert(again.bStoryPrimary);

    put(file,damaged);
    put(backup,damaged);
    APosadkaMode bad;
    selectSlot(bad,freeRoam);
    bad.RestoreLead();
    assert(bad.bStoryRehearsal && !bad.StoryWarning.empty());
    bad.RecordLead();
    assert(!bad.SaveStory() && get(file)==damaged && get(backup)==damaged);
    put(file,old);
    put(backup,prior);
}

// Each case upgrades a real v1 file, commits a v2 checkpoint and reaches
// the ending through both the scene and the choice. Reopen every disk state.
void checkV2(const fs::path& root,Ending expected)
{
    FPaths::Root=root.string();
    const auto path=root/"SaveGames/Story.p35save";
    const fs::path backup=path.string()+".bak";
    put(path,Legacy);
    APosadkaMode before;
    restart(before,false,Hero::Tsarev);
    auto& c=before.Story;
    const bool broken=expected==Ending::TsarevAlone || expected==Ending::UtyugAlone;
    c.Film=c.Compared=expected!=Ending::UtyugAlone;
    c.Together=c.Caught=!broken;
    c.Negative=expected==Ending::SecondTake;
    c.Mix=c.Keys=broken ? Job::Broken:Job::Kept;
    before.RecordLead();
    const auto checkpoint=get(path);
    assert(checkpoint[3]==2 && checkpoint==c.Encode() && get(backup)==Legacy);

    const auto load=[](APosadkaMode& mode,const Bytes& saved,bool primary,Hero lead)
    {
        selectSlot(mode,false);
        mode.RestoreLead();
        assert(!mode.bStoryRehearsal && !mode.bLeadPending && mode.StoryWarning.empty());
        assert(mode.bStoryPrimary==primary && mode.StoryDisk==saved && mode.Story.Encode()==saved);
        assert(mode.Story.Lead==lead && mode.Model.HasRole(lead==Hero::Utyug));
    };
    // A failed first write leaves only a version 1 backup.
    Bytes interrupted=checkpoint;
    interrupted[4]^=16;
    put(path,interrupted);
    APosadkaMode fallback;
    load(fallback,Legacy,false,c.Lead);
    assert(fallback.Story.Mix==Job::Missed && fallback.Story.Keys==Job::Missed && !fallback.Story.Compared);
    put(path,checkpoint);

    APosadkaMode play;
    load(play,checkpoint,true,c.Lead);
    auto& game=play.Story;
    assert(game.Place==Stop::Square && game.Mode==Phase::Travel && game.Compared==c.Compared);
    assert(game.Mix==c.Mix && game.Keys==c.Keys && game.StationDriver==c.StationDriver);
    assert(!game.Advance(.01,Input{.GarageMetres=1000.,.Press=true}) && game.Mode==Phase::Scene);
    assert(!game.Advance(.01,Input{.Skip=true}) && game.Mode==Phase::Choice);
    assert(game.Advance(.01,Input{.Pick=broken ? 2:1}) && game.Final==expected);
    play.RecordLead();
    const auto ending=get(path);
    assert(ending[3]==2 && ending==game.Encode() && get(backup)==checkpoint);

    APosadkaMode epilogue;
    load(epilogue,ending,true,c.Lead);
    assert(epilogue.Story.Mode==Phase::Finished && epilogue.Story.Final==expected && !epilogue.Story.Legacy);
    switchLead(epilogue);
    const auto switched=get(path);
    assert(switched!=ending && get(backup)==ending);
    APosadkaMode again;
    load(again,switched,true,c.Partner());
    assert(again.Story.Final==expected && again.Story.Live==broken && again.Story.StationDriver==c.StationDriver);
    assert(!again.Story.Advance(.01,Input{.Press=true}));
    assert(again.Story.Mode==Phase::Scene && again.Story.Duration()==32.);
    assert(!again.Story.Advance(32.,{}) && again.Story.Mode==Phase::Finished && get(path)==switched);

    Bytes damaged=switched;
    damaged[7]^=1;
    put(path,damaged);
    APosadkaMode restored;
    load(restored,ending,false,c.Lead);
    assert(restored.Story.Final==expected && get(path)==damaged && get(backup)==ending);
    switchLead(restored);
    assert(get(path)==switched && get(backup)==ending);
    APosadkaMode repaired;
    load(repaired,switched,true,c.Partner());
}

int main(int argc,char** argv)
{
    assert(argc==2);
    const fs::path root=fs::path(argv[1])/"Saved";
    assert(fs::create_directory(root));
    FPaths::Root=root.string();
    const auto story=root/"SaveGames/Story.p35save",freeFile=root/"SaveGames/FreeRoam.p35save";
    const auto storyBak=story.string()+".bak",freeBak=freeFile.string()+".bak";
    assert(fs::path(*StoryPath(false))==story && fs::path(*StoryPath(true))==freeFile);
    put(story,Legacy);
    APosadkaMode fresh;
    restart(fresh,true,Hero::Tsarev);
    assert(!fresh.bStoryPrimary && !fs::exists(freeFile));
    switchLead(fresh);
    assert(get(story)==Legacy && !fs::exists(storyBak) && !fs::exists(freeBak));
    const auto firstFree=get(freeFile);
    APosadkaMode story1,free1;
    restart(story1,false,Hero::Tsarev);
    restart(free1,true,Hero::Utyug);
    switchLead(free1);
    assert(get(freeBak)==firstFree && get(story)==Legacy);
    selectSlot(story1,false);
    switchLead(story1);
    assert(get(storyBak)==Legacy);
    const auto secondStory=get(story),secondFree=get(freeFile);
    APosadkaMode free2,story2;
    restart(free2,true,Hero::Tsarev);
    restart(story2,false,Hero::Utyug);
    assert(secondFree==free2.StoryDisk && secondStory==story2.StoryDisk);

    APosadkaMode missing;
    selectSlot(missing,false);
    missing.Model.Missing=true;
    missing.RestoreLead();
    assert(missing.bStoryRehearsal && missing.Story.Lead==Hero::Tsarev);
    missing.RecordLead();
    assert(get(story)==secondStory && get(storyBak)==Legacy);

    checkFailures(true,freeFile);
    checkFailures(false,story);
    selectSlot(free2,true);
    free2.Story=story2.Story; // accidental campaign write into FreeRoam
    assert(!free2.SaveStory() && get(freeFile)==secondFree);
    put(freeFile,Legacy); // preserve a misfiled campaign despite valid FreeRoam backup
    APosadkaMode wrong;
    selectSlot(wrong,true);
    assert(!wrong.ReadStory() && !wrong.SaveStory());
    assert(get(freeFile)==Legacy && get(freeBak)==firstFree);
    assert(get(story)==secondStory && get(storyBak)==Legacy);
    // No primary exists and .bak is the sole copy in a separate fresh save directory.
    const fs::path alternate=root/"Recovered";
    FPaths::Root=alternate.string();
    const auto only=alternate/"SaveGames/Story.p35save";
    put(only.string()+".bak",Legacy);
    APosadkaMode backupOnly;
    restart(backupOnly,false,Hero::Tsarev);
    assert(!backupOnly.bStoryPrimary && !fs::exists(only));
    switchLead(backupOnly);
    assert(get(only)==secondStory && get(only.string()+".bak")==Legacy);
    APosadkaMode absent;
    restart(absent,true,Hero::Tsarev);
    const auto created=alternate/"SaveGames/FreeRoam.p35save";
    put(created,secondFree); // another session created a valid primary with matching bytes
    assert(absent.Story.Swap(0.,true,true) && !absent.SaveStory());
    assert(get(created)==secondFree && !fs::exists(created.string()+".bak"));
    for (auto end:{Ending::Premiere,Ending::TsarevAlone,Ending::UtyugAlone,Ending::SecondTake})
        checkV2(root/("v2-"+std::to_string(int(end))),end);
    assert(get(story)==secondStory && get(storyBak)==Legacy && get(freeFile)==Legacy && get(freeBak)==firstFree);
    std::puts("DuoSave mock: v1 to v2, 4 endings, replay, hero swaps and v2 backup recovery OK");
    std::puts("DuoSave mock: both leads in both slots, v1 progress, backup, conflicts, disabled saves, missing rig and IO failures OK");
}
