// №27. Игровой ввод проходит через Bill::Take. На каждом кадре сверяем
// созданные компоненты, их трансформы, свет и команду переключения камеры.
static int RunBill(int Hz,bool Foot,int Door,bool CatchWheel)
{
    using Bill::Phase;
    APosadkaMode M(Foot);
    M.BeginBill(Door==2);
    M.Parked.Ticking=!Foot;
    auto& N=M.BillRun;
    assert(N.Now==Phase::Entry && N.Trusted==(Door==2));
    assert(M.StartBulletin() && !M.StartBulletin());
    unsigned Seen=Verify(M);
    const auto Parts=M.BulletinParts;
    const auto* Camera=M.BulletinEye;
    static const std::size_t Room=Bill::Props::Room().Indices.size()/3,
        Cart=Bill::Props::Cart().Indices.size()/3,Bag=Bill::Props::Bag().Indices.size()/3,
        Panel=Bill::Props::PanelMesh().Indices.size()/3;
    assert(Parts[0]->Triangles==Room && Parts[1]->Triangles==Cart && Parts[2]->Triangles==Bag);
    for (int I=3;I<6;++I) assert(Parts[I]->Triangles==Panel);
    bool Refused=false,Opened=false,Bright=false;
    int Frames=0;
    while (!N.Ready() && Frames<32*Hz)
    {
        Bill::Input K;
        K.Gas=true;
        if (N.Now==Phase::Shots && CatchWheel && N.T>=.65 && N.PressedAt<0.) K.Act=true;
        if (N.Now==Phase::Jam && N.T>.62) K.Held=true;
        if (N.Now==Phase::Fork) K.Pick=Door==1 && !Refused ? 2:Door;
        if (N.Now==Phase::Run && std::abs(N.Center()-N.X)>18.) K.Side=Door==2 ? 1:-1;
        if (N.Now==Phase::Shelter && N.T>2.) K.Act=true;
        N.Advance(1./Hz,K);
        if (K.Pick==2 && Door==1) {assert(N.Now==Phase::Fork && !N.Choice);Refused=true;}
        const int Last=M.BulletinCut,Cuts=M.User.Cuts;
        assert(M.UpdateBulletin());
        Seen|=Verify(M);
        assert(M.User.Cuts==Cuts+int(Last!=M.BulletinCut));
        assert(M.BulletinParts==Parts && M.BulletinEye==Camera && !M.Loads);
        Bright|=M.BulletinLights[4]->Power>2.*Bill::Lamps[4].Flux;
        Opened|=Parts[3]->Location.Z>230.;
        ++Frames;
    }
    assert(N.Ready() && N.Choice==Door && N.Caught==CatchWheel && N.Aligned());
    assert(N.Y==883. && Opened==(Door==2) && Refused==(Door==1) && Bright);
    assert(Seen==(0x3fffu ^ (1u<<(CatchWheel ? 5:4))));
    assert(M.Stage.Rooms.size()==1 && M.Stage.Cameras.size()==1);
    std::printf("%d,%d,%d,%d,%d,%d,%04x,%.3f,%.3f,%zu,%zu,%zu,%zu\n",
        Hz,Foot,Door,CatchWheel,Frames,M.User.Cuts,Seen,N.X,N.Y,Room,Cart,Bag,Panel);
    // Повтор сбрасывает проход и все три секции решётки без создания новой комнаты.
    M.StopBillSound();
    M.BeginBill(Door==2);
    assert(M.UpdateBulletin() && Verify(M)==1u);
    assert(M.BulletinParts==Parts && M.BulletinEye==Camera && !N.X && !N.Y && !N.Choice);
    assert(Parts[3]->Location.Z<1. && Parts[5]->Location.Z<160.);
    M.StopBulletin();
    assert(M.User.View==M.User.Pawn);
    Restored(M,!Foot);
    return Frames;
}

static int BillCases()
{
    Failures(27);
    for (int I=2;I<6;++I)
    {
        APosadkaMode M;
        M.BeginBill();
        M.Stage.FailAt=I;
        assert(!M.StartBulletin());
        M.StopBulletin();
        Restored(M,true);
        M.Stage.FailAt=-1;
        M.BeginBill();
        assert(M.StartBulletin());
        M.BulletinParts[I]->Alive=false;
        assert(!M.UpdateBulletin());
        M.StopBulletin();
        Restored(M,true);
    }
    // Нельзя одновременно показывать кафе и коридор. После остановки
    // разрешён возврат к каждой постановке, включая телевизионный выпуск.
    APosadkaMode M;
    const auto News=M.Broadcast;
    M.BeginShift();
    M.BeginBill();
    assert(!M.StartBulletin() && M.Stage.Rooms.empty());
    M.StopBulletin();
    M.Broadcast=News;
    assert(M.StartBulletin());
    Verify(M);
    M.StopBulletin();
    M.BeginBill();
    assert(M.StartBulletin());
    Verify(M);
    M.Broadcast=News;
    assert(!M.UpdateBulletin());
    M.StopBulletin();
    Restored(M,true);
    M.BeginShift();
    assert(M.StartBulletin());
    Verify(M);
    M.StopBulletin();
    M.BeginBill();
    assert(M.StartBulletin());
    Verify(M);
    const int Cuts=M.User.Cuts;
    M.StopBulletin(false);
    assert(M.User.Cuts==Cuts);
    Restored(M,false);
    std::puts("hz,foot,door,caught,frames,cuts,mask_hex,x,y,room_triangles,cart_triangles,bag_triangles,panel_triangles");
    int Ref[2][2]={};
    for (int Hz:{30,60,120}) for (bool Foot:{false,true})
        for (int Door:{1,2}) for (bool Caught:{false,true})
        {
            const int Frames=RunBill(Hz,Foot,Door,Caught);
            auto& Baseline=Ref[Door-1][Caught];
            if (!Baseline) Baseline=Frames;
            assert(std::abs(double(Frames)/Hz-Baseline/30.)<.16);
        }
    return 0;
}
