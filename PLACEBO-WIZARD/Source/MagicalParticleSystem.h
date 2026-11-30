#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

/**
 * Lightweight, allocation-free 2D particle system for golden sparkles,
 * ambient studio motes, and spell-cast bursts.
 */
class MagicalParticleSystem
{
public:
    enum class Style
    {
        GoldSparkle,
        ArcaneBlue,
        VioletEmber,
        AmbientMote
    };

    MagicalParticleSystem();

    void update(float deltaSeconds, juce::Rectangle<float> bounds);
    void paint(juce::Graphics& g) const;

    void spawnBurst(juce::Point<float> origin,
                    int count,
                    float minSpeed,
                    float maxSpeed,
                    Style style = Style::GoldSparkle);

    void spawnTrailParticle(juce::Point<float> origin,
                            juce::Point<float> velocityHint,
                            Style style = Style::GoldSparkle);

    void spawnAmbientMote(juce::Rectangle<float> bounds);

private:
    struct Particle
    {
        bool active = false;
        juce::Point<float> pos;
        juce::Point<float> vel;
        float life = 0.0f;
        float maxLife = 1.0f;
        float size = 3.0f;
        float rotation = 0.0f;
        float spin = 0.0f;
        Style style = Style::GoldSparkle;
    };

    static constexpr size_t maxParticles = 260;
    std::array<Particle, maxParticles> particles {};
    size_t nextSlot = 0;
    juce::Random rng;

    Particle& allocateParticle();
    static juce::Colour getColourForStyle(Style style, float alpha);
};
