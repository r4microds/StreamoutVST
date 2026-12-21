#pragma once
#include "PluginProcessor.h"

//==============================================================================
namespace Neo
{
    static const juce::Colour bg        (0xffE6EBF3);
    static const juce::Colour panelHi   (0xffF2F5FA);
    static const juce::Colour panelLo   (0xffE8ECF4);
    static const juce::Colour shadowDk  (0xffB4BED2);
    static const juce::Colour inset     (0xffDAE0EC);
    static const juce::Colour orangeA   (0xffFFCF1F);
    static const juce::Colour orangeB   (0xffFF9A00);
    static const juce::Colour title     (0xff2B3A55);
    static const juce::Colour label     (0xff3A4560);
    static const juce::Colour muted     (0xff8A93A8);
    static const juce::Colour amberText (0xffD9780F);

    inline juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions ("Segoe UI", h, bold ? juce::Font::bold : juce::Font::plain));
    }

    inline juce::ColourGradient orangeGradient (juce::Rectangle<float> r)
    {
        return juce::ColourGradient (orangeA, r.getX(), r.getY(), orangeB, r.getRight(), r.getY(), false);
    }

    void drawRaised (juce::Graphics&, juce::Rectangle<float>, float radius, float depth = 1.0f);
    void drawInset  (juce::Graphics&, juce::Rectangle<float>, float radius);
    void drawKnob   (juce::Graphics&, juce::Point<float> centre, float diameter);
}

//==============================================================================
class NeoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeoLookAndFeel();

    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    int  getSliderThumbRadius (juce::Slider&) override { return 12; }

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return Neo::font (17.0f, true); }

    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return Neo::font (15.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override { return Neo::font (15.0f); }
};

//==============================================================================
// Static background with the raised panels (cached as an image)
class Backdrop : public juce::Component
{
public:
    Backdrop();
    void setPanels (const juce::Array<juce::Rectangle<int>>& p) { panels = p; repaint(); }
    void paint (juce::Graphics&) override;
private:
    juce::Array<juce::Rectangle<int>> panels;
};

class StatusLed : public juce::Component
{
public:
    void setOn (bool b) { if (b != on) { on = b; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    bool on = false;
};

class LevelMeter : public juce::Component
{
public:
    void setLevel (float pos01, bool over) { if (! juce::exactlyEqual (pos01, level) || over != clipping) { level = pos01; clipping = over; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    float level = 0.0f;
    bool clipping = false;
};

//==============================================================================
class StreamOutEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit StreamOutEditor (StreamOutProcessor&);
    ~StreamOutEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void populateDevices (bool rescan);
    void setupSlider (juce::Slider&);
    void setupLabel (juce::Label&, float size, bool bold, juce::Colour, juce::Justification);
    void updateValueLabels();

    NeoLookAndFeel laf;
    StreamOutProcessor& processor;

    Backdrop backdrop;
    StatusLed led;
    LevelMeter meter;

    juce::Label titleLabel, subtitleLabel, statusLabel, deviceTitle, footerLabel;
    juce::Label gainName, latencyName, levelName, gainValue, latencyValue, levelValue;
    juce::ComboBox deviceBox;
    juce::TextButton refreshButton { "Refresh devices" };
    juce::ToggleButton streamToggle { "Stream" };
    juce::Slider gainSlider, latencySlider;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment, latencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> streamAttachment;
    juce::StringArray deviceNames;

    float meterDisplay = 0.0f;
    int tick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StreamOutEditor)
};
