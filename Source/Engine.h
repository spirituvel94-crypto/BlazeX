#pragma once
#include <JuceHeader.h>
#include "Params.h"
constexpr int TN = 2048, NT = 24, NF = 8, HARM = 512, STEPS = 32, LANES = 5; // lanes: gate, pitch, filter, mod, trance
using cpx = juce::dsp::Complex<float>;
constexpr float TAU = 6.28318530718f;

// Wavetables are stored as spectra so spectral warps and band-limiting happen at playback.
struct Bank {
  std::vector<cpx> data = std::vector<cpx>(NT * NF * HARM);
  cpx* frame(int t, int f) { return data.data() + (t * NF + f) * HARM; }
  static float bump(float h, float c, float w) { const float d = (h - c) / w; return std::exp(-d * d); }
  Bank() {
    juce::Random r(77);
    for (int t = 0; t < NT; ++t) for (int f = 0; f < NF; ++f) {
      const float x = f / float(NF - 1); cpx* s = frame(t, f);
      for (int h = 1; h < HARM; ++h) {
        const float H = float(h), saw = 1 / H, odd = h % 2 ? saw : 0; float a = 0, ph = 0;
        switch (t) {
          case 0: a = std::pow(H, -(1.6f - x * .8f)); break;
          case 1: a = odd + (h % 2 ? 0 : x * saw); break;
          case 2: a = h % 2 ? std::abs(std::sin(H * (1 + x * 3))) / std::pow(H, 2 - x) : 0; break;
          case 3: a = std::sin(juce::MathConstants<float>::pi * H * (.5f - x * .45f)) * saw; break;
          case 4: a = saw * .1f + bump(H, 7 - x * 3, 2) + .6f * bump(H, 11 + x * 12, 3); break;
          case 5: a = saw * .1f + bump(H, 4 - x * 2, 1.5f) + .5f * bump(H, 9 - x * 3, 2); break;
          case 6: for (int m : { 1, 3, 7, 11, 17, 23, 31, 43 }) if (h == m + int(x * m * .3f)) a = 1 / std::sqrt(float(m)); break;
          case 7: a = bump(H, 1, .5f) + .7f * bump(H, 3 + x * 11, .7f) + .5f * bump(H, 7 + x * 22, .8f); break;
          case 8: a = std::abs(std::sin(H * (.7f + x * 2.3f))) * bump(H, 1, 6 + x * 40); break;
          case 9: a = (h == 1 || h == 6 + f || h == 13 + f * 2 || h == 29 + f * 3) ? 1 / (1 + H * .05f) : 0; break;
          case 10: a = (h == 1 || h == 2 || h == 3 || h == 4 || h == 6 || h == 8 || h == 12 || h == 16) ? std::abs(std::cos(H + x * 3)) : 0; break;
          case 11: a = saw * (1 + 7 * bump(H, 3 + x * 30, 2)); break;
          case 12: a = saw * (std::abs(std::sin(H * .5f * (1 + x * 4))) + 3 * bump(H, 5 + x * 18, 3)); ph = x * H * .3f; break;
          case 13: a = bump(H, 9 + x * 14, 3) + bump(H, 23 - x * 10, 4) + saw * .2f; ph = H * H * .02f; break;
          case 14: a = h % (2 + f) == 1 ? saw * 2 : saw * .1f; break;
          case 15: a = h <= 1 + f * f ? saw : 0; break;
          case 16: { bool prime = h > 1; for (int d = 2; d * d <= h; ++d) prime &= h % d != 0; a = (prime || h == 1) ? std::pow(H, -1 + x * .5f) : 0; } break;
          case 17: a = h % 4 == 1 ? std::pow(H, -.8f) * (1 - x * bump(H, 9, 5)) : 0; break;
          case 18: a = bump(H, 1 + x * 60, 2 + x * 6) + .3f * saw; ph = H * x; break;
          case 19: a = bump(H, 3 + x * 5, 1) + bump(H, 14 - x * 4, 1.2f) + .7f * bump(H, 27 + x * 8, 2) + .2f * saw; ph = r.nextFloat() * x * 3; break;
          case 20: a = h < 120 ? r.nextFloat() / std::sqrt(H) * (x + .2f) : 0; ph = r.nextFloat() * TAU; break;
          case 21: { const float k = H / (1 + x * 7); a = saw * (.15f + bump(k, 1, .6f) * 5); } break;
          case 22: a = h == 1 ? 1 : h == 2 + f ? x : 0; break;
          default: a = saw; break;
        }
        s[h] = std::polar(a, ph);
      }
    }
  }
};

