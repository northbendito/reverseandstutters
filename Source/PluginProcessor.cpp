#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

ReverseAndStuttersAudioProcessor::ReverseAndStuttersAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#else
     :
#endif
       apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

ReverseAndStuttersAudioProcessor::~ReverseAndStuttersAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ReverseAndStuttersAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mainMode", 1 }, "Main Mode",
        juce::StringArray { "REVERSE", "STUTTERS" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bpm", 1 }, "BPM",
        juce::NormalisableRange<float> (60.0f, 220.0f, 1.0f), 154.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "timeSig", 1 }, "Time Sig",
        juce::StringArray { "4/4", "3/4", "6/8" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "stutterRate", 1 }, "Rate",
        juce::StringArray { "1/4", "1/8", "1/16", "1/32" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "stutterRepeats", 1 }, "Repeats", 1, 32, 6));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterBuild", 1 }, "Build",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterGate", 1 }, "Gate",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 79.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterFadeIn", 1 }, "Fade In",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 78.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterFilter", 1 }, "Filter",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 73.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "colorPhone", 1 }, "Phone", true));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "colorReverse", 1 }, "Reverse",
        juce::StringArray { "OFF", "FULL", "TAIL" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "colorPan", 1 }, "Pan",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "colorPitch", 1 }, "Pitch",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "outputLowCut", 1 }, "Low Cut", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputSwell", 1 }, "Swell",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGainDb", 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.2f));

    return { params.begin(), params.end() };
}

double ReverseAndStuttersAudioProcessor::rateIndexToHz (int rateIndex, double bpm) const
{
    const double beatsPerSecond = juce::jmax (0.5, bpm / 60.0);
    switch (rateIndex)
    {
        case 0: return beatsPerSecond * 1.0;  // 1/4
        case 1: return beatsPerSecond * 2.0;  // 1/8
        case 2: return beatsPerSecond * 4.0;  // 1/16
        case 3: return beatsPerSecond * 8.0;  // 1/32
        default: return beatsPerSecond * 2.0;
    }
}

void ReverseAndStuttersAudioProcessor::triggerCapture()
{
    const juce::ScopedLock sl (bufferLock);
    if (isCapturing.load())
    {
        stopCapture();
        return;
    }

    isPreviewing.store (false);
    capturedBuffer.clear();
    captureWriteIndex = 0;
    capturedLengthSamples.store (0);
    stutterReadPos = 0;
    stutterRepeatCounter = 0;
    isCapturing.store (true);
}

void ReverseAndStuttersAudioProcessor::stopCapture()
{
    const juce::ScopedLock sl (bufferLock);
    isCapturing.store (false);
    if (captureWriteIndex > 64)
    {
        capturedLengthSamples.store (captureWriteIndex);
        previewReadIndex = 0;
        stutterReadPos = 0;
        stutterRepeatCounter = 0;
        isPreviewing.store (true);
    }
}

void ReverseAndStuttersAudioProcessor::togglePreview()
{
    const juce::ScopedLock sl (bufferLock);
    if (isCapturing.load())
        stopCapture();

    if (capturedLengthSamples.load() <= 0)
        return;

    const bool nextState = ! isPreviewing.load();
    if (nextState)
    {
        previewReadIndex = 0;
        stutterReadPos = 0;
        stutterRepeatCounter = 0;
    }
    isPreviewing.store (nextState);
}

bool ReverseAndStuttersAudioProcessor::loadAudioFile (const juce::File& file)
{
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
        return false;

    const int maxSamples = static_cast<int> (currentSampleRate * 6.0);
    const int samplesToRead = juce::jmin (maxSamples, static_cast<int> (reader->lengthInSamples));
    if (samplesToRead <= 0)
        return false;

    const juce::ScopedLock sl (bufferLock);
    capturedBuffer.setSize (2, maxSamples);
    capturedBuffer.clear();
    reader->read (&capturedBuffer, 0, samplesToRead, 0, true, true);

    if (reader->numChannels == 1)
        capturedBuffer.copyFrom (1, 0, capturedBuffer, 0, 0, samplesToRead);

    isCapturing.store (false);
    capturedLengthSamples.store (samplesToRead);
    previewReadIndex = 0;
    stutterReadPos = 0;
    stutterRepeatCounter = 0;
    isPreviewing.store (true);
    return true;
}

