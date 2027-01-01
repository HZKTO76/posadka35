// «На спор». Только реплики Keys, без фонограммы, шумов и звона.
// c++ -std=c++20 -O2 -ISource/Posadka35 Tests/EncoreVoice.cpp -o EncoreVoice
// EncoreVoice Content/PosadkaStory/Voices/Keys kept|broken [voice.raw]
// Без файла проверяем стыки в памяти. RAW — 16 секунд, стерео s16le 48 кГц.
#include "PosadkaKeysLines.h"
#include <bit>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaStory;
namespace fs=std::filesystem;
namespace Dub=PosadkaStory::Keys;
using PCM=std::vector<int16_t>;
static_assert(Dub::Rate==48000 && std::endian::native==std::endian::little);

void Check(bool Ok,const std::string& What)
{
    if (!Ok) throw std::runtime_error(What);
}

PCM Voice(const fs::path& Folder,Dub::Cue At)
{
    const std::string Key=At.Part->Key;
    std::ifstream F(Folder/(Key+".pcm"),std::ios::binary);
    Check(bool(F),Key+" not found");
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(F),{}};
    Check(!F.bad() && Dub::Size(*At.Part,Bytes.size()),Key+" invalid length");
    auto Data=Dub::Render(At,Bytes.data(),Bytes.size());
    // Один байт моно 24 кГц равен по длительности одному кадру стерео 48 кГц.
    Check(Data.size()==2*Bytes.size(),Key+" missing samples");
    Check(Data[Data.size()-2]==0 && Data.back()==0,Key+" tail");
    Check(*std::max_element(Data.begin(),Data.end())>0 &&
          *std::min_element(Data.begin(),Data.end())<0,Key+" silent");
    return Data;
}

PCM Run(const fs::path& Folder,Job Mix,int Hz,bool CatchRing)
{
    // Отдельная проверка монтажных границ. Для размещения звука ниже
    // берём текущий такт Encore и решение игрового курсора.
    constexpr int CutMs[]={0,3200,6400,9400,11300,14000,16000};
    const char* Keys[]={"keys_bet_tsarev_01","keys_bet_utug_01","keys_bet_tsarev_02",
                        nullptr,nullptr,Mix==Job::Kept ? "keys_bet_tsarev_03":"keys_bet_tsarev_04"};
    Campaign Story;
    FirstTake Debut;
    Rescue::Signal Signal;
    Encore Scene;
    Scene.Start(Hero::Tsarev,Mix,false);
    Dub::Cursor Cursor;
    PCM Track(size_t(Encore::Duration*Dub::Rate)*2);
    int Index=0,Starts=0;
    std::string_view Previous;
    for (int Tick=0;Tick<Encore::Duration*Hz;++Tick)
    {
        Check(Scene.Open() && std::abs(Scene.Time-Tick/double(Hz))<1.e-6,"Encore clock");
        if (Tick*1000==CutMs[Index+1]*Hz) ++Index;
        const bool First=Tick*1000==CutMs[Index]*Hz;
        Check((Scene.Line()!=Previous)==First,"subtitle edge");
        Previous=Scene.Line();
        Check(Scene.Speaker()==((Index==1 || Index==4) ? Hero::Utyug:Hero::Tsarev),"speaker");
        const auto At=Dub::Select(Story,Debut,Scene,Signal,false,false);
        const bool Start=Cursor.Change(At) && At.Part;
        Check(bool(At.Part)==bool(Keys[Index]) && Start==(First && Keys[Index]),"voice edge");
        if (At.Part)
        {
            Check(std::string_view(At.Part->Key)==Keys[Index] && At.Part->Text==Previous &&
                  std::string_view(At.Part->Speaker)==Name(Scene.Speaker()),"subtitle mismatch");
            Check(std::abs(At.Elapsed-(Scene.Time-CutMs[Index]*.001))<1.e-6,"cue clock");
        }
        if (Start)
        {
            ++Starts;
            const size_t Begin=Tick*(Dub::Rate/Hz);
            const size_t Limit=CutMs[Index+1]*(Dub::Rate/1000);
            const auto Part=Voice(Folder,At);
            const size_t End=Begin+Part.size()/2;
            Check(End<=Limit && Limit<=Track.size()/2,"overlapping voices");
            std::copy(Part.begin(),Part.end(),Track.begin()+2*Begin);
            std::cout<<(Mix==Job::Kept ? "kept":"broken")<<','<<Hz<<','<<CatchRing<<','
                     <<At.Part->Key<<','<<Begin<<','<<End<<','<<(Limit-End)<<'\n';
        }
        if (Tick==9*Hz) Check(Scene.Sampled==CatchRing,"ring choice");
        Scene.Advance(1./Hz,CatchRing && Tick==8*Hz,false,false);
    }
    Check(!Scene.Open() && Index==5 && Starts==4,"incomplete take");
    Check(std::all_of(Track.begin()+2*9400*48,Track.begin()+2*14000*48,
                      [](int16_t X){return X==0;}),"unexpected voice during recording");
    return Track;
}
}

int main(int argc,char** argv)
try
{
    if (argc<3 || argc>4) throw std::runtime_error("EncoreVoice Keys kept|broken [voice.raw]");
    const std::string_view Choice=argv[2];
    Check(Choice=="kept" || Choice=="broken","expected kept or broken");
    const auto Mix=Choice=="kept" ? Job::Kept:Job::Broken;
    std::cout<<"mix,hz,sampled,key,first_frame,end_exclusive,spare_frames\n";
    PCM Reference;
    for (int Hz:{30,60,120}) for (bool Caught:{false,true})
    {
        auto Track=Run(argv[1],Mix,Hz,Caught);
        if (Reference.empty()) Reference=std::move(Track);
        else Check(Reference==Track,"different PCM across timing or ring choices");
    }
    if (argc==4)
    {
        Check(fs::path(argv[3]).extension()==".raw","expected .raw output");
        std::ofstream Out(argv[3],std::ios::binary);
        Out.write(reinterpret_cast<const char*>(Reference.data()),Reference.size()*sizeof(int16_t));
        Check(bool(Out.flush()),"cannot write output");
    }
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
