#include "Sound.h"

#ifdef VH_AUDIO
#include <SFML/Audio.hpp>
#include <cmath>
#include "../core/Algo.h"
#include "../core/Box.h"

namespace {
struct Audio {
    static constexpr unsigned kRate = 22050;
    static constexpr double kPi = 3.14159265358979;
};

// tiny deterministic noise generator (a local value, so no global state)
struct Noise {
    unsigned s = 12345u;
    double next() { s = s * 1664525u + 1013904223u; return ((double)(s >> 8) / 8388608.0) - 1.0; }   // -1 .. 1
};

void put(List<sf::Int16>& out, double v) {
    if (v > 1.0) v = 1.0;
    if (v < -1.0) v = -1.0;
    out.push_back((sf::Int16)(v * 30000.0));
}
double sine(double hz, double t) { return std::sin(2 * Audio::kPi * hz * t); }
int frames(double secs) { return (int)(Audio::kRate * secs); }
// note with a soft attack and an exponential decay (a pure tone plus a quiet octave)
double tone(double hz, double t, double len) {
    double env = (t < 0.008 ? t / 0.008 : 1.0) * std::exp(-4.0 * t / len);
    return env * (sine(hz, t) + 0.25 * sine(2.0 * hz, t));
}
// one note at time `at` seconds inside a longer sound
void note(List<double>& mix, double hz, double at, double len, double gain) {
    int i0 = frames(at), n = frames(len * 1.6);
    for (int i = 0; i < n; ++i) {
        size_t k = (size_t)(i0 + i);
        if (k >= mix.size()) break;
        mix[k] += gain * tone(hz, (double)i / Audio::kRate, len);
    }
}
List<sf::Int16> finish(const List<double>& mix) {
    List<sf::Int16> o;
    for (size_t i = 0; i < mix.size(); ++i) put(o, mix[i]);
    return o;
}
List<double> blank(double secs) { List<double> m; m.assign((size_t)frames(secs), 0.0); return m; }

// ---- the sounds. All short and soft: the puzzle is the focus, sound only confirms what happens. -----------------------------------
List<sf::Int16> makeType() {                      // typing tick
    List<sf::Int16> o; Noise n;
    for (int i = 0; i < frames(0.03); ++i) { double t = (double)i / Audio::kRate; put(o, 0.35 * n.next() * std::exp(-t * 180.0) + 0.25 * sine(900, t) * std::exp(-t * 150.0)); }
    return o;
}
List<sf::Int16> makeWhoosh() {                    // airy sweep
    List<sf::Int16> o; Noise n; double lp = 0;
    int N = frames(0.6);
    for (int i = 0; i < N; ++i) {
        double k = (double)i / N, env = std::sin(Audio::kPi * k);
        lp += (n.next() - lp) * (0.04 + 0.35 * k);
        put(o, 0.9 * lp * env * env);
    }
    return o;
}
List<sf::Int16> makeClick() {                     // button press
    List<sf::Int16> o;
    for (int i = 0; i < frames(0.07); ++i) { double t = (double)i / Audio::kRate; put(o, 0.45 * sine(520 + 5600 * t, t) * std::exp(-t * 60.0)); }
    return o;
}
List<sf::Int16> makeArp(const double* hz, int count, double step, double len) {
    List<double> m = blank(step * (count - 1) + len * 1.6 + 0.05);
    for (int k = 0; k < count; ++k) note(m, hz[k], k * step, len, 0.35);
    return finish(m);
}
List<sf::Int16> makeTick() {                      // compare / visit
    List<sf::Int16> o;
    for (int i = 0; i < frames(0.035); ++i) { double t = (double)i / Audio::kRate; put(o, 0.5 * sine(1500, t) * std::exp(-t * 130.0)); }
    return o;
}
List<sf::Int16> makeGood() {                      // two rising notes
    List<double> m = blank(0.4);
    note(m, 660.0, 0.0, 0.12, 0.4);
    note(m, 880.0, 0.08, 0.2, 0.4);
    return finish(m);
}
List<sf::Int16> makeBad() {                       // low dull thud with a falling pitch
    List<sf::Int16> o; Noise n;
    for (int i = 0; i < frames(0.22); ++i) {
        double t = (double)i / Audio::kRate;
        put(o, 0.7 * sine(150.0 - 360.0 * t, t) * std::exp(-t * 14.0) + 0.15 * n.next() * std::exp(-t * 40.0));
    }
    return o;
}
List<sf::Int16> makeBeep() {                      // alarm rose
    List<sf::Int16> o;
    for (int i = 0; i < frames(0.09); ++i) {
        double t = (double)i / Audio::kRate, sq = sine(880, t) > 0 ? 1.0 : -1.0;
        put(o, 0.22 * sq * (t < 0.01 ? t / 0.01 : 1.0) * (t > 0.07 ? (0.09 - t) / 0.02 : 1.0));
    }
    return o;
}
List<sf::Int16> makeSwap() {                      // quick two-room whoosh
    List<sf::Int16> o; Noise n; double lp = 0;
    int N = frames(0.16);
    for (int i = 0; i < N; ++i) {
        double k = (double)i / N, env = std::sin(Audio::kPi * k);
        lp += (n.next() - lp) * (0.1 + 0.5 * k);
        put(o, 0.8 * lp * env);
    }
    return o;
}
List<sf::Int16> makeRotate() {                    // creaking turn then a soft thud
    List<sf::Int16> o; Noise n;
    int N = frames(0.38);
    for (int i = 0; i < N; ++i) {
        double t = (double)i / Audio::kRate, k = (double)i / N;
        double creak = 0.18 * (sine(170 + 90 * k + 12 * sine(23, t), t) > 0 ? 1.0 : -1.0) * std::sin(Audio::kPi * std::fmin(1.0, k * 1.6));
        double thud = k > 0.62 ? 0.6 * sine(90, t) * std::exp(-(k - 0.62) * 22.0) : 0.0;
        put(o, creak * (k < 0.62 ? 1.0 : 0.0) + thud + (k > 0.62 ? 0.05 * n.next() * std::exp(-(k - 0.62) * 30.0) : 0.0));
    }
    return o;
}
List<sf::Int16> makePop() {                       // insert / unlink / extract
    List<sf::Int16> o;
    for (int i = 0; i < frames(0.09); ++i) { double t = (double)i / Audio::kRate; put(o, 0.55 * sine(420 + 5200 * t, t) * std::exp(-t * 38.0)); }
    return o;
}
List<sf::Int16> makeWarn() {                      // balance alert: two falling soft notes
    List<double> m = blank(0.5);
    note(m, 466.0, 0.0, 0.15, 0.35);
    note(m, 349.0, 0.14, 0.2, 0.35);
    return finish(m);
}
List<sf::Int16> makeSting() {                     // level start: sneaky three-note rise
    List<double> m = blank(0.8);
    note(m, 262.0, 0.0, 0.2, 0.3);
    note(m, 330.0, 0.14, 0.2, 0.3);
    note(m, 392.0, 0.28, 0.35, 0.34);
    return finish(m);
}
List<sf::Int16> makeCoin() {                      // bright coin ping
    List<double> m = blank(0.5);
    note(m, 1568.0, 0.0, 0.08, 0.35);
    note(m, 2093.0, 0.07, 0.28, 0.35);
    return finish(m);
}
List<sf::Int16> makeFreeze() {                    // icy glitter falling in pitch + crackle
    List<sf::Int16> o; Noise n;
    for (int i = 0; i < frames(0.6); ++i) {
        double t = (double)i / Audio::kRate;
        double v = 0.18 * (sine(2400 - 1800 * t, t) + 0.6 * sine(3100 - 2200 * t, t)) * std::exp(-t * 3.5);
        if (n.next() > 0.985) v += 0.3 * std::exp(-t * 2.0);                // little crackles
        put(o, v);
    }
    return o;
}
List<sf::Int16> makeThaw() {                      // the freeze reversed: rising and softer
    List<sf::Int16> o;
    for (int i = 0; i < frames(0.45); ++i) {
        double t = (double)i / Audio::kRate, k = t / 0.45;
        put(o, 0.2 * (sine(600 + 1500 * k, t) + 0.5 * sine(900 + 2000 * k, t)) * std::sin(Audio::kPi * k) * std::sin(Audio::kPi * k));
    }
    return o;
}
List<sf::Int16> makeGhost() {                     // wobbling low "ooo"
    List<sf::Int16> o;
    for (int i = 0; i < frames(0.7); ++i) {
        double t = (double)i / Audio::kRate, k = t / 0.7;
        put(o, 0.3 * sine(300 + 120 * sine(5, t) + 80 * k, t) * std::sin(Audio::kPi * k));
    }
    return o;
}
List<sf::Int16> makeHint() {                      // bulb "ding"
    List<double> m = blank(0.8);
    note(m, 1320.0, 0.0, 0.45, 0.4);
    note(m, 1980.0, 0.0, 0.3, 0.12);
    return finish(m);
}
List<sf::Int16> makeBuy() {                       // cha-ching
    List<double> m = blank(0.7);
    note(m, 1760.0, 0.0, 0.09, 0.35);
    note(m, 2349.0, 0.09, 0.09, 0.35);
    note(m, 3136.0, 0.18, 0.3, 0.35);
    return finish(m);
}
List<sf::Int16> makeLocked() {                    // short buzz
    List<sf::Int16> o;
    for (int i = 0; i < frames(0.16); ++i) {
        double t = (double)i / Audio::kRate;
        put(o, 0.2 * (sine(110, t) > 0 ? 1.0 : -1.0) * (t < 0.12 ? 1.0 : (0.16 - t) / 0.04));
    }
    return o;
}
List<sf::Int16> makeClunk() {                     // heavy vault thunk with a metallic shimmer
    List<sf::Int16> o; Noise n;
    for (int i = 0; i < frames(0.9); ++i) {
        double t = (double)i / Audio::kRate;
        double v = 0.75 * sine(68, t) * std::exp(-t * 7.0) + 0.1 * n.next() * std::exp(-t * 30.0);
        if (t > 0.2) v += 0.14 * (sine(620, t) + 0.6 * sine(1240, t)) * std::exp(-(t - 0.2) * 3.0);
        put(o, v);
    }
    return o;
}
List<sf::Int16> makeSiren() {                     // quiet two-second alarm loop (a slow rising / falling tone)
    List<sf::Int16> o;
    int N = frames(2.0);
    double ph = 0;
    for (int i = 0; i < N; ++i) {
        double k = (double)i / N;
        double hz = 640 + 220 * std::sin(2 * Audio::kPi * k);
        ph += 2 * Audio::kPi * hz / Audio::kRate;
        put(o, 0.2 * std::sin(ph));
    }
    return o;
}
List<sf::Int16> makeAmbient() {                   // fallback pad: slowly beating low chord, 12 s, loops seamlessly
    List<sf::Int16> o;
    const double secs = 12.0;
    const double hz[4] = {110.0, 164.5, 220.0, 277.5};
    int N = frames(secs);
    for (int i = 0; i < N; ++i) {
        double t = (double)i / Audio::kRate, v = 0;
        for (int k = 0; k < 4; ++k) {
            double f = std::floor(hz[k] * secs + 0.5) / secs;
            double lfo = 0.6 + 0.4 * std::sin(2 * Audio::kPi * (double)(k + 1) / secs * t + k);
            v += 0.11 * lfo * sine(f, t);
        }
        put(o, v);
    }
    return o;
}

// how loud each effect is (0..100): everything is quiet, the tick-like ones quietest
float volumeOf(int sfx) {
    switch (sfx) {
        case Sfx::Type: return 28.f;
        case Sfx::Tick: return 22.f;
        case Sfx::Swap: case Sfx::Pop: return 34.f;
        case Sfx::Click: return 40.f;
        case Sfx::Beep: return 34.f;
        case Sfx::Good: case Sfx::Bad: case Sfx::Warn: return 46.f;
        case Sfx::Win: case Sfx::Lose: case Sfx::Sting: case Sfx::Clunk: return 55.f;
        default: return 46.f;
    }
}
} // namespace

