#pragma once
// Where Fauna sends what an animal's sounds need. FaunaAudio mixes them. The
// simulation runs the same with none attached.
struct CreatureSounds {
    // Once per animal and step, so that a sound follows its owner.
    virtual void track(int species,float metres,float pan)noexcept=0;
    virtual void play(int species,int event,float metres,float pan,float gain=1.f)noexcept=0;
protected:
    ~CreatureSounds()=default;
};
