#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
StreamOutput::StreamOutput() : fifo (kCapacity)
{
    ring.clear();
    temp.clear();
    scratch.clear();
}

void StreamOutput::push (const float* left, const float* right, int numSamples) noexcept
{
    if (! active.load())
        return;

    const int n = juce::jmin (numSamples, fifo.getFreeSpace());
    if (n <= 0)
        return;

    int s1, z1, s2, z2;
    fifo.prepareToWrite (n, s1, z1, s2, z2);

    if (z1 > 0)
    {
        ring.copyFrom (0, s1, left,  z1);
        ring.copyFrom (1, s1, right, z1);
    }
    if (z2 > 0)
    {
        ring.copyFrom (0, s2, left  + z1, z2);
        ring.copyFrom (1, s2, right + z1, z2);
    }
    fifo.finishedWrite (z1 + z2);
}

void StreamOutput::audioDeviceAboutToStart (juce::AudioIODevice* d)
{
    deviceRate = d->getCurrentSampleRate();
    if (deviceRate < 1000.0)
        deviceRate = 48000.0;

    playing = false;
    lastGain = gain.load();
    interp[0].reset();
    interp[1].reset();
    fifo.reset();
    active.store (true);
}

void StreamOutput::audioDeviceStopped()
{
    active.store (false);
}

void StreamOutput::audioDeviceIOCallbackWithContext (const float* const*, int,
                                                     float* const* out, int numOut,
                                                     int numSamples,
                                                     const juce::AudioIODeviceCallbackContext&)
{
    for (int ch = 0; ch < numOut; ++ch)
        juce::FloatVectorOperations::clear (out[ch], numSamples);

    if (numOut <= 0)
        return;

    const double hr   = hostRate.load();
    const double base = hr / deviceRate;
    const int target  = juce::jmax (256, (int) (hr * targetSeconds.load()));

    float peakAcc = 0.0f;
    int done = 0;
    while (done < numSamples)
    {
        int ready = fifo.getNumReady();

        // Latency setting changed: re-buffer to the new target
        if (target != lastTarget)
        {
            lastTarget = target;
            playing = false;
            if (ready > target)
            {
                fifo.finishedRead (ready - target);
                ready = target;
            }
        }

        if (! playing)
        {
            if (ready < target)
                break;                       // keep filling, output silence
            playing = true;
            interp[0].reset();
            interp[1].reset();
        }

        // Too far behind (clock drift or hiccup): skip ahead back to target
        if (ready > juce::jmin (target * 3, kCapacity * 3 / 4))
        {
            fifo.finishedRead (ready - target);
            ready = target;
        }

        // Gently nudge the ratio to keep the buffer level steady (clock drift)
        const double err   = (double) (ready - target) / (double) target;
        const double nudge = juce::jlimit (-0.005, 0.005, err * 0.01);
        const double ratio = base * (1.0 + nudge);

        int chunk = juce::jmin (numSamples - done, kMaxChunk);
        chunk = juce::jmin (chunk, (int) ((kTempSize - 16) / ratio));
        if (chunk <= 0)
            break;

        const int need = (int) std::ceil (ratio * chunk) + 4;
        if (ready < need)
        {
            playing = false;                 // underrun: re-buffer
            break;
        }

        int s1, z1, s2, z2;
        fifo.prepareToRead (need, s1, z1, s2, z2);
        for (int ch = 0; ch < 2; ++ch)
        {
            if (z1 > 0) temp.copyFrom (ch, 0,  ring, ch, s1, z1);
            if (z2 > 0) temp.copyFrom (ch, z1, ring, ch, s2, z2);
        }

        int consumed = 0;
        for (int ch = 0; ch < 2; ++ch)
            consumed = interp[ch].process (ratio, temp.getReadPointer (ch),
                                           scratch.getWritePointer (ch), chunk);

        fifo.finishedRead (juce::jmin (consumed, need));

        const float gEnd = gain.load();
        const float gStart = lastGain;
        lastGain = gEnd;

        for (int i = 0; i < chunk; ++i)
        {
            const float g = gStart + (gEnd - gStart) * (float) i / (float) chunk;
            const float l = scratch.getSample (0, i) * g;
            const float r = scratch.getSample (1, i) * g;
            peakAcc = juce::jmax (peakAcc, std::abs (l), std::abs (r));

            if (numOut == 1)
            {
                out[0][done + i] = juce::jlimit (-1.0f, 1.0f, 0.5f * (l + r));
            }
            else
            {
                out[0][done + i] = juce::jlimit (-1.0f, 1.0f, l);
                out[1][done + i] = juce::jlimit (-1.0f, 1.0f, r);
            }
        }

        done += chunk;
    }

    if (peakAcc > peak.load())
        peak.store (peakAcc);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout StreamOutProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gain", 1 }, "Stream Gain",
        juce::NormalisableRange<float> (-60.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "latency", 1 }, "Stream Delay",
        juce::NormalisableRange<float> (50.0f, 500.0f, 10.0f), 150.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "stream", 1 }, "Stream On", true));
    return layout;
}

