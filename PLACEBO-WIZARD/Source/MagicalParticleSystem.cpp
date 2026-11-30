#include "MagicalParticleSystem.h"
#include <algorithm>
#include <cmath>

MagicalParticleSystem::MagicalParticleSystem() = default;

MagicalParticleSystem::Particle& MagicalParticleSystem::allocateParticle()
{
    for (size_t i = 0; i < maxParticles; ++i)
    {
        const size_t idx = (nextSlot + i) % maxParticles;
        if (!particles[idx].active)
        {
            nextSlot = (idx + 1) % maxParticles;
            return particles[idx];
        }
    }

    Particle& recycled = particles[nextSlot];
    nextSlot = (nextSlot + 1) % maxParticles;
    return recycled;
}

void MagicalParticleSystem::spawnBurst(juce::Point<float> origin,
                                       int count,
                                       float minSpeed,
                                       float maxSpeed,
                                       Style style)
{
    for (int i = 0; i < count; ++i)
    {
        Particle& p = allocateParticle();
        const float angle = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        const float speed = juce::jmap(rng.nextFloat(), minSpeed, maxSpeed);

        p.active = true;
        p.pos = origin + juce::Point<float>(rng.nextFloat() * 8.0f - 4.0f,
                                            rng.nextFloat() * 8.0f - 4.0f);
        p.vel = { std::cos(angle) * speed, std::sin(angle) * speed - 18.0f };
        p.maxLife = juce::jmap(rng.nextFloat(), 0.45f, 1.25f);
        p.life = p.maxLife;
        p.size = juce::jmap(rng.nextFloat(), 2.2f, 6.0f);
        p.rotation = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        p.spin = juce::jmap(rng.nextFloat(), -4.0f, 4.0f);
        p.style = style;
    }
}

void MagicalParticleSystem::spawnTrailParticle(juce::Point<float> origin,
                                               juce::Point<float> velocityHint,
                                               Style style)
{
    Particle& p = allocateParticle();
    p.active = true;
    p.pos = origin + juce::Point<float>(rng.nextFloat() * 10.0f - 5.0f,
                                        rng.nextFloat() * 10.0f - 5.0f);
    p.vel = velocityHint * 0.2f + juce::Point<float>(rng.nextFloat() * 28.0f - 14.0f,
                                                     rng.nextFloat() * 28.0f - 24.0f);
    p.maxLife = juce::jmap(rng.nextFloat(), 0.35f, 0.85f);
    p.life = p.maxLife;
    p.size = juce::jmap(rng.nextFloat(), 2.0f, 5.2f);
    p.rotation = rng.nextFloat() * juce::MathConstants<float>::twoPi;
    p.spin = juce::jmap(rng.nextFloat(), -3.0f, 3.0f);
    p.style = style;
}

void MagicalParticleSystem::spawnAmbientMote(juce::Rectangle<float> bounds)
{
    if (bounds.isEmpty())
        return;

    Particle& p = allocateParticle();
    p.active = true;
    p.pos = { bounds.getX() + rng.nextFloat() * bounds.getWidth(),
              bounds.getBottom() - rng.nextFloat() * (bounds.getHeight() * 0.35f) };
    p.vel = { rng.nextFloat() * 14.0f - 7.0f, -juce::jmap(rng.nextFloat(), 10.0f, 24.0f) };
    p.maxLife = juce::jmap(rng.nextFloat(), 2.5f, 5.0f);
    p.life = p.maxLife;
    p.size = juce::jmap(rng.nextFloat(), 1.6f, 3.4f);
    p.rotation = 0.0f;
    p.spin = 0.0f;
    p.style = Style::AmbientMote;
}

void MagicalParticleSystem::update(float deltaSeconds, juce::Rectangle<float> bounds)
{
    const float dt = std::clamp(deltaSeconds, 0.001f, 0.05f);

    for (auto& p : particles)
    {
        if (!p.active)
            continue;

        p.life -= dt;
        if (p.life <= 0.0f)
        {
            p.active = false;
            continue;
        }

        if (p.style != Style::AmbientMote)
        {
            p.vel.x *= (1.0f - 1.6f * dt);
            p.vel.y = p.vel.y * (1.0f - 1.2f * dt) - 16.0f * dt;
        }

        p.pos += p.vel * dt;
        p.rotation += p.spin * dt;

        if (!bounds.expanded(40.0f).contains(p.pos))
            p.active = false;
    }
}

juce::Colour MagicalParticleSystem::getColourForStyle(Style style, float alpha)
{
    switch (style)
    {
        case Style::GoldSparkle: return juce::Colour::fromFloatRGBA(1.0f, 0.84f, 0.32f, alpha);
        case Style::ArcaneBlue:  return juce::Colour::fromFloatRGBA(0.38f, 0.78f, 1.0f, alpha);
        case Style::VioletEmber: return juce::Colour::fromFloatRGBA(0.76f, 0.45f, 1.0f, alpha);
        case Style::AmbientMote: return juce::Colour::fromFloatRGBA(0.95f, 0.82f, 0.45f, alpha * 0.55f);
    }
    return juce::Colours::gold.withAlpha(alpha);
}

void MagicalParticleSystem::paint(juce::Graphics& g) const
{
    for (const auto& p : particles)
    {
        if (!p.active)
            continue;

        const float normalizedLife = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        const float fade = (p.style == Style::AmbientMote)
                               ? std::sin(normalizedLife * juce::MathConstants<float>::pi)
                               : std::sqrt(normalizedLife);

        const float radius = p.size * (0.5f + 0.5f * normalizedLife);

        // Soft outer halo
        g.setColour(getColourForStyle(p.style, fade * 0.25f));
        g.fillEllipse(p.pos.x - radius * 2.1f, p.pos.y - radius * 2.1f, radius * 4.2f, radius * 4.2f);

        // Bright core
        g.setColour(getColourForStyle(p.style, fade * 0.92f));
        g.fillEllipse(p.pos.x - radius * 0.75f, p.pos.y - radius * 0.75f, radius * 1.5f, radius * 1.5f);

        // Four-point star glint on larger sparkles
        if (p.style != Style::AmbientMote && p.size > 3.2f)
        {
            g.setColour(juce::Colours::white.withAlpha(fade * 0.75f));
            const float arm = radius * 1.9f;
            const float c = std::cos(p.rotation);
            const float s = std::sin(p.rotation);
            g.drawLine(p.pos.x - c * arm, p.pos.y - s * arm,
                       p.pos.x + c * arm, p.pos.y + s * arm, 1.0f);
            g.drawLine(p.pos.x + s * arm, p.pos.y - c * arm,
                       p.pos.x - s * arm, p.pos.y + c * arm, 1.0f);
        }
    }
}