juce::File ReverseAndStuttersAudioProcessor::exportProcessedAudioToTempFile()
{
    const juce::ScopedLock sl (bufferLock);
    const int totalCap = capturedLengthSamples.load();
    if (totalCap <= 0)
        return {};

    juce::AudioBuffer<float> exportBuf (2, totalCap);
    exportBuf.clear();

    const int mainMode = static_cast<int> (apvts.getRawParameterValue ("mainMode")->load());
    const double bpm = static_cast<double> (apvts.getRawParameterValue ("bpm")->load());
    const int rateIdx = static_cast<int> (apvts.getRawParameterValue ("stutterRate")->load());
    const float gatePct = apvts.getRawParameterValue ("stutterGate")->load() * 0.01f;
    const float fadeInPct = apvts.getRawParameterValue ("stutterFadeIn")->load() * 0.01f;
    const float gainLinear = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outputGainDb")->load());

    const int sliceLen = juce::jlimit (64, totalCap, static_cast<int> (currentSampleRate / rateIndexToHz (rateIdx, bpm)));

    for (int i = 0; i < totalCap; ++i)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            float s = 0.0f;
            if (mainMode == 0)
            {
                s = capturedBuffer.getSample (ch, totalCap - 1 - i);
            }
            else
            {
                const int posInSlice = i % sliceLen;
                s = capturedBuffer.getSample (ch, posInSlice);
                const float phase = static_cast<float> (posInSlice) / static_cast<float> (sliceLen);
                const float gateThresh = juce::jlimit (0.1f, 1.0f, 0.25f + gatePct * 0.75f);
                const float gateEnv = phase <= gateThresh ? 1.0f : 0.0f;
                const float fadeNorm = juce::jlimit (0.01f, 0.5f, fadeInPct * 0.45f);
                const float fadeEnv = phase < fadeNorm ? (phase / fadeNorm) : 1.0f;
                s *= gateEnv * fadeEnv;
            }
            exportBuf.setSample (ch, i, s * gainLinear);
        }
    }

    auto tempFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                        .getChildFile ("ReverseAndStutters_Capture.wav");
    tempFile.deleteFile();

    juce::WavAudioFormat wavFormat;
    if (auto stream = std::unique_ptr<juce::FileOutputStream> (tempFile.createOutputStream()))
    {
        if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (
                wavFormat.createWriterFor (stream.get(), currentSampleRate, 2, 24, {}, 0)))
        {
            stream.release();
            writer->writeFromAudioSampleBuffer (exportBuf, 0, totalCap);
            return tempFile;
        }
    }

    return {};
}

const juce::String ReverseAndStuttersAudioProcessor::getName() const { return JucePlugin_Name; }
bool ReverseAndStuttersAudioProcessor::acceptsMidi() const { return false; }
bool ReverseAndStuttersAudioProcessor::producesMidi() const { return false; }
bool ReverseAndStuttersAudioProcessor::isMidiEffect() const { return false; }
double ReverseAndStuttersAudioProcessor::getTailLengthSeconds() const { return 1.0; }
int ReverseAndStuttersAudioProcessor::getNumPrograms() { return 1; }
int ReverseAndStuttersAudioProcessor::getCurrentProgram() { return 0; }
void ReverseAndStuttersAudioProcessor::setCurrentProgram (int index) { juce::ignoreUnused (index); }
const juce::String ReverseAndStuttersAudioProcessor::getProgramName (int index) { juce::ignoreUnused (index); return {}; }
void ReverseAndStuttersAudioProcessor::changeProgramName (int index, const juce::String& newName) { juce::ignoreUnused (index, newName); }

void ReverseAndStuttersAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    const juce::ScopedLock sl (bufferLock);
    const int maxCapSamples = static_cast<int> (currentSampleRate * 6.0);
    capturedBuffer.setSize (2, maxCapSamples);
    capturedBuffer.clear();

    const int maxLiveRev = static_cast<int> (currentSampleRate * 2.0);
    liveReverseBuffer.setSize (2, maxLiveRev);
    liveReverseBuffer.clear();
    liveRevWritePos = 0;
    liveRevReadPos = 0;

    lpState.fill (0.0f);
    hpPrevInput.fill (0.0f);
    hpPrevOutput.fill (0.0f);
}

void ReverseAndStuttersAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool ReverseAndStuttersAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void ReverseAndStuttersAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    if (numSamples <= 0)
        return;

    // Medir nivel de entrada para el aro visual
    float peak = 0.0f;
    for (int ch = 0; ch < totalNumInputChannels; ++ch)
        peak = juce::jmax (peak, buffer.getMagnitude (ch, 0, numSamples));
    currentInputLevel.store (peak);

    const int mainMode      = static_cast<int> (apvts.getRawParameterValue ("mainMode")->load());
    const double bpm        = static_cast<double> (apvts.getRawParameterValue ("bpm")->load());
    const int rateIdx       = static_cast<int> (apvts.getRawParameterValue ("stutterRate")->load());
    const int maxRepeats    = juce::jmax (1, static_cast<int> (apvts.getRawParameterValue ("stutterRepeats")->load()));
    const float buildPct    = apvts.getRawParameterValue ("stutterBuild")->load() * 0.01f;
    const float gatePct     = apvts.getRawParameterValue ("stutterGate")->load() * 0.01f;
    const float fadeInPct   = apvts.getRawParameterValue ("stutterFadeIn")->load() * 0.01f;
    const float filterPct   = apvts.getRawParameterValue ("stutterFilter")->load() * 0.01f;
    const bool phoneOn      = apvts.getRawParameterValue ("colorPhone")->load() > 0.5f;
    const int revMode       = static_cast<int> (apvts.getRawParameterValue ("colorReverse")->load());
    const float panNorm     = juce::jlimit (-1.0f, 1.0f, apvts.getRawParameterValue ("colorPan")->load() * 0.01f);
    const float pitchSt     = apvts.getRawParameterValue ("colorPitch")->load();
    const bool lowCutOn     = apvts.getRawParameterValue ("outputLowCut")->load() > 0.5f;
    const float swellPct    = apvts.getRawParameterValue ("outputSwell")->load() * 0.01f;
    const float gainLinear  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outputGainDb")->load());

    const int sliceLen = juce::jlimit (64, juce::jmax (128, capturedBuffer.getNumSamples() - 1),
        static_cast<int> (currentSampleRate / rateIndexToHz (rateIdx, bpm)));

    const float lpFreq = 500.0f + filterPct * 17500.0f;
    const float lpAlpha = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * lpFreq / static_cast<float> (currentSampleRate));

    // Filtro pasa-altos correcto y transparente
    const float hpFreq = lowCutOn ? 120.0f : 15.0f;
    const float rc = 1.0f / (2.0f * juce::MathConstants<float>::pi * hpFreq);
    const float dt = 1.0f / static_cast<float> (currentSampleRate);
    const float hpAlpha = rc / (rc + dt);

    const float pitchRatio = std::pow (2.0f, pitchSt / 12.0f);
    const float panAngle = (panNorm * 0.5f + 0.5f) * juce::MathConstants<float>::halfPi;
    const float panL = std::cos (panAngle) * 1.4142f;
    const float panR = std::sin (panAngle) * 1.4142f;

    const juce::ScopedTryLock stl (bufferLock);
    const bool capturingNow = isCapturing.load() && stl.isLocked();
    const int capLen = capturedLengthSamples.load();
    const bool previewingNow = isPreviewing.load() && capLen > 64 && stl.isLocked();

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float inL = totalNumInputChannels > 0 ? buffer.getSample (0, sample) : 0.0f;
        const float inR = totalNumInputChannels > 1 ? buffer.getSample (1, sample) : inL;

        // 1) Si el usuario pulsó CAPTURE, grabar la voz que está pasando sin silenciarla
        if (capturingNow)
        {
            if (captureWriteIndex < capturedBuffer.getNumSamples())
            {
                capturedBuffer.setSample (0, captureWriteIndex, inL);
                capturedBuffer.setSample (1, captureWriteIndex, inR);
                ++captureWriteIndex;
                capturedLengthSamples.store (captureWriteIndex);
            }
            else
            {
                isCapturing.store (false);
                previewReadIndex = 0;
                stutterReadPos = 0;
                isPreviewing.store (true);
            }
        }

        float procL = inL;
        float procR = inR;

        // 2) Si hay audio capturado/arrastrado y está activo PREVIEW, procesar el buffer capturado
        if (previewingNow)
        {
            if (mainMode == 0) // REVERSE sobre el audio capturado
            {
                const int revIdx = juce::jlimit (0, capLen - 1, capLen - 1 - previewReadIndex);
                procL = capturedBuffer.getSample (0, revIdx);
                procR = capturedBuffer.getSample (1, revIdx);

                previewReadIndex = (previewReadIndex + 1) % capLen;
            }
            else // STUTTERS sobre el audio capturado
            {
                const int activeSlice = juce::jmin (sliceLen, capLen);
                const float scaledPos = static_cast<float> (stutterReadPos) * pitchRatio;
                const int wrappedPos = static_cast<int> (scaledPos) % activeSlice;
                const int sampleIdx = (revMode == 1 || revMode == 2) ? (activeSlice - 1 - wrappedPos) : wrappedPos;

                procL = capturedBuffer.getSample (0, juce::jlimit (0, capLen - 1, sampleIdx));
                procR = capturedBuffer.getSample (1, juce::jlimit (0, capLen - 1, sampleIdx));

                const float phase = static_cast<float> (wrappedPos) / static_cast<float> (activeSlice);
                const float gateThresh = juce::jlimit (0.1f, 1.0f, 0.25f + gatePct * 0.75f);
                const float gateEnv = phase <= gateThresh ? 1.0f : juce::jmax (0.0f, 1.0f - (phase - gateThresh) / juce::jmax (0.05f, 1.0f - gateThresh));

                const float fadeNorm = juce::jlimit (0.01f, 0.5f, fadeInPct * 0.45f);
                const float fadeEnv = phase < fadeNorm ? (phase / fadeNorm) : 1.0f;

                const float buildProg = static_cast<float> (stutterRepeatCounter) / static_cast<float> (maxRepeats);
                const float buildEnv = 1.0f + buildPct * buildProg * 0.6f;

                const float env = gateEnv * fadeEnv * buildEnv;
                procL *= env;
                procR *= env;

                ++stutterReadPos;
                if (stutterReadPos >= activeSlice)
                {
                    stutterReadPos = 0;
                    ++stutterRepeatCounter;
                    if (stutterRepeatCounter >= maxRepeats)
                        stutterRepeatCounter = 0;
                }
            }

            // Aplicar Color (Phone, Filter, LowCut, Pan, Output) al audio procesado
            float chans[2] = { procL, procR };
            const float swellEnv = 1.0f - swellPct * 0.45f * (1.0f - static_cast<float> (sample) / juce::jmax (1, numSamples));

            for (int ch = 0; ch < 2; ++ch)
            {
                float s = chans[ch];
                if (phoneOn)
                    s = std::tanh (s * 1.6f) * 0.8f;

                lpState[ch] += lpAlpha * (s - lpState[ch]);
                float f = lpState[ch];

                const float hpOut = hpAlpha * (hpPrevOutput[ch] + f - hpPrevInput[ch]);
                hpPrevInput[ch] = f;
                hpPrevOutput[ch] = hpOut;

                chans[ch] = hpOut * swellEnv * gainLinear;
            }

            // Mezclar voz en vivo + audio del plugin para que nunca te quedes mudo
            procL = inL + chans[0] * panL;
            procR = inR + chans[1] * panR;
        }
        else
        {
            // Sin captura reproduciéndose: la voz pasa limpia 100% (no apaga tu canal)
            procL = inL;
            procR = inR;
        }

        if (totalNumOutputChannels >= 2)
        {
            buffer.setSample (0, sample, procL);
            buffer.setSample (1, sample, procR);
        }
        else if (totalNumOutputChannels == 1)
        {
            buffer.setSample (0, sample, 0.5f * (procL + procR));
        }
    }
}

bool ReverseAndStuttersAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* ReverseAndStuttersAudioProcessor::createEditor() { return new ReverseAndStuttersAudioProcessorEditor (*this); }

void ReverseAndStuttersAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ReverseAndStuttersAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ReverseAndStuttersAudioProcessor();
}
