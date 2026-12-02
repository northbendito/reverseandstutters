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
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 89.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "colorPitch", 1 }, "Pitch",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "outputLowCut", 1 }, "Low Cut", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputSwell", 1 }, "Swell",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 62.0f));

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

const juce::String ReverseAndStuttersAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ReverseAndStuttersAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool ReverseAndStuttersAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool ReverseAndStuttersAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double ReverseAndStuttersAudioProcessor::getTailLengthSeconds() const
{
    return 1.5;
}

int ReverseAndStuttersAudioProcessor::getNumPrograms()
{
    return 1;
}

int ReverseAndStuttersAudioProcessor::getCurrentProgram()
{
    return 0;
}

void ReverseAndStuttersAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String ReverseAndStuttersAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void ReverseAndStuttersAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void ReverseAndStuttersAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    const int maxRevSamples = static_cast<int> (currentSampleRate * 2.0) + 16;
    reverseBuffer.setSize (2, maxRevSamples);
    reverseBuffer.clear();
    reverseWritePos = 0;
    reverseReadPos = 0;

    const int maxStutSamples = static_cast<int> (currentSampleRate * 2.0) + 16;
    stutterBuffer.setSize (2, maxStutSamples);
    stutterBuffer.clear();
    stutterWritePos = 0;
    stutterReadPos = 0;
    stutterCapturedSamples = 0;
    stutterSliceSamples = juce::jmax (64, static_cast<int> (currentSampleRate / 8.0));
    stutterRepeatCount = 0;
    stutterCapturing = false;
    stutterPlaying = false;

    lpState.fill (0.0f);
    hpState.fill (0.0f);
}

void ReverseAndStuttersAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool ReverseAndStuttersAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void ReverseAndStuttersAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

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

    const double hz = rateIndexToHz (rateIdx, bpm);
    const int sliceLen = juce::jlimit (64, stutterBuffer.getNumSamples() - 1,
        static_cast<int> (currentSampleRate / hz));

    const int revSize = reverseBuffer.getNumSamples();
    const int revWindow = juce::jlimit (128, revSize - 1,
        static_cast<int> (currentSampleRate * 0.45));

    if (mainMode == 1 && ! stutterCapturing && ! stutterPlaying)
    {
        stutterCapturing = true;
        stutterCapturedSamples = 0;
        stutterSliceSamples = sliceLen;
        stutterWritePos = 0;
        stutterRepeatCount = 0;
    }
    else if (mainMode == 0)
    {
        stutterCapturing = false;
        stutterPlaying = false;
        stutterCapturedSamples = 0;
        stutterReadPos = 0;
        stutterRepeatCount = 0;
    }

    const float lpFreq = 400.0f + filterPct * 16000.0f;
    const float lpAlpha = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * lpFreq / static_cast<float> (currentSampleRate));
    const float hpFreq = lowCutOn ? 140.0f : 25.0f;
    const float hpAlpha = std::exp (-2.0f * juce::MathConstants<float>::pi * hpFreq / static_cast<float> (currentSampleRate));

    const float pitchRatio = std::pow (2.0f, pitchSt / 12.0f);
    const float panAngle = (panNorm * 0.5f + 0.5f) * juce::MathConstants<float>::halfPi;
    const float panL = std::cos (panAngle);
    const float panR = std::sin (panAngle);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float outL = 0.0f;
        float outR = 0.0f;

        const float swellFactor = 1.0f - swellPct * 0.5f * (1.0f - static_cast<float> (sample) / juce::jmax (1, numSamples));

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const int inCh = juce::jmin (ch, juce::jmax (0, totalNumInputChannels - 1));
            const float dry = totalNumInputChannels > 0 ? buffer.getSample (inCh, sample) : 0.0f;

            const int revCh = juce::jmin (ch, reverseBuffer.getNumChannels() - 1);
            reverseBuffer.setSample (revCh, reverseWritePos, dry);

            int readIdx = reverseWritePos - (revWindow - reverseReadPos);
            while (readIdx < 0)
                readIdx += revSize;
            readIdx %= revSize;

            const float revSample = reverseBuffer.getSample (revCh, readIdx);

            float wet = dry;
            const int stutCh = juce::jmin (ch, stutterBuffer.getNumChannels() - 1);

            if (mainMode == 0 || revMode == 1)
            {
                wet = revSample;
            }
            else if (mainMode == 1)
            {
                if (stutterCapturing)
                {
                    stutterBuffer.setSample (stutCh, stutterWritePos, dry);
                    if (ch == totalNumOutputChannels - 1)
                    {
                        stutterWritePos = (stutterWritePos + 1) % stutterBuffer.getNumSamples();
                        ++stutterCapturedSamples;
                        if (stutterCapturedSamples >= stutterSliceSamples)
                        {
                            stutterCapturing = false;
                            stutterPlaying = true;
                            stutterReadPos = 0;
                            stutterRepeatCount = 0;
                            stutterSliceSamples = sliceLen;
                        }
                    }
                }
                else if (stutterPlaying && stutterSliceSamples > 0)
                {
                    const float scaledPos = static_cast<float> (stutterReadPos) * pitchRatio;
                    const int wrappedPos = static_cast<int> (scaledPos) % stutterSliceSamples;
                    const int sampleIndex = (revMode == 2) ? (stutterSliceSamples - 1 - wrappedPos) : wrappedPos;
                    float s = stutterBuffer.getSample (stutCh, juce::jlimit (0, stutterBuffer.getNumSamples() - 1, sampleIndex));

                    const float phase = static_cast<float> (wrappedPos) / static_cast<float> (stutterSliceSamples);
                    const float gateThreshold = juce::jlimit (0.1f, 1.0f, 0.25f + gatePct * 0.75f);
                    const float gateEnv = phase <= gateThreshold ? 1.0f : juce::jmax (0.0f, 1.0f - (phase - gateThreshold) / juce::jmax (0.05f, 1.0f - gateThreshold));

                    const float fadeLenNorm = juce::jlimit (0.01f, 0.5f, fadeInPct * 0.45f);
                    const float fadeInEnv = phase < fadeLenNorm ? (phase / fadeLenNorm) : 1.0f;

                    const float buildProgress = static_cast<float> (stutterRepeatCount) / static_cast<float> (maxRepeats);
                    const float buildEnv = 1.0f + buildPct * buildProgress * 0.65f;

                    wet = s * gateEnv * fadeInEnv * buildEnv;

                    if (ch == totalNumOutputChannels - 1)
                    {
                        ++stutterReadPos;
                        if (stutterReadPos >= stutterSliceSamples)
                        {
                            stutterReadPos = 0;
                            ++stutterRepeatCount;
                            if (stutterRepeatCount >= maxRepeats)
                            {
                                stutterRepeatCount = 0;
                                stutterSliceSamples = sliceLen;
                            }
                        }
                    }
                }
            }

            if (phoneOn)
            {
                wet = std::tanh (wet * 1.8f) * 0.75f;
            }

            const int fCh = juce::jmin (ch, 1);
            lpState[fCh] += lpAlpha * (wet - lpState[fCh]);
            float filtered = lpState[fCh];

            const float prevHp = hpState[fCh];
            hpState[fCh] = filtered;
            filtered = hpAlpha * (filtered - prevHp);

            const float finalSample = filtered * swellFactor * gainLinear;
            if (ch == 0) outL = finalSample * panL;
            if (ch == 1) outR = finalSample * panR;
            if (totalNumOutputChannels == 1) outL = finalSample;
        }

        if (totalNumOutputChannels >= 2)
        {
            buffer.setSample (0, sample, outL);
            buffer.setSample (1, sample, outR);
        }
        else if (totalNumOutputChannels == 1)
        {
            buffer.setSample (0, sample, outL);
        }

        reverseWritePos = (reverseWritePos + 1) % revSize;
        reverseReadPos = (reverseReadPos + 1) % revWindow;
    }
}

bool ReverseAndStuttersAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* ReverseAndStuttersAudioProcessor::createEditor()
{
    return new ReverseAndStuttersAudioProcessorEditor (*this);
}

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
