#include <JuceHeader.h>
#include <BinaryData.h>
#include "Presets.h"
using juce::var;

struct FilterPreset { const char* name; int type; float cut, res, motion; int curve; };
static const FilterPreset fpresets[] = {
 {"Open Clean",0,16000,.05f,0,0}, {"Velvet Low",1,700,.2f,.3f,1}, {"Acid Squelch",1,450,.85f,.8f,3}, {"Talking Bass",6,600,.6f,.7f,4}, {"Rising Tide",1,900,.4f,.8f,2}, {"Falling Star",1,2500,.5f,.8f,5},
 {"Gallop",1,800,.6f,.8f,6}, {"Laser Band",2,1800,.8f,.8f,7}, {"Metal Comb",5,300,.8f,.5f,1}, {"Alien Vowels",6,1200,.7f,.9f,8}, {"Thin Air",3,900,.3f,.6f,2}, {"Hollow Notch",4,1100,.6f,.8f,1},
 {"Stairway",1,700,.5f,.9f,9}, {"Chaos Jumps",2,1500,.65f,1,10}, {"Pulse Pump",1,500,.35f,1,11}, {"Deep Portal",5,120,.9f,.6f,8} };

struct BlazeX : juce::AudioProcessor, juce::AsyncUpdater {
  std::unique_ptr<Engine> engine = std::make_unique<Engine>();
  juce::RangedAudioParameter* params[NUM_P] {};
  std::atomic<bool> play { false }; std::atomic<int> revision { 0 };
  int program = 0; juce::String presetName = "FM Screaming Leads - Ignite", samplePath; juce::SpinLock sampleLock;

