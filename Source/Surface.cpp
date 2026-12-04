#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include "Presets.h"
#include "Ascent.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace surface
{
using State = juce::AudioProcessorValueTreeState;
constexpr auto riseId = "rise";
constexpr auto clarityId = "clarity";
constexpr auto widthId = "width";
constexpr auto bypassId = "bypass";

State::ParameterLayout makeLayout()
{
    State::ParameterLayout layout;
    const auto add = [&layout](const char* id, const char* name, float initial)
    {
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> { 0, 100, 0.1f },
            initial, juce::AudioParameterFloatAttributes().withLabel("%")));
    };
    add(riseId, "Rise", presets[0].rise);
    add(clarityId, "Clarity", presets[0].clarity);
    add(widthId, "Width", presets[0].width);
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { bypassId, 1 }, "Bypass", false));
    return layout;
}

class Processor final : public juce::AudioProcessor
{
public:
    Processor() : AudioProcessor(BusesProperties()
                    .withInput("Input", juce::AudioChannelSet::stereo(), true)
                    .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {}

    const juce::String getName() const override { return "SURFACE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.12; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Factory"; }
    void changeProgramName(int, const juce::String&) override {}
    juce::AudioProcessorParameter* getBypassParameter() const override
    {
        return state.getParameter(bypassId);
    }

    bool isBusesLayoutSupported(const BusesLayout& layout) const override
    {
        const auto output = layout.getMainOutputChannelSet();
        return layout.getMainInputChannelSet() == output
            && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
    }

    void prepareToPlay(double sampleRate, int) override
    {
        rate = sampleRate;
        ascent.prepare(sampleRate);
        resetSmoother(cutoff, ascent.coefficient(rise->load() * 0.01f), 0.025);
        resetSmoother(riseSmooth, rise->load() * 0.01f, 0.025);
        resetSmoother(claritySmooth, clarity->load() * 0.01f, 0.025);
        resetSmoother(widthSmooth, width->load() * 0.01f, 0.025);
        resetSmoother(active, bypass->load() < 0.5f ? 1.0f : 0.0f, 0.012);
        prepared = true;
    }

    void releaseResources() override { prepared = false; }

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        process(buffer, false);
    }

    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        process(buffer, true);
    }

    void getStateInformation(juce::MemoryBlock& bytes) override
    {
        if (const auto xml = state.copyState().createXml())
            copyXmlToBinary(*xml, bytes);
    }

    void setStateInformation(const void* bytes, int size) override
    {
        if (auto xml = getXmlFromBinary(bytes, size))
            if (xml->hasTagName(state.state.getType().toString()))
                state.replaceState(juce::ValueTree::fromXml(*xml));
    }

    void loadPreset(std::size_t index)
    {
        if (index >= presets.size())
            return;
        const auto& preset = presets[index];
        setValue(riseId, preset.rise);
        setValue(clarityId, preset.clarity);
        setValue(widthId, preset.width);
    }

    int matchingPreset() const noexcept
    {
        const auto d = rise->load(), p = clarity->load(), m = width->load();
        for (std::size_t i = 0; i < presets.size(); ++i)
        {
            const auto& preset = presets[i];
            if (std::abs(preset.rise - d) < 0.04f && std::abs(preset.clarity - p) < 0.04f
                && std::abs(preset.width - m) < 0.04f)
                return static_cast<int>(i);
        }
        return -1;
    }

    State state { *this, nullptr, "SURFACE_STATE", makeLayout() };

