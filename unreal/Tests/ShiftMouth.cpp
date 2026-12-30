// №26. Тот же P35H и каталоги, что у ShiftCast. Запуск из unreal/.
// c++ -std=c++20 -O2 -UNDEBUG Tests/ShiftMouth.cpp -o ShiftMouth
// ./ShiftMouth Content/PosadkaData UTUG
#include "../Source/Posadka35/PosadkaShiftStage.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "ShiftReview.h"
#include "OralContacts.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string_view>

namespace
{
namespace S=PosadkaShift;
using namespace PosadkaRig;
template<class T> void Load(T& M,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Bytes.data(),Bytes.size()));
}
Vec FromUE(Vec P) {return {-.01f*P.Y,.01f*P.Z,.01f*P.X};}
}

int main(int argc,char** argv)
{
    const bool All=argc==4 && std::string_view(argv[3])=="--all";
    if (argc!=3 && !All) return 2;
    Model Utug;
    PosadkaGait::Library Gait;
    Load(Gait,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Utug,std::filesystem::path(argv[2])/"runtime/utug.rig");
    const auto Unfitted=Utug.Parts[Teeth];
    assert(PosadkaUtug::IsWitness(Utug) && PosadkaOral::Fit(Utug,true));
    const auto& Bind=Utug.Parts[Face];
    const auto& Mouth=Utug.Parts[Teeth];
    auto Expression=Bind,Surface=Bind,Dental=Mouth;
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Bind,true);
    std::puts("reply,phase,t,jaw,round,tension,seam_mm,face_pairs,dental_pairs,restart,old_export_pairs");
    for (int Pick=1;Pick<=3;++Pick)
    {
        PosadkaChapters::Reading Book;
        while (Book.Page<26)
        {
            const int P=Book.Page;
            assert(Book.Record(P==4 || P==5 || P==25 ? 3:P==23 || (Pick==2 && P==21) ? 2:1,true));
        }
        S::Take Shot;
        Shot.Begin(Book);
        assert(Shot.Trusted);
        std::vector<S::Take> Lines[2];
        for (int I=0;I<ShiftReview::Ticks;++I)
        {
            auto Input=ShiftReview::Keys(I);
            if (Input.Pick) Input.Pick=Pick;
            if (Pick==3 && Shot.Now==S::Phase::Slide) Input.Act=false;
            if (S::Talking(Shot)) Lines[Shot.Now==S::Phase::Reply].push_back(Shot);
            Shot.Advance(1./120.,Input);
        }
        assert(Shot.Ready() && Shot.Choice==Pick && Shot.Caught==(Pick!=3) && Shot.Hurt==(Pick==2));
        const auto Check=[&](const S::Take& N,bool Restart=false)
        {
            const auto C=S::Face(N);
            std::array<float,27*12> Bones{};
            const float Closed=C.Lids(S::Pose(N,Gait,Utug,Bones.data()));
            Cheeks.Apply(Expression,C.Smile,C.Tension,C.Jaw,C.Round);
            // Как в UpdatePose, лицо привязано к скелету, зубы к голове.
            // Для OralContacts возвращаем обе поверхности в локальные метры P35H.
            const auto Head=PosadkaFirst::Get(Bones.data(),4);
            Skin(Expression,Bones.data(),Closed,[&](size_t I,Vec P,Vec,Vec)
            {
                Vec Delta{};
                PosadkaFace::Brow(Bind.Rest[I],Delta,C.Brow,true);
                P=P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
                const auto V=FromUE(P)+Head.Point({})*(-1.f);
                Surface.Rest[I].P={V.Dot(Head.Rotate({1,0,0})),V.Dot(Head.Rotate({0,1,0})),V.Dot(Head.Rotate({0,0,1}))};
            });
            const auto Contacts=[&](const Section& TeethLayer)
            {
                Skin(TeethLayer,nullptr,0,[&](size_t I,Vec P,Vec,Vec)
                {
                    PosadkaFirst::Mouth(true,{C.Jaw,C.Round},nullptr,TeethLayer.Rest[I],P,I,true);
                    Dental.Rest[I].P=FromUE(P);
                });
                return OralContacts::contacts(Surface,Dental);
            };
            // В короткой серии сравниваем те же позы с прежним экспортом.
            // В --all проверяем только игровую посадку, -1 означает пропуск.
            const int Old=All ? -1:int(Contacts(Unfitted).size());
            const auto Pairs=Contacts(Mouth);
            const int TeethHits=int(std::count_if(Pairs.begin(),Pairs.end(),[](auto H){return H.first<0;}));
            const float Gap=1000*(Surface.Rest.at(1621).P.Y-Surface.Rest.at(2254).P.Y);
            std::printf("%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d\n",Pick,int(N.Now),N.T,
                C.Jaw,C.Round,C.Tension,Gap,int(Pairs.size())-TeethHits,TeethHits,int(Restart),Old);
            assert(Pairs.empty() && Gap>=0 && (C.Jaw>0 || Gap<.8f) && (C.Jaw<.8f || Gap>4.5f));
            if (Restart) assert(N.Now==S::Phase::Greeting && !C.Jaw && !C.Round && !C.Smile);
        };
        for (auto& Line:Lines)
        {
            assert(!Line.empty());
            const auto Peak=[&](auto Value)
            {
                return std::max_element(Line.begin(),Line.end(),
                    [&](const auto& A,const auto& B){return Value(S::Face(A))<Value(S::Face(B));});
            };
            const auto Jaw=Peak([](auto C){return C.Jaw;});
            assert(S::Face(*Jaw).Jaw>.8f);
            const std::set Samples{Line.begin(),Line.end()-1,Jaw,Peak([](auto C){return C.Round;}),
                Peak([](auto C){return -C.Round;}),Peak([](auto C){return C.Tension;}),
                Peak([](auto C){return C.Round*C.Jaw;})};
            if (All) {for (const auto& N:Line) Check(N);}
            else {for (auto It:Samples) Check(*It);}
            if (Jaw->Now==S::Phase::Reply)
            {
                Shot=*Jaw;
                Check(Shot);
                Shot.Begin(Book);
                Check(Shot,true);
            }
        }
    }
}
