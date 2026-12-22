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

    const int blur = juce::jmax (7, (int) (d * 0.22f));
    const int off  = juce::jmax (2, (int) (d * 0.07f));
    juce::DropShadow (shadowDk.withAlpha (0.85f), blur, { off, off + 1 }).drawForPath (g, p);
    juce::DropShadow (juce::Colours::white.withAlpha (0.9f), blur, { -off, -off }).drawForPath (g, p);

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

void NeoLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                       float startA, float endA, juce::Slider&)
{
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float d = juce::jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float arcR = d * 0.5f - 6.0f;
    const float angle = startA + pos * (endA - startA);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startA, endA, true);
    value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startA, angle, true);

    const juce::PathStrokeType stroke (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (juce::Colour (0xffD3DAE7));
    g.strokePath (track, stroke);

    if (pos > 0.002f)
    {
        g.setGradientFill (juce::ColourGradient (Neo::orangeA, b.getX(), b.getY(),
                                                 Neo::orangeB, b.getRight(), b.getBottom(), false));
        g.strokePath (value, stroke);
    }

    const float faceD = d - 46.0f;
    Neo::drawKnob (g, c, faceD);

    // pointer dot
    const float pr = faceD * 0.5f * 0.68f, dd = 8.0f;
    const juce::Point<float> pc (c.x + pr * std::sin (angle), c.y - pr * std::cos (angle));
    g.setGradientFill (juce::ColourGradient (Neo::orangeA, pc.x - dd, pc.y - dd, Neo::orangeB, pc.x + dd, pc.y + dd, false));
    g.fillEllipse (pc.x - dd * 0.5f, pc.y - dd * 0.5f, dd, dd);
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

void NeoLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool, bool down)
{
    if ((bool) b.getProperties()["refreshIcon"])
    {
        const auto r = b.getLocalBounds().toFloat().reduced (3.0f);
        const float d = juce::jmin (r.getWidth(), r.getHeight());
        const auto sq = r.withSizeKeepingCentre (d, d);

        if (down) Neo::drawInset (g, sq, d * 0.5f);
        else      Neo::drawRaised (g, sq, d * 0.5f, 0.45f);

        const auto c = sq.getCentre();
        const float rad = d * 0.25f, endA = 5.35f;

        juce::Path arc;
        arc.addCentredArc (c.x, c.y, rad, rad, 0.0f, 0.6f, endA, true);
        g.setColour (Neo::orangeB);
        g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const juce::Point<float> tip (c.x + rad * std::sin (endA), c.y - rad * std::cos (endA));
        const juce::Point<float> dir (std::cos (endA), std::sin (endA)), perp (-std::sin (endA), std::cos (endA));
        juce::Path head;
        head.addTriangle (tip + dir * 5.0f, tip - dir * 1.0f + perp * 4.4f, tip - dir * 1.0f - perp * 4.4f);
        g.fillPath (head);
        return;
    }

    auto r = b.getLocalBounds().toFloat().reduced (5.0f);
    if (down) Neo::drawInset (g, r, r.getHeight() * 0.5f);
    else      Neo::drawRaised (g, r, r.getHeight() * 0.5f, 0.5f);
}

void NeoLookAndFeel::drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool)
{
    // icon-only buttons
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

//==============================================================================
void StreamOutEditor::setupKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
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

    deviceTitle.setText ("Output device", juce::dontSendNotification);
    gainName.setText ("Gain", juce::dontSendNotification);
    latencyName.setText ("Delay", juce::dontSendNotification);
    footerLabel.setText ("r4microds", juce::dontSendNotification);

    setupLabel (statusLabel,  13.0f, false, Neo::amberText, juce::Justification::centredLeft);
    setupLabel (deviceTitle,  17.0f, true,  Neo::label,     juce::Justification::centredLeft);
    setupLabel (gainName,     19.0f, true,  Neo::label,     juce::Justification::centred);
    setupLabel (latencyName,  19.0f, true,  Neo::label,     juce::Justification::centred);
    setupLabel (gainValue,    13.0f, false, Neo::muted,     juce::Justification::centred);
    setupLabel (latencyValue, 13.0f, false, Neo::muted,     juce::Justification::centred);
    setupLabel (footerLabel,  12.0f, false, Neo::muted,     juce::Justification::centred);

    addAndMakeVisible (deviceBox);
    deviceBox.onChange = [this]
    {
        const int id = deviceBox.getSelectedId();
        if (id <= 1)
            processor.setOutputDevice ({});
        else if (id - 2 < deviceNames.size())
            processor.setOutputDevice (deviceNames[id - 2]);
    };

    refreshButton.getProperties().set ("refreshIcon", true);
    refreshButton.onClick = [this] { populateDevices (true); };
    addAndMakeVisible (refreshButton);

    addAndMakeVisible (streamToggle);
    setupKnob (gainSlider);
    setupKnob (latencySlider);

    gainAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "gain", gainSlider);
    latencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "latency", latencySlider);
    streamAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "stream", streamToggle);

    populateDevices (false);
    updateValueLabels();

    setSize (420, 456);
    startTimerHz (5);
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
    statusLabel.setText (processor.getStatusText(), juce::dontSendNotification);
    led.setOn (processor.isStreaming());
}

void StreamOutEditor::paint (juce::Graphics& g)
{
    g.fillAll (Neo::bg);
}

void StreamOutEditor::resized()
{
    backdrop.setBounds (getLocalBounds());

    const juce::Rectangle<int> panelA (16, 56, 388, 98), panelB (16, 168, 388, 250);
    backdrop.setPanels ({ panelA, panelB });

    statusLabel.setBounds (26, 18, 320, 22);
    led.setBounds (362, 10, 38, 38);

    deviceTitle.setBounds (34, 64, 240, 28);
    refreshButton.setBounds (348, 62, 40, 40);
    deviceBox.setBounds (30, 100, 356, 40);

    streamToggle.setBounds (28, 180, 300, 44);

    const int knobY = 232, knobSize = 130;
    gainSlider.setBounds (16 + 97 - knobSize / 2, knobY, knobSize, knobSize);
    latencySlider.setBounds (16 + 291 - knobSize / 2, knobY, knobSize, knobSize);

    gainName.setBounds (16 + 97 - 70, knobY + knobSize + 2, 140, 28);
    latencyName.setBounds (16 + 291 - 70, knobY + knobSize + 2, 140, 28);
    gainValue.setBounds (16 + 97 - 70, knobY + knobSize + 28, 140, 20);
    latencyValue.setBounds (16 + 291 - 70, knobY + knobSize + 28, 140, 20);

    footerLabel.setBounds (16, 428, 388, 20);
}
