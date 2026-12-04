#include "PluginProcessor.h"
#include "PluginEditor.h"

ChordGeneratorProcessor::ChordGeneratorProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    addParameter(keyRoot = new juce::AudioParameterChoice("keyRoot", "Key Root",
                                                          juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"},
                                                          0));

    addParameter(keyQuality = new juce::AudioParameterChoice("keyQuality", "Key Quality",
                                                             juce::StringArray{"Major", "Minor"},
                                                             0));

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

juce::String ChordGeneratorProcessor::getNoteName(int midiNote)
{
    const char *noteNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return juce::String(noteNames[midiNote % 12]);
}

int ChordGeneratorProcessor::quantizeToKey(int note)
{
    int keyRootNote = keyRoot->getIndex(); // 0-11 for C-B
    bool isMajorKey = keyQuality->getIndex() == 0;

    // Major scale intervals: 0, 2, 4, 5, 7, 9, 11
    // Minor scale intervals: 0, 2, 3, 5, 7, 8, 10
    std::vector<int> scaleIntervals = isMajorKey ? std::vector<int>{0, 2, 4, 5, 7, 9, 11} : std::vector<int>{0, 2, 3, 5, 7, 8, 10};

    int octave = note / 12;
    int chromaticNote = note % 12;
    int relativeNote = (chromaticNote - keyRootNote + 12) % 12;

    // Find closest scale degree
    int closestInterval = scaleIntervals[0];
    int minDistance = std::abs(relativeNote - closestInterval);

    for (int interval : scaleIntervals)
    {
        int distance = std::abs(relativeNote - interval);
        if (distance < minDistance)
        {
            minDistance = distance;
            closestInterval = interval;
        }
    }

    return octave * 12 + ((keyRootNote + closestInterval) % 12);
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

juce::String ChordGeneratorProcessor::detectChordName(const std::vector<int> &notes)
{
    if (notes.empty())
        return "None";

    int root = findRoot(notes);
    juce::String rootName = getNoteName(root);

    // Normalize to intervals
    std::set<int> intervals;
    for (int note : notes)
    {
        int interval = (note - root) % 12;
        if (interval < 0)
            interval += 12;
        intervals.insert(interval);
    }

    bool hasMinorThird = intervals.count(3) > 0;
    bool hasMajorThird = intervals.count(4) > 0;
    bool hasFifth = intervals.count(7) > 0;
    bool hasMinorSeventh = intervals.count(10) > 0;
    bool hasMajorSeventh = intervals.count(11) > 0;
    bool hasNinth = intervals.count(2) > 0;

    juce::String chordName = rootName;

    if (hasMinorThird)
    {
        chordName += "m";
        if (hasMajorSeventh)
            chordName += "maj7";
        else if (hasMinorSeventh)
            chordName += "7";
    }
    else if (hasMajorThird)
    {
        if (hasMajorSeventh)
            chordName += "maj7";
        else if (hasMinorSeventh)
            chordName += "7";
    }

    if (hasNinth && intervals.size() > 3)
        chordName += "add9";

    return chordName;
}

std::vector<int> ChordGeneratorProcessor::analyzeAndGenerateChord(const std::vector<int> &inputNotes)
{
    std::vector<int> chordNotes;

    if (inputNotes.empty())
    {
        detectedChord = "None";
        generatedChord = "None";
        return chordNotes;
    }

    // Find and quantize root note to key
    int rawRoot = findRoot(inputNotes);
    int root = quantizeToKey(rawRoot);

    // Detect input chord
    detectedChord = detectChordName(inputNotes);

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

    // Filter intervals based on note toggles
    std::vector<int> filteredIntervals;
    for (int interval : targetIntervals)
    {
        if ((interval == 0 && *includeRoot) ||
            ((interval == 3 || interval == 4) && *includeThird) ||
            (interval == 7 && *includeFifth) ||
            ((interval == 10 || interval == 11) && *includeSeventh) ||
            (interval == 14 && *includeNinth))
        {
            filteredIntervals.push_back(interval);
        }
    }

    // Apply voicing
    int voicingType = voicing->getIndex();

    if (voicingType == 0) // Close voicing
    {
        for (int interval : filteredIntervals)
        {
            chordNotes.push_back(root + interval);
        }
    }
    else if (voicingType == 1) // Open voicing (add octave to some notes)
    {
        for (size_t i = 0; i < filteredIntervals.size(); ++i)
        {
            int interval = filteredIntervals[i];
            int octaveShift = (i % 2 == 1) ? 12 : 0; // Alternate octaves
            chordNotes.push_back(root + interval + octaveShift);
        }
    }
    else if (voicingType == 2) // Drop 2
    {
        for (int interval : filteredIntervals)
        {
            chordNotes.push_back(root + interval);
        }

        if (chordNotes.size() >= 2)
        {
            int secondHighest = chordNotes[chordNotes.size() - 2];
            chordNotes[chordNotes.size() - 2] = secondHighest - 12;
        }
    }
    else if (voicingType == 3) // Spread
    {
        for (size_t i = 0; i < filteredIntervals.size(); ++i)
        {
            int interval = filteredIntervals[i];
            int octaveShift = (i / 2) * 12;
            chordNotes.push_back(root + interval + octaveShift);
        }
    }

    // Generate chord name for display
    std::vector<int> tempNotes = chordNotes;
    generatedChord = detectChordName(tempNotes);

    return chordNotes;
}

void ChordGeneratorProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midiMessages)
{
    buffer.clear();

    juce::MidiBuffer processedMidi;
    std::vector<int> newGeneratedNotes;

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

            // Generate new chord
            newGeneratedNotes = analyzeAndGenerateChord(inputNotes);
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

            // If all notes released, clear
            if (currentlyPlayingNotes.empty())
            {
                newGeneratedNotes.clear();
                detectedChord = "None";
                generatedChord = "None";
            }
            else
            {
                // Regenerate chord with remaining notes
                std::vector<int> inputNotes;
                for (const auto &n : currentlyPlayingNotes)
                    inputNotes.push_back(n.noteNumber);

                newGeneratedNotes = analyzeAndGenerateChord(inputNotes);
            }
        }
        else
        {
            // Pass through other MIDI messages
            processedMidi.addEvent(message, samplePos);
        }
    }

    // Now handle note changes - turn off old notes, turn on new ones
    // This prevents glitches by ensuring clean transitions
    int samplePos = 0;

    // Turn off notes that are no longer in the new chord
    for (int oldNote : generatedNotes)
    {
        if (std::find(newGeneratedNotes.begin(), newGeneratedNotes.end(), oldNote) == newGeneratedNotes.end())
        {
            processedMidi.addEvent(juce::MidiMessage::noteOff(1, oldNote), samplePos);
        }
    }

    // Turn on notes that are new
    for (int newNote : newGeneratedNotes)
    {
        if (std::find(generatedNotes.begin(), generatedNotes.end(), newNote) == generatedNotes.end())
        {
            int velocity = currentlyPlayingNotes.empty() ? 100 : currentlyPlayingNotes[0].velocity;
            processedMidi.addEvent(juce::MidiMessage::noteOn(1, newNote, (juce::uint8)velocity), samplePos);
        }
    }

    generatedNotes = newGeneratedNotes;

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

    stream.writeInt(keyRoot->getIndex());
    stream.writeInt(keyQuality->getIndex());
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

    *keyRoot = stream.readInt();
    *keyQuality = stream.readInt();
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