struct Osc { // one live, band-limited table rebuilt only when its settings change
  float tab[2][TN + 1] {}; int cur = 0; float key[5] { -1, -1, -1, -1, -1 };
  void build(Bank& b, juce::dsp::FFT& fft, int t, float pos, int mode, float amt, int maxH) {
    const float k[5] { float(t), std::round(pos * 200), float(mode), std::round(amt * 100), float(maxH) };
    if (std::equal(k, k + 5, key)) return;
    std::copy(k, k + 5, key);
    static_assert(TN == 2048);
    std::array<cpx, TN> in {}, out {}; std::array<cpx, HARM> h {};
    const float fp = pos * (NF - 1); const int f0 = int(fp), f1 = std::min(NF - 1, f0 + 1); const float fr = fp - f0;
    for (int i = 1; i < HARM; ++i) h[i] = b.frame(t, f0)[i] * (1 - fr) + b.frame(t, f1)[i] * fr;
    std::array<cpx, HARM> m = h;
    for (int i = 1; i < HARM && mode > 0; ++i) {
      if (mode == 1) m[i] = i % 2 ? h[i] : h[i] * (1 - amt);
      else if (mode == 2) { const float src = 1 + (i - 1) / (1 + amt * 3); const int s = int(src); m[i] = h[s] * (1 - (src - s)) + h[std::min(HARM - 1, s + 1)] * (src - s); }
      else if (mode == 3) { const int s = i - int(amt * 24); m[i] = s > 0 ? h[s] : cpx(); }
      else if (mode == 4) m[i] = h[i] * (1 - amt * (.5f - .5f * std::cos(i * TAU / (2 + amt * 9))));
      else if (mode == 5) m[i] = h[i] * std::pow(float(i), amt * .9f);
      else if (mode == 6) m[i] = h[i] * std::polar(1.f, amt * i * i * .37f);
      else if (mode == 7) m[i] = h[i] * (1 - amt + amt * 5 * Bank::bump(float(i), 3 + amt * 25, 3));
    }
    for (int i = 1; i < std::min(HARM, maxH + 1); ++i) { in[i] = m[i]; in[TN - i] = std::conj(m[i]); }
    fft.perform(in.data(), out.data(), true);
    float peak = 1.0e-9f; for (auto& c : out) peak = std::max(peak, std::abs(c.real()));
    const int nx = 1 - cur;
    for (int i = 0; i < TN; ++i) tab[nx][i] = out[i].real() / peak;
    tab[nx][TN] = tab[nx][0]; cur = nx;
  }
  float read(float ph) const { ph -= std::floor(ph); const float x = ph * TN; const int i = std::min(TN - 1, int(x)); return tab[cur][i] + (tab[cur][i + 1] - tab[cur][i]) * (x - i); }
};

struct Svf { float a = 0, b = 0;
  void tick(float x, float g, float k, float& lp, float& bp, float& hp) {
    hp = (x - (k + g) * a - b) / (1 + g * (g + k)); bp = g * hp + a; lp = g * bp + b; a = g * hp + bp; b = g * bp + lp; } };

struct Voice { bool on = false; int age = 0, gate = 0; float freq = 110, target = 110, env = 0, t = 0, pe = 1; int stage = 0;
  float pa[5] {}, pb[5] {}, sp = 0, la = 0, lb = 0; };