StreamOutProcessor::StreamOutProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

StreamOutProcessor::~StreamOutProcessor()
{
    cancelPendingUpdate();
    closeDevice();
}

void StreamOutProcessor::prepareToPlay (double sampleRate, int)
{
    stream.setHostRate (sampleRate);
}

bool StreamOutProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == layouts.getMainOutputChannelSet();
}

void StreamOutProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // The audio itself is left completely untouched (pure pass-through).
    const float db = apvts.getRawParameterValue ("gain")->load();
    const bool on  = apvts.getRawParameterValue ("stream")->load() > 0.5f;
    stream.gain.store (on ? juce::Decibels::decibelsToGain (db, -59.9f) : 0.0f);
    stream.targetSeconds.store ((double) apvts.getRawParameterValue ("latency")->load() * 0.001);

    const int n = buffer.getNumSamples();
    if (n > 0 && buffer.getNumChannels() > 0)
    {
        const float* l = buffer.getReadPointer (0);
        const float* r = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : l;
        stream.push (l, r, n);
    }
}

//==============================================================================
void StreamOutProcessor::ensureDeviceType()
{
#if JUCE_WINDOWS
    if (deviceType == nullptr)
        deviceType.reset (juce::AudioIODeviceType::createAudioIODeviceType_WASAPI (juce::WASAPIDeviceMode::shared));
#endif
}

juce::StringArray StreamOutProcessor::getOutputDeviceNames (bool rescan)
{
    ensureDeviceType();
    if (deviceType == nullptr)
        return {};

    if (rescan || ! deviceScanned)
    {
        deviceType->scanForDevices();
        deviceScanned = true;
    }
    return deviceType->getDeviceNames (false);   // false = outputs
}

void StreamOutProcessor::setOutputDevice (const juce::String& name)
{
    desiredDevice = name;
    apvts.state.setProperty ("device", name, nullptr);
    triggerAsyncUpdate();
}

void StreamOutProcessor::handleAsyncUpdate()
{
    if (desiredDevice == openedDevice && device != nullptr && device->isPlaying())
        return;
    openDevice();
}

void StreamOutProcessor::closeDevice()
{
    if (device != nullptr)
    {
        device->stop();
        device->close();
        device.reset();
    }
    openedDevice = {};
}

void StreamOutProcessor::openDevice()
{
    closeDevice();
    lastError = {};

    if (desiredDevice.isEmpty())
        return;

    ensureDeviceType();
    if (deviceType == nullptr)
    {
        lastError = "Windows audio is not available";
        return;
    }

    if (! getOutputDeviceNames (true).contains (desiredDevice))
    {
        lastError = "Device not found: " + desiredDevice;
        return;
    }

    device.reset (deviceType->createDevice (desiredDevice, {}));
    if (device == nullptr)
    {
        lastError = "Could not create device";
        return;
    }

    juce::BigInteger outs;
    outs.setRange (0, juce::jmax (1, juce::jmin (2, device->getOutputChannelNames().size())), true);

    // Prefer the host's sample rate to avoid resampling, otherwise 48 kHz, otherwise the first available
    const auto rates = device->getAvailableSampleRates();
    double sr = getSampleRate();
    if (! rates.contains (sr))
        sr = rates.contains (48000.0) ? 48000.0 : (rates.isEmpty() ? 48000.0 : rates[0]);

    const auto err = device->open (juce::BigInteger(), outs, sr, device->getDefaultBufferSize());
    if (err.isNotEmpty())
    {
        lastError = err;
        device.reset();
        return;
    }

    device->start (&stream);
    openedDevice = desiredDevice;
}

juce::String StreamOutProcessor::getStatusText() const
{
    if (desiredDevice.isEmpty())
        return "Choose an output device";
    if (device != nullptr && device->isPlaying())
        return "Streaming to: " + desiredDevice;
    if (lastError.isNotEmpty())
        return lastError;
    return "Connecting...";
}

//==============================================================================
void StreamOutProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    apvts.state.setProperty ("device", desiredDevice, nullptr);
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void StreamOutProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            desiredDevice = apvts.state.getProperty ("device").toString();
            triggerAsyncUpdate();
        }
    }
}

juce::AudioProcessorEditor* StreamOutProcessor::createEditor()
{
    return new StreamOutEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StreamOutProcessor();
}
