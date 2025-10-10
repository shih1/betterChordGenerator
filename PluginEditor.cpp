#include "PluginProcessor.h"
#include "PluginEditor.h"

ChordGeneratorEditor::ChordGeneratorEditor(ChordGeneratorProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
  setSize(500, 400);

  // Chord Type Selector
  chordTypeLabel.setText("Chord Type", juce::dontSendNotification);
  chordTypeLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(chordTypeLabel);

  chordTypeBox.addItem("Analyze Input", 1);
  chordTypeBox.addItem("Major", 2);
  chordTypeBox.addItem("Minor", 3);
  chordTypeBox.addItem("Dominant 7", 4);
  chordTypeBox.addItem("Major 7", 5);
  chordTypeBox.addItem("Minor 7", 6);
  chordTypeBox.setSelectedId(audioProcessor.chordType->getIndex() + 1);
  chordTypeBox.onChange = [this]
  {
    *audioProcessor.chordType = chordTypeBox.getSelectedId() - 1;
  };
  addAndMakeVisible(chordTypeBox);

  // Note toggles
  rootToggle.setButtonText("Root");
  rootToggle.setToggleState(*audioProcessor.includeRoot, juce::dontSendNotification);
  rootToggle.onClick = [this]
  {
    *audioProcessor.includeRoot = rootToggle.getToggleState();
  };
  addAndMakeVisible(rootToggle);

  thirdToggle.setButtonText("3rd");
  thirdToggle.setToggleState(*audioProcessor.includeThird, juce::dontSendNotification);
  thirdToggle.onClick = [this]
  {
    *audioProcessor.includeThird = thirdToggle.getToggleState();
  };
  addAndMakeVisible(thirdToggle);

  fifthToggle.setButtonText("5th");
  fifthToggle.setToggleState(*audioProcessor.includeFifth, juce::dontSendNotification);
  fifthToggle.onClick = [this]
  {
    *audioProcessor.includeFifth = fifthToggle.getToggleState();
  };
  addAndMakeVisible(fifthToggle);

  seventhToggle.setButtonText("7th");
  seventhToggle.setToggleState(*audioProcessor.includeSeventh, juce::dontSendNotification);
  seventhToggle.onClick = [this]
  {
    *audioProcessor.includeSeventh = seventhToggle.getToggleState();
  };
  addAndMakeVisible(seventhToggle);

  ninthToggle.setButtonText("9th");
  ninthToggle.setToggleState(*audioProcessor.includeNinth, juce::dontSendNotification);
  ninthToggle.onClick = [this]
  {
    *audioProcessor.includeNinth = ninthToggle.getToggleState();
  };
  addAndMakeVisible(ninthToggle);

  // Voicing Selector
  voicingLabel.setText("Voicing", juce::dontSendNotification);
  voicingLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(voicingLabel);

  voicingBox.addItem("Close", 1);
  voicingBox.addItem("Open", 2);
  voicingBox.addItem("Drop 2", 3);
  voicingBox.addItem("Spread", 4);
  voicingBox.setSelectedId(audioProcessor.voicing->getIndex() + 1);
  voicingBox.onChange = [this]
  {
    *audioProcessor.voicing = voicingBox.getSelectedId() - 1;
  };
  addAndMakeVisible(voicingBox);
}

ChordGeneratorEditor::~ChordGeneratorEditor()
{
}

void ChordGeneratorEditor::paint(juce::Graphics &g)
{
  g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));

  g.setColour(juce::Colours::white);
  g.setFont(24.0f);
  g.drawFittedText("Chord Generator", getLocalBounds().removeFromTop(50),
                   juce::Justification::centred, 1);
}

void ChordGeneratorEditor::resized()
{
  auto area = getLocalBounds().reduced(20);
  area.removeFromTop(50); // Title space

  area.removeFromTop(20); // Spacing

  // Chord Type
  auto chordTypeArea = area.removeFromTop(30);
  chordTypeLabel.setBounds(chordTypeArea.removeFromLeft(100));
  chordTypeBox.setBounds(chordTypeArea.removeFromLeft(200));

  area.removeFromTop(30); // Spacing

  // Note toggles section
  auto toggleArea = area.removeFromTop(120);
  auto labelArea = toggleArea.removeFromTop(25);

  juce::Font labelFont(16.0f, juce::Font::bold);

  auto toggleWidth = 80;
  auto toggleHeight = 25;
  auto spacing = 10;

  auto toggleRow = toggleArea.removeFromTop(toggleHeight);
  rootToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));
  toggleRow.removeFromLeft(spacing);
  thirdToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));
  toggleRow.removeFromLeft(spacing);
  fifthToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));

  toggleArea.removeFromTop(10);
  toggleRow = toggleArea.removeFromTop(toggleHeight);
  seventhToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));
  toggleRow.removeFromLeft(spacing);
  ninthToggle.setBounds(toggleRow.removeFromLeft(toggleWidth));

  area.removeFromTop(30); // Spacing

  // Voicing
  auto voicingArea = area.removeFromTop(30);
  voicingLabel.setBounds(voicingArea.removeFromLeft(100));
  voicingBox.setBounds(voicingArea.removeFromLeft(200));
}