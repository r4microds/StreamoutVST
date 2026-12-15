#include "PluginEditor.h"

StreamOutEditor::StreamOutEditor (StreamOutProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    deviceLabel.setText ("Stream output device (Windows audio)", juce::dontSendNotification);
    addAndMakeVisible (deviceLabel);

    addAndMakeVisible (deviceBox);
    deviceBox.onChange = [this]
    {
        const int id = deviceBox.getSelectedId();
        if (id <= 1)
            processor.setOutputDevice ({});
        else if (id - 2 < deviceNames.size())
            processor.setOutputDevice (deviceNames[id - 2]);
    };

    addAndMakeVisible (refreshButton);
    refreshButton.onClick = [this] { populateDevices (true); };

    gainLabel.setText ("Stream gain", juce::dontSendNotification);
    gainLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (gainLabel);

    gainSlider.setTextValueSuffix (" dB");
    addAndMakeVisible (gainSlider);
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, "gain", gainSlider);

    statusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (statusLabel);

    populateDevices (false);
    setSize (400, 230);
    startTimerHz (2);
    timerCallback();
}

StreamOutEditor::~StreamOutEditor()
{
    stopTimer();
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
}

void StreamOutEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff202225));
    g.setColour (juce::Colours::white);
    statusLabel.setColour (juce::Label::textColourId, juce::Colours::lightgreen);
    deviceLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    gainLabel.setColour (juce::Label::textColourId, juce::Colours::white);
}

void StreamOutEditor::resized()
{
    auto r = getLocalBounds().reduced (14);
    deviceLabel.setBounds (r.removeFromTop (22));
    auto row = r.removeFromTop (28);
    refreshButton.setBounds (row.removeFromRight (80));
    row.removeFromRight (6);
    deviceBox.setBounds (row);
    r.removeFromTop (8);
    statusLabel.setBounds (r.removeFromBottom (24));
    gainLabel.setBounds (r.removeFromTop (20));
    gainSlider.setBounds (r.withSizeKeepingCentre (120, r.getHeight()));
}
