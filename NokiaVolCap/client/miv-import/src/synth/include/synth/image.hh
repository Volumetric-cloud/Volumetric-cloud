#pragma once
#include "defs.hh"
#include "color.hh"
#include <vector>

namespace synth {

/**
 * RGBA image with 8-bit channels.
 */
struct Image
{
    using value_type = Color;

    Size               m_size;
    std::vector<Color> pixels;

    Image();
    Image(Size size);

    Size size() const { return m_size; }
    int  width() const { return m_size.width(); }
    int  height() const { return m_size.height(); }
    bool isNull() const;

	size_t         dataSize() const { return m_size.area() * sizeof(value_type); }
    uint8_t *      bits();
    const uint8_t *bits() const;
    const uint8_t *constBits() const;
    Color *        row(int y);
    const Color *  row(int y) const;
    Color          pixel(int x, int y) const;
    inline Color   pixel(glm::ivec2 pos) const { return pixel(pos.x, pos.y); }
    Color          pixelClamp(const glm::ivec2 &pos) const;

    void        blit(const Image &img, glm::ivec2 pos);
    void        blit(const Image &img, int x, int y);
    void        fill(Color color = 0);
    void        setPixel(int x, int y, Color color);
    inline void setPixel(glm::ivec2 pos, Color color) { setPixel(pos.x, pos.y, color); }
};

/**
 * RGBA image with 16-bit channels.
 */
template <typename PixelType>
class Image16T
{
    Size m_size;

public:
    std::vector<PixelType> pixels;

    using value_type = PixelType;

public:
    Image16T() = default;

    Image16T(const Size &size)
        : m_size(size)
    {
        pixels.resize(size.area());
    }

    Image16T(Image16T &&)      = default;
    Image16T(const Image16T &) = default;
    Image16T &operator=(Image16T &&) = default;
    Image16T &operator=(const Image16T &) = default;

    void setSize(Size size)
    {
        m_size = size;
        pixels.resize(size.area());
    }

    Size size() const { return m_size; }
    int  width() const { return m_size.width(); }
    int  height() const { return m_size.height(); }
    bool isNull() const { return m_size == Size(0, 0); }

    uint16_t *            bits() { return isNull() ? nullptr : reinterpret_cast<uint16_t *>(pixels.data()); }
    const uint16_t *      bits() const { return isNull() ? nullptr : reinterpret_cast<const uint16_t *>(pixels.data()); }
    const uint16_t *      constBits() const { return isNull() ? nullptr : reinterpret_cast<const uint16_t *>(pixels.data()); }
    PixelType *           row(int y) { return &pixels[0] + y * m_size.width(); }
    inline const PixelType *row(int y) const { return &pixels[0] + y * m_size.width(); }
    inline PixelType      pixel(int x, int y) const { return row(y)[x]; }
    inline PixelType      pixel(const glm::ivec2 pos) const { return pixel(pos.x, pos.y); }

    void fill(PixelType color)
    {
        for (auto &pix : pixels)
            pix = color;
    }

    PixelType pixelClamp(const glm::ivec2 &pos) const
    {
        return pixel(glm::clamp(pos, glm::ivec2(0, 0), m_size - glm::ivec2(1, 1)));
    }

    inline PixelType pixelClamp(int x, int y) const { return pixelClamp({x, y}); }

    void setPixel(int x, int y, PixelType color)
    {
        if (x >= 0 && y >= 0 && x < m_size.width() && y < m_size.height())
        {
            row(y)[x] = color;
        }
    }

    inline void setPixel(glm::ivec2 pos, Color16 color) { setPixel(pos.x, pos.y, color); }
};

struct Image16 : public Image16T<Color16>
{
    Image16() = default;
    Image16(Size size);
    Image16(Size size, PixelFormat format, const void *data, size_t len);
    Image16(const std::string &path); // .yuv or .depth

    void convertYCbCrToRgb();       // BT.709
    void convertRgbToYCbCr();       // BT.709
    void convertToGammaCorrected(); // BT.709
    void convertToLinear();         // BT.709

    Image shiftedTo8bit() const;

    void write(std::ostream &os, PixelFormat format) const;
    void copyFromData(Size size, PixelFormat format, const void *data, size_t len);

    static size_t  byteCount(const Size &size, PixelFormat format);
    static Image16 fromStreamFile(const std::string &path,
                                  const glm::ivec2 & size,
                                  PixelFormat        pixelFormat,
                                  size_t             frameNumber = 1);
    static Image16 fromImage(const Image &);

    static Image16 normalizeDepth(const Image &depthImage, float minDepth);
};

struct ImageR16 : public Image16T<Red16>
{
    ImageR16() = default;

    ImageR16(Size size)
        : Image16T<Red16>(size)
    {}

    static ImageR16 fromImage16(const Image16 &source);
};

class ImageYCbCr
{
    Size                 m_size;
    PixelFormat          m_format = PixelFormat::YUV420P;
    std::vector<uint8_t> m_planes;

public:
    ImageYCbCr() = default;
    ImageYCbCr(const ImageYCbCr &) = default;
    ImageYCbCr(ImageYCbCr &&moved) noexcept
        : m_size(moved.m_size)
        , m_format(moved.m_format)
        , m_planes(std::move(moved.m_planes))
    {}
    ImageYCbCr(Size pixelSize, PixelFormat format);

    ImageYCbCr &operator=(const ImageYCbCr &) = default;
    ImageYCbCr &operator=(ImageYCbCr &&moved) noexcept
    {
        m_size = moved.m_size;
        m_format = moved.m_format;
        std::swap(m_planes, moved.m_planes);
        return *this;
    }

    void setSize(Size size, PixelFormat format);
    void setData(const void *data, size_t len);

    PixelFormat format() const { return m_format; }
    Size        pixelSize() const { return m_size; }
    uint32_t    width() const { return uint32_t(m_size.x); }
    uint32_t    height() const { return uint32_t(m_size.y); }
    size_t      dataSize() const { return m_planes.size(); }
    const void *bits() const { return m_planes.data(); }

    void readStreamFile(const std::string &path, size_t frameNumber = 1);
    void shift_u16(int bits);
};

} // namespace synth
