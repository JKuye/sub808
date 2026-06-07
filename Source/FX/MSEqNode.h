#pragma once
#include "FXNode.h"

class MSEqNode : public FXNode
{
public:
    MSEqNode() : FXNode("mseq") {}
    void prepare(double sr, int blockSize) override;
    void processWet(juce::AudioBuffer<float>& buffer,
                    juce::AudioProcessorValueTreeState& apvts) override;
private:
    struct Biquad {
        double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
        float process(float x) noexcept {
            double y = b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y;
            return (float)y;
        }
        void reset(){z1=z2=0;}
        void setShelf(bool isHigh, double freq, double gainDB, double sr);
    };
    Biquad loShelf, hiShelf, subLpf[2];
    double cachedLoGain = -99, cachedHiGain = -99;
};