private:
    using Smoother = juce::SmoothedValue<float>;

    void resetSmoother(Smoother& value, float initial, double duration)
    {
        value.reset(rate, duration);
        value.setCurrentAndTargetValue(initial);
    }

    void setValue(const char* id, float value)
    {
        auto& param = *state.getParameter(id);
        const auto normalized = param.convertTo0to1(value);
        if (param.getValue() != normalized)
        {
            param.beginChangeGesture();
            param.setValueNotifyingHost(normalized);
            param.endChangeGesture();
        }
    }

    void process(juce::AudioBuffer<float>& buffer, bool hostBypassed) noexcept
    {
        juce::ScopedNoDenormals noDenormals;
        const int channels = juce::jmin(2, getTotalNumInputChannels(), buffer.getNumChannels());
        for (int c = channels; c < buffer.getNumChannels(); ++c)
            buffer.clear(c, 0, buffer.getNumSamples());
        if (channels == 0 || !prepared)
            return;

        const auto position = rise->load() * 0.01f;
        if (position != riseSmooth.getTargetValue())
            cutoff.setTargetValue(ascent.coefficient(position));
        riseSmooth.setTargetValue(position);
        claritySmooth.setTargetValue(clarity->load() * 0.01f);
        widthSmooth.setTargetValue(width->load() * 0.01f);
        active.setTargetValue(!hostBypassed && bypass->load() < 0.5f ? 1.0f : 0.0f);

        auto* const* audio = buffer.getArrayOfWritePointers();
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const auto open = riseSmooth.getNextValue();
            const auto tone = claritySmooth.getNextValue();
            const auto spread = widthSmooth.getNextValue();
            const auto engage = active.getNextValue();
            ascent.process(audio, channels, i, cutoff.getNextValue(), open, tone, spread, engage);
        }
    }

    const std::atomic<float>* rise = state.getRawParameterValue(riseId);
    const std::atomic<float>* clarity = state.getRawParameterValue(clarityId);
    const std::atomic<float>* width = state.getRawParameterValue(widthId);
    const std::atomic<float>* bypass = state.getRawParameterValue(bypassId);
    double rate = 48000.0;
    bool prepared = false;
    Ascent ascent;
    Smoother cutoff, riseSmooth, claritySmooth, widthSmooth, active;
};

juce::Image imageFrom(const void* data, int bytes)
{
    return juce::ImageCache::getFromMemory(data, bytes);
}

class GlassLook final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                          float position, float start, float end, juce::Slider&) override
    {
        const auto size = static_cast<float>(juce::jmin(w, h)) - 6.0f;
        const auto rect = juce::Rectangle<float>(size, size)
            .withCentre(juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                        static_cast<float>(w), static_cast<float>(h)).getCentre());
        const auto centre = rect.getCentre();
        g.drawImage(socket, rect);
        const float angle = start + (end - start) * position;
        {
            const juce::Graphics::ScopedSaveState save(g);
            g.addTransform(juce::AffineTransform::rotation(angle, centre.x, centre.y));
            g.drawImage(knob, rect.reduced(size * 0.135f));
            const auto mark = juce::Rectangle<float>(size * 0.024f, size * 0.125f)
                .withCentre({centre.x, centre.y - size * 0.28f});
            g.setColour(juce::Colour(0xff07313d));
            g.fillRoundedRectangle(mark.expanded(2.0f), 4.0f);
            g.setColour(juce::Colour(0xffe6ffff));
            g.fillRoundedRectangle(mark, 3.0f);
        }
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float position,
                          float, float, juce::Slider::SliderStyle, juce::Slider&) override
    {
        const auto cx = static_cast<float>(x) + static_cast<float>(w) * 0.5f;
        const float trackHeight = static_cast<float>(h) + 18.0f;
        const float trackWidth = juce::jmin(43.0f, trackHeight * 0.22f);
        g.drawImage(track, { cx - trackWidth / 2.0f, static_cast<float>(y) - 9.0f, trackWidth, trackHeight });
        g.drawImage(thumb, { cx - 30.0f, position - 21.0f, 60.0f, 42.0f });
    }

    int getSliderThumbRadius(juce::Slider&) override { return 21; }

    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
                              bool hover, bool down) override
    {
        g.drawImage(button, b.getLocalBounds().toFloat());
        if (hover || b.hasKeyboardFocus(false) || b.getToggleState())
        {
            g.setColour(juce::Colours::white.withAlpha(down ? 0.30f : 0.15f));
            g.fillRoundedRectangle(b.getLocalBounds().toFloat().reduced(3.0f), 13.0f);
        }
    }

