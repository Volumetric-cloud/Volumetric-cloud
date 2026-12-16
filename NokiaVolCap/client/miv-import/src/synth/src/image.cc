#include "synth/image.hh"
#include <fstream>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include <glm/common.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace synth {

Image::Image()
    : m_size{0, 0}
{}

Image::Image(Size size)
    : m_size(size)
{
    pixels.resize(size.width() * size.height());
}

bool Image::isNull() const
{
    return m_size == Size(0, 0);
}

uint8_t *Image::bits()
{
    if (isNull()) return nullptr;
    return reinterpret_cast<uint8_t *>(&pixels[0]);
}

const uint8_t *Image::bits() const
{
    if (isNull()) return nullptr;
    return reinterpret_cast<const uint8_t *>(&pixels[0]);
}

const uint8_t *Image::constBits() const
{
    if (isNull()) return nullptr;
    return reinterpret_cast<const uint8_t *>(&pixels[0]);
}

Color *Image::row(int y)
{
    return &pixels[0] + y * m_size.width();
}

const Color *Image::row(int y) const
{
    return &pixels[0] + y * m_size.width();
}

Color Image::pixel(int x, int y) const
{
    return row(y)[x];
}

void Image::blit(const Image &img, glm::ivec2 pos)
{
    blit(img, pos.x, pos.y);
}

void Image::blit(const Image &img, int x, int y)
{
    // NOTE: The `img` is not clipped.

    assert(x + img.width() <= m_size.width());
    assert(y + img.height() <= m_size.height());
    assert(x >= 0);
    assert(y >= 0);

    for (int sy = 0; sy < img.height(); ++sy)
    {
        std::memcpy(row(y + sy) + x, img.row(sy), sizeof(Color) * img.width());
    }
}

void Image::fill(Color color)
{
    for (auto &pix : pixels)
        pix = color;
}

void Image::setPixel(int x, int y, Color color)
{
    if (x >= 0 && y >= 0 && x < m_size.width() && y < m_size.height())
    {
        row(y)[x] = color;
    }
}

Color Image::pixelClamp(const glm::ivec2 &pos) const
{
    return pixel(glm::clamp(pos, glm::ivec2(0, 0), m_size - glm::ivec2(1, 1)));
}

//-------------------------------------------------------------------------------------------------

Image16::Image16(Size size)
    : Image16T<Color16>(size)
{}

Image16::Image16(Size size, PixelFormat format, const void *data, size_t len)
{
    copyFromData(size, format, data, len);
}

Image16::Image16(const std::string &path)
{
    using namespace glm;
    using namespace std;

    static const regex pattern{".*_([0-9]+)x([0-9]+)_.*\\.(yuv|depth)", regex::icase};

    smatch m;
    if (regex_match(path, m, pattern))
    {
        const std::string ext = m[3];
        setSize({stoi(m[1]), stoi(m[2])});

        if (ifstream f{path, ios::binary})
        {
            f.seekg(0, ios::end);
            const auto len = f.tellg();
            f.seekg(0, ios::beg);

            vector<uint16_t> udata(unsigned(len / 2));
            f.read(reinterpret_cast<char *>(&udata[0]), len);

            copyFromData(size(),
                         ext == "yuv" ? PixelFormat::YUV444P_16LE : PixelFormat::GRAY_16LE,
                         &udata[0],
                         len);
        }
        else
        {
            setSize({0, 0});
        }
    }
}

