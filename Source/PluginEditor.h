#pragma once
#include "PluginProcessor.h"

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

    StreamOutProcessor& processor;

    juce::Label deviceLabel, statusLabel, gainLabel;
    juce::ComboBox deviceBox;
    juce::TextButton refreshButton { "Refresh" };
    juce::Slider gainSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    juce::StringArray deviceNames;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StreamOutEditor)
};
