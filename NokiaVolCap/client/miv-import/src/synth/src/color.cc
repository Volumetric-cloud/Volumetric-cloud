#include "synth/color.hh"

namespace synth {

Color::Color(const glm::vec3 &rgbf, float alpha)
{
    using namespace glm;
    const ivec4 rgba8 = ivec4(vec4(rgbf, alpha) * 255.f + vec4(.5f));
    m_rgba            = pack(rgba8.r, rgba8.g, rgba8.b, rgba8.a);
}

float Color::depthValue() const
{
    float depth;
    static_assert(sizeof(depth) == 4, "32-bit float expected");
    std::memcpy(&depth, &m_rgba, sizeof(depth));
    return depth;
}

Color Color::fromDepthValue(float depth) // static
{
    uint32_t clr;
    static_assert(sizeof(depth) == 4, "32-bit float expected");
    std::memcpy(&clr, &depth, sizeof(depth));
    return clr;
}

void Color::setRed(uint8_t value)
{
    m_rgba = pack(value, green8u(), blue8u(), alpha8u());
}

void Color::setGreen(uint8_t value)
{
    m_rgba = pack(red8u(), value, blue8u(), alpha8u());
}

void Color::setBlue(uint8_t value)
{
    m_rgba = pack(red8u(), green8u(), value, alpha8u());
}

Color16::Color16(const glm::vec3 &rgbf, float alpha)
{
    using namespace glm;
    const ivec4 rgba16 = ivec4(vec4(rgbf, alpha) * 65535.f + vec4(.5f));
    m_rgba.u16[0] = uint16_t(rgba16.r);
    m_rgba.u16[1] = uint16_t(rgba16.g);
    m_rgba.u16[2] = uint16_t(rgba16.b);
    m_rgba.u16[3] = uint16_t(rgba16.a);
}

double Color16::depthValue() const
{
    double depth;
    static_assert(sizeof(double) == 8, "64-bit double expected");
    std::memcpy(&depth, &m_rgba, sizeof(depth));
    return depth;
}

void Color16::setRed(uint16_t value)
{
    m_rgba.u16[0] = value;
}

void Color16::setGreen(uint16_t value)
{
    m_rgba.u16[1] = value;
}

void Color16::setBlue(uint16_t value)
{
    m_rgba.u16[2] = value;
}

void Color16::setAlpha(uint16_t value)
{
    m_rgba.u16[3] = value;
}

Color16 Color16::fromDepthValue(double depth) // static
{
    uint64_t clr;
    static_assert(sizeof(depth) == 8, "64-bit double expected");
    std::memcpy(&clr, &depth, sizeof(depth));
    return clr;
}

} // namespace synth