struct SpectralFx {
  static constexpr int N = 1024, HOP = 256;
  juce::dsp::FFT fft { 10 }; float in[2][N] {}, out[2][N] {}, mag[2][N] {}; int pos = 0, count = 0; juce::Random r;
  void reset() { juce::zeromem(in, sizeof in); juce::zeromem(out, sizeof out); juce::zeromem(mag, sizeof mag); pos = count = 0; }
  void frame(int c, int mode, float amt) {
    std::array<cpx, N> t {}, f {};
    for (int i = 0; i < N; ++i) t[i] = { in[c][(pos + i) % N] * (.5f - .5f * std::cos(TAU * i / N)), 0 };
    fft.perform(t.data(), f.data(), false);
    std::array<cpx, N> g {};
    for (int k = 0; k <= N / 2; ++k) {
      float m = std::abs(f[k]), ph = std::arg(f[k]);
      if (mode == 1) { mag[c][k] = std::max(m, mag[c][k] * (.6f + amt * .39f)); m = mag[c][k]; ph += (r.nextFloat() - .5f) * amt * 2; }
      else if (mode == 2) { if (m < amt * amt * 6) m = 0; }
      else if (mode == 3) { const int s = k - int(amt * 60); m = s >= 0 ? std::abs(f[s]) : 0; }
      else if (mode == 4) { ph = 0; m *= 2.5f; }
      else if (mode == 5) ph = r.nextFloat() * TAU;
      else if (mode == 6) { if (r.nextFloat() > amt * .995f) mag[c][k] = m; m = mag[c][k]; ph = r.nextFloat() * TAU; }
      g[k] = std::polar(m, ph); if (k > 0 && k < N / 2) g[N - k] = std::conj(g[k]);
    }
    fft.perform(g.data(), t.data(), true);
    for (int i = 0; i < N; ++i) out[c][(pos + i) % N] += t[i].real() * (.5f - .5f * std::cos(TAU * i / N)) * .667f;
  }
  // Fixed N-sample latency; dry and wet stay aligned.
  void tick(float& l, float& r2, int mode, float amt, float mix) {
    float* io[2] { &l, &r2 };
    for (int c = 0; c < 2; ++c) { const float dry = in[c][pos]; in[c][pos] = *io[c]; const float wet = out[c][pos]; out[c][pos] = 0;
      *io[c] = mode ? dry * (1 - mix) + wet * mix : dry; }
    pos = (pos + 1) % N;
    if (++count >= HOP) { count = 0; if (mode && mix > 0) for (int c = 0; c < 2; ++c) frame(c, mode, amt); }
  }
};

struct Grain { bool on = false; double pos = 0, inc = 1; int age = 0, len = 1; float l = 0, r = 0; bool fromSample = false; };

struct Engine {
  Bank bank; juce::dsp::FFT fft { 11 }; Osc oa, ob; juce::Random rnd;
  std::atomic<float> lane[LANES][STEPS];
  float p[NUM_P] {}; // current parameter values
  juce::AudioBuffer<float> sample; // swapped under the processor's lock
  double sr = 48000; Voice voices[8]; Svf sv[2][3]; SpectralFx spec; juce::Reverb reverb;
  std::vector<float> gbuf[2], dbuf[2], sbuf[2], rbuf[2], cbuf[2]; int gw = 0, dw = 0, sw = 0, rw = 0, cw = 0; Grain grains[48];
  float scope[512] {}; int scw = 0, scc = 0; std::atomic<int> current { -1 };
  // transport
  double toNext = 0, stepLen = 6000, gclock = 0, tphase = 0; int step = 0, held = 0, note = 60, age = 0; bool wasPlaying = false; long long lastTick = -1;
  float lfo[3] {}, lph[3] {}, lr[3] {}, lrn[3] {}, rand1 = 0, fl = 0, modv = 0, flc = 0, ramp = 0, tg = 1, rlp[2] {}, dc[2] {}, dcx[2] {}, crushHold[2] {}; float crushPh = 0;
  int stLen = 0, stPos = 0, stLeft = 0, stStart = 0; bool stRev = false; int gsince = 0;

  Engine() { for (auto& l : lane) for (auto& v : l) v = 0; for (int i = 0; i < NUM_P; ++i) p[i] = defs[i].def; }
  void prepare(double rate) {
    sr = rate;
    for (int c = 0; c < 2; ++c) { gbuf[c].assign(size_t(sr * 4), 0); dbuf[c].assign(size_t(sr * 4), 0); sbuf[c].assign(size_t(sr * 4), 0); rbuf[c].assign(8192 * 2, 0); cbuf[c].assign(8192 * 2, 0); }
    gw = dw = sw = rw = cw = 0; reverb.setSampleRate(sr); reverb.reset(); spec.reset(); reset();
  }
  void reset() { for (auto& v : voices) v = {}; for (auto& g : grains) g.on = false; step = held = 0; toNext = 0; stLeft = 0; wasPlaying = false; lastTick = -1; for (auto& f : sv) for (auto& s : f) s = {}; }
  double stepBeats() const { static const double b[] { 2, 1, .5, .25, 1.0 / 6, .125, 4 }; return b[juce::jlimit(0, 6, int(p[rate]))]; }

