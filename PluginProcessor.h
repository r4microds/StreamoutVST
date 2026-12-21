#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>

//==============================================================================
// Receives a copy of the master audio, resamples it to the output device's rate
// and plays it through a normal Windows (WASAPI shared mode) device.
class StreamOutput : public juce::AudioIODeviceCallback
{
public:
    StreamOutput();

    void setHostRate (double r) noexcept { hostRate.store (r); }
    void push (const float* left, const float* right, int numSamples) noexcept;

    std::atomic<float> gain { 1.0f };
    std::atomic<double> targetSeconds { 0.15 };   // delay of the stream copy
    std::atomic<float> peak { 0.0f };             // peak level of the stream copy (read + reset by the UI)

    void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;
    void audioDeviceIOCallbackWithContext (const float* const* inputChannelData, int numInputChannels,
                                           float* const* outputChannelData, int numOutputChannels,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext& context) override;

private:
    static constexpr int kCapacity  = 1 << 18;   // ~5 s at 48 kHz
    static constexpr int kTempSize  = 32768;
    static constexpr int kMaxChunk  = 2048;

    juce::AbstractFifo fifo;
    juce::AudioBuffer<float> ring { 2, kCapacity };
    juce::AudioBuffer<float> temp { 2, kTempSize };
    juce::AudioBuffer<float> scratch { 2, kMaxChunk };
    juce::LagrangeInterpolator interp[2];

    std::atomic<double> hostRate { 48000.0 };
    std::atomic<bool> active { false };
    double deviceRate = 48000.0;
    bool playing = false;
    int lastTarget = 0;
    float lastGain = 1.0f;
};

//==============================================================================
class StreamOutProcessor : public juce::AudioProcessor,
                           private juce::AsyncUpdater
{
public:
    StreamOutProcessor();
    ~StreamOutProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Stream Out"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Message-thread only:
    juce::StringArray getOutputDeviceNames (bool rescan);
    void setOutputDevice (const juce::String& name);
    juce::String getOutputDevice() const { return desiredDevice; }
    juce::String getStatusText() const;
    bool isStreaming() const { return device != nullptr && device->isPlaying(); }
    float takeStreamPeak() { return stream.peak.exchange (0.0f); }

    juce::AudioProcessorValueTreeState apvts;

private:
    void handleAsyncUpdate() override;
    void openDevice();
    void closeDevice();
    void ensureDeviceType();

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    StreamOutput stream;
    std::unique_ptr<juce::AudioIODeviceType> deviceType;
    std::unique_ptr<juce::AudioIODevice> device;
    juce::String desiredDevice, openedDevice, lastError;
    bool deviceScanned = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StreamOutProcessor)
};
