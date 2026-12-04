#pragma once

#include <JuceHeader.h>

class ChordGeneratorProcessor : public juce::AudioProcessor
{
public:
    ChordGeneratorProcessor();
    ~ChordGeneratorProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String &newName) override;

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    // Parameters
    juce::AudioParameterChoice *keyRoot;
    juce::AudioParameterChoice *keyQuality;
    juce::AudioParameterChoice *chordType;
    juce::AudioParameterBool *includeRoot;
    juce::AudioParameterBool *includeThird;
    juce::AudioParameterBool *includeFifth;
    juce::AudioParameterBool *includeSeventh;
    juce::AudioParameterBool *includeNinth;
    juce::AudioParameterChoice *voicing;

    // Chord detection info
    juce::String getDetectedChord() const { return detectedChord; }
    juce::String getGeneratedChord() const { return generatedChord; }

private:
    struct ActiveNote
    {
        int noteNumber;
        int velocity;
        int channel;
    };

    std::vector<ActiveNote> currentlyPlayingNotes;
    std::vector<int> generatedNotes;
    juce::String detectedChord;
    juce::String generatedChord;

    std::vector<int> analyzeAndGenerateChord(const std::vector<int> &inputNotes);
    int findRoot(const std::vector<int> &notes);
    int quantizeToKey(int note);
    juce::String detectChordName(const std::vector<int> &notes);
    juce::String getNoteName(int midiNote);
    bool isMinorThird(int interval);
    bool isMajorThird(int interval);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordGeneratorProcessor)
};