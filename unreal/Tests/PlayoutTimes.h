// Длительности очередей на маршруте VoiceTrip. Их сверяет ChapterTakes
// с настоящим результатом PlayChapterSignal и микшером из проекта.
#pragma once

namespace PlayoutTimes
{
inline double Length(const PosadkaContract::Take& V)
{
    using P=PosadkaContract::Phase;
    switch (V.Now)
    {
    case P::Entry:return 6.;
    case P::Read:case P::Case:case P::Tape:case P::Seal:return 4.;
    case P::Miss:case P::Review:return 2.;
    case P::Answer:return 10.;
    default:return 0.;
    }
}
inline double Length(const PosadkaWindow::Take& V)
{
    using P=PosadkaWindow::Phase;
    switch (V.Now)
    {
    case P::Entry:case P::Proof:case P::Answer:return 8.;
    case P::Ticket:case P::Wrong:case P::Review:return 4.;
    default:return 0.;
    }
}
inline double Length(const PosadkaStudio::Take& V)
{
    using P=PosadkaStudio::Phase;
    switch (V.Now)
    {
    case P::Entry:case P::Mix:case P::Answer:return 8.;
    case P::Listen:case P::Review:return 4.;
    case P::Miss:return 2.;
    default:return 0.;
    }
}
inline double Length(const PosadkaAdvance::Take& V)
{
    using P=PosadkaAdvance::Phase;
    switch (V.Now)
    {
    case P::Entry:case P::Live:case P::Answer:return 6.;
    case P::Inspect:case P::Trial:case P::Review:return 4.;
    default:return 0.;
    }
}
inline double Length(const PosadkaCourtesy::Take& V)
{
    return V.Now==PosadkaCourtesy::Phase::Grip ? 0.:.001*V.DurationMs();
}
inline double Length(const PosadkaBrace::Take& V)
{
    return V.Now==PosadkaBrace::Phase::Fall ? 0.:.001*V.DurationMs();
}
inline double Length(const PosadkaFund::Take& V){return V.Parts()*2.4;}
inline double Length(const PosadkaSuite::Take& V){return V.Parts()*2.4;}
inline double Length(const PosadkaTour::Take& V){return V.Parts()*PosadkaTour::Seconds;}
inline double Length(const PosadkaSolo::Take& V){return V.Parts()*PosadkaSolo::Seconds;}
inline double Length(const PosadkaEight::Take& V)
{
    return V.Now==PosadkaEight::Phase::Count ? 0.:.001*V.DurationMs();
}
inline double Length(PosadkaEscape::Event E){return E==PosadkaEscape::Event::None ? 0.:.001*PosadkaEscape::DurationMs;}
inline double Length(PosadkaCylinder::Event E){return PosadkaCylinder::Part(E).Role!=PosadkaCylinder::Voice::None ? 2.8:0.;}
}
