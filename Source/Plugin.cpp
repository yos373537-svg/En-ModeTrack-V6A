#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "BinaryData.h"
#include "Dsp.h"
#include "Presets.h"
using namespace juce;
using APVTS = AudioProcessorValueTreeState;

static APVTS::ParameterLayout layout() {
    APVTS::ParameterLayout l;
    auto f = [&](const char* id, float lo, float hi, float def, float mid = 1.0e9f) {
        NormalisableRange<float> r(lo, hi);
        if (mid < 1.0e8f) r.setSkewForCentre(mid);
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1}, id, r, def));
    };
    f("input",-24,24,0); f("thresh",-40,0,-18); f("attack",0.1f,10,1,1); f("release",50,1000,250,250);
    f("output",-24,24,0); f("mix",0,100,100); f("headroom",-12,12,0); f("sat",0,2,1); f("harm",0,1,0.5f);
    f("freq",100,10000,100,1000); f("tone",-1,1,0);
    for (auto id : {"sidechain","link","limit","ms","bypass"})
        l.add(std::make_unique<AudioParameterBool>(ParameterID{id,1}, id, String(id)=="link"));
    return l;
}

class Processor : public AudioProcessor {
public:
    UndoManager undo;
    APVTS state { *this, &undo, "V6A", layout() };
    std::atomic<float> meterGr { 0 };
    int program = 0;

    Processor() : AudioProcessor(BusesProperties().withInput("In", AudioChannelSet::stereo())
                                                  .withOutput("Out", AudioChannelSet::stereo())) {}
    float get(const char* id) const { return state.getRawParameterValue(id)->load(); }
    void set(const char* id, float v) {
        auto* p = state.getParameter(id);
        p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture();
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto o = b.getMainOutputChannelSet();
        return o == b.getMainInputChannelSet() && (o == AudioChannelSet::mono() || o == AudioChannelSet::stereo());
    }
    void prepareToPlay(double sr, int block) override {
        os = std::make_unique<dsp::Oversampling<float>>((size_t) getTotalNumOutputChannels(), 2,
                 dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        os->initProcessing((size_t) block);
        setLatencySamples(roundToInt(os->getLatencyInSamples()));
        engine.prepare(sr * 4);
    }
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& buf, MidiBuffer&) override {
        ScopedNoDenormals nd;
        Settings s;
        const bool byp = get("bypass") > 0.5f;   // neutro, conserva la latencia
        s.input=get("input"); s.thresh=get("thresh"); s.attack=get("attack"); s.release=get("release");
        s.output=get("output"); s.mix=byp ? 0.0f : get("mix")*0.01f; s.headroom=get("headroom");
        s.tone=get("tone"); s.freq=get("freq"); s.sat=get("sat"); s.harm=get("harm");
        s.sidechain=get("sidechain")>0.5f; s.link=get("link")>0.5f; s.limit=get("limit")>0.5f; s.ms=get("ms")>0.5f;
        dsp::AudioBlock<float> block(buf);
        auto up = os->processSamplesUp(block);
        engine.process(up.getChannelPointer(0), up.getNumChannels() > 1 ? up.getChannelPointer(1) : nullptr,
                       (int) up.getNumSamples(), s);
        os->processSamplesDown(block);
        meterGr = byp ? 0.0f : engine.grDb;
    }
    AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    const String getName() const override { return "ModeTrack V-6A"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return (int) std::size(presets); }
    int getCurrentProgram() override { return program; }
    const String getProgramName(int i) override { return presets[i].name; }
    void changeProgramName(int, const String&) override {}
    void setCurrentProgram(int i) override {
        if (i == program || ! isPositiveAndBelow(i, getNumPrograms())) return;
        apply(i);
    }
    void apply(int i) {
        program = i; auto& p = presets[i];
        undo.beginNewTransaction();
        const std::pair<const char*, float> v[] = {{"input",p.in},{"thresh",p.th},{"attack",p.att},{"release",p.rel},
            {"output",p.out},{"sat",p.sat},{"harm",p.harm},{"mix",p.mix},{"tone",p.tone},{"limit",p.limit},
            {"headroom",0},{"sidechain",0}};
        for (auto& [id, x] : v) set(id, x);
    }
    void getStateInformation(MemoryBlock& m) override {
        auto t = state.copyState(); t.setProperty("program", program, nullptr);
        if (auto x = t.createXml()) copyXmlToBinary(*x, m);
    }
    void setStateInformation(const void* d, int n) override {
        if (auto x = getXmlFromBinary(d, n)) restore(*x);
    }
    void restore(const XmlElement& x) {
        if (! x.hasTagName("V6A")) return;
        auto t = ValueTree::fromXml(x);
        program = jlimit(0, getNumPrograms()-1, (int) t.getProperty("program", 0));
        state.replaceState(t);
    }
private:
    Dsp engine;
    std::unique_ptr<dsp::Oversampling<float>> os;
};

