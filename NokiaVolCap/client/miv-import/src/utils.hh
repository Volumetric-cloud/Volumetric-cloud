#pragma once

#include <iostream>
#include <string>
#include <streambuf>
#include <vector>
#include <glm/mat4x4.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/ext.hpp>

#include <cstdio>

#define ALOGV(...) {fprintf(stdout, __VA_ARGS__); fputc('\n', stdout); fflush(stdout);}
#define ALOGE(...) {fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); fflush(stderr);}

using strings = std::vector<std::string>;
using byte = unsigned char;

inline int modi(int a, int b)
{
    const int r = a % b;
    return r < 0 ? r + b : r;
}

inline glm::fquat quaternionFromEuler(float yawDeg, float pitchDeg, float rollDeg)
{
    using namespace glm;
    const fquat qYaw   = angleAxis(radians(yawDeg), vec3{0.f, 0.f, 1.f});
    const fquat qPitch = angleAxis(radians(pitchDeg), vec3{0.f, 1.f, 0.f});
    const fquat qRoll  = angleAxis(radians(rollDeg), vec3{1.f, 0.f, 0.f});
    return qYaw * qPitch * qRoll;
}

struct Rect
{
    glm::ivec2 topLeft;
    glm::ivec2 size;
};

using ByteArray = std::vector<char>;

template <typename CharT, typename TraitsT = std::char_traits<CharT>>
class vectorstreambuf : public std::basic_streambuf<CharT, TraitsT>
{
    using Base = std::basic_streambuf<CharT, TraitsT>;
    using pos_type = typename Base::pos_type;
    using off_type = typename Base::off_type;

public:
    vectorstreambuf(const std::vector<CharT> &vec)
    {
        Base::setg(const_cast<CharT *>(vec.data()),
                   const_cast<CharT *>(vec.data()),
                   const_cast<CharT *>(vec.data() + vec.size()));
    }

    pos_type seekoff(off_type off, std::ios_base::seekdir dir, std::ios_base::openmode which = std::ios_base::in)
    {
        if (dir == std::ios_base::cur)
        {
            Base::gbump(int(off));
        }
        else if (dir == std::ios_base::end)
        {
            Base::setg(Base::eback(), Base::egptr() + off, Base::egptr());
        }
        else if (dir == std::ios_base::beg)
        {
            Base::setg(Base::eback(), Base::eback() + off, Base::egptr());
        }
        return Base::gptr() - Base::eback();
    }
};

inline bool beginsWith(const std::string &str, const char *prefix)
{
    const auto n = strlen(prefix);
    if (str.size() < n) return false;
    return strncmp(str.c_str(), prefix, n) == 0;
}

ByteArray decodeBase64(const std::string& encoded);

std::vector<std::string> splitString(const std::string& s, char sep);