void Image16::copyFromData(Size size, PixelFormat format, const void *data, size_t len)
{
    using namespace std;

    setSize(size);

    const uint16_t *u16data    = reinterpret_cast<const uint16_t *>(data);
    const uint8_t * u8data     = reinterpret_cast<const uint8_t *>(data);
    const int       pixelCount = size.area();

    if (len != byteCount(size, format))
    {
        throw runtime_error("unexpected length for Image16 data");
    }

    switch (format)
    {
        case PixelFormat::YUV444P_16LE:
        {
            const uint16_t *pY  = &u16data[0];
            const uint16_t *pCb = &u16data[pixelCount];
            const uint16_t *pCr = &u16data[2 * pixelCount];

            for (int i = 0; i < pixelCount; ++i)
            {
                pixels[i] = Color16(*pY++, *pCb++, *pCr++);
            }
            break;
        }
        case PixelFormat::YUV420P_16LE:
        {
            const uint16_t *pY  = &u16data[0];
            const uint16_t *pCb = &u16data[pixelCount];
            const uint16_t *pCr = &u16data[pixelCount + pixelCount / 4];

            uint16_t yRange[2] = {0xffff, 0};

            for (int i = 0; i < pixelCount; ++i)
            {
                pixels[i] = Color16(*pY++, 0, 0);

                yRange[0] = std::min(yRange[0], pixels[i].red16u());
                yRange[1] = std::max(yRange[1], pixels[i].red16u());
            }
            for (int y = 0; y < size.y; y += 2)
            {
                for (int x = 0; x < size.x; x += 2)
                {
                    Color16 *px = &pixels[y * size.x + x];
                    {
                        const uint16_t cb = *pCb++;
                        px[0].setGreen(cb);
                        px[1].setGreen(cb);
                        px[size.x].setGreen(cb);
                        px[size.x + 1].setGreen(cb);
                    }
                    {
                        const uint16_t cr = *pCr++;
                        px[0].setBlue(cr);
                        px[1].setBlue(cr);
                        px[size.x].setBlue(cr);
                        px[size.x + 1].setBlue(cr);
                    }
                }
            }
            cout << "  YUV420P_16LE Y range: " << yRange[0] << "..." << yRange[1] << endl;
            break;
        }
        case PixelFormat::YUV420P_10LE:
        {
            const uint16_t *pY  = &u16data[0];
            const uint16_t *pCb = &u16data[pixelCount];
            const uint16_t *pCr = &u16data[pixelCount + pixelCount / 4];

            uint16_t yRange[2] = {0xffff, 0};
            set<uint16_t> uniqueValues;

            for (int i = 0; i < pixelCount; ++i)
            {
                uniqueValues.insert(*pY);

                pixels[i] = Color16(*pY++ << 6, 0, 0);

                //if (pixels[i].red16u() <= 0x8000)
                {
                    yRange[0] = std::min(yRange[0], pixels[i].red16u());
                    yRange[1] = std::max(yRange[1], pixels[i].red16u());
                }
            }
            for (int y = 0; y < size.y; y += 2)
            {
                for (int x = 0; x < size.x; x += 2)
                {
                    Color16 *px = &pixels[y * size.x + x];
                    {
                        const uint16_t cb = *pCb++ << 6;
                        px[0].setGreen(cb);
                        px[1].setGreen(cb);
                        px[size.x].setGreen(cb);
                        px[size.x + 1].setGreen(cb);
                    }
                    {
                        const uint16_t cr = *pCr++ << 6;
                        px[0].setBlue(cr);
                        px[1].setBlue(cr);
                        px[size.x].setBlue(cr);
                        px[size.x + 1].setBlue(cr);
                    }
                }
            }
            cout << "  YUV420P_10LE Y range (expanded to 16-bit): " << yRange[0] << "..." << yRange[1] << " ("
                 << uniqueValues.size() << " unique)" << endl;
            break;
        }
        case PixelFormat::YUV420P:
        {
            const uint8_t *pY  = &u8data[0];
            const uint8_t *pCb = &u8data[pixelCount];
            const uint8_t *pCr = &u8data[pixelCount + pixelCount / 4];

            for (int i = 0; i < pixelCount; ++i)
            {
                const int y = *pY++;
                pixels[i]   = Color16(y | (y << 8), 0, 0); // FF => FFFF, 80 => 8080, 00 => 0000
            }
            for (int y = 0; y < size.y; y += 2)
            {
                for (int x = 0; x < size.x; x += 2)
                {
                    Color16 *px = &pixels[y * size.x + x];
                    {
                        const uint16_t cb = *pCb++ << 8;
                        px[0].setGreen(cb);
                        px[1].setGreen(cb);
                        px[size.x].setGreen(cb);
                        px[size.x + 1].setGreen(cb);
                    }
                    {
                        const uint16_t cr = *pCr++ << 8;
                        px[0].setBlue(cr);
                        px[1].setBlue(cr);
                        px[size.x].setBlue(cr);
                        px[size.x + 1].setBlue(cr);
                    }
                }
            }
            break;
        }
        case PixelFormat::GRAY_16LE:
        {
            // Store the depth data in the red channel.
            uint16_t range[2] = {0xffff, 0};
            for (unsigned i = 0; i < len / 2; ++i)
            {
                if (u16data[i] != 0xffff)
                {
                    range[0] = std::min(range[0], u16data[i]);
                    range[1] = std::max(range[1], u16data[i]);
                }
                pixels[i] = Color16(u16data[i], 0, 0);
            }
            cout << "  GRAY_16LE range: " << range[0] << "..." << range[1] << endl;
            break;
        }
        default:
        {
            throw runtime_error("unsupported Image16 input format");
        }
    }
}

