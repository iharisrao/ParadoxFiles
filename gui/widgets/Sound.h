#pragma once

namespace Sound
{
    enum class Effect
    {
        Click,
        Tick,
        Whoosh,
        Pin,
        Sting
    };

    void startMusic();
    void installClickSounds();
    void toggleMute();
    bool muted();
    void play(Effect effect);
    void shutdown();
}
