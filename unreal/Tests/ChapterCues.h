// №41–46. Все звуковые события для проверки реплик и игровой очереди.
// У переезда ответ идёт отдельным событием, доступным после окна отмены.
#pragma once
#include "PosadkaChapterCues.h"
#include "PosadkaSidingSound.h"

namespace ChapterCueTests
{
inline PosadkaSiding::Event Event(const PosadkaSiding::Take& V)
{
    using E=PosadkaSiding::Event;
    if (V.Tape()) return !V.Part() ? E::Lead:V.Muted() ? E::Gap:E::Reply;
    if (V.Now==PosadkaSiding::Phase::Call) return E::Call;
    if (V.Now==PosadkaSiding::Phase::Hold) return E::Hold;
    return V.Pick==1 ? E::Card:V.Pick==2 ? E::Keep:E::Number;
}

template<class F>
void Visit(F Callback)
{
    {
        using P=PosadkaDuet::Phase;
        for (bool Partner:{false,true}) for (bool Masked:{false,true}) for (bool Receipt:{false,true})
        for (bool Mark:{false,true}) for (bool Chime:{false,true}) for (int Pick:{1,2,3})
        {
            PosadkaDuet::Take V;
            V.Partner=Partner;V.Masked=Masked;V.Receipt=Receipt;V.Mark=Mark;V.Chime=Chime;
            V.Cut(P::Arrival);Callback(V);
            V.Pick=Pick;
            V.Cut(P::Brief);Callback(V);
            if (!V.Private())
            {
                V.Cut(P::Start);Callback(V);
                V.Cut(P::Miss);Callback(V);
            }
            V.Passed=true;
            V.Cut(P::Play);Callback(V);
            V.Cut(P::Call);Callback(V);
            for (int Edit:{1,2}) {V.Edit=Edit;V.Cut(P::Close);Callback(V);}
        }
    }
    {
        using P=PosadkaMothersYard::Phase;
        for (bool Joint:{false,true}) for (bool Foyer:{false,true}) for (bool Fire:{false,true})
        {
            PosadkaMothersYard::Take V;
            V.Joint=Joint;V.Foyer=Foyer;V.Fire=Fire;
            for (auto Phase:{P::Arrival,P::Lift,P::Miss,P::Pin,P::Open,P::Ask})
            {
                V.Cut(Phase);Callback(V);
            }
            for (int Pick=1;Pick<=2+Joint;++Pick)
            {
                V.Pick=Pick;
                for (auto Phase:{P::Talk,P::Key,P::Leave}) {V.Cut(Phase);Callback(V);}
            }
        }
    }
    {
        using P=PosadkaWall::Phase;
        for (bool Fire:{false,true}) for (int Answer:{1,2,3})
        {
            PosadkaWall::Take V;
            V.Truth=Answer!=2;V.Read=Answer==3;V.Fire=Fire;
            V.Cut(P::Arrival);Callback(V);
            for (int Channel:{1,2,3})
            {
                V.Channel=Channel;
                V.Cut(P::Listen);Callback(V);
                V.Cut(P::Miss);Callback(V);
            }
            V.Mask=7;
            V.Cut(P::Voices);Callback(V);
            for (int Pick:{1,2})
            {
                V.Pick=Pick;
                V.Cut(P::Preview);Callback(V);
                V.Cut(P::Copy);Callback(V);
                V.Cut(P::Walk);Callback(V);
            }
        }
    }
    {
        using P=PosadkaLatch::Phase;
        for (bool Edited:{false,true}) for (bool Honest:{false,true}) for (int Evidence:{0,1,2})
        {
            PosadkaLatch::Take V;
            V.Edited=Edited;V.Honest=Honest;V.Fire=Evidence==1;V.Neighbour=Evidence==2;
            V.Cut(P::Arrival);Callback(V);
            V.Cut(P::Replay);Callback(V); // WallSound, а не LatchSound
            for (int Pick=1;Pick<=2+V.Evidence();++Pick)
            {
                V.Pick=Pick;V.Called=Pick==1;
                if (Pick==1) for (auto Phase:{P::First,P::Miss,P::Second}) {V.Cut(Phase);Callback(V);}
                for (auto Phase:{P::Answer,P::Tray,P::Exit}) {V.Cut(Phase);Callback(V);}
            }
        }
    }
    {
        using P=PosadkaSpare::Phase;
        for (int Lock:{0,1,2})
        {
            PosadkaSpare::Take V;
            V.Jammed=Lock==1;V.Share=Lock==2;
            V.Cut(P::Arrival);Callback(V);
            for (int Item:{1,2,3}) {V.Item=Item;V.Cut(P::Inspect);Callback(V);}
            V.Item=0;V.Step=1;
            for (auto Phase:{P::Return,P::Roll,P::Miss}) {V.Cut(Phase);Callback(V);}
            V.Step=2;V.Cut(P::Listen);Callback(V);
            for (int Step:{2,3}) for (int Pick=1;Pick<=2+V.Share;++Pick)
            {
                V.Step=Step;V.Pick=Pick;
                V.Cut(P::Hand);Callback(V);
                V.Cut(P::Exit);Callback(V);
            }
        }
    }
    {
        using P=PosadkaSiding::Phase;
        for (int Key:{1,2,3}) for (bool Fight:{false,true}) for (bool Edited:{false,true})
        {
            if (Key==3 && Fight) continue;
            PosadkaSiding::Take V;
            V.Trusted=Key==1;V.Shared=Key==3;V.Fight=Fight;V.Edited=Edited;
            V.Cut(P::Call);Callback(V);
            V.Cut(P::Hold);Callback(V);
            V.Here=true;
            V.Cut(P::Preview);Callback(V);V.T=2.;Callback(V);
            for (int Pick=1;Pick<=2+Edited;++Pick)
            {
                V.Pick=Pick;
                if (Pick!=2) {V.Cut(P::Play);Callback(V);V.T=2.;Callback(V);}
                V.Cut(P::Answer);Callback(V);
            }
        }
    }
}
}
