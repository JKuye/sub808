#include "FXGraph.h"
#include "MSEqNode.h"
#include "ChorusNode.h"
#include "HaasNode.h"
#include "TransientNode.h"
#include "CompNode.h"
#include "BitcrusherNode.h"
#include "RingModNode.h"
#include "TremoloNode.h"
#include "LimiterNode.h"

FXGraph::FXGraph()
{
    buildDefaultChain();
}

void FXGraph::buildDefaultChain()
{
    nodes.clear();
    nodes.push_back(std::make_unique<MSEqNode>());
    nodes.push_back(std::make_unique<ChorusNode>());
    nodes.push_back(std::make_unique<HaasNode>());
    nodes.push_back(std::make_unique<TransientNode>());
    nodes.push_back(std::make_unique<CompNode>());
    nodes.push_back(std::make_unique<BitcrusherNode>());
    nodes.push_back(std::make_unique<RingModNode>());
    nodes.push_back(std::make_unique<TremoloNode>());
    nodes.push_back(std::make_unique<LimiterNode>());
}

void FXGraph::prepareAll(double sampleRate, int blockSize)
{
    for (auto& n : nodes)
        n->prepare(sampleRate, blockSize);
}

void FXGraph::process(juce::AudioBuffer<float>& buffer,
                       juce::MidiBuffer& /*midi*/,
                       juce::AudioProcessorValueTreeState& apvts)
{
    for (auto& n : nodes)
        n->process(buffer, apvts);
}

void FXGraph::reorder(int fromIndex, int toIndex)
{
    if (fromIndex < 0 || fromIndex >= (int)nodes.size()) return;
    if (toIndex   < 0 || toIndex   >= (int)nodes.size()) return;
    if (fromIndex == toIndex) return;

    auto it = nodes.begin() + fromIndex;
    auto ptr = std::move(*it);
    nodes.erase(it);
    nodes.insert(nodes.begin() + toIndex, std::move(ptr));
}

FXNode* FXGraph::getNodeByID(const juce::String& id)
{
    for (auto& n : nodes)
        if (n->getID() == id) return n.get();
    return nullptr;
}

void FXGraph::applyOrderString(const juce::String& orderStr)
{
    juce::StringArray ids;
    ids.addTokens(orderStr, ",", "");

    std::vector<std::unique_ptr<FXNode>> reordered;
    std::vector<bool> used(nodes.size(), false);

    for (auto& id : ids)
    {
        id = id.trim();
        for (int i = 0; i < (int)nodes.size(); ++i)
        {
            if (!used[i] && nodes[i]->getID() == id)
            {
                reordered.push_back(std::move(nodes[i]));
                used[i] = true;
                break;
            }
        }
    }

    // Append any unlisted nodes at the end
    for (int i = 0; i < (int)nodes.size(); ++i)
        if (!used[i] && nodes[i])
            reordered.push_back(std::move(nodes[i]));

    nodes = std::move(reordered);
}

juce::String FXGraph::getOrderString() const
{
    juce::StringArray ids;
    for (auto& n : nodes)
        ids.add(n->getID());
    return ids.joinIntoString(",");
}
