#include "TS808.h"

template <class FloatType>
TS808<FloatType>::TS808()
{
}

template <class FloatType>
TS808<FloatType>::~TS808()
{
}

template <class FloatType>
void TS808<FloatType>::prepare(const juce::dsp::ProcessSpec& spec) noexcept
{
    channels = spec.numChannels;
    sampleRate = spec.sampleRate;
    Ts = 1.0 / sampleRate;
    R1 = Ts / (2.0 * C1);
    R2 = Ts / (2.0 * C2);
    R3 = Ts / (2.0 * C3);
    R4 = Ts / (2.0 * C4);
    CR1 = Ts / (2.0 * CC1);
    CR2 = Ts / (2.0 * CC2);
}


template<typename FloatType>
template<typename SampleType>
SampleType JUCE_VECTOR_CALLTYPE TS808<FloatType>::processSample(SampleType s) noexcept
{
    return s;
}

template <class FloatType>
void TS808<FloatType>::setLevel(float newLevel)
{
    float lvl = 0.0f;

    if (newLevel < 0.0001f)
    {
        lvl = 0.0001f;
    }
    else
    {
        lvl = newLevel;
    }

    level = lvl;
}

template <class FloatType>
void TS808<FloatType>::setTone(float newTone)
{
    float tn = 0.0f;

    if (newTone < 0.0001f)
    {
        tn = 0.0001f;
    }
    else
    {
        tn = newTone;
    }

    tone = tn;
}

template <class FloatType>
void TS808<FloatType>::setDrive(float newDrive)
{
    float drv = 0.0f;

    if (newDrive > 1.0f)
    {
        drv = 1.0f;
    }
    else if (newDrive < 0.0f)
    {
        drv = 0.0f;
    }
    else
    {
        drv = newDrive;
    }

    drive = drv;
}

template <class FloatType>
void TS808<FloatType>::setChannels(int newChannels)
{
    int chans = 1;

    if (newChannels > 0)
    {
        chans = newChannels;
    }

    channels = newChannels;
}

template <class FloatType>
FloatType TS808<FloatType>::processToneSection(FloatType inputSample)
{
    FloatType outputSample = (FloatType)0.0;
    
    FloatType R10 = (FloatType)100e3 * (1.0 - level);
    FloatType R11 = (FloatType)100e3 * level;

    FloatType P1 = (FloatType)20000.0 * tone;
    FloatType P2 = (FloatType)20000.0 * (1.0 - tone);

    // Grouped resistances
    FloatType G2 = 1.0 + R2 / P1 + R5 / P1;
    FloatType G3 = 1.0 + R3 / P2 + R8 / P2;
    FloatType Gx = 1.0 + R7 / (G3 * P2);
    FloatType Gz = (1.0 / R1 + 1.0 / R6 + 1.0 / (G2 * P1));
    FloatType Go = (1.0 + R10 / R11 + R9 / R11 + R4 / R11);
    FloatType Gr = 1.0 + P1 / R2 + R5 / R2;
    FloatType Gs = 1.0 + P2 / R3 + R8 / R3;


    FloatType b0 = Gx / (Go * R6 * Gz);
    FloatType b1 = Gx / (Go * Gz);
    FloatType b2 = Gx * R2 / (G2 * Gz * Go * P1);
    FloatType b3 = -R3 * R7 / (Go * G3 * P2);
    FloatType b4 = -R4 / Go;

    outputSample = b0 * inputSample + b1 * tx1 + b2 * tx2 + b3 * tx3 + b4 * tx4;
    FloatType vx = inputSample / (R6 * Gz) + tx1 / Gz + tx2 * R2 / (G2 * Gz * P1);

    tx1 = (2.0 / R1) * (vx)-tx1;
    tx2 = (2.0 / R2) * (vx / Gr + tx2 * (P1 + R5) / Gr) - tx2;
    tx3 = (2.0 / R3) * (vx / Gs + tx3 * (P2 + R8) / Gs) - tx3;
    tx4 = (2.0 * outputSample) / R11 + tx4;

    return outputSample;
}


template <class FloatType>
FloatType TS808<FloatType>::processClippingSection(FloatType inputSample)
{
    FloatType outputSample = (FloatType)0.0;

    FloatType P1 = drive * (FloatType)500000.0;
    FloatType CR3 = (FloatType)51000.0 + P1;
    FloatType CR4 = (FloatType)4700.0;
    FloatType G1 = (1.0 + CR4 / CR1);
    FloatType G4 = (1.0 + CR1 / CR4);

    FloatType p = -inputSample / (G4 * CR4) + CR1 / (G4 * CR4) * cx1 - cx2;

    int iter = 1;
    FloatType num = p + Vd / CR2 + Vd / CR3 + 2.0 * Is * sinh(Vd / (eta * Vt));

    while (iter < 50 && abs(num) > thr)
    {
        FloatType den = 2.0 * Is / (eta * Vt) * cosh(Vd / (eta * Vt)) + 1.0 / CR2 + 1.0 / CR3;
        Vd = Vd - num / den;
        iter++;
        num = p + Vd / CR2 + Vd / CR3 + 2.0 * Is * sinh(Vd / (eta * Vt));
    }

    outputSample = (FloatType)Vd + inputSample;

    cx1 = (2.0 / CR1) * (inputSample / G1 + cx1 * CR4 / G1) - cx1;
    cx2 = (2.0 / CR2) * (Vd)-cx2;

    return outputSample;
}

template class TS808<float>;
template class TS808<double>;