private:
    const juce::Image socket = imageFrom(BinaryData::socket_png, BinaryData::socket_pngSize);
    const juce::Image knob = imageFrom(BinaryData::knob_png, BinaryData::knob_pngSize);
    const juce::Image track = imageFrom(BinaryData::track_png, BinaryData::track_pngSize);
    const juce::Image thumb = imageFrom(BinaryData::thumb_png, BinaryData::thumb_pngSize);
    const juce::Image button = imageFrom(BinaryData::button_png, BinaryData::button_pngSize);
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor(Processor& processor)
        : AudioProcessorEditor(processor), owner(processor)
    {
        setLookAndFeel(&glass);
        setup(rise, "Rise", "Opens tone and stereo image as you ascend", presets[0].rise, true);
        setup(clarity, "Clarity", "Adds upper-frequency clarity as the filter opens", presets[0].clarity, false);
        setup(width, "Width", "Sets stereo side level at the surface", presets[0].width, false);
        for (auto* b : { &presetButton, &bypass })
        {
            b->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
            b->setColour(juce::TextButton::textColourOnId, juce::Colours::white);
            b->setWantsKeyboardFocus(true);
            addAndMakeVisible(b);
        }
        presetButton.setTitle("Factory presets");
        presetButton.setTooltip("Open the factory preset menu");
        presetButton.onClick = [this] { showPresets(); };
        bypass.setClickingTogglesState(true);
        bypass.setTitle("Bypass");
        bypass.setTooltip("Toggle effect bypass");
        bypass.onStateChange = [this] { refreshBypass(); };

        riseAttachment = std::make_unique<State::SliderAttachment>(owner.state, riseId, rise);
        clarityAttachment = std::make_unique<State::SliderAttachment>(owner.state, clarityId, clarity);
        widthAttachment = std::make_unique<State::SliderAttachment>(owner.state, widthId, width);
        bypassAttachment = std::make_unique<State::ButtonAttachment>(owner.state, bypassId, bypass);

        setResizable(true, true);
        setResizeLimits(580, 362, 1248, 780);
        if (auto* constrainer = getConstrainer())
            constrainer->setFixedAspectRatio(1.6);
        setSize(768, 480);
        refreshBypass();
        timerCallback();
        startTimerHz(12);
    }

    ~Editor() override
    {
        stopTimer();
        setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff142e35));
        auto area = getLocalBounds().toFloat();
        g.drawImage(panel, area);
        g.setColour(juce::Colour(0x1b020a16));
        g.fillRoundedRectangle(area.reduced(12.0f), 19.0f);
        g.setColour(ink);
        g.setFont(juce::FontOptions(static_cast<float>(getHeight()) * 0.031f, juce::Font::bold).withKerningFactor(0.12f));
        g.drawFittedText("D.A PRODUCTION", box(116, 22, 355, 26), juce::Justification::centredLeft, 1);
        g.setFont(juce::FontOptions(static_cast<float>(getHeight()) * 0.095f, juce::Font::bold).withKerningFactor(0.04f));
        g.drawFittedText("SURFACE", box(111, 49, 374, 65), juce::Justification::centredLeft, 1);
        g.setColour(juce::Colour(0x86040e1e));
        g.fillRoundedRectangle(box(428, 132, 281, 290).toFloat(), 22.0f);
        g.setColour(ink);
        g.setFont(juce::FontOptions(static_cast<float>(getHeight()) * 0.034f, juce::Font::bold).withKerningFactor(0.07f));
        g.drawFittedText("RISE", box(119, 399, 270, 31), juce::Justification::centred, 1);
        g.setColour(juce::Colour(0xffefffff));
        g.drawFittedText("CLARITY", box(442, 143, 125, 29), juce::Justification::centred, 1);
        g.drawFittedText("WIDTH", box(568, 143, 125, 29), juce::Justification::centred, 1);
    }

    void resized() override
    {
        rise.setBounds(box(113, 120, 282, 279));
        clarity.setBounds(box(453, 174, 102, 220));
        width.setBounds(box(581, 174, 102, 220));
        presetButton.setBounds(box(491, 45, 217, 46));
        bypass.setBounds(box(598, 431, 112, 33));
    }

