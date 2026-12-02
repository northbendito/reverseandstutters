#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

class ReverseAndStuttersAudioProcessor : public juce::AudioProcessor
{
public:
    ReverseAndStuttersAudioProcessor();
    ~ReverseAndStuttersAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Control de captura, preview y carga/exportación de audio
    void triggerCapture();
    void stopCapture();
    void togglePreview();
    bool isCapturingAudio() const noexcept { return isCapturing.load(); }
    bool isPreviewingAudio() const noexcept { return isPreviewing.load(); }
    bool hasCapturedAudio() const noexcept { return capturedLengthSamples.load() > 0; }
    int getCapturedSamplesCount() const noexcept { return capturedLengthSamples.load(); }
    float getInputLevel() const noexcept { return currentInputLevel.load(); }

    bool loadAudioFile (const juce::File& file);
    juce::File exportProcessedAudioToTempFile();

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    double rateIndexToHz (int rateIndex, double bpm) const;
    float processSampleEffect (int channel, float inputSample, int sampleIndexInBlock, int totalBlockSamples);

    double currentSampleRate = 44100.0;

    // Buffer principal de captura (hasta 6 segundos estéreo)
    juce::AudioBuffer<float> capturedBuffer;
    std::atomic<int> capturedLengthSamples { 0 };
    std::atomic<bool> isCapturing { false };
    std::atomic<bool> isPreviewing { false };
    std::atomic<float> currentInputLevel { 0.0f };

    int captureWriteIndex = 0;
    int previewReadIndex = 0;

    // Estado de Reverse en tiempo real
    juce::AudioBuffer<float> liveReverseBuffer;
    int liveRevWritePos = 0;
    int liveRevReadPos = 0;

    // Estado de Stutter
    int stutterReadPos = 0;
    int stutterRepeatCounter = 0;

    // Filtros One-Pole estables
    std::array<float, 2> lpState { 0.0f, 0.0f };
    std::array<float, 2> hpPrevInput { 0.0f, 0.0f };
    std::array<float, 2> hpPrevOutput { 0.0f, 0.0f };

    juce::CriticalSection bufferLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverseAndStuttersAudioProcessor)
};
