// Included in RunnerAudioSpatial.cpp. Only -RunnerAudioProbe calls this.
// These numerical inputs never enter the UE mixer or a playback device.
void ProbePaths(UWorld* World)
{
    using namespace Runner;
    const Transmission Open=Paths(World,FVector(250.,0.,1620.),FVector(390.,0.,1620.));
    // Cross the living room shell (group 3, Y 1400..1480) above the sofa.
    const Transmission Wall=Paths(World,FVector(-900.,1280.,1880.),FVector(-900.,1570.,1880.));
    std::array<Transmission,5> PathsAtEdge{};
    PathsAtEdge[0]=Wall;
    const auto Edge=Transmission::combine(PathsAtEdge);
    const auto Decoded=Transmission::unpack(Edge.packed());
    auto Ratio=[&](double Frequency){
        auto Input=std::make_shared<std::vector<float>>(4801);
        for(unsigned I=0;I<Input->size();++I)
            (*Input)[I]=.04f*float(std::sin(Frequency*2.*UE_DOUBLE_PI*I/48000.));
        const SpatialCue Cue{Input,0,0,1.f,1.f};
        SpatialVoice Voice(Cue);
        AcousticFrame State;
        State.playing=true;
        State.sfx=100;
        Voice.set(State);
        auto Power=[&](Transmission Profile){
            Voice.path.store(Profile.packed(),std::memory_order_relaxed);
            SpatialCursor Cursor;
            std::array<float,480> Samples{};
            double Energy=0.;
            for(int32 Block=0;Block<10;++Block){
                Cursor.render(Voice,Samples.data(),int(Samples.size()));
                if(Block>=5)for(float V:Samples)Energy+=double(V)*V;
            }
            return Energy;
        };
        const double Base=Power(Open);
        return Base>0.?std::sqrt(Power(Wall)/Base):0.;
    };
    const double Bass=Ratio(120.),Treble=Ratio(8000.);
    // The edge should recover significant high frequencies while the solid
    // path has substantially less high-band energy than the low band.
    const bool Passed=Open.bass>.999f&&Open.treble>.999f&&Wall.bass>.45f&&Wall.bass<.74f&&
        Wall.treble>.08f&&Wall.treble<.35f&&Edge.bass>Wall.bass&&Edge.treble>Wall.treble&&
        Edge.bass<Open.bass&&Edge.treble<Open.treble&&
        FMath::Abs(Decoded.bass-Edge.bass)<.00001f&&FMath::Abs(Decoded.treble-Edge.treble)<.00001f&&
        Bass>.46&&Bass<.76&&Treble>.1&&Treble<.41&&Treble<Bass*.7;
    UE_LOG(LogRunnerSpatial,Display,TEXT("RunnerPathProbe open %.4f/%.4f wall %.4f/%.4f partial %.4f/%.4f, wall/open RMS 120 Hz %.5f 8000 Hz %.5f"),
        Open.bass,Open.treble,Wall.bass,Wall.treble,Edge.bass,Edge.treble,Bass,Treble);
    if(Passed){
        UE_LOG(LogRunnerSpatial,Display,TEXT("PASS RunnerPathProbe: live wall and clear paths, weighted edge, control precision, spectral attenuation"));
    }else{
        UE_LOG(LogRunnerSpatial,Error,TEXT("RunnerPathProbe failed geometry or two-band response checks"));
    }
}