Image Image16::shiftedTo8bit() const
{
    Image           img(size());
    const uint16_t *in  = constBits();
    uint8_t *       out = img.bits();
    for (int i = 0; i < width() * height() * 4; ++i)
    {
        *out++ = uint8_t((*in++) >> 8);
    }
    return img;
}

static float linearToGammaCorrected(float v)
{
    // ITU-R BT.709-6 page 3 (1.2)
    if (v < .018f)
    {
        return v * 4.5f;
    }
    return 1.099f * std::pow(v, .45f) - .099f;
}

static float gammaCorrectedToLinear(float v)
{
    // inverse of function above
    if (v < 0.018f * 4.5f)
    {
        return v / 4.5f;
    }
    return std::pow((v + .099f) / 1.099f, 1.f / .45f);
}

static glm::vec3 linearToGammaCorrected(const glm::vec3 &norm)
{
    return {linearToGammaCorrected(norm.x),
            linearToGammaCorrected(norm.y),
            linearToGammaCorrected(norm.z)};
}

static glm::vec3 gammaCorrectedToLinear(const glm::vec3 &norm)
{
    return {gammaCorrectedToLinear(norm.x),
            gammaCorrectedToLinear(norm.y),
            gammaCorrectedToLinear(norm.z)};
}

static glm::vec3 linearRgbToBt709YCbCr(const glm::vec3 &linearRgb)
{
    // For reference, see ITU-R BT.709-6 page 4.

    const glm::vec3 E = linearToGammaCorrected(linearRgb);

    const float Y  = .2126f * E.r + .7152f * E.g + .0722f * E.b;
    const float Cb = (E.b - Y) / 1.8556f;
    const float Cr = (E.r - Y) / 1.5748f;

    return {Y, Cb, Cr};
}

static glm::vec3 bt709YCbCrToLinearRgb(const glm::vec3 &yCbCr)
{
    // For reference, see ITU-R BT.709-6 page 4.

    const float Y  = yCbCr.x;
    const float Cb = yCbCr.y;
    const float Cr = yCbCr.z;

    glm::vec3 E;
    E.r = 1.5748f * Cr + Y;
    E.b = 1.8556f * Cb + Y;
    E.g = (Y - .2126f * E.r - .0722f * E.b) / .7152f;

    return gammaCorrectedToLinear(E);
}

void Image16::convertYCbCrToRgb()
{
    using namespace glm;

    // vec2 yRange{1.f, 0.f}, cbRange{1.f, 0.f}, crRange{1.f, 0.f};

    Parallel(8).forRange(pixels.size(), [this](int pixelIndex) {
        auto &px = pixels[pixelIndex];
        if (px.alpha() != 0)
        {
#if 0
            // Keep tabs on the value range.
            {
                const float Y  = px.redF();
                const float Cb = px.greenF();
                const float Cr = px.blueF();

                yRange.s = std::min(yRange.s, Y);
                yRange.t = std::max(yRange.t, Y);

                cbRange.s = std::min(cbRange.s, Cb);
                cbRange.t = std::max(cbRange.t, Cb);

                crRange.s = std::min(crRange.s, Cr);
                crRange.t = std::max(crRange.t, Cr);
            }
#endif

            // For reference, see ITU-R BT.709-6 page 4.

            // Undo the quantization first.
            vec3 D = (vec3(px.red(), px.green(), px.blue()) / 256.f - vec3(16.f, 128.f, 128.f)) /
                     vec3(219.f, 224.f, 224.f);

            const vec3 linearColor = bt709YCbCrToLinearRgb(D);

            ivec3 rgb16Color =
                clamp(ivec3(linearColor * 65535.f + vec3(.5f)), ivec3(0), ivec3(65535));

            px = Color16(rgb16Color, px.alpha());
        }
        else
        {
            px = Color16(0);
        }
    });

#if 0
    // Just for information, ranges mapped to 8-bit values.
    {
        const ivec2 yRange8  = ivec2(yRange * 256.f);
        const ivec2 cbRange8 = ivec2(cbRange * 256.f);
        const ivec2 crRange8 = ivec2(crRange * 256.f);

        std::cout << "   Y range: " << yRange8.s << "..." << yRange8.t << std::endl
                  << "  Cb range: " << cbRange8.s << "..." << cbRange8.t << std::endl
                  << "  Cr range: " << crRange8.s << "..." << crRange8.t << std::endl;
    }
#endif
}