struct KnobLook : LookAndFeel_V4 {
    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override {
        auto r = Rectangle<int>(x,y,w,h).toFloat().reduced(1);
        g.setGradientFill(ColourGradient(Colour(0xff4a4643), r.getTopLeft(), Colour(0xff0d0c0b), r.getBottomRight(), false));
        g.fillEllipse(r);
        g.setColour(Colour(0xff6b625a)); g.drawEllipse(r, 1.2f);
        Path p; const float rad = r.getWidth()*0.5f;
        p.addRoundedRectangle(-rad*0.05f, -rad*0.95f, rad*0.1f, rad*0.5f, 2.0f);
        g.setColour(Colour(0xffffb23e));
        g.fillPath(p, AffineTransform::rotation(a0 + pos*(a1-a0)).translated(r.getCentre()));
    }
};

class Editor : public AudioProcessorEditor, private Timer {
    static constexpr float W = 1672, H = 941;
    struct Knob { const char* id; float x, y, r; };
    const Knob knobs[10] = {{"input",182,570,60},{"thresh",479,570,56},{"attack",731,570,49},{"release",971,570,49},
        {"output",1258,570,60},{"mix",1525,514,33},{"headroom",1525,671,27},{"sat",1370,262,39},
        {"harm",1545,262,39},{"freq",470,850,28}};
public:
    Editor(Processor& pr) : AudioProcessorEditor(pr), p(pr), image(ImageCache::getFromMemory(BinaryData::panel_png, BinaryData::panel_pngSize)) {
        for (auto& k : knobs) {
            auto* s = sliders.add(new Slider(Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox));
            s->setLookAndFeel(&look); s->setRotaryParameters(MathConstants<float>::pi*1.25f, MathConstants<float>::pi*2.75f, true);
            place(s, {k.x-k.r, k.y-k.r, k.r*2, k.r*2});
            attach.add(new APVTS::SliderAttachment(p.state, k.id, *s));
            s->setPopupDisplayEnabled(true, true, this);
        }
        button({76,178,142,38}, [this]{ toggle("link"); });
        button({250,178,140,38}, [this]{ toggle("limit"); });
        button({1130,810,118,90}, [this]{ toggle("sidechain"); });
        for (int i = 0; i < 3; ++i) button({50.f+i*86, 830, 84, 50}, [this,i]{ p.set("tone", (float)i-1); });
        button({420,28,46,40}, [this]{ p.undo.undo(); });
        button({486,28,46,40}, [this]{ p.undo.redo(); });
        button({913,28,98,42}, [this]{ save(); });
        button({1026,28,105,42}, [this]{ menu(); });
        button({1330,28,40,40}, [this]{ ab(0); });
        button({1384,28,40,40}, [this]{ ab(1); });
        button({1448,28,68,40}, [this]{ SystemClipboard::copyTextToClipboard(p.state.copyState().toXmlString()); });
        button({1520,28,70,40}, [this]{ if (auto x = parseXML(SystemClipboard::getTextFromClipboard())) p.restore(*x); });
        button({1566,816,37,48}, [this]{ step(-1); });
        button({1604,816,37,48}, [this]{ step(1); });
        for (auto* c : {&top, &browser}) {
            for (int i = 0; i < p.getNumPrograms(); ++i) {
                if (i==0) c->addSectionHeading("VOCALS"); if (i==8) c->addSectionHeading("BASS & 808");
                if (i==14) c->addSectionHeading("DRUMS"); if (i==20) c->addSectionHeading("MIX BUS");
                if (i==27) c->addSectionHeading("SPECIAL");
                c->addItem(presets[i].name, i+1);
            }
            c->setColour(ComboBox::backgroundColourId, Colour(0xff121110));
            c->setSelectedId(p.program+1, dontSendNotification);
            c->onChange = [this,c]{ p.setCurrentProgram(c->getSelectedId()-1); };
        }
        place(&top, {580,38,302,38}); place(&browser, {1346,816,210,48});
        setResizable(true, true);
        setResizeLimits(836, 471, 2508, 1412);
        getConstrainer()->setFixedAspectRatio(W/H);
        const int w = p.state.state.getProperty("width", 1100);
        setSize(w, roundToInt(w*H/W));
        startTimerHz(30);
    }
    ~Editor() override { for (auto* s : sliders) s->setLookAndFeel(nullptr); }

