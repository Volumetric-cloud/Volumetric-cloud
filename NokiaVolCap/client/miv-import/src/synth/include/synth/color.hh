#pragma once
#include "defs.hh"
#include <glm/vec3.hpp>

namespace synth {

struct Color
{
    uint32_t m_rgba;

    Color()
        : m_rgba(0xff000000)
    {}

    Color(uint32_t rgbaValue)
        : m_rgba(rgbaValue)
    {}

    Color(int red, int green, int blue, int alpha = 255)
        : m_rgba(pack(red, green, blue, alpha))
    {}

    Color(const glm::ivec3 &rgb8, int alpha = 255)
        : m_rgba(pack(rgb8.r, rgb8.g, rgb8.b, alpha))
    {}

    Color(const glm::vec3 &rgbf, float alpha = 1.f);

    int        red() const { return m_rgba & 0xff; }
    int        green() const { return (m_rgba >> 8) & 0xff; }
    int        blue() const { return (m_rgba >> 16) & 0xff; }
    int        alpha() const { return (m_rgba >> 24) & 0xff; }
    glm::vec3  to_vec3() const { return {redF(), greenF(), blueF()}; }
    glm::ivec3 to_ivec3() const { return {red(), green(), blue()}; }
    float      depthValue() const;

    uint8_t red8u() const { return uint8_t(red()); }
    uint8_t green8u() const { return uint8_t(green()); }
    uint8_t blue8u() const { return uint8_t(blue()); }
    uint8_t alpha8u() const { return uint8_t(alpha()); }

    float redF() const { return float(red()) / 255.f; }
    float greenF() const { return float(green()) / 255.f; }
    float blueF() const { return float(blue()) / 255.f; }
    float alphaF() const { return float(alpha()) / 255.f; }

    uint32_t rgba() const { return m_rgba; }

    inline bool operator==(const Color &c) const { return c.m_rgba == m_rgba; }
    inline bool operator!=(const Color &c) const { return c.m_rgba != m_rgba; }

    void setRed(uint8_t value);
    void setGreen(uint8_t value);
    void setBlue(uint8_t value);

    static inline uint32_t pack(int red, int green, int blue, int alpha)
    {
        return (uint32_t(red) & 0xff) | ((uint32_t(green) & 0xff) << 8) |
               ((uint32_t(blue) & 0xff) << 16) | ((uint32_t(alpha) & 0xff) << 24);
    }

    static Color fromDepthValue(float depth);
};

struct Color16
{
    union
    {
        uint16_t u16[4];
        uint64_t u64;
    } m_rgba;

    Color16() {}

    Color16(const Color16 &c)
        : m_rgba(c.m_rgba)
    {}

    Color16(uint64_t rgba16) { m_rgba.u64 = rgba16; }

    Color16(int red, int green, int blue, int alpha = 0xffff)
        : m_rgba({uint16_t(red), uint16_t(green), uint16_t(blue), uint16_t(alpha)})
    {}

    Color16(const glm::ivec3 &rgb16, int alpha = 0xffff)
        : m_rgba({uint16_t(rgb16.r), uint16_t(rgb16.g), uint16_t(rgb16.b), uint16_t(alpha)})
    {}

    Color16(const glm::vec3 &rgbf, float alpha = 1.f);

    explicit Color16(const Color &color8)
        : m_rgba({uint16_t(color8.red() << 8),
                  uint16_t(color8.green() << 8),
                  uint16_t(color8.blue() << 8),
                  uint16_t(color8.alpha() << 8)})
    {}

    inline int red() const { return m_rgba.u16[0]; }
    inline int green() const { return m_rgba.u16[1]; }
    inline int blue() const { return m_rgba.u16[2]; }
    inline int alpha() const { return m_rgba.u16[3]; }
    glm::ivec3 to_ivec3() const { return {red(), green(), blue()}; }
    glm::vec3  to_vec3() const { return {redF(), greenF(), blueF()}; }
    glm::vec4  to_vec4() const { return {redF(), greenF(), blueF(), alphaF()}; }
    double     depthValue() const;

    uint16_t red16u() const { return m_rgba.u16[0]; }
    uint16_t green16u() const { return m_rgba.u16[1]; }
    uint16_t blue16u() const { return m_rgba.u16[2]; }
    uint16_t alpha16u() const { return m_rgba.u16[3]; }

    float redF() const { return float(red()) / 65535.f; }
    float greenF() const { return float(green()) / 65535.f; }
    float blueF() const { return float(blue()) / 65535.f; }
    float alphaF() const { return float(alpha()) / 65535.f; }

    uint64_t rgba16() const { return m_rgba.u64; }

    inline bool isOccupied() const { return m_rgba.u16[0] < 0x8000; }
    inline float occupancy() const { return isOccupied() ? 1.f : 0.f; }

    inline bool operator==(const Color16 &c) const { return c.m_rgba.u64 == m_rgba.u64; }
    inline bool operator!=(const Color16 &c) const { return c.m_rgba.u64 != m_rgba.u64; }

    inline Color16 mix(const Color16 &other, float t) const
    {
        if (t <= 0.f) return *this;
        if (t >= 1.f) return other;

        const int w1 = int(t * 256);
        const int w2 = 256 - w1;

        return {(other.red() * w1 + red() * w2) >> 8,
                (other.green() * w1 + green() * w2) >> 8,
                (other.blue() * w1 + blue() * w2) >> 8,
                (other.alpha() * w1 + alpha() * w2) >> 8};
    }

    void setRed(uint16_t value);
    void setGreen(uint16_t value);
    void setBlue(uint16_t value);
    void setAlpha(uint16_t value);

    static Color16 fromDepthValue(double depth);
};

struct Red16
{
    uint16_t m_red;

    Red16() = default;
    Red16(const Red16 &) = default;

    Red16(uint16_t r16)
        : m_red(r16)
    {}

    Red16(float redf) 
        : m_red(uint16_t(clamp(redf, 0.0f, 1.0f) * 65535.f + .5f))
    {}

    inline int      red() const { return m_red; }
    inline float    redF() const { return float(red()) / 65535.f; }
    inline uint16_t red16u() const { return m_red; }

    inline bool  isOccupied() const { return m_red < 0x8000; }
    inline float occupancy() const { return isOccupied() ? 1.f : 0.f; }

    inline bool operator==(const Red16 &c) const { return c.m_red == m_red; }
    inline bool operator!=(const Red16 &c) const { return c.m_red != m_red; }

    void setRed(uint16_t value) { m_red = value; }
};

} // namespace synth
