#include "synth/defs.hh"

#if defined(WIN32)
#    define WIN32_LEAN_AND_MEAN
#    include <direct.h>
#    include <io.h>
#    undef min
#    undef max
#    define access _access
#    define getcwd _getcwd
#    define mkdir _mkdir
#    define chdir _chdir
#    define DIR_SEP "\\"
#else
#    include <unistd.h>    // For function getcwd
#    include <sys/stat.h>  // For function mkdir
#    include <sys/types.h> // For function mkdir
#    define DIR_SEP "/"
#endif

#include <algorithm>
#include <future>
#include <iomanip>
#include <sstream>
#include <regex>

namespace synth {

Size Size::parse(const std::string &sizeText, bool allowSubstring) // static
{
    using namespace std;
    const regex sizePattern(allowSubstring ? ".*_(\\d+)x(\\d+)_.*" : "(\\d+)x(\\d+)", regex::icase);
    smatch      m;
    if (regex_match(sizeText, m, sizePattern))
    {
        glm::ivec2 size = {stoi(m[1]), stoi(m[2])};
        if (size.x <= 0 || size.y <= 0)
        {
            throw invalid_argument("invalid size: " + sizeText);
        }
        return size;
    }
    return {};
}

std::string Rect::str() const
{
    std::ostringstream os;
    os << topLeft.x << "," << topLeft.y << "+" << size.x << "," << size.y;
    return os.str();
}

glm::fquat quaternionFromEuler(float yawDeg, float pitchDeg, float rollDeg)
{
    using namespace glm;
    const fquat qYaw   = angleAxis(radians(yawDeg), vec3{0.f, 0.f, 1.f});
    const fquat qPitch = angleAxis(radians(pitchDeg), vec3{0.f, 1.f, 0.f});
    const fquat qRoll  = angleAxis(radians(rollDeg), vec3{1.f, 0.f, 0.f});
    return qYaw * qPitch * qRoll;
}

bool beginsWith(const std::string &text, const std::string &beginning)
{
    for (std::string::const_iterator i = text.begin(), j = beginning.begin();; i++, j++)
    {
        if (j == beginning.end()) return true;
        if (i == text.end()) return false;
        if (*i != *j) break;
    }
    return false;
}

bool endsWith(const std::string &text, const std::string &ending)
{
    for (std::string::const_reverse_iterator i = text.rbegin(), j = ending.rbegin();; i++, j++)
    {
        if (j == ending.rend()) return true;
        if (i == text.rend()) return false;
        if (*i != *j) break;
    }
    return false;
}

std::string filePath(const std::string &path)
{
    const auto sep = path.find_last_of(DIR_SEP);
    if (sep == std::string::npos)
    {
        return std::string(); // Does not contain a path.
    }
    return path.substr(0, sep);
}

std::string fileBaseName(const std::string &path)
{
    const auto sep = path.find_last_of(DIR_SEP);
    if (sep == std::string::npos)
    {
        return path; // Does not contain a path.
    }
    return path.substr(sep + 1);
}

std::string fileExtension(const std::string &path)
{
    const auto base = fileBaseName(path);
    const auto sep  = base.find_last_of('.');
    if (sep == 0 || sep == std::string::npos) // Unix hidden name, or not found
    {
        return {}; // Does not contain an extension
    }
    return base.substr(sep);
}

std::string pathWithoutExtension(const std::string &path)
{
    const auto dirSep = path.find_last_of(DIR_SEP);
    const auto sep    = path.find_last_of('.');
    if (sep == std::string::npos) return path;
    if (dirSep != std::string::npos && sep < dirSep) return path; // Not in base name.
    return path.substr(0, sep);
}

bool isAbsolutePath(const std::string &path)
{
    if (beginsWith(path, DIR_SEP)) return true;
#if defined(WIN32)
    if (path.size() >= 2 && path[1] == ':') return true;
#endif
    return false;
}

std::string absolutePath(const std::string &path)
{
    if (isAbsolutePath(path)) return path;
    return concatPath(currentPath(), path);
}

std::string cleanPath(const std::string &path)
{
#if defined(WIN32)
    std::string cleaned = path;
    std::replace(cleaned.begin(), cleaned.end(), '/', '\\');
    return cleaned;
#else
    return path;
#endif
}

std::string concatPath(const std::string &path, const std::string &concatenated)
{
    if (isAbsolutePath(concatenated)) return concatenated;
    return appendDirSeparator(path) + concatenated;
}

std::string appendDirSeparator(const std::string &path)
{
    std::string p = path;
    if (p.empty()) return path;
    if (!endsWith(p, DIR_SEP)) p += DIR_SEP;
    return p;
}

std::string currentPath()
{
    char *      p = getcwd(nullptr, 0);
    std::string current{p};
    free(p);
    return appendDirSeparator(current);
}

void setCurrentPath(const std::string &path)
{
    const int rc = chdir(path.c_str());
    if (rc)
    {
        std::cerr << "[setCurrentPath] " << path << ": " << strerror(errno) << std::endl;
    }
}

std::list<std::string> expandGlob(const std::string &wild)
{
    using namespace std;

#if defined(_MSC_VER)
    list<string> matches;
    _finddata_t  filedata;
    intptr_t     file = _findfirst(wild.c_str(), &filedata);
    if (file != -1)
    {
        do
        {
            matches.push_back(concatPath(filePath(wild), filedata.name));
        } while (_findnext(file, &filedata) == 0);
    }
    return matches;
#else
    return {wild};
#endif
}

float randomf()
{
    static std::atomic_uint32_t seed{0xc791a34b};

    seed = (22695477 * seed + 1);
    return float((seed >> 16) & 0x7fff) / float(0x7fff);
}

void Parallel::forQuietRange(size_t count, const std::function<void(int x)> &sliceFunc)
{
    const bool oldQuiet = m_quiet;
    setQuiet(true);
    forRange(count, sliceFunc);
    m_quiet = oldQuiet;
}

void Parallel::forRange(size_t count, const std::function<void(int x)> &sliceFunc)
{
    using namespace std;

    if (count == 0) return;
    m_count = int(count);

    auto loopFunc = [this, &sliceFunc](int x) {
        do
        {
            if (x < m_count)
            {
                sliceFunc(x);
            }
        } while (advance(x));
    };

    list<future<void>> slices;
    for (int slice = 0; slice < std::min(m_count, int(m_threadCount)); ++slice)
    {
        slices.emplace_back(async(launch::async, loopFunc, slice));
    }

    bool               done = false;
    condition_variable cvDone;
    mutex              m;

    // One more thread to show a progress indicator.
    m_progress = 0;
    unique_ptr<thread> printer;
    if (m_showProgress && !m_quiet)
    {
        printer.reset(new thread{[this, &m, &cvDone, &done]() {
            if (!m_showProgress) return;
            const auto startedAt = chrono::system_clock::now();
            while (!done)
            {
                const auto      elapsed = chrono::system_clock::now() - startedAt;
                const long long seconds = chrono::duration_cast<chrono::seconds>(elapsed).count();
                const float     prog    = float(m_progress) / float(m_count);
                // long long       estimatedTotal = (prog > .05 ? (long long) (seconds / prog) : 0);
                cout << "  ";
                const int progChars = int(roundl(10 * prog));
                for (int i = 0; i < 10; ++i)
                {
                    cout << (i < progChars ? "+" : "_");
                }
                cout << "  " << setw(2) << setw(2) << setfill('0') << seconds / 60 % 60 << ":"
                     << setw(2) << seconds % 60 << " elapsed";
                cout << "\r";
                cout.flush();
                // Sleep until done or time to refresh.
                {
                    unique_lock<mutex> lk(m);
                    if (!done)
                    {
                        cvDone.wait_for(lk, chrono::milliseconds(1000));
                    }
                }
            }
            cout << "  ++++++++++" << endl;
        }});
    }

    // Wait until everything is complete.
    for (auto &slice : slices)
    {
        slice.wait();
    }

    // Tell the progress printer to stop.
    if (printer)
    {
        {
            unique_lock<mutex> lk(m);
            done = true;
        }
        cvDone.notify_all();
        printer->join();
    }
}

bool Parallel::advance(int &value)
{
    value += int(m_threadCount);
    ++m_progress;
    return value < m_count;
}

} // namespace synth
