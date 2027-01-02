// Общая траектория Читырки для отдельного заезда и сквозного прохождения.
// M, V, Hz, Key и Heard задаёт стенд. Позицию фургона меняет только TickConvoy.
const double Start=-C::Distance(C::Road::Ready,C::Mark(0.));
const double Dt=1./Hz;
double Along=Start,Speed=0.,MaxVan=0.,MaxTow=0.,Signal=-1.,MinGap=100.,MaxGap=0.;
const auto Position=[&](double Offset=0.,bool Reverse=false)
{
    const auto A=C::Place(std::max(0.,Along));
    const double X=std::cos(A.Yaw),Y=std::sin(A.Yaw);
    const double Back=std::clamp(Along/Start,0.,1.);
    M.Auto.At={100.*(A.X+Back*(C::Road::Ready.X-A.X)-Offset*Y),
        100.*(A.Y+Back*(C::Road::Ready.Y-A.Y)+Offset*X),100.*A.Z};
    M.Auto.Forward=Reverse ? FVector2D{-X,-Y}:FVector2D{X,Y};
    M.Auto.Speed={100.*Speed*X,100.*Speed*Y};
    M.Steady=std::abs(Speed)<.25;
};
const auto Roll=[&](double Requested,bool Pass=false)
{
    const double Next=Speed+std::clamp(Requested-Speed,(Speed<0. ? -1.65:-3.2)*Dt,(Speed<0. ? 3.2:1.65)*Dt);
    Along+=.5*(Speed+Next)*Dt;
    Speed=Next;
    // При объезде стоящего фургона оставляем ширину полосы сбоку.
    const double Wide=Pass ? 3.6*std::clamp((10.-std::abs(Along-C::Road::Failure))/5.,0.,1.):0.;
    Position(Wide);
    const auto Previous=V.Phase;
    const double Before=V.At,OldSpeed=V.Speed;
    Key(K::None);
    const bool Pull=Previous==L::Haul;
    const double Limit=Pull ? 5.:10.5;
    assert(V.At>=Before && V.At-Before<=Dt*Limit+.0011);
    assert(V.Speed>=0. && V.Speed<=Limit && V.Speed-OldSpeed<=(Pull ? 1.75:2.2)*Dt+1.e-6);
    if (Pull)
    {
        assert(!V.Slack && V.Phase!=L::Hook);
        const double Gap=C::Distance(C::Mark(V.At),C::Mark(Along));
        MinGap=std::min(Gap,MinGap);MaxGap=std::max(Gap,MaxGap);
        MaxTow=std::max(MaxTow,V.Speed);
    }
    else MaxVan=std::max(MaxVan,V.Speed);
    if (V.Playing==Cue::Signal && Signal<0.)
    {
        Signal=C::Road::Swap-V.At;
        Heard(E::Signal);assert(Signal>=44. && Signal<=45.);
    }
};
const auto StopAt=[&](double Goal,double Limit,bool Pass=false)
{
    while (std::abs(Goal-Along)>.004 || std::abs(Speed)>.012)
    {
        const double D=Goal-Along;
        const double Wanted=std::min({Limit,std::sqrt(2.9*std::abs(D)),3.*std::abs(D)});
        Roll(std::copysign(Wanted,D),Pass);
    }
    Speed=0.;Position();
};
const auto Follow=[&](L Leg)
{
    while (V.Phase==Leg)
        Roll(std::clamp(V.Speed+.9*(V.At-Along-10.),0.,11.));
    while (Speed>.001) Roll(0.);
    assert(std::abs(V.At-Along-10.)<1.5);
};
