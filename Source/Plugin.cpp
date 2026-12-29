#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "BinaryData.h"
using namespace juce;

struct Proc : AudioProcessor {
    std::atomic<bool> playing{false};
    std::atomic<double> sec{0}, ppq{0}, bpm{120};
    std::atomic<int> num{4}, den{4};
    std::atomic<float> l{0}, r{0};
    String state;
    Proc() : AudioProcessor(BusesProperties().withInput("In", AudioChannelSet::stereo())
                                             .withOutput("Out", AudioChannelSet::stereo())) {}
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& b, MidiBuffer&) override {   // audio passa sem mudança
        if (auto* h = getPlayHead())
            if (auto p = h->getPosition()) {
                playing = p->getIsPlaying();
                if (auto v = p->getTimeInSeconds()) sec = *v;
                if (auto v = p->getPpqPosition()) ppq = *v;
                if (auto v = p->getBpm()) bpm = *v;
                if (auto v = p->getTimeSignature()) { num = v->numerator; den = v->denominator; }
            }
        if (b.getNumChannels() > 1) {
            l = b.getMagnitude(0, 0, b.getNumSamples());
            r = b.getMagnitude(1, 0, b.getNumSamples());
        }
    }
    AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const String getName() const override { return "TUBE-SYNC"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int, const String&) override {}
    void getStateInformation(MemoryBlock& m) override { m.replaceAll(state.toRawUTF8(), state.getNumBytesAsUTF8()); }
    void setStateInformation(const void* d, int n) override { state = String::fromUTF8((const char*) d, n); }
};

struct Editor : AudioProcessorEditor, private Timer {
    Proc& p;
    WebBrowserComponent web;
    static WebBrowserComponent::Options options(Proc& p) {
        return WebBrowserComponent::Options{}
            .withBackend(WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options(WebBrowserComponent::Options::WinWebView2{}
                .withUserDataFolder(File::getSpecialLocation(File::tempDirectory).getChildFile("TubeSync")))
            .withKeepPageLoadedWhenBrowserIsHidden()
            .withNativeIntegrationEnabled()
            .withInitialisationData("state", p.state)
            .withEventListener("save", [&p](var v) { p.state = v.toString(); })
            .withResourceProvider([](const String& path) -> std::optional<WebBrowserComponent::Resource> {
                if (path != "/" && path != "/index.html") return std::nullopt;
                auto* d = reinterpret_cast<const std::byte*>(BinaryData::index_html);
                return WebBrowserComponent::Resource{ { d, d + BinaryData::index_htmlSize }, "text/html" };
            });
    }
    Editor(Proc& pr) : AudioProcessorEditor(pr), p(pr), web(options(pr)) {
        addAndMakeVisible(web);
        setResizable(true, true);
        setSize(1074, 740);
        web.goToURL(WebBrowserComponent::getResourceProviderRoot());
        startTimerHz(30);
    }
    void resized() override { web.setBounds(getLocalBounds()); }
    void timerCallback() override {
        auto* o = new DynamicObject();
        o->setProperty("playing", p.playing.load()); o->setProperty("sec", p.sec.load());
        o->setProperty("ppq", p.ppq.load());         o->setProperty("bpm", p.bpm.load());
        o->setProperty("num", p.num.load());         o->setProperty("den", p.den.load());
        o->setProperty("l", p.l.load());             o->setProperty("r", p.r.load());
        web.emitEventIfBrowserIsVisible("daw", var(o));
    }
};
AudioProcessorEditor* Proc::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
