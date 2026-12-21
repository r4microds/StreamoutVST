#include "PluginEditor.h"

//==============================================================================
// Drawing helpers
void Neo::drawRaised (juce::Graphics& g, juce::Rectangle<float> r, float radius, float depth)
{
    juce::Path p;
    p.addRoundedRectangle (r, radius);

    const int blur = (int) (12.0f * depth), off = (int) (5.0f * depth);
    juce::DropShadow (shadowDk.withAlpha (0.65f), blur, { off, off }).drawForPath (g, p);
    juce::DropShadow (juce::Colours::white.withAlpha (0.95f), blur, { -off, -off }).drawForPath (g, p);

    g.setGradientFill (juce::ColourGradient (panelHi, r.getTopLeft(), panelLo, r.getBottomRight(), false));
    g.fillPath (p);
}

void Neo::drawInset (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    g.setColour (inset);
    g.fillRoundedRectangle (r, radius);

    g.setGradientFill (juce::ColourGradient (shadowDk.withAlpha (0.8f), r.getX(), r.getY(),
                                             juce::Colours::white.withAlpha (0.9f), r.getX(), r.getBottom(), false));
    g.drawRoundedRectangle (r.reduced (0.7f), radius, 1.4f);
}

void Neo::drawKnob (juce::Graphics& g, juce::Point<float> c, float d)
{
    juce::Path p;
    p.addEllipse (c.x - d * 0.5f, c.y - d * 0.5f, d, d);
    juce::DropShadow (shadowDk.withAlpha (0.8f), 7, { 2, 3 }).drawForPath (g, p);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, c.x - d * 0.4f, c.y - d * 0.5f,
                                             juce::Colour (0xffDCE2EE), c.x + d * 0.4f, c.y + d * 0.5f, false));
    g.fillPath (p);
}

//==============================================================================
NeoLookAndFeel::NeoLookAndFeel()
{
    using namespace Neo;
    setColour (juce::ComboBox::textColourId, label);
    setColour (juce::PopupMenu::backgroundColourId, panelHi);
    setColour (juce::PopupMenu::textColourId, label);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, orangeB);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void NeoLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                       juce::Slider::SliderStyle, juce::Slider&)
{
    const float r = 12.0f, th = 7.0f, cy = (float) y + (float) h * 0.5f;
    const juce::Rectangle<float> track ((float) x, cy - th * 0.5f, (float) w, th);
    const float kx = juce::jlimit ((float) x + r, (float) (x + w) - r, pos);

    Neo::drawInset (g, track.expanded (0.0f, 1.0f), th * 0.5f + 1.0f);

    juce::Path clip;
    clip.addRoundedRectangle (track, th * 0.5f);
    g.saveState();
    g.reduceClipRegion (juce::Rectangle<int> (x, y, (int) (kx - (float) x), h));
    g.setGradientFill (Neo::orangeGradient (track));
    g.fillPath (clip);
    g.restoreState();

    Neo::drawKnob (g, { kx, cy }, 2.0f * r - 2.0f);
}

void NeoLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const auto r = b.getLocalBounds().toFloat();
    const float pw = 50.0f, ph = 27.0f;
    const juce::Rectangle<float> pill (r.getX() + 3.0f, r.getCentreY() - ph * 0.5f, pw, ph);
    const bool on = b.getToggleState();

    if (on)
    {
        juce::Path p;
        p.addRoundedRectangle (pill, ph * 0.5f);
        juce::DropShadow (Neo::orangeB.withAlpha (0.35f), 8, { 0, 3 }).drawForPath (g, p);
        g.setGradientFill (Neo::orangeGradient (pill));
        g.fillPath (p);
    }
    else
    {
        Neo::drawInset (g, pill, ph * 0.5f);
    }

    const float kx = on ? pill.getRight() - ph * 0.5f : pill.getX() + ph * 0.5f;
    Neo::drawKnob (g, { kx, pill.getCentreY() }, ph - 5.0f);

    g.setColour (Neo::label);
    g.setFont (Neo::font (19.0f, true));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (pw + 22.0f).toNearestInt(), juce::Justification::centredLeft);
}

void NeoLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hl, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (5.0f);
    const float rad = r.getHeight() * 0.5f;

    if ((bool) b.getProperties()["primary"])
    {
        juce::Path p;
        p.addRoundedRectangle (r, rad);
        juce::DropShadow (Neo::orangeB.withAlpha (down ? 0.2f : 0.4f), 10, { 0, 4 }).drawForPath (g, p);
        g.setGradientFill (Neo::orangeGradient (r));
        g.fillPath (p);
        if (down)      { g.setColour (juce::Colours::black.withAlpha (0.08f)); g.fillPath (p); }
        else if (hl)   { g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillPath (p); }
    }
    else if (down)
        Neo::drawInset (g, r, rad);
    else
        Neo::drawRaised (g, r, rad, 0.5f);
}

void NeoLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour ((bool) b.getProperties()["primary"] ? juce::Colours::white : Neo::label);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

void NeoLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const juce::Rectangle<float> r (0.0f, 0.0f, (float) w, (float) h);
    Neo::drawInset (g, r.reduced (1.0f), 13.0f);

    const float cx = (float) w - 24.0f, cy = (float) h * 0.5f;
    juce::Path chev;
    chev.startNewSubPath (cx - 5.0f, cy - 2.5f);
    chev.lineTo (cx, cy + 2.5f);
    chev.lineTo (cx + 5.0f, cy - 2.5f);
    g.setColour (Neo::orangeB);
    g.strokePath (chev, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void NeoLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (14, 1, box.getWidth() - 48, box.getHeight() - 2);
    l.setFont (getComboBoxFont (box));
}

//==============================================================================
Backdrop::Backdrop()
{
    setInterceptsMouseClicks (false, false);
    setBufferedToImage (true);
}

void Backdrop::paint (juce::Graphics& g)
{
    g.fillAll (Neo::bg);
    for (auto& p : panels)
        Neo::drawRaised (g, p.toFloat(), 24.0f);
}

void StatusLed::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (3.0f);
    const auto c = b.getCentre();
    Neo::drawRaised (g, b.withSizeKeepingCentre (b.getWidth(), b.getWidth()), b.getWidth() * 0.5f, 0.4f);

    const auto col = on ? juce::Colour (0xff34C759) : juce::Colour (0xffE5484D);
    const float d = 15.0f;
    juce::Path dot;
    dot.addEllipse (c.x - d * 0.5f, c.y - d * 0.5f, d, d);
    juce::DropShadow (col.withAlpha (0.55f), 9, { 0, 0 }).drawForPath (g, dot);
    g.setColour (col);
    g.fillPath (dot);
}

void LevelMeter::paint (juce::Graphics& g)
{
    const float th = 12.0f;
    const auto track = getLocalBounds().toFloat().withSizeKeepingCentre ((float) getWidth(), th);
    Neo::drawInset (g, track, th * 0.5f);

    const float w = juce::jmax (0.0f, level * track.getWidth());
    if (w > 1.0f)
    {
        juce::Path clip;
        clip.addRoundedRectangle (track.reduced (1.5f), (th - 3.0f) * 0.5f);
        g.saveState();
        g.reduceClipRegion (juce::Rectangle<int> (0, 0, (int) w, getHeight()));
        g.setGradientFill (clipping ? juce::ColourGradient (Neo::orangeB, track.getX(), 0.0f, juce::Colour (0xffE5484D), track.getRight(), 0.0f, false)
                                    : Neo::orangeGradient (track));
        g.fillPath (clip);
        g.restoreState();
    }
}

//==============================================================================
void StreamOutEditor::setupSlider (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.onValueChange = [this] { updateValueLabels(); };
    addAndMakeVisible (s);
}

void StreamOutEditor::setupLabel (juce::Label& l, float size, bool bold, juce::Colour c, juce::Justification j)
{
    l.setFont (Neo::font (size, bold));
    l.setColour (juce::Label::textColourId, c);
    l.setJustificationType (j);
    l.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (l);
}