  BlazeX() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)) {
    for (int i = 0; i < NUM_P; ++i) {
      const auto& d = defs[i]; const juce::ParameterID id { d.id, 1 };
      const juce::String label = juce::String(d.group) + " " + d.name;
      if (*d.choices) params[i] = new juce::AudioParameterChoice(id, label, juce::StringArray::fromTokens(d.choices, "|", ""), int(d.def));
      else {
        juce::NormalisableRange<float> range(d.lo, d.hi);
        if (i == uni || i == len || i == tuneA || i == tuneB) range.interval = 1;
        if (i == cut || i == l1r || i == l2r || i == l3r || i == att || i == dec || i == rel || i == ptime) range.setSkewForCentre(std::sqrt(d.lo * d.hi));
        params[i] = new juce::AudioParameterFloat(id, label, range, d.def);
      }
      addParameter(params[i]);
    }
    load(0);
  }
  float value(int i) const { return params[i]->convertFrom0to1(params[i]->getValue()); }
  void set(int i, float v) {
    const float n = params[i]->convertTo0to1(juce::jlimit(defs[i].lo, defs[i].hi, v));
    if (std::abs(n - params[i]->getValue()) < 1.0e-6f) return;
    params[i]->beginChangeGesture(); params[i]->setValueNotifyingHost(n); params[i]->endChangeGesture();
  }
  void apply(const Patch& s) {
    for (int i = 0; i < NUM_P; ++i) if (i != bpm && i != trig && i != vol) set(i, s.p[i]);
    for (int l = 0; l < LANES; ++l) for (int i = 0; i < STEPS; ++i) engine->lane[l][i] = s.lane[l][i];
    ++revision;
  }
  void load(int i) { program = juce::jlimit(0, NPRE - 1, i); presetName = juce::String(cats[program / NV]) + " - " + vnames[program % NV]; apply(makePreset(program / NV, program % NV)); }
  void randomise(bool mutate) {
    auto& r = juce::Random::getSystemRandom();
    if (!mutate) { auto s = makePreset(r.nextInt(NC), r.nextInt(NV)); auto other = makePreset(r.nextInt(NC), r.nextInt(NV));
      for (int l = 0; l < LANES; ++l) std::copy(other.lane[l], other.lane[l] + STEPS, s.lane[l]);
      s.p[tabA] = float(r.nextInt(23)); s.p[posA] = r.nextFloat(); presetName = "Random"; apply(s); return; }
    for (int i : { posA, a1A, a2A, saA, posB, a1B, a2B, fm, rm, cut, res, gpos, gsize, mx1, mx2, mx3 })
      set(i, params[i]->convertFrom0to1(juce::jlimit(0.f, 1.f, params[i]->getValue() + (r.nextFloat() - .5f) * .3f)));
    for (int n = 0; n < 4; ++n) { const int i = r.nextInt(STEPS); engine->lane[1][i] = float(r.nextInt(25) - 12); engine->lane[0][r.nextInt(STEPS)] = r.nextBool() ? 1.f : 0.f; }
    ++revision;
  }
  void filterPreset(int n) {
    if (n < 0 || n >= int(std::size(fpresets))) return;
    const auto& f = fpresets[n];
    set(ftype, float(f.type)); set(cut, f.cut); set(res, f.res); set(motion, f.motion);
    juce::Random r(55);
    for (int i = 0; i < STEPS; ++i) {
      const float x = (i % 16) / 16.f, j = float(i % 4);
      const float c[] { 0, std::sin(x * TAU) * .5f, x * 2 - 1, i % 3 == 0 ? .8f : -.3f, std::sin(x * TAU * 3), 1 - x * 2, j == 0 ? -.5f : j * .3f, (i % 2) * 1.4f - .6f, std::sin(i * 2.3f), std::floor(x * 4) / 2 - .75f, r.nextFloat() * 2 - 1, j / 2 - .8f };
      engine->lane[2][i] = c[f.curve];
    }
    ++revision;
  }

  // ---- files -----
  static juce::File folder() { return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Blaze X Presets"); }
  juce::StringArray userPresets() const { juce::StringArray a; for (auto& f : folder().findChildFiles(juce::File::findFiles, false, "*.blazex")) a.add(f.getFileNameWithoutExtension()); a.sort(true); return a; }
  juce::String stateText() {
    auto* o = new juce::DynamicObject(); var root(o); auto* ps = new juce::DynamicObject();
    for (int i = 0; i < NUM_P; ++i) ps->setProperty(defs[i].id, value(i));
    o->setProperty("p", var(ps)); o->setProperty("lanes", lanes()); o->setProperty("name", presetName); o->setProperty("sample", samplePath); o->setProperty("program", program);
    return juce::JSON::toString(root, true);
  }
  var lanes() const { juce::Array<var> all; for (int l = 0; l < LANES; ++l) { juce::Array<var> a; for (int i = 0; i < STEPS; ++i) a.add(engine->lane[l][i].load()); all.add(var(a)); } return var(all); }
  void restoreText(const juce::String& text) {
    const var v = juce::JSON::parse(text); if (v["p"].isVoid()) return;
    for (int i = 0; i < NUM_P; ++i) if (!v["p"][defs[i].id].isVoid()) set(i, (float) v["p"][defs[i].id]);
    for (int l = 0; l < LANES; ++l) for (int i = 0; i < STEPS; ++i) engine->lane[l][i] = (float) v["lanes"][l][i];
    presetName = v["name"].toString(); program = (int) v["program"];
    const juce::File f(v["sample"].toString()); if (v["sample"].toString().isNotEmpty() && f.existsAsFile()) loadSample(f);
    ++revision;
  }
  void save(const juce::String& name) {
    const auto n = juce::File::createLegalFileName(name).trim(); if (n.isEmpty()) return;
    presetName = n; folder().createDirectory(); folder().getChildFile(n + ".blazex").replaceWithText(stateText()); ++revision;
  }
  void loadUser(const juce::String& name) { const auto f = folder().getChildFile(juce::File::createLegalFileName(name) + ".blazex"); if (f.existsAsFile()) restoreText(f.loadFileAsString()); }
  // A sample feeds the granular engine and also becomes the "User Sample" wavetable.
  bool loadSample(const juce::File& file) {
    juce::AudioFormatManager fm_; fm_.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(fm_.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples < TN) return false;
    const int n = int(std::min<juce::int64>(reader->lengthInSamples, juce::int64(reader->sampleRate * 20)));
    juce::AudioBuffer<float> b(int(std::min(2u, reader->numChannels)), n); reader->read(&b, 0, n, 0, true, true);
    std::vector<cpx> spectra(NF * HARM); juce::dsp::FFT fft(11);
    for (int f = 0; f < NF; ++f) {
      std::array<cpx, TN> in {}, out {}; const int start = int((juce::int64) (n - TN) * f / (NF - 1));
      for (int i = 0; i < TN; ++i) in[i] = { b.getSample(0, start + i) * (.5f - .5f * std::cos(TAU * i / TN)), 0 };
      fft.perform(in.data(), out.data(), false);
      for (int h = 1; h < HARM; ++h) spectra[size_t(f * HARM + h)] = out[h];
    }
    { const juce::ScopedLock l(getCallbackLock());
      std::copy(spectra.begin(), spectra.end(), engine->bank.frame(NT - 1, 0));
      std::swap(engine->sample, b); for (auto& g : engine->grains) g.on = false;
      engine->oa.key[0] = engine->ob.key[0] = -1; }
    samplePath = file.getFullPathName(); ++revision; return true;
  }

  // ---- audio -----
  void prepareToPlay(double rate, int) override { engine->prepare(rate); setLatencySamples(SpectralFx::N); }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override {
    juce::ScopedNoDenormals noDenormals;
    auto& e = *engine;
    for (int i = 0; i < NUM_P; ++i) e.p[i] = value(i);
    for (const auto meta : midi) {
      const auto m = meta.getMessage();
      if (m.isNoteOn()) { ++e.held; e.note = m.getNoteNumber(); }
      else if (m.isNoteOff()) e.held = std::max(0, e.held - 1);
      else if (m.isAllNotesOff() || m.isAllSoundOff()) e.held = 0;
    }
    double tempo = e.p[bpm], ppq = -1; bool hostRunning = false;
    if (auto* head = getPlayHead())
      if (auto pos = head->getPosition()) {
        hostRunning = pos->getIsPlaying();
        if (hostRunning && pos->getBpm()) tempo = *pos->getBpm();
        if (hostRunning && pos->getPpqPosition()) ppq = *pos->getPpqPosition();
      }
    const bool follow = hostRunning && e.p[trig] < .5f;
    const bool playing = e.held > 0 || play.load() || follow;
    buffer.clear();
    e.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), tempo, follow ? ppq : -1.0, playing);
  }
  void handleAsyncUpdate() override {}
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Blaze X"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 6; }
  int getNumPrograms() override { return NPRE; }
  int getCurrentProgram() override { return program; }
  void setCurrentProgram(int i) override { if (i != program) load(i); }
  const juce::String getProgramName(int i) override { return juce::String(cats[i / NV]) + " - " + vnames[i % NV]; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock& m) override { const auto t = stateText(); m.replaceAll(t.toRawUTF8(), t.getNumBytesAsUTF8()); }
  void setStateInformation(const void* d, int n) override { restoreText(juce::String::fromUTF8((const char*) d, n)); }
};