  void trigger(int n) {
    const int len_ = std::max(1, int(p[len])), i = n % len_;
    current = i; fl = lane[2][i]; modv = lane[3][i]; rand1 = rnd.nextFloat() * 2 - 1;
    if (i == 0) ramp = 0;
    if (p[stut] > 0 && stLeft <= 0 && rnd.nextFloat() < p[stut] * .5f) { // beat repeat
      const int div = 1 << rnd.nextInt(4); stLen = std::max(64, int(stepLen / div)); stPos = 0; stLeft = int(stepLen * (1 + rnd.nextInt(2)));
      stStart = (sw - stLen + int(sbuf[0].size())) % int(sbuf[0].size()); stRev = rnd.nextFloat() < p[srev];
    } else if (p[srev] > 0 && stLeft <= 0 && rnd.nextFloat() < p[srev] * .5f) { stLen = int(stepLen); stPos = 0; stLeft = stLen; stRev = true; stStart = (sw - stLen + int(sbuf[0].size())) % int(sbuf[0].size()); }
    if (lane[0][i] < .5f) return;
    int span = 1; if (p[glen] >= .99f) while (span < len_ && lane[0][(i + span) % len_] < .5f) ++span; // full gate length holds until the next note
    static const int ch[7][3] { {0,-99,-99}, {0,12,-99}, {0,7,-99}, {0,3,7}, {0,3,6}, {0,1,2}, {0,5,7} };
    for (int k : ch[juce::jlimit(0, 6, int(p[chord]))]) {
      if (k == -99) continue;
      Voice* v = &voices[0];
      for (auto& c : voices) { if (!c.on) { v = &c; break; } if (c.age < v->age) v = &c; }
      const float f = 440 * std::pow(2.f, (note - 24 + lane[1][i] + k - 69) / 12.f);
      const float from = p[glide] > 0 && age > 0 ? last : f;
      const bool was = v->on; const float e = was ? v->env : 0;
      *v = {}; v->env = e; v->on = true; v->age = ++age; v->freq = from; v->target = f; v->gate = std::max(16, int(stepLen * p[glen] * span));
      for (int u = 0; u < 5; ++u) { v->pa[u] = u ? rnd.nextFloat() : 0; v->pb[u] = u ? rnd.nextFloat() : 0; }
      if (k == 0) last = f;
    }
  }
  float last = 110;

  static float warp(float ph, int m, float a, float other, float self) {
    switch (m) {
      case 1: return ph * (1 + a * 7);
      case 2: return std::pow(ph, 1 + a * 4);
      case 3: { const float k = .5f - a * .48f; return ph < k ? ph * .5f / k : .5f + (ph - k) * .5f / (1 - k); }
      case 4: return std::min(1.f, ph / (1 - a * .93f));
      case 5: return ph + a * ((ph < .5f ? ph * 2 : 2 - ph * 2) - ph);
      case 6: { const float n = 64 - a * 60; return ph + a * (std::floor(ph * n) / n - ph); }
      case 7: return ph + self * a * .45f;
      case 9: return ph + other * a * 1.5f;
      default: return ph;
    }
  }
  static float shape(float y, int m, float a, float other) {
    if (m == 8) return std::sin(y * (1 + a * 7) * 1.5707963f);
    if (m == 10) return y * (1 - a + a * other);
    if (m == 11) return y * (1 - a * .5f + a * .5f * other);
    return y;
  }

  void controlLfo(int n) {
    for (int l = 0; l < 3; ++l) {
      const int shp = int(p[l1s + l * 2]); lph[l] += float(p[l1r + l * 2] * n / sr);
      if (lph[l] >= 1) { lph[l] -= std::floor(lph[l]); lr[l] = lrn[l]; lrn[l] = rnd.nextFloat() * 2 - 1; }
      const float x = lph[l];
      lfo[l] = shp == 0 ? std::sin(x * TAU) : shp == 1 ? 1 - 4 * std::abs(x - .5f) : shp == 2 ? 1 - 2 * x : shp == 3 ? (x < .5f ? 1.f : -1.f) : shp == 4 ? lrn[l] : lr[l] + (lrn[l] - lr[l]) * x;
    }
  }