struct SoundSystem::Impl {
    sf::SoundBuffer buf[Sfx::Count];
    sf::SoundBuffer ambientBuf, sirenBuf;
    sf::Sound voices[12];
    sf::Sound ambient, siren;
    sf::Music music;
    bool musicOk = false;
    int nextVoice = 0;
    bool ok = false;
    bool load(sf::SoundBuffer& b, const List<sf::Int16>& s) { return b.loadFromSamples(s.data(), s.size(), 1, Audio::kRate); }
};

SoundSystem::SoundSystem() {}
SoundSystem::~SoundSystem() { delete impl_; }
bool SoundSystem::available() const { return impl_ && impl_->ok; }
bool SoundSystem::musicPlaying() const { return impl_ && impl_->musicOk; }

void SoundSystem::start(const std::string& assetDir) {
    if (impl_) return;
    impl_ = new Impl();
    const double winN[5] = {523.25, 659.25, 783.99, 1046.5, 1318.5};
    const double loseN[3] = {392.0, 329.63, 261.63};
    const double cheatN[4] = {880.0, 1174.7, 1568.0, 2093.0};
    const double errN[2] = {220.0, 196.0};
    Impl& m = *impl_;
    bool ok = m.load(m.buf[Sfx::Type], makeType()) && m.load(m.buf[Sfx::Whoosh], makeWhoosh()) && m.load(m.buf[Sfx::Click], makeClick()) &&
              m.load(m.buf[Sfx::Win], makeArp(winN, 5, 0.11, 0.5)) && m.load(m.buf[Sfx::Lose], makeArp(loseN, 3, 0.22, 0.6)) &&
              m.load(m.buf[Sfx::Cheat], makeArp(cheatN, 4, 0.07, 0.3)) && m.load(m.buf[Sfx::Error], makeArp(errN, 2, 0.12, 0.3)) &&
              m.load(m.buf[Sfx::Tick], makeTick()) && m.load(m.buf[Sfx::Good], makeGood()) && m.load(m.buf[Sfx::Bad], makeBad()) &&
              m.load(m.buf[Sfx::Beep], makeBeep()) && m.load(m.buf[Sfx::Swap], makeSwap()) && m.load(m.buf[Sfx::Rotate], makeRotate()) &&
              m.load(m.buf[Sfx::Pop], makePop()) && m.load(m.buf[Sfx::Warn], makeWarn()) && m.load(m.buf[Sfx::Sting], makeSting()) &&
              m.load(m.buf[Sfx::Coin], makeCoin()) && m.load(m.buf[Sfx::Freeze], makeFreeze()) && m.load(m.buf[Sfx::Thaw], makeThaw()) &&
              m.load(m.buf[Sfx::Ghost], makeGhost()) && m.load(m.buf[Sfx::Hint], makeHint()) && m.load(m.buf[Sfx::Buy], makeBuy()) &&
              m.load(m.buf[Sfx::Locked], makeLocked()) && m.load(m.buf[Sfx::Clunk], makeClunk()) &&
              m.load(m.ambientBuf, makeAmbient()) && m.load(m.sirenBuf, makeSiren());
    m.ok = ok;
    if (!ok) return;
    m.siren.setBuffer(m.sirenBuf);
    m.siren.setLoop(true);
    m.siren.setVolume(0.f);
    if (m.music.openFromFile(assetDir + "/audio/bob_what_was_that_noise.mp3")) {     // background music, loops for ever
        m.musicOk = true;
        m.music.setLoop(true);
        m.music.setVolume(muted_ ? 0.f : 38.f);
        m.music.play();
    }
    m.ambient.setBuffer(m.ambientBuf);                                         // the drone under the theme (and the whole music when the file is missing)
    m.ambient.setLoop(true);
    m.ambient.setVolume(muted_ ? 0.f : (m.musicOk ? 0.f : 22.f));
    m.ambient.play();
}

