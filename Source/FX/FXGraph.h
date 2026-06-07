#pragma once
#include <JuceHeader.h>
#include "FXNode.h"
#include <vector>
#include <memory>

class FXGraph
{
public:
    FXGraph();
    ~FXGraph() = default;

    void prepareAll(double sampleRate, int blockSize);
    void process(juce::AudioBuffer<float>& buffer,
                 juce::MidiBuffer& midi,
                 juce::AudioProcessorValueTreeState& apvts);

    // Reorder node at fromIndex to toIndex, preserving DSP state
    void reorder(int fromIndex, int toIndex);

    int getNumNodes() const { return (int)nodes.size(); }
    FXNode* getNode(int index) { return nodes[index].get(); }
    FXNode* getNodeByID(const juce::String& id);

    // Serialise/restore order from APVTS fxOrder string
    void applyOrderString(const juce::String& orderStr);
    juce::String getOrderString() const;

private:
    std::vector<std::unique_ptr<FXNode>> nodes;
    void buildDefaultChain();
};