StreamOutEditor::StreamOutEditor (StreamOutProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);

    addAndMakeVisible (backdrop);
    addAndMakeVisible (led);

    titleLabel.setText ("Stream Out", juce::dontSendNotification);
    subtitleLabel.setText ("Master copy to Windows audio", juce::dontSendNotification);
    deviceTitle.setText ("Output device", juce::dontSendNotification);
    gainName.setText ("Gain", juce::dontSendNotification);
    latencyName.setText ("Delay", juce::dontSendNotification);
    levelName.setText ("Level", juce::dontSendNotification);
    footerLabel.setText ("Vibe Coded by Mykrode using Claude Sonnet 5.5", juce::dontSendNotification);

    setupLabel (titleLabel,    28.0f, true,  Neo::title,     juce::Justification::centredLeft);
    setupLabel (subtitleLabel, 13.0f, false, Neo::muted,     juce::Justification::centredLeft);
    setupLabel (statusLabel,   13.0f, false, Neo::amberText, juce::Justification::centredLeft);
    setupLabel (deviceTitle,   17.0f, true,  Neo::label,     juce::Justification::centredLeft);
    setupLabel (gainName,      19.0f, true,  Neo::label,     juce::Justification::centredLeft);
    setupLabel (latencyName,   19.0f, true,  Neo::label,     juce::Justification::centredLeft);
    setupLabel (levelName,     19.0f, true,  Neo::label,     juce::Justification::centredLeft);
    setupLabel (gainValue,     13.0f, false, Neo::muted,     juce::Justification::centredRight);
    setupLabel (latencyValue,  13.0f, false, Neo::muted,     juce::Justification::centredRight);
    setupLabel (levelValue,    13.0f, false, Neo::muted,     juce::Justification::centredRight);
    setupLabel (footerLabel,   12.0f, false, Neo::muted,     juce::Justification::centred);

    addAndMakeVisible (deviceBox);
    deviceBox.onChange = [this]
    {
        const int id = deviceBox.getSelectedId();
        if (id <= 1)
            processor.setOutputDevice ({});
        else if (id - 2 < deviceNames.size())
            processor.setOutputDevice (deviceNames[id - 2]);
    };

    refreshButton.getProperties().set ("primary", true);
    refreshButton.onClick = [this] { populateDevices (true); };
    addAndMakeVisible (refreshButton);

    addAndMakeVisible (streamToggle);
    setupSlider (gainSlider);
    setupSlider (latencySlider);
    addAndMakeVisible (meter);

    gainAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "gain", gainSlider);
    latencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "latency", latencySlider);
    streamAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "stream", streamToggle);

    populateDevices (false);
    updateValueLabels();

    setSize (420, 548);
    startTimerHz (30);
    timerCallback();
}

StreamOutEditor::~StreamOutEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void StreamOutEditor::updateValueLabels()
{
    const double g = gainSlider.getValue();
    gainValue.setText (g <= -59.9 ? juce::String ("Off") : juce::String (g, 1) + " dB", juce::dontSendNotification);
    latencyValue.setText (juce::String ((int) latencySlider.getValue()) + " ms", juce::dontSendNotification);
}

void StreamOutEditor::populateDevices (bool rescan)
{
    deviceNames = processor.getOutputDeviceNames (rescan);

    deviceBox.clear (juce::dontSendNotification);
    deviceBox.addItem ("(none)", 1);
    for (int i = 0; i < deviceNames.size(); ++i)
        deviceBox.addItem (deviceNames[i], i + 2);

    const int idx = deviceNames.indexOf (processor.getOutputDevice());
    deviceBox.setSelectedId (idx >= 0 ? idx + 2 : 1, juce::dontSendNotification);
}

void StreamOutEditor::timerCallback()
{
    const float pk = processor.takeStreamPeak();
    meterDisplay = juce::jmax (pk, meterDisplay * 0.9f);

    const float db = juce::Decibels::gainToDecibels (meterDisplay, -60.0f);
    meter.setLevel (juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f), db > 0.0f);

    statusLabel.setText (processor.getStatusText(), juce::dontSendNotification);
    led.setOn (processor.isStreaming());

    if (++tick % 6 == 0)
        levelValue.setText (db <= -59.9f ? juce::String ("-inf") : juce::String (db, 0) + " dB", juce::dontSendNotification);
}

void StreamOutEditor::paint (juce::Graphics& g)
{
    g.fillAll (Neo::bg);
}

void StreamOutEditor::resized()
{
    backdrop.setBounds (getLocalBounds());

    const juce::Rectangle<int> panelA (16, 86, 388, 100), panelB (16, 200, 388, 244);
    backdrop.setPanels ({ panelA, panelB });

    titleLabel.setBounds (24, 12, 300, 40);
    subtitleLabel.setBounds (26, 50, 320, 18);
    statusLabel.setBounds (26, 66, 320, 18);
    led.setBounds (360, 20, 38, 38);

    deviceTitle.setBounds (34, 96, 300, 24);
    deviceBox.setBounds (30, 128, 356, 40);

    const int top = 216, rowH = 56;
    auto row = [&] (int i) { return top + i * rowH; };

    streamToggle.setBounds (28, row (0), 300, 44);

    gainName.setBounds (36, row (1), 110, 44);
    gainSlider.setBounds (146, row (1) + 7, 198, 30);
    gainValue.setBounds (346, row (1), 50, 44);

    latencyName.setBounds (36, row (2), 110, 44);
    latencySlider.setBounds (146, row (2) + 7, 198, 30);
    latencyValue.setBounds (346, row (2), 50, 44);

    levelName.setBounds (36, row (3), 110, 44);
    meter.setBounds (150, row (3) + 10, 190, 24);
    levelValue.setBounds (346, row (3), 50, 44);

    refreshButton.setBounds (16, 458, 388, 54);
    footerLabel.setBounds (16, 518, 388, 20);
}