void SoundSystem::play(int sfx) {
    if (!available() || muted_ || sfx < 0 || sfx >= Sfx::Count) return;
    sf::Sound& v = impl_->voices[impl_->nextVoice];
    impl_->nextVoice = (impl_->nextVoice + 1) % 12;
    v.setBuffer(impl_->buf[sfx]);
    v.setVolume(volumeOf(sfx));
    v.play();
}

namespace {
// the mood of every act (functions, not tables): tempo / pitch of the theme, pitch of the drone under it
float moodPitch(int m) { switch (m) { case 1: return 0.97f; case 2: return 1.10f; case 3: return 0.88f; case 4: return 1.03f; case 5: return 1.07f; default: return 1.f; } }
float moodPadPitch(int m) { switch (m) { case 1: return 0.5f; case 2: return 0.75f; case 3: return 0.35f; case 4: return 0.6f; case 5: return 1.0f; default: return 1.f; } }
}

void SoundSystem::endFrame() {
    if (!available()) return;
    {   // glide towards the mood of the current screen
        float tp = moodPitch(mood_), tpad = mood_ > 0 ? 11.f : 0.f;
        curPitch_ += (tp - curPitch_) * 0.03f;
        curPad_ += (tpad - curPad_) * 0.03f;
        curPadPitch_ += (moodPadPitch(mood_) - curPadPitch_) * 0.03f;
        if (impl_->musicOk) { impl_->music.setPitch(curPitch_); impl_->ambient.setPitch(curPadPitch_); impl_->ambient.setVolume(muted_ ? 0.f : curPad_); }
    }
    if (sirenWant_ && !sirenOn_ && !muted_) { impl_->siren.setVolume(14.f); impl_->siren.play(); sirenOn_ = true; }
    if ((!sirenWant_ || muted_) && sirenOn_) { impl_->siren.stop(); sirenOn_ = false; }
}

void SoundSystem::toggleMute() {
    muted_ = !muted_;
    if (available()) {
        if (!impl_->musicOk) impl_->ambient.setVolume(muted_ ? 0.f : 22.f);
        impl_->music.setVolume(muted_ ? 0.f : 38.f);
    }
}

#else   // built without audio: every call is a no-op

struct SoundSystem::Impl {};
SoundSystem::SoundSystem() { impl_ = nullptr; sirenOn_ = false; curPitch_ = curPad_ = curPadPitch_ = 0.f; }          // (touches the fields so the silent build has no unused-field warning)
SoundSystem::~SoundSystem() {}
void SoundSystem::start(const std::string&) {}
bool SoundSystem::musicPlaying() const { return false; }
void SoundSystem::play(int) {}
void SoundSystem::endFrame() {}
void SoundSystem::toggleMute() { muted_ = !muted_; }
bool SoundSystem::available() const { return false; }

#endif