  // ppq < 0 means the host timeline is not being followed
  void process(float* L, float* R, int total, double bpmNow, double ppq, bool playing) {
    if (playing && !wasPlaying) { step = 0; toNext = 0; lastTick = -1; ramp = 0; tphase = 0; }
    if (!playing) current = -1;
    wasPlaying = playing;
    const double beat = sr * 60 / bpmNow; stepLen = beat * stepBeats();
    for (int start = 0; start < total; start += 64) {
      const int n = std::min(64, total - start);
      if (playing) {
        if (ppq >= 0) {
          const double at = ppq + start / beat; const long long k = (long long) std::floor((at + n / beat - 1.0e-9) / stepBeats());
          if (k != lastTick && k >= 0) { lastTick = k; trigger(int(k % (1LL << 30))); }
        } else { toNext -= n; if (toNext <= 0) { trigger(step++); toNext += stepLen * (1 + (step % 2 ? p[swing] : -p[swing])); } }
      }
      chunk(L + start, R + start, n, bpmNow, ppq >= 0 ? ppq + start / beat : -1, playing);
    }
  }

  void chunk(float* L, float* R, int n, double bpmNow, double ppq, bool playing) {
    controlLfo(n);
    ramp = std::min(1.f, ramp + float(n / (stepLen * std::max(1.f, p[len]))));
    float env0 = 0; for (auto& v : voices) if (v.on) env0 = std::max(env0, v.env);
    float m[16] {};
    for (int s = 0; s < 6; ++s) {
      const int src = int(p[ms1 + s * 3]); if (!src) continue;
      const float val = src == 1 ? lfo[0] : src == 2 ? lfo[1] : src == 3 ? lfo[2] : src == 4 ? env0 : src == 5 ? modv : src == 6 ? rand1 : ramp;
      m[juce::jlimit(0, 15, int(p[md1 + s * 3]))] += val * p[mx1 + s * 3];
    }
    auto c01 = [](float x) { return juce::jlimit(0.f, 1.f, x); };
    float hi = 55; for (auto& v : voices) if (v.on) hi = std::max(hi, v.target);
    const float pm = m[9] * 24 + p[rise] * ramp;
    auto maxH = [&](float semi) { const float f = hi * std::pow(2.f, (semi + pm) / 12); int h = int(sr * .9 / std::max(20.f, f)); int q = 4; while (q * 2 <= h && q < 512) q *= 2; return q; };
    oa.build(bank, fft, int(p[tabA]), c01(p[posA] + m[2]), int(p[spA]), c01(p[saA] + m[10]), maxH(p[tuneA]));
    ob.build(bank, fft, int(p[tabB]), c01(p[posB] + m[3]), int(p[spB]), c01(p[saB] + m[11]), maxH(p[tuneB]));
    const float a1a = c01(p[a1A] + m[4]), a2a = c01(p[a2A] + m[4]), a1b = c01(p[a1B] + m[5]), a2b = c01(p[a2B] + m[5]);
    const float fma = c01(p[fm] + m[6]), rma = c01(p[rm] + m[7]), ama = c01(p[am] + m[8]);
    const int wa1 = int(p[w1A]), wa2 = int(p[w2A]), wb1 = int(p[w1B]), wb2 = int(p[w2B]), nu = juce::jlimit(1, 5, int(p[uni] + .5f));
    const float attC = float(1 / (p[att] * sr)), decC = float(1 - std::exp(-3 / (p[dec] * sr))), relC = float(1 - std::exp(-4 / (p[rel] * sr)));
    const float gl = p[glide] > 0 ? float(1 - std::exp(-1 / (p[glide] * .3 * sr))) : 1.f, pdec = float(std::exp(-4 / (p[ptime] * sr)));
    float bufL[64] {}, bufR[64] {};
    for (auto& v : voices) {
      if (!v.on) continue;
      const float base = std::pow(2.f, pm / 12);
      float ratioA = std::pow(2.f, p[tuneA] / 12), ratioB = std::pow(2.f, p[tuneB] / 12);
      float pitchE = std::pow(2.f, p[penv] * v.pe / 12);
      float det5[5], panL[5], panR[5];
      for (int u = 0; u < nu; ++u) { const float x = nu > 1 ? u / float(nu - 1) * 2 - 1 : 0; det5[u] = std::pow(2.f, x * p[det] * .5f / 12);
        panL[u] = std::sqrt(.5f * (1 - x * p[width])); panR[u] = std::sqrt(.5f * (1 + x * p[width])); }
      for (int i = 0; i < n; ++i) {
        v.freq += (v.target - v.freq) * gl;
        if (i % 16 == 0) pitchE = std::pow(2.f, p[penv] * v.pe / 12);
        v.pe *= pdec;
        if (v.gate > 0) --v.gate; else v.stage = 2;
        if (v.stage == 0) { v.env += attC; if (v.env >= 1) { v.env = 1; v.stage = 1; } }
        else if (v.stage == 1) v.env += (p[sus] - v.env) * decC;
        else v.env -= v.env * relC;
        const float f = v.freq * base * pitchE, ia = f * ratioA / float(sr * 2), ib = f * ratioB / float(sr * 2);
        float l = 0, r = 0;
        for (int os = 0; os < 2; ++os) {
          float la = 0, lb = 0;
          for (int u = 0; u < nu; ++u) {
            float qb = v.pb[u]; qb = warp(qb, wb1, a1b, v.la, v.lb); qb = warp(qb - std::floor(qb), wb2, a2b, v.la, v.lb);
            float yb = ob.read(qb); yb = shape(shape(yb, wb1, a1b, v.la), wb2, a2b, v.la);
            float qa = v.pa[u]; qa = warp(qa, wa1, a1a, yb, v.la); qa = warp(qa - std::floor(qa), wa2, a2a, yb, v.la);
            float ya = oa.read(qa + yb * fma * fma * 2); ya = shape(shape(ya, wa1, a1a, yb), wa2, a2a, yb);
            ya *= (1 - rma + rma * yb) * (1 - ama * .5f + ama * .5f * yb);
            const float y = ya * p[levA] + yb * p[levB];
            l += y * panL[u]; r += y * panR[u]; if (u == 0) { la = ya; lb = yb; }
            v.pa[u] += ia * det5[u]; v.pa[u] -= std::floor(v.pa[u]); v.pb[u] += ib * det5[u]; v.pb[u] -= std::floor(v.pb[u]);
          }
          v.la = la; v.lb = lb;
        }
        const float g = .5f / std::sqrt(float(nu));
        v.sp += f / float(sr) * .5f; v.sp -= std::floor(v.sp);
        const float extra = std::sin(v.sp * TAU) * p[sub] + (rnd.nextFloat() * 2 - 1) * p[noise];
        bufL[i] += (l * g + extra * .7f) * v.env * .5f; bufR[i] += (r * g + extra * .7f) * v.env * .5f;
      }
      if (v.stage == 2 && v.env < .0004f) v.on = false;
    }
    // filter
    flc += (fl - flc) * .4f;
    const float oct = flc * p[motion] * 4 + p[fenv] * env0 * 4 + m[0] * 4;
    const float fc = juce::jlimit(25.f, float(sr * .45), p[cut] * std::pow(2.f, oct));
    const float q = c01(p[res] + m[1]); const int type = int(p[ftype]);
    const float g = std::tan(3.14159265f * fc / float(sr)), k = 2 - q * 1.96f, fd = 1 + p[fdrive] * 6;
    float fg[3] { g, g, g };
    if (type == 6) { // formant: cutoff sweeps through vowels
      static const float v[5][3] { {300,870,2240}, {400,800,2600}, {730,1090,2440}, {530,1840,2480}, {270,2290,3010} };
      const float x = juce::jlimit(0.f, 3.999f, std::log2(fc / 100) / 6 * 4); const int i = int(x);
      for (int j = 0; j < 3; ++j) fg[j] = std::tan(3.14159265f * (v[i][j] + (v[i + 1][j] - v[i][j]) * (x - i)) / float(sr));
    }
    const int cd = juce::jlimit(2, 16000, int(sr / std::max(30.f, fc)));
    float* b[2] { bufL, bufR };
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) {
      float x = b[c][i]; if (p[fdrive] > 0) x = std::tanh(x * fd) / std::sqrt(fd);
      float lp, bp, hp, y;
      if (type == 5) { auto& cb = cbuf[c]; const int w = (cw + i) & 16383; y = x + cb[size_t((w - cd) & 16383)] * q * .96f; cb[size_t(w)] = y; y *= 1 - q * .6f; }
      else if (type == 6) { y = 0; for (int j = 0; j < 3; ++j) { sv[c][j].tick(x, fg[j], .25f - q * .2f, lp, bp, hp); y += bp * (.25f - q * .2f) * (j ? 1.2f : 2.f); } }
      else { sv[c][0].tick(x, g, k, lp, bp, hp); y = type == 2 ? bp : type == 3 ? hp : type == 4 ? lp + hp : lp;
             if (type == 1) { sv[c][1].tick(lp, g, 1.4f, lp, bp, hp); y = lp; } }
      b[c][i] = y;
    }
    cw = (cw + n) & 16383;
    // destroy, resonator
    const float drv = c01(p[drive] + m[14]), dg = 1 + drv * drv * 30; const int dt = int(p[dtype]);
    const float steps = std::pow(2.f, p[bits] - 1), hold = p[srate];
    const float rf = 110 * std::pow(2.f, (note - 60 + p[rtune]) / 12.f); const float rd = juce::jlimit(2.f, 16000.f, float(sr / rf));
    const float panm = juce::jlimit(-1.f, 1.f, m[15]);
    for (int i = 0; i < n; ++i) {
      float s[2] { bufL[i], bufR[i] };
      crushPh += 1; const bool take = crushPh >= hold; if (take) crushPh -= hold;
      for (int c = 0; c < 2; ++c) {
        float x = s[c];
        if (drv > 0) { const float d = x * dg; float y = dt == 0 ? std::tanh(d) : dt == 1 ? juce::jlimit(-.8f, .8f, d) : dt == 2 ? std::asin(std::sin(d)) * .64f : dt == 3 ? std::sin(d) : std::tanh(std::abs(d) * 2 - .6f);
          x += (y * .6f - x) * std::min(1.f, drv * 3); }
        if (take) crushHold[c] = x; if (hold > 1) x = crushHold[c];
        if (p[bits] < 15.9f) x = std::round(x * steps) / steps;
        if (p[rmix] > 0) { auto& rb = rbuf[c]; float rp = rw - rd; if (rp < 0) rp += 16384; const int a = int(rp); const float fr = rp - a;
          const float d = rb[size_t(a & 16383)] * (1 - fr) + rb[size_t((a + 1) & 16383)] * fr;
          rlp[c] += (d - rlp[c]) * (1 - p[rdamp] * .9f);
          rb[size_t(rw)] = std::tanh(x * .5f + rlp[c] * (.6f + p[rfb] * .42f)); x += (rb[size_t(rw)] - x) * p[rmix]; }
        s[c] = x;
      }
      rw = (rw + 1) & 16383;
      bufL[i] = s[0] * (1 - std::max(0.f, panm)); bufR[i] = s[1] * (1 + std::min(0.f, panm));
    }
    // granular
    const int gn = int(gbuf[0].size());
    const bool useSample = p[gsrc] > .5f && sample.getNumSamples() > 64;
    const float gm = p[gmix];
    for (int i = 0; i < n; ++i) {
      if (gm > 0 && !(p[gscan] < -.99f)) { gbuf[0][size_t(gw)] = bufL[i]; gbuf[1][size_t(gw)] = bufR[i]; gw = (gw + 1) % gn; } // scan fully left = freeze
      if (gm <= 0) continue;
      if (--gsince <= 0) {
        gsince = int(sr / p[gdens] * (1 + (rnd.nextFloat() - .5f) * p[grand]));
        for (auto& gr : grains) if (!gr.on) {
          const int srcLen = useSample ? sample.getNumSamples() : gn;
          gr.on = true; gr.fromSample = useSample; gr.age = 0; gr.len = std::max(32, int(p[gsize] * sr));
          const float where = c01(p[gpos] + m[12]) + p[gscan] * float(std::fmod(gclock * .1, 1.0)) + (rnd.nextFloat() - .5f) * p[grand] * .3f;
          gr.pos = useSample ? (where - std::floor(where)) * srcLen : double(gw) - sr * (.05 + (where - std::floor(where)) * 2.5) - gr.len * 1.5;
          while (gr.pos < 0) gr.pos += srcLen;
          static const float iv[] { -12, -5, 0, 7, 12 };
          float semi = p[gpitch] + m[13] * 24; if (rnd.nextFloat() < p[grand] * .5f) semi += iv[rnd.nextInt(5)];
          gr.inc = std::pow(2.f, semi / 12) * (rnd.nextFloat() < p[grev] ? -1 : 1);
          const float pan = (rnd.nextFloat() * 2 - 1) * p[gspread]; gr.l = std::sqrt(.5f * (1 - pan)); gr.r = std::sqrt(.5f * (1 + pan));
          break;
        }
      }
      float yl = 0, yr = 0;
      for (auto& gr : grains) if (gr.on) {
        const int len_ = gr.fromSample ? sample.getNumSamples() : gn;
        if (len_ <= 1) { gr.on = false; continue; }
        while (gr.pos >= len_) gr.pos -= len_; while (gr.pos < 0) gr.pos += len_;
        const int a = int(gr.pos) % len_, c = (a + 1) % len_; const float fr = float(gr.pos - std::floor(gr.pos));
        const float* sl = gr.fromSample ? sample.getReadPointer(0) : gbuf[0].data();
        const float* sr_ = gr.fromSample ? sample.getReadPointer(sample.getNumChannels() > 1 ? 1 : 0) : gbuf[1].data();
        const float win = .5f - .5f * std::cos(TAU * gr.age / gr.len);
        yl += (sl[a] + (sl[c] - sl[a]) * fr) * win * gr.l; yr += (sr_[a] + (sr_[c] - sr_[a]) * fr) * win * gr.r;
        gr.pos += gr.inc; if (++gr.age >= gr.len) gr.on = false;
      }
      const float norm = 1.3f / std::sqrt(std::max(1.f, p[gdens] * p[gsize]));
      // sample grains follow the sequence envelope so they stay rhythmic
      const float follow = useSample ? env0 : 1.f;
      bufL[i] = bufL[i] * (1 - gm) + yl * norm * gm * follow; bufR[i] = bufR[i] * (1 - gm) + yr * norm * gm * follow;
    }
    gclock += n / sr;
    // stutter, trance gate, spectral, delay
    const int sn = int(sbuf[0].size());
    static const float dbeats[] { .125f, .25f, 1.f / 3, .5f, .75f, 1.f };
    const int dd = juce::jlimit(1, int(dbuf[0].size()) - 1, int(sr * 60 / bpmNow * dbeats[juce::jlimit(0, 5, int(p[dtime]))]));
    const int dn = int(dbuf[0].size()); const double sixteenth = sr * 15 / bpmNow;
    for (int i = 0; i < n; ++i) {
      float l = bufL[i], r = bufR[i];
      if (stLeft > 0) {
        const int off = stRev ? stLen - 1 - stPos : stPos; const int at = (stStart + off) % sn;
        const float fade = std::min(1.f, std::min(stPos, stLen - 1 - stPos) / 48.f);
        l = sbuf[0][size_t(at)] * fade; r = sbuf[1][size_t(at)] * fade; stPos = (stPos + 1) % std::max(1, stLen); --stLeft;
      }
      sbuf[0][size_t(sw)] = bufL[i]; sbuf[1][size_t(sw)] = bufR[i]; sw = (sw + 1) % sn;
      if (p[tgate] > 0 && playing) {
        const double pos16 = ppq >= 0 ? ppq * 4 + i / sixteenth : tphase / sixteenth;
        const bool open = lane[4][int((long long) pos16 % 16)] > .5f && (pos16 - std::floor(pos16)) < .85;
        tg += ((open ? 1.f : 0.f) - tg) * .01f; const float a = 1 - p[tgate] * (1 - tg); l *= a; r *= a;
      }
      tphase += 1;
      spec.tick(l, r, int(p[smode]), p[samt], p[smix]);
      const int rp = (dw - dd + dn) % dn; const float el = dbuf[0][size_t(rp)], er = dbuf[1][size_t(rp)];
      dbuf[0][size_t(dw)] = (l + r) * .5f + er * p[dfb]; dbuf[1][size_t(dw)] = el * p[dfb]; dw = (dw + 1) % dn;
      bufL[i] = l + el * p[dmix]; bufR[i] = r + er * p[dmix];
    }
    juce::Reverb::Parameters rv; rv.roomSize = p[rsize]; rv.wetLevel = p[rvb] * .5f; rv.dryLevel = .8f - p[rvb] * .3f; rv.damping = .35f; rv.width = 1;
    reverb.setParameters(rv); reverb.processStereo(bufL, bufR, n);
    const float vg = p[vol] * p[vol] * 2.4f * p[trim];
    for (int i = 0; i < n; ++i) {
      float s[2] { bufL[i], bufR[i] };
      for (int c = 0; c < 2; ++c) { const float y = s[c] - dcx[c] + .9995f * dc[c]; dcx[c] = s[c]; dc[c] = y; s[c] = std::tanh(y * vg); }
      L[i] = s[0]; R[i] = s[1];
      if (++scc >= 4) { scc = 0; scope[scw] = s[0]; scw = (scw + 1) % 512; }
    }
  }
};
