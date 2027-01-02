// Не пересчитываем позу. Сразу после Turn.Read сохраняем фактические
// позиции с выхода компонента и нормали, переданные в секцию P35H.
#ifdef P35_DIAGONAL_VIEW
// Утюг через 75 мс после старта. Смотрим вдоль грани +45°.
if (const char* Filename=std::getenv("P35_CURB_MESH");Filename && Friend && Hz==120 && Spin==-1 &&
    Degrees==45 && Road.Side==1 && Road.Shift==0.f && Road.Grade==.125f)
{
    constexpr int First=9,FinalStep=9;
    const int Step=I;
    const auto& Rest=Full.Parts[Body].Rest;
    const auto& Index=Full.Parts[Body].Index;
#elif defined(P35_EDGE_VIEW)
// Та же сетка. Для other_side верхняя плоскость слева по мировой X.
// Повернём контрольную камеру на 180° вокруг вертикали для сравнения.
if (const char* Filename=std::getenv("P35_CURB_MESH");Filename && Kind==OtherSide && Friend && Hz==120)
{
    constexpr int First=19,FinalStep=48;
    const int Step=I;
    const auto& Rest=Mesh;
    const auto& Index=M.Parts[Body].Index;
#elif defined(P35_REVEAL_FRAME)
// Первый открытый кадр после ShowForShot. Поза ещё не успела сделать шаг.
if (const char* Filename=std::getenv("P35_CURB_MESH");Filename && Partner && Hz==120 && !Other)
{
    constexpr int First=0,FinalStep=0,Step=0;
    const auto& Rest=S.Avatar->Parts[PosadkaRig::Body].Rest;
    const auto& Index=S.Avatar->Parts[PosadkaRig::Body].Index;
    const auto& Points=Mesh.P;
#else
if (const char* Filename=std::getenv("P35_CURB_MESH");Filename && Partner && Hz==120)
{
    constexpr int First=10,FinalStep=16;
    const int Step=I-Frames+1;
    const auto& Index=S.Avatar->Parts[PosadkaRig::Body].Index;
#endif
    if (Step>=First && Step<=FinalStep)
    {
        std::ofstream Out(Filename,std::ios::binary|(Step==First ? std::ios::trunc:std::ios::app));
        if (Step==First)
        {
            std::vector<int> Id(Rest.size(),-1);
            int VertexCount=0;
            for (size_t J=0;J<Rest.size();++J) if (Rest[J].P.Y<=.35f) Id[J]=VertexCount++;
            assert(VertexCount>0 && VertexCount<65536);
            std::vector<uint16_t> Tri;
            for (size_t J=0;J<Index.size();J+=3)
            {
                if (Id[Index[J]]<0 || Id[Index[J+1]]<0 || Id[Index[J+2]]<0) continue;
                for (int K=0;K<3;++K) Tri.push_back(uint16_t(Id[Index[J+K]]));
            }
            const uint32_t Header[]={uint32_t(VertexCount),uint32_t(Tri.size())};
            Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
            Out.write(reinterpret_cast<const char*>(Tri.data()),Tri.size()*sizeof(uint16_t));
        }
        for (size_t J=0;J<Rest.size();++J)
        {
            if (Rest[J].P.Y>.35f) continue;
#ifdef P35_DIAGONAL_VIEW
            const auto Skin=Bone(B.data(),Rest[J]);
            const auto P=Rotate(World(Skin.Point(Rest[J].P)),-Angle);
            const auto Normal=Rotate(Skin.Rotate(Rest[J].N).Unit(),F.Angle-Angle);
            const float Position[]={100.f*P.Z,100.f*(P.Y+.02f),-100.f*P.X};
            const Vec SurfaceNormal{Normal.Z,-Normal.X,Normal.Y};
#elif defined(P35_EDGE_VIEW)
            const auto Skin=Bone(B.data(),Rest[J]);
            const auto P=World(Skin.Point(Rest[J].P));
            const auto Normal=Rotate(Skin.Rotate(Rest[J].N).Unit(),Yaw);
            const float Position[]={-100.f*P.Z,100.f*(P.Y+.02f),100.f*P.X};
            const Vec SurfaceNormal{-Normal.Z,Normal.X,Normal.Y};
#else
            const auto P=Actor.Transform.TransformPosition(Points[J]);
            const auto SurfaceNormal=Actor.Transform.TransformPosition(S.Dynamic[0].N[J])-Actor.Transform.Location;
            const float Position[]={float(P.X-344.),float(P.Z-80.),float(P.Y+209.)};
#endif
            const auto Pack=[](double A){return int8_t(std::lround(127.*std::clamp(A,-1.,1.)));};
            const int8_t Info[]={Pack(SurfaceNormal.X),Pack(SurfaceNormal.Z),Pack(SurfaceNormal.Y),int8_t(Rest[J].P.Y<=.125f)};
            Out.write(reinterpret_cast<const char*>(Position),sizeof(Position));
            Out.write(reinterpret_cast<const char*>(Info),sizeof(Info));
        }
        Out.close();
        assert(Out.good());
    }
}