struct Editor : juce::AudioProcessorEditor, juce::Timer {
  BlazeX& proc; std::unique_ptr<juce::FileChooser> chooser; int seen = -1; bool ready = false; juce::WebBrowserComponent web;
  static juce::WebBrowserComponent::Options options(BlazeX& p, Editor* e) {
    using B = juce::WebBrowserComponent;
    return B::Options()
      .withBackend(B::Options::Backend::webview2)
      .withWinWebView2Options(B::Options::WinWebView2().withUserDataFolder(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("BlazeX")))
      .withNativeIntegrationEnabled()
      .withEventListener("ready", [e](const var&) { e->ready = true; e->sendInit(); })
      .withEventListener("set", [&p](const var& v) { const auto id = v["id"].toString(); for (int i = 0; i < NUM_P; ++i) if (id == defs[i].id) p.set(i, (float) v["v"]); })
      .withEventListener("lane", [&p](const var& v) { const int l = v["l"], i = v["i"]; if (l >= 0 && l < LANES && i >= 0 && i < STEPS) p.engine->lane[l][i] = (float) v["v"]; })
      .withEventListener("preset", [&p](const var& v) { p.load((int) v["i"]); })
      .withEventListener("user", [&p](const var& v) { p.loadUser(v["name"].toString()); })
      .withEventListener("save", [&p, e](const var& v) { p.save(v["name"].toString()); e->sendInit(); })
      .withEventListener("rand", [&p](const var& v) { p.randomise((bool) v["mutate"]); })
      .withEventListener("fpreset", [&p](const var& v) { p.filterPreset((int) v["i"]); })
      .withEventListener("play", [&p](const var& v) { p.play = (bool) v["on"]; })
      .withEventListener("sample", [e](const var&) { e->choose(); })
      .withResourceProvider([](const juce::String&) -> std::optional<B::Resource> {
          auto* d = reinterpret_cast<const std::byte*>(BinaryData::index_html);
          return B::Resource { std::vector<std::byte>(d, d + BinaryData::index_htmlSize), "text/html" }; });
  }
  explicit Editor(BlazeX& p) : AudioProcessorEditor(p), proc(p), web(options(p, this)) {
    addAndMakeVisible(web); setResizable(true, true); setResizeLimits(960, 600, 1920, 1200); setSize(1280, 800);
    web.goToURL(juce::WebBrowserComponent::getResourceProviderRoot()); startTimerHz(30);
  }
  void choose() {
    chooser = std::make_unique<juce::FileChooser>("Load a sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) {
      const auto f = c.getResult(); if (f.existsAsFile() && proc.loadSample(f)) { proc.set(gsrc, 1); if (proc.value(gmix) < .05f) proc.set(gmix, .8f); } });
  }
  void sendInit() {
    auto* o = new juce::DynamicObject(); var msg(o);
    juce::Array<var> ps, cs, us, fs;
    for (int i = 0; i < NUM_P; ++i) { auto* d = new juce::DynamicObject(); const auto& x = defs[i];
      d->setProperty("id", x.id); d->setProperty("name", x.name); d->setProperty("group", x.group); d->setProperty("lo", x.lo); d->setProperty("hi", x.hi); d->setProperty("def", x.def); d->setProperty("choices", x.choices);
      ps.add(var(d)); }
    for (auto* c : cats) cs.add(c);
    for (auto& u : proc.userPresets()) us.add(u);
    for (auto& f : fpresets) fs.add(f.name);
    o->setProperty("params", ps); o->setProperty("cats", cs); o->setProperty("user", us); o->setProperty("filters", fs);
    web.emitEventIfBrowserIsVisible("init", msg); seen = -1;
  }
  void resized() override { web.setBounds(getLocalBounds()); }
  void timerCallback() override {
    if (!ready) return;
    auto* o = new juce::DynamicObject(); var msg(o);
    juce::Array<var> vals, wave;
    for (int i = 0; i < NUM_P; ++i) vals.add(proc.value(i));
    auto& e = *proc.engine;
    for (int i = 0; i < 256; ++i) wave.add(e.scope[(e.scw + i * 2) % 512]);
    o->setProperty("v", vals); o->setProperty("wave", wave); o->setProperty("step", e.current.load()); o->setProperty("play", proc.play.load());
    const int rev = proc.revision.load();
    if (rev != seen) { seen = rev; o->setProperty("lanes", proc.lanes()); o->setProperty("name", proc.presetName); o->setProperty("program", proc.program);
      o->setProperty("sample", juce::File(proc.samplePath).getFileName()); }
    web.emitEventIfBrowserIsVisible("tick", msg);
  }
};
juce::AudioProcessorEditor* BlazeX::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlazeX(); }