void Image16::convertRgbToYCbCr()
{
    using namespace glm;

    Parallel(8).forRange(pixels.size(), [this](int pixelIndex) {
        auto &px = pixels[pixelIndex];
        if (px.alpha() != 0)
        {
            ivec3 quantized =
                ivec3((linearRgbToBt709YCbCr(px.to_vec3()) * vec3(219.f, 224.f, 224.f) +
                       vec3(16.f, 128.f, 128.f)) *
                          256.f +
                      vec3(.5f));

            px = Color16(quantized, px.alpha());
        }
        else
        {
            px = Color16(0);
        }
    });
}

void Image16::convertToGammaCorrected()
{
    using namespace glm;
    Parallel(8).forRange(pixels.size(), [this](int pixelIndex) {
        auto &      px        = pixels[pixelIndex];
        const vec3  nonLinear = linearToGammaCorrected(px.to_vec3());
        const ivec3 clamped = clamp(ivec3(nonLinear * 65535.f + vec3(.5f)), ivec3(0), ivec3(65535));
        px                  = Color16(clamped, px.alpha());
    });
}

void Image16::convertToLinear()
{
    using namespace glm;
    Parallel(8).forRange(pixels.size(), [this](int pixelIndex) {
        auto &      px      = pixels[pixelIndex];
        const vec3  linear  = gammaCorrectedToLinear(px.to_vec3());
        const ivec3 clamped = clamp(ivec3(linear * 65535.f + vec3(.5f)), ivec3(0), ivec3(65535));
        px                  = Color16(clamped, px.alpha());
    });
}

void Image16::write(std::ostream &os, PixelFormat format) const
{
    using namespace std;

    const int pixelCount = width() * height();

    if (format == PixelFormat::YUV444P_16LE)
    {
        for (int channel = 0; channel < 3; ++channel)
        {
            for (int i = 0; i < pixelCount; ++i)
            {
                const auto     pixel = pixels[i];
                const uint16_t value =
                    (channel == 0 ? pixel.red16u()
                                  : channel == 1 ? pixel.green16u() : pixel.blue16u());
                // TODO: if host is big-endian, swap the bytes
                os.write(reinterpret_cast<const char *>(&value), 2);
            }
        }
    }
    else if (format == PixelFormat::YUV420P_10LE)
    {
        {
            vector<uint16_t> yPlane(pixelCount);
            for (int i = 0; i < pixelCount; ++i)
            {
                // TODO: if host is big-endian, swap the bytes
                yPlane[i] = pixels[i].red16u() >> 6;
            }
            os.write(reinterpret_cast<const char *>(&yPlane[0]), pixelCount * 2);
        }
        {
            // Downsample U and V.
            vector<uint16_t> downsampled(pixelCount / 2);
            uint16_t *       cbOutp = &downsampled[0];
            uint16_t *       crOutp = &downsampled[downsampled.size() / 2];
            for (int y = 0; y < height(); y += 2)
            {
                for (int x = 0; x < width(); x += 2)
                {
                    const Color16 quad[4] = {
                        pixel(x, y), pixel(x + 1, y), pixel(x, y + 1), pixel(x + 1, y + 1)};

                    int cb =
                        (quad[0].green() + quad[1].green() + quad[2].green() + quad[3].green()) / 4;
                    int cr =
                        (quad[0].blue() + quad[1].blue() + quad[2].blue() + quad[3].blue()) / 4;

                    *cbOutp++ = uint16_t(cb) >> 6;
                    *crOutp++ = uint16_t(cr) >> 6;
                    // TODO: if host is big-endian, swap the bytes
                }
            }
            os.write(reinterpret_cast<const char *>(&downsampled[0]),
                     sizeof(downsampled[0]) * downsampled.size());
        }
    }
    else if (format == PixelFormat::YUV420P)
    {
        {
            vector<uint8_t> yPlane(pixelCount);
            for (int i = 0; i < pixelCount; ++i)
            {
                yPlane[i] = pixels[i].red16u() >> 8;
            }
            os.write(reinterpret_cast<const char *>(&yPlane[0]), pixelCount);
        }
        {
            vector<uint8_t> downsampled(pixelCount / 2);
            uint8_t *       cbOutp = &downsampled[0];
            uint8_t *       crOutp = &downsampled[downsampled.size() / 2];
            for (int y = 0; y < height(); y += 2)
            {
                for (int x = 0; x < width(); x += 2)
                {
                    const Color16 quad[4] = {
                        pixel(x, y), pixel(x + 1, y), pixel(x, y + 1), pixel(x + 1, y + 1)};

                    int cb =
                        (quad[0].green() + quad[1].green() + quad[2].green() + quad[3].green()) / 4;
                    int cr =
                        (quad[0].blue() + quad[1].blue() + quad[2].blue() + quad[3].blue()) / 4;

                    *cbOutp++ = uint8_t(cb >> 8);
                    *crOutp++ = uint8_t(cr >> 8);
                }
            }
            os.write(reinterpret_cast<const char *>(&downsampled[0]),
                     sizeof(downsampled[0]) * downsampled.size());
        }
    }
}

