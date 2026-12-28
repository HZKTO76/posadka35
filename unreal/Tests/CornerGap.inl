// Pair a recorded pose with the full set of nominal oncoming poses on
// the nearby 64 m of the paired line. No reaction to an extra actual car.
// Positive SAT separation is a lower bound at the tested samples only.
struct Encounter
{
    struct Box
    {
        double X,Y,C,S,Length,Width;
        explicit Box(const Pose& P):X(P.X),Y(P.Y),C(std::cos(P.Heading)),S(std::sin(P.Heading)),
            Length(Body(P).HalfLength),Width(Body(P).HalfWidth) {}
        double Separate(const Box& B) const
        {
            const double X0=B.X-X,Y0=B.Y-Y;
            const double K=std::abs(C*B.C+S*B.S),L=std::abs(C*B.S-S*B.C);
            return std::max({std::abs(X0*C+Y0*S)-Length-B.Length*K-B.Width*L,
                std::abs(Y0*C-X0*S)-Width-B.Width*K-B.Length*L,
                std::abs(X0*B.C+Y0*B.S)-B.Length-Length*K-Width*L,
                std::abs(Y0*B.C-X0*B.S)-B.Width-Width*K-Length*L});
        }
    };
    std::vector<Box> Other;
    Encounter(const Flow& F,Bend B)
    {
        const auto& R=F.Roads[B.Index^1];
        const double Center=Site::Reverse(F,B);
        for(int I=-640;I<=640;++I) Other.emplace_back(R.Sample(Center+.05*I,4));
    }
    double Gap(const Pose& Car) const
    {
        const Box A(Car);
        double Best=1.e6;
        for(const auto& B:Other) Best=std::min(Best,A.Separate(B));
        return Best;
    }
};
