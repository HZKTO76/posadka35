// Run the production handover and TickProof. Only key state, visibility,
// the parked transform and the disk writer come from the host fixture.
void CheckProof()
{
    using namespace PosadkaStory;
    int Runs=0;
    for (int Hz:{30,60,120}) for (bool Utug:{false,true}) for (int Side:{-1,1})
    {
        Pair P;
        auto& M=P.Mode;
        auto& C=M.Story;
        M.bStory=true;
        M.bFreeDuo=false;
        C.Place=Stop::Paint;
        C.Lead=C.StationDriver=Utug ? Hero::Utyug:Hero::Tsarev;
        C.Together=C.Film=true;
        UPosadkaHero Pilot;
        P.Car.Pilot=&Pilot;
        P.A.Utug=Utug;
        P.B.Utug=!Utug;
        M.RestoreLead();
        const auto Tick=[&](int Keys=0)
        {
            P.PC.Keys=Keys;
            M.TickProof(1.f/Hz);
            return M.Trial.Next();
        };
        const auto Tab=[&]()
        {
            P.PC.Keys=EKeys::Tab;
            assert(M.PassKey());
            M.RecordLead(); // as in TickStory
            Tick(EKeys::Tab);
        };
        const FVector Origin{1700,-430,0};
        P.Car.Position=Origin;
        const auto Left=Origin+P.First.Position,Right=Origin+P.Second.Position;
        P.First.Position=Origin+FVector{-270.,90.*Side,91};
        P.Second.Position=Origin+FVector{Proof::PlateX-400.,0,91};
        M.PaintMetres=35.01;
        assert(Tick(EKeys::E)==Instruction::None);
        M.PaintMetres=35.;
        const auto LineUp=[&]()
        {
            assert(Tick()==Instruction::SetMark);
            assert(Tick(EKeys::E)==Instruction::Change && M.Trial.Marked());
            Tab();
            assert(M.Walker==&P.Second && M.Companion==&P.First && P.PC.Pawn==&P.Second);
            assert(!M.Walker->ThirdPerson() && Pilot.HasRole(!Utug));
            P.PC.View={};
            assert(Tick()==Instruction::Aim && M.World.Photos>0);
            const auto Plate=Origin+FVector{Proof::PlateX,0,Proof::PlateZ};
            assert((M.World.Plate-Plate).SizeSquared()==0.);
            assert((M.World.Eye-P.Second.GetPawnViewLocation()).SizeSquared()==0.);
            assert(M.Trial.Distance()==4.);
            P.PC.View.Pitch=std::atan2(Plate.Z-M.World.Eye.Z,400.)*180./3.141592653589793;
            M.World.Wall=true;
            assert(Tick(EKeys::E)==Instruction::Blocked && !M.Trial.Progress());
            M.World.Wall=false;
            assert(Tick(EKeys::E)==Instruction::Release && !M.Trial.Progress());
            assert(Tick()==Instruction::Expose);
            // Centre clear but one corner behind a fence.
            M.World.BlockPhoto=M.World.Photos+5;
            assert(Tick(EKeys::E)==Instruction::Blocked && !M.Trial.Progress());
            assert(M.World.Photos==M.World.BlockPhoto);
            assert(Tick()==Instruction::Expose);
        };
        LineUp();
        for (int I=0;I<Hz/3;++I) Tick(EKeys::E);
        assert(M.Trial.Progress()>0. && M.Saves==1);
        M.Pursuit.Stars=1;
        assert(Tick(EKeys::E)==Instruction::None && !M.Trial.Progress() && !M.Trial.Marked());
        M.Pursuit.Stars=0;
        assert(Tick()==Instruction::FindDriver && C.Place==Stop::Paint);
        Tab();
        LineUp();
        const int Before=M.Saves;
        for (int I=1;I<Hz*7/10;++I)
            assert(Tick(EKeys::E)==Instruction::Expose && M.Saves==Before);
        assert(Tick(EKeys::E)==Instruction::Print && M.Saves==Before+1);
        assert(C.Place==Stop::Station && C.SecondPass && !C.Caught && C.Lead==(Utug ? Hero::Tsarev:Hero::Utyug));
        for (int I=0;I<Hz;++I) Tick(EKeys::E);
        assert(M.Saves==Before+1 && !M.CanBoard());
        P.First.Position=Left;
        P.Second.Position=Right;
        Tick(EKeys::F);
        P.Board();
        assert(M.Saves==Before+1 && C.SecondPass && Pilot.HasRole(!Utug));
        ++Runs;
    }
    std::printf("Proof: %d paired runs with interrupted exposure, visibility, single save and boarding OK\n",Runs);
}