    void paint(Graphics& g) override {
        g.addTransform(AffineTransform::scale(getWidth()/W));
        g.drawImageAt(image, 0, 0);
        auto sw = [&](Rectangle<float> r, const char* a, const char* b, bool second) {
            g.setColour(Colour(0xff100f0e)); g.fillRoundedRectangle(r, 6);
            g.setColour(Colour(0xffe8901c)); g.fillRoundedRectangle(second ? r.withTrimmedLeft(r.getWidth()/2) : r.withWidth(r.getWidth()/2), 6);
            g.setColour(Colours::white); g.setFont(20.0f);
            g.drawText(a, r.withWidth(r.getWidth()/2), Justification::centred);
            g.drawText(b, r.withTrimmedLeft(r.getWidth()/2), Justification::centred);
        };
        sw({76,178,142,38}, "OFF", "ON", p.get("link") > 0.5f);
        sw({250,178,140,38}, "COMP", "LIMIT", p.get("limit") > 0.5f);
        sw({1132,900,116,24}, "OFF", "ON", p.get("sidechain") > 0.5f);
        g.setColour(Colour(0xff151312)); g.fillRect(160, 796, 34, 34);
        g.setColour(Colour(0xffffa726)); g.fillEllipse(83 + (p.get("tone")+1)*86.0f, 804, 16, 16);
        // VU: aguja = reduccion de ganancia (0 = sin compresion)
        Rectangle<float> face(628,142,412,205);
        g.setGradientFill(ColourGradient(Colour(0xfffff0b0), 834, 320, Colour(0xffd58a28), 628, 142, true));
        g.fillRoundedRectangle(face, 14);
        const Point<float> pivot(834, 390);
        auto angle = [](float db) { return jmap(db, -20.0f, 3.0f, -0.62f, 0.62f); };
        g.setFont(19.0f); g.setColour(Colour(0xff25140a));
        for (int db : {-20,-10,-7,-5,-3,-1,0,1,3}) {
            const float a = angle((float) db);
            g.drawLine(Line<float>(pivot.getPointOnCircumference(182, a), pivot.getPointOnCircumference(198, a)), 2.0f);
            g.drawText(String(db), Rectangle<float>(40,22).withCentre(pivot.getPointOnCircumference(217, a)), Justification::centred);
        }
        g.drawText("VU  -  GR", face.withTrimmedTop(100), Justification::centredTop);
        g.drawText("ModeTrack", face.withTrimmedTop(145), Justification::centredTop);
        g.drawLine(Line<float>(pivot.getPointOnCircumference(60, angle(needle)), pivot.getPointOnCircumference(200, angle(needle))), 3.0f);
        if (p.get("bypass") > 0.5f) {
            g.setColour(Colours::orange);
            g.drawText("BYPASS", 660, 150, 90, 24, Justification::left);
        }
    }
    void resized() override {
        const float k = getWidth()/W;
        for (auto& [c, r] : placed) c->setBounds((r*k).toNearestInt());
        p.state.state.setProperty("width", getWidth(), nullptr);
    }
private:
    void place(Component* c, Rectangle<float> r) { addAndMakeVisible(c); placed.push_back({c, r}); }
    void button(Rectangle<float> r, std::function<void()> fn) {
        auto* b = buttons.add(new TextButton()); b->setAlpha(0.0f); b->onClick = fn; place(b, r);
    }
    void toggle(const char* id) { p.set(id, p.get(id) > 0.5f ? 0.0f : 1.0f); }
    void step(int d) { const int n = p.getNumPrograms(); p.apply((p.program + d + n) % n); }
    void ab(int slot) {
        if (slot == current) return;
        snap[current] = p.state.copyState();
        if (snap[slot].isValid()) p.state.replaceState(snap[slot].createCopy());
        current = slot;
    }
    void save() {
        chooser = std::make_unique<FileChooser>("Guardar preset", File(), "*.v6a");
        chooser->launchAsync(FileBrowserComponent::saveMode, [this](const FileChooser& f) {
            if (f.getResult() != File()) f.getResult().withFileExtension("v6a").replaceWithText(p.state.copyState().toXmlString());
        });
    }
    void load() {
        chooser = std::make_unique<FileChooser>("Cargar preset", File(), "*.v6a");
        chooser->launchAsync(FileBrowserComponent::openMode, [this](const FileChooser& f) {
            if (auto x = parseXML(f.getResult())) p.restore(*x);
        });
    }
    void menu() {
        PopupMenu m;
        m.addItem("Cargar preset...", [this]{ load(); });
        m.addItem("Restablecer", [this]{ p.undo.beginNewTransaction();
            for (auto* q : p.getParameters()) q->setValueNotifyingHost(q->getDefaultValue()); });
        m.addItem("Mid/Side", true, p.get("ms") > 0.5f, [this]{ toggle("ms"); });
        m.addItem("Bypass", true, p.get("bypass") > 0.5f, [this]{ toggle("bypass"); });
        m.showMenuAsync(PopupMenu::Options().withTargetScreenArea(getScreenBounds().withSizeKeepingCentre(1,1)));
    }
    void timerCallback() override {
        if (! isMouseButtonDownAnywhere()) p.undo.beginNewTransaction();
        needle += 0.25f * (jlimit(-20.0f, 0.0f, -p.meterGr.load()) - needle);
        for (auto* c : {&top, &browser}) if (! c->isPopupActive()) c->setSelectedId(p.program+1, dontSendNotification);
        repaint();
    }
    Processor& p; Image image; KnobLook look;
    OwnedArray<Slider> sliders; OwnedArray<APVTS::SliderAttachment> attach; OwnedArray<TextButton> buttons;
    ComboBox top, browser; std::vector<std::pair<Component*, Rectangle<float>>> placed;
    std::unique_ptr<FileChooser> chooser;
    ValueTree snap[2]; int current = 0; float needle = 0;
};

AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