size_t Image16::byteCount(const Size &size, PixelFormat format) // static
{
    switch (format)
    {
        case PixelFormat::YUV444P_16LE: return 2 * 3 * size.area();
        case PixelFormat::YUV420P_16LE: return 2 * 3 * size.area() / 2;
        case PixelFormat::YUV420P_10LE: return 2 * 3 * size.area() / 2;
        case PixelFormat::YUV420P: return 3 * size.area() / 2;
        case PixelFormat::GRAY_16LE: return 2 * size.area();
    }
    return 0;
}

Image16 Image16::fromStreamFile(const std::string &path,
                                const glm::ivec2 & size,
                                PixelFormat        pixelFormat,
                                size_t             frameNumber) // static
{
    using namespace std;

    assert(byteCount(size, pixelFormat) != 0);
    assert(frameNumber >= 1);

    Image16 frame(size);

    const streamoff frameBytes  = byteCount(size, pixelFormat);
    const streamoff startOffset = (frameNumber - 1) * frameBytes;

    unique_ptr<char[]> data(new char[frameBytes]);
    if (ifstream f{path, ios::binary})
    {
        f.seekg(startOffset, ios::beg);
        f.read(data.get(), frameBytes);
        if (f.gcount() != frameBytes)
        {
            return Image16();
        }
        return Image16(size, pixelFormat, data.get(), frameBytes);
    }
    throw runtime_error("failed to open stream file: " + path);
}

Image16 Image16::normalizeDepth(const Image &depthImage, float minDepth) // static
{
    const Size size = depthImage.size();
    Image16    norm(size);
    for (int i = 0; i < size.width() * size.height(); ++i)
    {
        const float depth      = depthImage.pixels[i].depthValue();
        const int   normalized = int(65535 * minDepth / depth);
        norm.pixels[i]         = Color16(normalized, 32768, 32768);
    }
    return norm;
}

Image16 Image16::fromImage(const Image &img)
{
    Image16 out{img.size()};
    for (size_t i = 0; i < img.pixels.size(); ++i)
    {
        out.pixels[i] = Color16(img.pixels[i].to_vec3());
    }
    return out;
}

ImageR16 ImageR16::fromImage16(const Image16 &source)
{
    ImageR16 r16(source.size());
    for (size_t i = 0; i < source.pixels.size(); ++i)
    {
        r16.pixels[i] = Red16(source.pixels[i].red16u());
    }
    return r16;
}

//-------------------------------------------------------------------------------------------------

ImageYCbCr::ImageYCbCr(Size pixelSize, PixelFormat format)
    : m_size(pixelSize)
    , m_format(format)
{
    setSize(pixelSize, format);
}

void ImageYCbCr::setSize(Size size, PixelFormat format)
{
    m_size   = size;
    m_format = format;
    m_planes.resize(Image16::byteCount(size, format));
}

void ImageYCbCr::setData(const void *data, size_t len)
{
    assert(len >= dataSize());
    memcpy(m_planes.data(), data, dataSize());
}

void ImageYCbCr::readStreamFile(const std::string &path, size_t frameNumber)
{
    using namespace std;

    assert(dataSize() != 0);
    assert(frameNumber >= 1);

    const streamoff frameBytes  = dataSize();
    const streamoff startOffset = (frameNumber - 1) * frameBytes;

    if (ifstream f{path, ios::binary})
    {
        f.seekg(startOffset, ios::beg);
        f.read(reinterpret_cast<char *>(m_planes.data()), frameBytes);
    }
    else
    {
        throw runtime_error("failed to open stream file: " + path);
    }
}

void ImageYCbCr::shift_u16(int bits)
{
    uint16_t *valPtr = reinterpret_cast<uint16_t *>(m_planes.data());
    for (size_t i = 0; i < m_planes.size() / 2; ++i)
    {
        *valPtr++ <<= bits;
    }
}

} // namespace synth
