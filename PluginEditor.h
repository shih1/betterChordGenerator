#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ChordGeneratorEditor : public juce::AudioProcessorEditor
{
public:
  ChordGeneratorEditor(ChordGeneratorProcessor &);
  ~ChordGeneratorEditor() override;

  void paint(juce::Graphics &) override;
  void resized() override;

private:
  ChordGeneratorProcessor &audioProcessor;

  juce::ComboBox chordTypeBox;
  juce::Label chordTypeLabel;

  juce::ToggleButton rootToggle;
  juce::ToggleButton thirdToggle;
  juce::ToggleButton fifthToggle;
  juce::ToggleButton seventhToggle;
  juce::ToggleButton ninthToggle;

  juce::ComboBox voicingBox;
  juce::Label voicingLabel;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordGeneratorEditor)
};