#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
// loads each VST3 the way the DAW does: find, create, stereo buses, prepare, play, open the editor, save and restore the state
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::AudioPluginFormatManager formats; formats.addFormat (new juce::VST3PluginFormat());
    juce::VST3PluginFormat vst3;
    for (int i = 1; i < argc; ++i)
    {
        juce::OwnedArray<juce::PluginDescription> found; vst3.findAllTypesForFile (found, juce::String::fromUTF8 (argv[i]));
        if (found.isEmpty()) { std::cout << argv[i] << ": NOT FOUND AS A PLUGIN\n"; continue; }
        juce::String err; auto p = formats.createPluginInstance (*found[0], 44100, 1024, err);
        if (p == nullptr) { std::cout << argv[i] << ": NOT CREATED " << err << "\n"; continue; }
        juce::AudioProcessor::BusesLayout st; st.inputBuses.add (juce::AudioChannelSet::stereo()); st.outputBuses.add (juce::AudioChannelSet::stereo());
        const bool stereo = p->setBusesLayout (st); p->prepareToPlay (44100, 1024);
        juce::AudioBuffer<float> b (juce::jmax (2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 1024); juce::MidiBuffer m; float peak = 0; juce::Random r (1);
        for (int k = 0; k < 40; ++k) { for (int c = 0; c < b.getNumChannels(); ++c) for (int s = 0; s < 1024; ++s) b.setSample (c, s, r.nextFloat() * 0.4f - 0.2f); p->processBlock (b, m); peak = juce::jmax (peak, b.getMagnitude (0, 1024)); }
        juce::MemoryBlock mb; p->getStateInformation (mb); p->setStateInformation (mb.getData(), (int) mb.getSize());
        juce::String ed = "none"; { std::unique_ptr<juce::AudioProcessorEditor> e (p->createEditorIfNeeded()); if (e != nullptr) { juce::DocumentWindow w ("t", juce::Colours::black, 0, false); w.setUsingNativeTitleBar (true); w.setContentNonOwned (e.get(), true); w.addToDesktop(); w.setVisible (true); w.setTopLeftPosition (20, 40); w.toFront (true); juce::MessageManager::getInstance()->runDispatchLoopUntil (1200); std::cout << "window \"" << p->getName() << "\" showing " << w.isShowing() << "\n" << std::flush; std::system (("powershell -NoProfile -File shot.ps1 \"" + p->getName() + "\"").toRawUTF8()); juce::MessageManager::getInstance()->runDispatchLoopUntil (100); ed = juce::String (e->getWidth()) + "x" + juce::String (e->getHeight()); } }
        std::cout << found[0]->name << " | " << found[0]->manufacturerName << " | id " << juce::String::toHexString (found[0]->uniqueId) << " | stereo " << stereo << " peak " << peak << " state " << mb.getSize() << " editor " << ed << std::endl;
    }
}
