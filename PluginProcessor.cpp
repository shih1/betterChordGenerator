#include "PluginProcessor.h"
#include "PluginEditor.h"

ChordGeneratorProcessor::ChordGeneratorProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    addParameter(chordType = new juce::AudioParameterChoice("chordType", "Chord Type",
                                                            juce::StringArray{"Analyze Input", "Major", "Minor", "Dominant 7", "Major 7", "Minor 7"},
                                                            0));

    addParameter(includeRoot = new juce::AudioParameterBool("includeRoot", "Root", true));
    addParameter(includeThird = new juce::AudioParameterBool("includeThird", "3rd", true));
    addParameter(includeFifth = new juce::AudioParameterBool("includeFifth", "5th", true));
    addParameter(includeSeventh = new juce::AudioParameterBool("includeSeventh", "7th", true));
    addParameter(includeNinth = new juce::AudioParameterBool("includeNinth", "9th", false));

    addParameter(voicing = new juce::AudioParameterChoice("voicing", "Voicing",
                                                          juce::StringArray{"Close", "Open", "Drop 2", "Spread"},
                                                          0));
}

ChordGeneratorProcessor::~ChordGeneratorProcessor()
{
}

const juce::String ChordGeneratorProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ChordGeneratorProcessor::acceptsMidi() const
{
    return true;
}

bool ChordGeneratorProcessor::producesMidi() const
{
    return true;
}

bool ChordGeneratorProcessor::isMidiEffect() const
{
    return true;
}

double ChordGeneratorProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int ChordGeneratorProcessor::getNumPrograms()
{
    return 1;
}

int ChordGeneratorProcessor::getCurrentProgram()
{
    return 0;
}

void ChordGeneratorProcessor::setCurrentProgram(int index)
{
}

const juce::String ChordGeneratorProcessor::getProgramName(int index)
{
    return {};
}

void ChordGeneratorProcessor::changeProgramName(int index, const juce::String &newName)
{
}

void ChordGeneratorProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
}

void ChordGeneratorProcessor::releaseResources()
{
}

bool ChordGeneratorProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return true;
}

bool ChordGeneratorProcessor::isMinorThird(int interval)
{
    return (interval % 12) == 3;
}

bool ChordGeneratorProcessor::isMajorThird(int interval)
{
    return (interval % 12) == 4;
}

int ChordGeneratorProcessor::findRoot(const std::vector<int> &notes)
{
    if (notes.empty())
        return 60; // Default to middle C

    // Use lowest note as root
    int lowest = notes[0];
    for (int note : notes)
    {
        if (note < lowest)
            lowest = note;
    }
    return lowest;
}

std::vector<int> ChordGeneratorProcessor::analyzeAndGenerateChord(const std::vector<int> &inputNotes)
{
    std::vector<int> chordNotes;

    if (inputNotes.empty())
        return chordNotes;

    // Find root note
    int root = findRoot(inputNotes);

    // Normalize input notes to intervals from root
    std::set<int> intervals;
    for (int note : inputNotes)
    {
        int interval = (note - root) % 12;
        if (interval < 0)
            interval += 12;
        intervals.insert(interval);
    }

    // Determine chord quality if analyzing
    bool isMinor = intervals.count(3) > 0;
    bool isMajor = intervals.count(4) > 0;
    bool hasSeventh = intervals.count(10) > 0 || intervals.count(11) > 0;

    int selectedType = chordType->getIndex();

    // Build chord based on type
    std::vector<int> targetIntervals;

    if (selectedType == 0) // Analyze Input
    {
        if (isMinor)
        {
            targetIntervals = {0, 3, 7}; // Minor triad
            if (hasSeventh)
                targetIntervals.push_back(10); // Minor 7th
        }
        else if (isMajor)
        {
            targetIntervals = {0, 4, 7}; // Major triad
            if (hasSeventh)
                targetIntervals.push_back(11); // Major 7th
        }
        else
        {
            targetIntervals = {0, 4, 7}; // Default to major
        }
    }
    else if (selectedType == 1) // Major
    {
        targetIntervals = {0, 4, 7};
    }
    else if (selectedType == 2) // Minor
    {
        targetIntervals = {0, 3, 7};
    }
    else if (selectedType == 3) // Dominant 7
    {
        targetIntervals = {0, 4, 7, 10};
    }
    else if (selectedType == 4) // Major 7
    {
        targetIntervals = {0, 4, 7, 11};
    }
    else if (selectedType == 5) // Minor 7
    {
        targetIntervals = {0, 3, 7, 10};
    }

    // Add 9th if enabled
    if (*includeNinth && targetIntervals.size() >= 3)
    {
        targetIntervals.push_back(14); // 9th (octave + 2)
    }

    // Apply voicing
    int voicingType = voicing->getIndex();

    if (voicingType == 0) // Close voicing
    {
        for (int interval : targetIntervals)
        {
            if ((interval == 0 && *includeRoot) ||
                ((interval == 3 || interval == 4) && *includeThird) ||
                (interval == 7 && *includeFifth) ||
                ((interval == 10 || interval == 11) && *includeSeventh) ||
                (interval == 14 && *includeNinth))
            {
                chordNotes.push_back(root + interval);
            }
        }
    }
    else if (voicingType == 1) // Open voicing (add octave to some notes)
    {
        for (size_t i = 0; i < targetIntervals.size(); ++i)
        {
            int interval = targetIntervals[i];
            int octaveShift = (i % 2 == 1) ? 12 : 0; // Alternate octaves

            if ((interval == 0 && *includeRoot) ||
                ((interval == 3 || interval == 4) && *includeThird) ||
                (interval == 7 && *includeFifth) ||
                ((interval == 10 || interval == 11) && *includeSeventh) ||
                (interval == 14 && *includeNinth))
            {
                chordNotes.push_back(root + interval + octaveShift);
            }
        }
    }
    else if (voicingType == 2) // Drop 2 (drop second highest note by octave)
    {
        std::vector<int> tempNotes;
        for (int interval : targetIntervals)
        {
            if ((interval == 0 && *includeRoot) ||
                ((interval == 3 || interval == 4) && *includeThird) ||
                (interval == 7 && *includeFifth) ||
                ((interval == 10 || interval == 11) && *includeSeventh) ||
                (interval == 14 && *includeNinth))
            {
                tempNotes.push_back(root + interval);
            }
        }

        if (tempNotes.size() >= 2)
        {
            int secondHighest = tempNotes[tempNotes.size() - 2];
            tempNotes[tempNotes.size() - 2] = secondHighest - 12;
        }

        chordNotes = tempNotes;
    }
    else if (voicingType == 3) // Spread (wide voicing)
    {
        for (size_t i = 0; i < targetIntervals.size(); ++i)
        {
            int interval = targetIntervals[i];
            int octaveShift = (i / 2) * 12; // Spread across octaves

            if ((interval == 0 && *includeRoot) ||
                ((interval == 3 || interval == 4) && *includeThird) ||
                (interval == 7 && *includeFifth) ||
                ((interval == 10 || interval == 11) && *includeSeventh) ||
                (interval == 14 && *includeNinth))
            {
                chordNotes.push_back(root + interval + octaveShift);
            }
        }
    }

    return chordNotes;
}

void ChordGeneratorProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midiMessages)
{
    buffer.clear();

    juce::MidiBuffer processedMidi;

    // Track note on/off events
    for (const auto metadata : midiMessages)
    {
        auto message = metadata.getMessage();
        int samplePos = metadata.samplePosition;

        if (message.isNoteOn())
        {
            ActiveNote note;
            note.noteNumber = message.getNoteNumber();
            note.velocity = message.getVelocity();
            note.channel = message.getChannel();
            currentlyPlayingNotes.push_back(note);

            // Regenerate chord with new notes
            std::vector<int> inputNotes;
            for (const auto &n : currentlyPlayingNotes)
                inputNotes.push_back(n.noteNumber);

            // Turn off previously generated notes
            for (int oldNote : generatedNotes)
            {
                processedMidi.addEvent(juce::MidiMessage::noteOff(1, oldNote), samplePos);
            }

            // Generate new chord
            generatedNotes = analyzeAndGenerateChord(inputNotes);

            // Send all chord notes
            for (int chordNote : generatedNotes)
            {
                processedMidi.addEvent(juce::MidiMessage::noteOn(1, chordNote, (juce::uint8)note.velocity), samplePos);
            }
        }
        else if (message.isNoteOff())
        {
            // Remove from currently playing
            int noteToRemove = message.getNoteNumber();
            currentlyPlayingNotes.erase(
                std::remove_if(currentlyPlayingNotes.begin(), currentlyPlayingNotes.end(),
                               [noteToRemove](const ActiveNote &n)
                               { return n.noteNumber == noteToRemove; }),
                currentlyPlayingNotes.end());

            // If all notes released, turn off generated notes
            if (currentlyPlayingNotes.empty())
            {
                for (int chordNote : generatedNotes)
                {
                    processedMidi.addEvent(juce::MidiMessage::noteOff(1, chordNote), samplePos);
                }
                generatedNotes.clear();
            }
            else
            {
                // Regenerate chord with remaining notes
                std::vector<int> inputNotes;
                for (const auto &n : currentlyPlayingNotes)
                    inputNotes.push_back(n.noteNumber);

                // Turn off old notes
                for (int oldNote : generatedNotes)
                {
                    processedMidi.addEvent(juce::MidiMessage::noteOff(1, oldNote), samplePos);
                }

                // Generate new chord
                generatedNotes = analyzeAndGenerateChord(inputNotes);

                // Send new chord notes
                for (int chordNote : generatedNotes)
                {
                    int velocity = currentlyPlayingNotes.empty() ? 100 : currentlyPlayingNotes[0].velocity;
                    processedMidi.addEvent(juce::MidiMessage::noteOn(1, chordNote, (juce::uint8)velocity), samplePos);
                }
            }
        }
        else
        {
            // Pass through other MIDI messages
            processedMidi.addEvent(message, samplePos);
        }
    }

    midiMessages.swapWith(processedMidi);
}

bool ChordGeneratorProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor *ChordGeneratorProcessor::createEditor()
{
    return new ChordGeneratorEditor(*this);
}

void ChordGeneratorProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    juce::MemoryOutputStream stream(destData, true);

    stream.writeInt(chordType->getIndex());
    stream.writeBool(*includeRoot);
    stream.writeBool(*includeThird);
    stream.writeBool(*includeFifth);
    stream.writeBool(*includeSeventh);
    stream.writeBool(*includeNinth);
    stream.writeInt(voicing->getIndex());
}

void ChordGeneratorProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);

    *chordType = stream.readInt();
    *includeRoot = stream.readBool();
    *includeThird = stream.readBool();
    *includeFifth = stream.readBool();
    *includeSeventh = stream.readBool();
    *includeNinth = stream.readBool();
    *voicing = stream.readInt();
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new ChordGeneratorProcessor();
}