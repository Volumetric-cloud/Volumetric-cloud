#pragma once

#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <glm/fwd.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <iostream>
#include <list>
#include <string>
#include <vector>

namespace synth {

typedef unsigned char byte;

enum class PixelFormat { YUV444P_16LE, YUV420P_16LE, YUV420P_10LE, YUV420P, GRAY_16LE };
enum class DebugMode { NONE, DEPTH, VIEW_COUNT, BLEND_COUNT, SAMPLING_MODE, BLEND_DOT_PRODUCT };

template <typename T> inline bool isZero(T value)
{
    return std::abs(value) <= std::numeric_limits<T>::epsilon();
}

inline int sign(float fv)
{
    return fv > 0 ? 1 : fv < 0 ? -1 : 0;
};

template <typename T> inline T clamp(T a, T low, T high)
{
    return std::min(std::max(a, low), high);
}

inline float mix(float a, float b, float t)
{
    return a + t * (b - a);
}

inline int mix(int a, int b, float t)
{
    return int(mix(float(a), float(b), t));
}

inline std::ostream &operator<<(std::ostream &os, const glm::vec2 &vec)
{
    os << "(" << vec.x << " " << vec.y << ")";
    return os;
}

inline std::ostream &operator<<(std::ostream &os, const glm::vec3 &vec)
{
    os << "(" << vec.x << " " << vec.y << " " << vec.z << ")";
    return os;
}

glm::fquat quaternionFromEuler(float yawDeg, float pitchDeg, float rollDeg);

struct Size : public glm::ivec2
{
    Size()
        : glm::ivec2{0, 0}
    {}
    Size(int x, int y)
        : glm::ivec2{x, y}
    {}
    Size(const glm::ivec2 &s)
        : glm::ivec2(s)
    {}

    inline int width() const { return x; }
    inline int height() const { return y; }
    inline int area() const { return x * y; }

    inline uint32_t uwidth() const { return uint32_t(x); }
    inline uint32_t uheight() const { return uint32_t(y); }

    inline bool contains(const glm::ivec2 &pos) const
    {
        return pos.x >= 0 && pos.y >= 0 && pos.x < width() && pos.y < height();
    }

    static Size parse(const std::string &sizeText, bool allowSubstring = false);
};

struct Rect
{
    glm::ivec2 topLeft;
    glm::ivec2 size;

    std::string str() const;
    int right() const { return topLeft.x + size.x; }
    int bottom() const { return topLeft.y + size.y; }
    float aspect() const { return float(size.x) / float(size.y); }
};

// Helpers:
std::string            absolutePath(const std::string &path);
std::string            appendDirSeparator(const std::string &path);
bool                   beginsWith(const std::string &text, const std::string &beginning);
std::string            cleanPath(const std::string &path);
std::string            concatPath(const std::string &path, const std::string &concatenated);
std::string            currentPath();
bool                   endsWith(const std::string &text, const std::string &ending);
std::list<std::string> expandGlob(const std::string &wild);
std::string            fileBaseName(const std::string &path);
std::string            fileExtension(const std::string &path);
std::string            filePath(const std::string &path);
bool                   isAbsolutePath(const std::string &path);
std::string            pathWithoutExtension(const std::string &path);
void                   setCurrentPath(const std::string &path);
float                  randomf();

inline glm::vec2 randomVec2()
{
    return {randomf(), randomf()};
}

inline float pow2(float v)
{
    return v * v;
}

struct Parallel
{
    size_t          m_threadCount;
    bool            m_showProgress;
    bool            m_quiet = false;
    int             m_count = 0;
    std::atomic_int m_progress{};

    Parallel(size_t threadCount = 20, bool showProgress = false)
        : m_threadCount(threadCount)
        , m_showProgress(showProgress)
    {}

    void setThreadCount(size_t threads) { m_threadCount = threads; }
    void showProgress(bool show) { m_showProgress = show; }
    void setQuiet(bool quiet) { m_quiet = quiet; }

    void forRange(size_t count, const std::function<void(int x)> &sliceFunc);
    void forQuietRange(size_t count, const std::function<void(int x)> &sliceFunc);

private:
    bool advance(int &value);
};

class PerfTimer
{
    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point m_start;

public:
    PerfTimer()
        : m_start(Clock::now())
    {}

    uint64_t microseconds() const
    {
        using namespace std;
        return chrono::duration_cast<chrono::microseconds>(Clock::now() - m_start).count();
    }

    uint64_t milliseconds() const
    {
        using namespace std;
        return chrono::duration_cast<chrono::milliseconds>(Clock::now() - m_start).count();
    }

    double seconds() const
    {
        using namespace std;
        return chrono::duration_cast<chrono::microseconds>(Clock::now() - m_start).count() / 1.0e6;
    }
};

} // namespace synth
