// PERIGEE procedural audio: engine hum + UI blips, no assets/SDL_mixer.
// Included inside client namespace; uses platform.h SDL audio subset.
#pragma once
struct Audio {
    SDL_AudioDeviceID dev=0;
    float engine=0;      // 0..1 throttle-ish
    float boost=0;
    float blip=0;        // decaying UI tone
    float blip_freq=880;
    double phase=0, phase2=0;
    bool muted=false;
    static void cb(void* ud, unsigned char* stream, int len){
        Audio* a=(Audio*)ud; short* out=(short*)stream; int n=len/2;
        for(int i=0;i<n;i++){
            a->phase += 6.2831853*(55+90*a->engine+60*a->boost)/44100.0;
            a->phase2 += 6.2831853*a->blip_freq/44100.0;
            double v = 0.16*a->engine*std::sin(a->phase)
                     + 0.05*a->engine*std::sin(a->phase*2.7)
                     + 0.10*a->boost*std::sin(a->phase*3.1)
                     + 0.18*a->blip*std::sin(a->phase2);
            a->blip*=0.9995f;
            if(a->muted) v=0;
            out[i]=(short)std::clamp(v,-0.9,0.9)*32767;
        }
    }
    void init(){
        SDL_AudioSpec want{}; want.freq=44100; want.format=0x8010; // AUDIO_S16
        want.channels=1; want.samples=1024; want.callback=cb; want.userdata=this;
        SDL_AudioSpec got{};
        dev=SDL_OpenAudioDevice(nullptr,0,&want,&got,0);
        if(dev) SDL_PauseAudioDevice(dev,0);
    }
    void tone(float f){ blip_freq=f; blip=1; }
};