private:
    juce::Rectangle<int> box(int x, int y, int w, int h) const
    {
        const auto sx = static_cast<float>(getWidth()) / 768.0f;
        const auto sy = static_cast<float>(getHeight()) / 480.0f;
        return { juce::roundToInt(x * sx), juce::roundToInt(y * sy),
                 juce::roundToInt(w * sx), juce::roundToInt(h * sy) };
    }

    void setup(juce::Slider& slider, const char* label, const char* help, double initial, bool rotary)
    {
        slider.setName(label);
        slider.setTitle(label);
        slider.setTooltip(help);
        slider.setSliderStyle(rotary ? juce::Slider::RotaryHorizontalVerticalDrag : juce::Slider::LinearVertical);
        if (rotary)
            slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                       juce::MathConstants<float>::pi * 2.75f, true);
        slider.setMouseDragSensitivity(190);
        slider.setRange(0.0, 100.0, 0.1);
        slider.setNumDecimalPlacesToDisplay(1);
        slider.setTextValueSuffix(" %");
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 24);
        slider.setColour(juce::Slider::textBoxTextColourId, ink);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff081a2d));
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff608db5));
        slider.setDoubleClickReturnValue(true, initial);
        slider.setWantsKeyboardFocus(true);
        addAndMakeVisible(slider);
    }

    void showPresets()
    {
        juce::PopupMenu menu;
        const auto current = owner.matchingPreset();
        for (std::size_t group = 0; group < categories.size(); ++group)
        {
            juce::PopupMenu entries;
            for (std::size_t i = group * 10; i < group * 10 + 10; ++i)
                entries.addItem(static_cast<int>(i + 1), presets[i].name, true, current == static_cast<int>(i));
            menu.addSubMenu(categories[group], entries);
        }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetButton),
            [safe = juce::Component::SafePointer<Editor>(this)](int id)
            {
                if (safe != nullptr && id > 0 && id <= static_cast<int>(presets.size()))
                {
                    safe->owner.loadPreset(static_cast<std::size_t>(id - 1));
                    safe->timerCallback();
                }
            });
    }

    void refreshBypass()
    {
        const auto label = bypass.getToggleState() ? "BYPASSED" : "ACTIVE";
        if (bypass.getButtonText() != label)
            bypass.setButtonText(label);
    }

    void timerCallback() override
    {
        const auto current = owner.matchingPreset();
        if (current != shownPreset)
        {
            shownPreset = current;
            const auto text = current < 0 ? juce::String("Custom")
                                         : juce::String(presets[static_cast<std::size_t>(current)].name);
            presetButton.setButtonText(text + "  " + juce::String::charToString(0x25be));
        }
    }

    Processor& owner;
    GlassLook glass;
    const juce::Colour ink { 0xffeaf8ff };
    const juce::Image panel = imageFrom(BinaryData::panel_png, BinaryData::panel_pngSize);
    juce::Slider rise, clarity, width;
    juce::TextButton presetButton, bypass;
    juce::TooltipWindow tooltips { this, 700 };
    std::unique_ptr<State::SliderAttachment> riseAttachment, clarityAttachment, widthAttachment;
    std::unique_ptr<State::ButtonAttachment> bypassAttachment;
    int shownPreset = -2;
};

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace surface

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new surface::Processor();
}
