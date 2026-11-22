#pragma once

// Use GE_Math.h to avoid shadowing the system <math.h> header on Windows.

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

#include <algorithm>
#include <cmath>
#include <numbers>
#include <ostream>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>

// Adapted from Docs/Core Mathematical Concepts.pdf. Page numbers refer to the PDF.
// Angles are in radians. Matrices are stored row-major and multiply column vectors.
#define SQ(x) ((x) * (x))

// PDF p. 7.
template <typename T>
static T lerp(const T a, const T b, float t)
{
    return a * (1.0f - t) + (b * t);
}

class Vec2
{
public:
    union
    {
        float v[2];
        struct
        {
            float x, y;
        };
    };

    Vec2() : v{0.0f, 0.0f} {}
    Vec2(float x, float y) : v{x, y} {}

    float &operator[](int index) { return v[index]; }
    const float &operator[](int index) const { return v[index]; }

    // operators for Vec2
    Vec2 operator+(const Vec2 &pVec) const
    {
        return Vec2(v[0] + pVec.v[0], v[1] + pVec.v[1]);
    }
    Vec2 operator-(const Vec2 &pVec) const
    {
        return Vec2(v[0] - pVec.v[0], v[1] - pVec.v[1]);
    }
    Vec2 operator*(float val) const
    {
        return Vec2(v[0] * val, v[1] * val);
    }

    Vec2 operator/(float val) const
    {
        return Vec2(v[0] / val, v[1] / val);
    }
    Vec2 &operator+=(const Vec2 &pVec)
    {
        v[0] += pVec.v[0];
        v[1] += pVec.v[1];
        return *this;
    }
    Vec2 &operator-=(const Vec2 &pVec)
    {
        v[0] -= pVec.v[0];
        v[1] -= pVec.v[1];
        return *this;
    }
    Vec2 &operator*=(float val)
    {
        v[0] *= val;
        v[1] *= val;
        return *this;
    }
    Vec2 &operator/=(float val)
    {
        v[0] /= val;
        v[1] /= val;
        return *this;
    }
};

// PDF pp. 10-25.
class Vec3
{
public:
    union
    {
        float v[3];
        struct
        {
            float x, y, z;
        };
    };

    Vec3() : v{0.0f, 0.0f, 0.0f} {}
    Vec3(float x, float y, float z) : v{x, y, z} {}

    float &operator[](int index) { return v[index]; }
    const float &operator[](int index) const { return v[index]; }

    Vec3 operator+(const Vec3 &pVec) const
    {
        return Vec3(v[0] + pVec.v[0], v[1] + pVec.v[1], v[2] + pVec.v[2]);
    }

    Vec3 &operator+=(const Vec3 &pVec)
    {
        v[0] += pVec.v[0];
        v[1] += pVec.v[1];
        v[2] += pVec.v[2];
        return *this;
    }

    Vec3 operator-(const Vec3 &pVec) const
    {
        return Vec3(v[0] - pVec.v[0], v[1] - pVec.v[1], v[2] - pVec.v[2]);
    }

    Vec3 operator*(const Vec3 &pVec) const
    {
        return Vec3(v[0] * pVec.v[0], v[1] * pVec.v[1], v[2] * pVec.v[2]);
    }

    Vec3 operator/(const Vec3 &pVec) const
    {
        return Vec3(v[0] / pVec.v[0], v[1] / pVec.v[1], v[2] / pVec.v[2]);
    }

    Vec3 operator+(float val) const { return Vec3(v[0] + val, v[1] + val, v[2] + val); }
    Vec3 operator-(float val) const { return Vec3(v[0] - val, v[1] - val, v[2] - val); }

    Vec3 operator*(const float val) const
    {
        return Vec3(v[0] * val, v[1] * val, v[2] * val);
    }

    Vec3 operator/(float val) const { return Vec3(v[0] / val, v[1] / val, v[2] / val); }

    Vec3 &operator-=(const Vec3 &pVec) { return *this = *this - pVec; }
    Vec3 &operator*=(const Vec3 &pVec) { return *this = *this * pVec; }
    Vec3 &operator/=(const Vec3 &pVec) { return *this = *this / pVec; }
    Vec3 &operator+=(float val) { return *this = *this + val; }
    Vec3 &operator-=(float val) { return *this = *this - val; }
    Vec3 &operator*=(float val) { return *this = *this * val; }
    Vec3 &operator/=(float val) { return *this = *this / val; }

    Vec3 operator-() const
    {
        return Vec3(-v[0], -v[1], -v[2]);
    }

    friend Vec3 operator*(float val, const Vec3 &vec) { return vec * val; }

    float lengthSquared() const { return v[0] * v[0] + v[1] * v[1] + v[2] * v[2]; }
    float length() const { return sqrtf(lengthSquared()); }

    Vec3 normalize() const
    {
        const float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (length == 0.0f)
            return *this;

        float len = 1.0f / length;
        return Vec3(x * len, y * len, z * len);
    }

    float normalize_GetLength()
    {
        float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (length == 0.0f)
            return length;

        float len = 1.0f / length;
        v[0] *= len;
        v[1] *= len;
        v[2] *= len;
        return length;
    }

    float Dot(const Vec3 &pVec) const
    {
        return v[0] * pVec.v[0] + v[1] * pVec.v[1] + v[2] * pVec.v[2];
    }

    // The member version on p. 23 computes v1 x *this.
    Vec3 Cross(const Vec3 &v1) const
    {
        return Vec3(v[1] * v1.v[2] - v[2] * v1.v[1],
                    v[2] * v1.v[0] - v[0] * v1.v[2],
                    v[0] * v1.v[1] - v[1] * v1.v[0]);
    }

    float angle(const Vec3 &other) const
    {
        const Vec3 a = normalize();
        const Vec3 b = other.normalize();
        if (a.lengthSquared() == 0.0f || b.lengthSquared() == 0.0f)
            throw std::domain_error("Angle requires two nonzero vectors");

        return std::acos(std::clamp(a.Dot(b), -1.0f, 1.0f));
    }

    float Min() const { return (std::min)(x, (std::min)(y, z)); }
    float Max() const { return (std::max)(x, (std::max)(y, z)); }

    friend std::ostream &operator<<(std::ostream &stream, const Vec3 &vec)
    {
        return stream << '(' << vec.x << ", " << vec.y << ", " << vec.z << ')';
    }

    std::string toString() const
    {
        std::ostringstream stream;
        stream << *this;
        return stream.str();
    }
};

inline const Vec3 kWorldRight(1.0f, 0.0f, 0.0f);
inline const Vec3 kWorldUp(0.0f, 1.0f, 0.0f);
inline const Vec3 kWorldForward(0.0f, 0.0f, 1.0f);

inline float Dot(const Vec3 &v1, const Vec3 &v2)
{
    return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

// Cross(v1, v2) computes v1 x v2 in argument order.
inline Vec3 Cross(const Vec3 &v1, const Vec3 &v2) { return v1.Cross(v2); }

inline Vec3 Max(const Vec3 &v1, const Vec3 &v2)
{
    return Vec3((std::max)(v1.v[0], v2.v[0]),
                (std::max)(v1.v[1], v2.v[1]),
                (std::max)(v1.v[2], v2.v[2]));
}

inline Vec3 Min(const Vec3 &v1, const Vec3 &v2)
{
    return Vec3((std::min)(v1.v[0], v2.v[0]),
                (std::min)(v1.v[1], v2.v[1]),
                (std::min)(v1.v[2], v2.v[2]));
}

// PDF pp. 26-28.
class Vec4
{
public:
    union
    {
        float v[4];
        struct
        {
            float x, y, z, w;
        };
    };

    Vec4() : v{0.0f, 0.0f, 0.0f, 0.0f} {}
    Vec4(float x, float y, float z, float w) : v{x, y, z, w} {}
    explicit Vec4(const Vec3 &vec, float w = 1.0f) : v{vec.x, vec.y, vec.z, w} {}

    float &operator[](int index) { return v[index]; }
    const float &operator[](int index) const { return v[index]; }

    Vec4 operator+(const Vec4 &vec) const { return Vec4(x + vec.x, y + vec.y, z + vec.z, w + vec.w); }
    Vec4 operator-(const Vec4 &vec) const { return Vec4(x - vec.x, y - vec.y, z - vec.z, w - vec.w); }
    Vec4 operator*(const Vec4 &vec) const { return Vec4(x * vec.x, y * vec.y, z * vec.z, w * vec.w); }
    Vec4 operator/(const Vec4 &vec) const { return Vec4(x / vec.x, y / vec.y, z / vec.z, w / vec.w); }
    Vec4 operator+(float val) const { return Vec4(x + val, y + val, z + val, w + val); }
    Vec4 operator-(float val) const { return Vec4(x - val, y - val, z - val, w - val); }
    Vec4 operator*(float val) const { return Vec4(x * val, y * val, z * val, w * val); }
    Vec4 operator/(float val) const { return Vec4(x / val, y / val, z / val, w / val); }

    Vec4 &operator+=(const Vec4 &vec) { return *this = *this + vec; }
    Vec4 &operator-=(const Vec4 &vec) { return *this = *this - vec; }
    Vec4 &operator*=(const Vec4 &vec) { return *this = *this * vec; }
    Vec4 &operator/=(const Vec4 &vec) { return *this = *this / vec; }
    Vec4 &operator+=(float val) { return *this = *this + val; }
    Vec4 &operator-=(float val) { return *this = *this - val; }
    Vec4 &operator*=(float val) { return *this = *this * val; }
    Vec4 &operator/=(float val) { return *this = *this / val; }

    Vec4 operator-() const { return Vec4(-x, -y, -z, -w); }
    friend Vec4 operator*(float val, const Vec4 &vec) { return vec * val; }

    float Dot(const Vec4 &vec) const { return x * vec.x + y * vec.y + z * vec.z + w * vec.w; }
    Vec4 Cross(const Vec4 &vec) const
    {
        return Vec4(v[1] * vec.v[2] - v[2] * vec.v[1],
                    v[2] * vec.v[0] - v[0] * vec.v[2],
                    v[0] * vec.v[1] - v[1] * vec.v[0],
                    0.0f);
    }
    float lengthSquared() const { return Dot(*this); }
    float length() const { return sqrtf(lengthSquared()); }

    Vec4 normalize() const
    {
        Vec4 result = *this;
        result.normalize_GetLength();
        return result;
    }

    float normalize_GetLength()
    {
        const float len = length();
        if (len != 0.0f)
            *this *= 1.0f / len;

        return len;
    }

    Vec4 project() const
    {
        if (w == 0.0f)
            throw std::domain_error("Homogeneous projection requires nonzero w");

        // 1.0f / w is saved fro interpolation correction.
        return Vec4(x / w, y / w, z / w, 1.0f / w);
    }

    float Min() const { return (std::min)({x, y, z, w}); }
    float Max() const { return (std::max)({x, y, z, w}); }

    friend std::ostream &operator<<(std::ostream &stream, const Vec4 &vec)
    {
        return stream << '(' << vec.x << ", " << vec.y << ", " << vec.z << ", " << vec.w << ')';
    }

    std::string toString() const
    {
        std::ostringstream stream;
        stream << *this;
        return stream.str();
    }
};

inline float Dot(const Vec4 &v1, const Vec4 &v2) { return v1.Dot(v2); }
inline Vec4 Cross(const Vec4 &v1, const Vec4 &v2) { return v1.Cross(v2); }

inline Vec4 Min(const Vec4 &v1, const Vec4 &v2)
{
    const Vec3 xyz = Min(Vec3(v1.x, v1.y, v1.z), Vec3(v2.x, v2.y, v2.z));
    return Vec4(xyz, (std::min)(v1.w, v2.w));
}

inline Vec4 Max(const Vec4 &v1, const Vec4 &v2)
{
    const Vec3 xyz = Max(Vec3(v1.x, v1.y, v1.z), Vec3(v2.x, v2.y, v2.z));
    return Vec4(xyz, (std::max)(v1.w, v2.w));
}

inline float edgeFunction(const Vec4 &v0, const Vec4 &v1, const Vec4 &p)
{
    return (p.x - v0.x) * (v1.y - v0.y) - (p.y - v0.y) * (v1.x - v0.x);
}

template <typename T>
struct Triangle
{
    T v0, v1, v2;
};

// class Triangle specialization for Vec4
template <>
struct Triangle<Vec4>
{
public:
    Vec4 v0, v1, v2;

    // barycentric coordinates
    Vec4 barycentrics(const Vec4 &p) const
    {
        float area = edgeFunction(v0, v1, v2);
        Vec4 bary;
        bary.x = edgeFunction(v1, v2, p) / area;
        bary.y = edgeFunction(v2, v0, p) / area;
        bary.z = edgeFunction(v0, v1, p) / area;
        return bary;
    }

    // perspective-correct barycentric coordinates
    Vec4 perspectiveBarycentrics(const Vec4 &p) const
    {
        Vec4 result;
        auto bary = barycentrics(p);
        float dominator = bary.x * v0.w + bary.y * v1.w + bary.z * v2.w;
        result.x = bary.x * v0.w / dominator;
        result.y = bary.y * v1.w / dominator;
        result.z = bary.z * v2.w / dominator;
        return result;
    }
};

// PDF pp. 32-75. In (A * B) * v, B acts on v first.
class Matrix
{
public:
    union
    {
        float a[4][4];
        float m[16];
    };

    Matrix() : Matrix(1, 0, 0, 0,
                      0, 1, 0, 0,
                      0, 0, 1, 0,
                      0, 0, 0, 1) {}

    Matrix(float m00, float m01, float m02, float m03,
           float m10, float m11, float m12, float m13,
           float m20, float m21, float m22, float m23,
           float m30, float m31, float m32, float m33)
        : m{m00, m01, m02, m03, m10, m11, m12, m13,
            m20, m21, m22, m23, m30, m31, m32, m33} {}

    static Matrix identity() { return Matrix(); }

    float &operator[](int index)
    {
        return m[index];
    }

    const float &operator[](int index) const { return m[index]; }

    static Matrix createProjectiveMatrix(float fovY, float aspect, float nearVal, float farVal)
    {
        const float v11 = 1.0f / (std::tan(fovY * 0.5f) * aspect);
        const float v22 = 1.0f / std::tan(fovY * 0.5f);
        const float v33 = farVal / (farVal - nearVal);
        const float v34 = -nearVal * farVal / (farVal - nearVal);

        return Matrix(
            v11, 0, 0, 0,
            0, v22, 0, 0,
            0, 0, v33, v34,
            0, 0, 1, 0);
    }

    static Matrix translation(const Vec3 &t)
    {
        return Matrix(1, 0, 0, t.x,
                      0, 1, 0, t.y,
                      0, 0, 1, t.z,
                      0, 0, 0, 1);
    }

    static Matrix scaling(const Vec3 &s)
    {
        return Matrix(s.x, 0, 0, 0,
                      0, s.y, 0, 0,
                      0, 0, s.z, 0,
                      0, 0, 0, 1);
    }

    static Matrix rotationX(float angle)
    {
        const float c = std::cos(angle), s = std::sin(angle);
        return Matrix(1, 0, 0, 0,
                      0, c, -s, 0,
                      0, s, c, 0,
                      0, 0, 0, 1);
    }

    static Matrix rotationY(float angle)
    {
        const float c = std::cos(angle), s = std::sin(angle);
        return Matrix(c, 0, s, 0,
                      0, 1, 0, 0,
                      -s, 0, c, 0,
                      0, 0, 0, 1);
    }

    static Matrix rotationZ(float angle)
    {
        const float c = std::cos(angle), s = std::sin(angle);
        return Matrix(c, -s, 0, 0,
                      s, c, 0, 0,
                      0, 0, 1, 0,
                      0, 0, 0, 1);
    }

    static Matrix fromBasis(const Vec3 &xAxis, const Vec3 &yAxis, const Vec3 &zAxis,
                            const Vec3 &origin = Vec3())
    {
        return Matrix(xAxis.x, yAxis.x, zAxis.x, origin.x,
                      xAxis.y, yAxis.y, zAxis.y, origin.y,
                      xAxis.z, yAxis.z, zAxis.z, origin.z,
                      0, 0, 0, 1);
    }

    /**
     * Implementation Details Using x_cam as an Example.
     * x_cam
     * = right · (to - from)
     * = right · to - right · from
     * = (right.x * to.x + right.y * to.y + right.z * to.z)
     *   - (right.x * from.x + right.y * from.y + right.z * from.z)
     */
    static Matrix lookAt(const Vec4 &from, const Vec4 &to, const Vec4 &up)
    {
        Vec4 dir = (to - from).normalize();
        Vec4 right = Cross(up, dir).normalize();
        Vec4 up1 = Cross(dir, right);

        return Matrix(
            right.x, right.y, right.z, -Dot(from, right),
            up1.x, up1.y, up1.z, -Dot(from, up1),
            dir.x, dir.y, dir.z, -Dot(from, dir),
            0, 0, 0, 1);
    }

    // PDF p. 41.
    Vec4 mul(const Vec4 &v) const
    {
        return Vec4(
            (v.x * m[0] + v.y * m[1] + v.z * m[2] + v.w * m[3]),
            (v.x * m[4] + v.y * m[5] + v.z * m[6] + v.w * m[7]),
            (v.x * m[8] + v.y * m[9] + v.z * m[10] + v.w * m[11]),
            (v.x * m[12] + v.y * m[13] + v.z * m[14] + v.w * m[15]));
    }

    // PDF p. 43.
    // For a projective transform use mul(Vec4(v, 1.0f)).project().
    Vec3 mulPoint(const Vec3 &v) const
    {
        Vec3 v1 = Vec3(
            (v.x * m[0] + v.y * m[1] + v.z * m[2]) + m[3],
            (v.x * m[4] + v.y * m[5] + v.z * m[6]) + m[7],
            (v.x * m[8] + v.y * m[9] + v.z * m[10]) + m[11]);
        return v1;
    }

    Vec3 mulVec(const Vec3 &v) const
    {
        return Vec3(
            (v.x * m[0] + v.y * m[1] + v.z * m[2]),
            (v.x * m[4] + v.y * m[5] + v.z * m[6]),
            (v.x * m[8] + v.y * m[9] + v.z * m[10]));
    }

    // PDF p. 59.
    Matrix mul(const Matrix &matrix) const
    {
        Matrix ret;
        ret.m[0] = m[0] * matrix.m[0] + m[1] * matrix.m[4] + m[2] * matrix.m[8] + m[3] * matrix.m[12];
        ret.m[1] = m[0] * matrix.m[1] + m[1] * matrix.m[5] + m[2] * matrix.m[9] + m[3] * matrix.m[13];
        ret.m[2] = m[0] * matrix.m[2] + m[1] * matrix.m[6] + m[2] * matrix.m[10] + m[3] * matrix.m[14];
        ret.m[3] = m[0] * matrix.m[3] + m[1] * matrix.m[7] + m[2] * matrix.m[11] + m[3] * matrix.m[15];
        ret.m[4] = m[4] * matrix.m[0] + m[5] * matrix.m[4] + m[6] * matrix.m[8] + m[7] * matrix.m[12];
        ret.m[5] = m[4] * matrix.m[1] + m[5] * matrix.m[5] + m[6] * matrix.m[9] + m[7] * matrix.m[13];
        ret.m[6] = m[4] * matrix.m[2] + m[5] * matrix.m[6] + m[6] * matrix.m[10] + m[7] * matrix.m[14];
        ret.m[7] = m[4] * matrix.m[3] + m[5] * matrix.m[7] + m[6] * matrix.m[11] + m[7] * matrix.m[15];
        ret.m[8] = m[8] * matrix.m[0] + m[9] * matrix.m[4] + m[10] * matrix.m[8] + m[11] * matrix.m[12];
        ret.m[9] = m[8] * matrix.m[1] + m[9] * matrix.m[5] + m[10] * matrix.m[9] + m[11] * matrix.m[13];
        ret.m[10] = m[8] * matrix.m[2] + m[9] * matrix.m[6] + m[10] * matrix.m[10] + m[11] * matrix.m[14];
        ret.m[11] = m[8] * matrix.m[3] + m[9] * matrix.m[7] + m[10] * matrix.m[11] + m[11] * matrix.m[15];
        ret.m[12] = m[12] * matrix.m[0] + m[13] * matrix.m[4] + m[14] * matrix.m[8] + m[15] * matrix.m[12];
        ret.m[13] = m[12] * matrix.m[1] + m[13] * matrix.m[5] + m[14] * matrix.m[9] + m[15] * matrix.m[13];
        ret.m[14] = m[12] * matrix.m[2] + m[13] * matrix.m[6] + m[14] * matrix.m[10] + m[15] * matrix.m[14];
        ret.m[15] = m[12] * matrix.m[3] + m[13] * matrix.m[7] + m[14] * matrix.m[11] + m[15] * matrix.m[15];
        return ret;
    }

    Matrix operator*(const Matrix &matrix) const
    {
        return mul(matrix);
    }

    Vec4 operator*(const Vec4 &v) const { return mul(v); }

    Matrix transpose() const
    {
        return Matrix(m[0], m[4], m[8], m[12],
                      m[1], m[5], m[9], m[13],
                      m[2], m[6], m[10], m[14],
                      m[3], m[7], m[11], m[15]);
    }

    float determinant() const
    {
        Matrix cofactors;
        firstRowCofactors(cofactors);
        return m[0] * cofactors[0] + m[1] * cofactors[4] + m[2] * cofactors[8] + m[3] * cofactors[12];
    }

    // PDF p. 75.
    Matrix invert() const
    {
        Matrix inv;
        firstRowCofactors(inv);
        float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
        if (det == 0.0f)
            throw std::domain_error("Singular matrix has no inverse");

        inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
        inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
        inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
        inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
        inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
        inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
        inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
        inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
        inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
        inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
        inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
        inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
        det = 1.0f / det;
        for (int i = 0; i < 16; i++)
            inv[i] = inv[i] * det;

        return inv;
    }

private:
    void firstRowCofactors(Matrix &inv) const
    {
        inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
        inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
        inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
        inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    }
};

// PDF pp. 76-81 and p. 118. The shading space uses the normal as its Z axis.
class ShadingFrame
{
public:
    explicit ShadingFrame(const Vec3 &normal)
    {
        const Vec3 n = normal.normalize();
        if (n.lengthSquared() == 0.0f)
            throw std::domain_error("A shading frame requires a nonzero normal");

        const Vec3 axis = std::abs(n.x) < 0.9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0);
        const Vec3 u = Cross(n, axis).normalize();
        const Vec3 v = Cross(n, u);
        frame = Matrix::fromBasis(u, v, n);
    }

    // Use an existing orthonormal tangent, bitangent and normal basis.
    ShadingFrame(const Vec3 &tangent, const Vec3 &bitangent, const Vec3 &normal)
        : frame(Matrix::fromBasis(tangent, bitangent, normal)) {}

    Vec3 toWorld(const Vec3 &local) const { return frame.mulVec(local); }
    Vec3 toLocal(const Vec3 &world) const { return frame.transpose().mulVec(world); }

private:
    Matrix frame;
};

// PDF pp. 88-90. The 3x3 sample covariance matrix occupies the upper-left block.
inline Matrix covarianceMatrix(std::span<const Vec3> samples)
{
    if (samples.size() < 2)
        throw std::invalid_argument("Sample covariance requires at least two points");

    double mean[3] = {};
    for (const Vec3 &point : samples)
    {
        for (int j = 0; j < 3; ++j)
            mean[j] += point[j];
    }
    for (double &component : mean)
        component /= static_cast<double>(samples.size());

    double sum[3][3] = {};
    for (const Vec3 &point : samples)
    {
        const double delta[] = {point.x - mean[0], point.y - mean[1], point.z - mean[2]};
        for (int i = 0; i < 3; ++i)
        {
            for (int j = i; j < 3; ++j)
                sum[i][j] += delta[i] * delta[j];
        }
    }

    Matrix covariance;
    const double denominator = static_cast<double>(samples.size() - 1);
    for (int i = 0; i < 3; ++i)
    {
        for (int j = i; j < 3; ++j)
            covariance[4 * i + j] = covariance[4 * j + i] = static_cast<float>(sum[i][j] / denominator);
    }
    covariance[15] = 0.0f;
    return covariance;
}

struct EigenPair
{
    float value;
    Vec3 vector;
};

// PDF p. 87.
// The seed must have a component along the desired eigenvector.
inline EigenPair powerIteration(const Matrix &matrix, const Vec3 &seed,
                                int maxIterations = 64, float tolerance = 1.0e-6f)
{
    Vec3 v = seed.normalize();
    if (v.lengthSquared() == 0.0f || maxIterations <= 0 || !(tolerance > 0.0f))
        throw std::invalid_argument("Power iteration requires a nonzero seed and positive iteration limit and tolerance");

    Vec3 av = matrix.mulVec(v);
    for (int i = 0; i < maxIterations; ++i)
    {
        const float scale = std::hypot(av.x, av.y, av.z);
        if (scale == 0.0f)
            return {0.0f, v};

        const float eigenvalue = Dot(v, av) / v.lengthSquared();
        const Vec3 residual = av / scale - v * (eigenvalue / scale);
        if (residual.lengthSquared() <= SQ(tolerance))
            return {eigenvalue, v};

        v = av / scale;
        av = matrix.mulVec(v);
    }

    return {Dot(v, av) / v.lengthSquared(), v};
}

// Try each coordinate axis so an orthogonal initial seed cannot hide a principal axis.
inline EigenPair powerIteration(const Matrix &matrix)
{
    EigenPair result = powerIteration(matrix, Vec3(1, 0, 0));
    for (const Vec3 &seed : {Vec3(0, 1, 0), Vec3(0, 0, 1)})
    {
        const EigenPair candidate = powerIteration(matrix, seed);
        if (std::abs(candidate.value) > std::abs(result.value))
            result = candidate;
    }
    return result;
}

// PDF pp. 91-94. theta is measured from the up axis and phi from +X.
class SphericalCoordinates
{
public:
    enum class UpAxis
    {
        Z,
        Y
    };

    float theta;
    float phi;
    float r;

    SphericalCoordinates(float theta = 0.0f, float phi = 0.0f, float r = 1.0f)
        : theta(theta), phi(phi), r(r) {}

    static SphericalCoordinates fromCartesian(const Vec3 &vector, UpAxis up = UpAxis::Z)
    {
        const float r = std::hypot(vector.x, vector.y, vector.z);
        if (r == 0.0f)
            return SphericalCoordinates(0.0f, 0.0f, 0.0f);

        const float vertical = up == UpAxis::Z ? vector.z : vector.y;
        const float horizontal = up == UpAxis::Z ? vector.y : vector.z;
        const float theta = std::acos(std::clamp(vertical / r, -1.0f, 1.0f));
        float phi = std::atan2(horizontal, vector.x);
        if (phi < 0.0f)
            phi += 2.0f * std::numbers::pi_v<float>;

        return SphericalCoordinates(theta, phi, r);
    }

    Vec3 toCartesian(UpAxis up = UpAxis::Z) const
    {
        const float horizontal = r * std::sin(theta);
        const float vertical = r * std::cos(theta);
        const float x = horizontal * std::cos(phi);
        const float side = horizontal * std::sin(phi);
        return up == UpAxis::Z ? Vec3(x, side, vertical) : Vec3(x, vertical, side);
    }
};

// PDF pp. 97-114. q = d + ai + bj + ck.
class Quaternion
{
public:
    union
    {
        struct
        {
            float a;
            float b;
            float c;
            float d;
        };
        float q[4];
    };

    Quaternion() : q{0.0f, 0.0f, 0.0f, 1.0f} {}
    Quaternion(float a, float b, float c, float d) : q{a, b, c, d} {}

    Quaternion operator+(const Quaternion &other) const
    {
        return Quaternion(a + other.a, b + other.b, c + other.c, d + other.d);
    }

    Quaternion operator-() const { return Quaternion(-a, -b, -c, -d); }
    Quaternion operator*(float scale) const { return Quaternion(a * scale, b * scale, c * scale, d * scale); }
    Quaternion operator/(float scale) const { return Quaternion(a / scale, b / scale, c / scale, d / scale); }

    Quaternion operator*(const Quaternion &other) const
    {
        return Quaternion(d * other.a + a * other.d + b * other.c - c * other.b,
                          d * other.b - a * other.c + b * other.d + c * other.a,
                          d * other.c + a * other.b - b * other.a + c * other.d,
                          d * other.d - a * other.a - b * other.b - c * other.c);
    }

    float Dot(const Quaternion &other) const
    {
        return d * other.d + a * other.a + b * other.b + c * other.c;
    }

    float magnitudeSquared() const { return Dot(*this); }
    float magnitude() const { return sqrtf(magnitudeSquared()); }

    Quaternion normalize() const
    {
        const float length = magnitude();
        if (length == 0.0f)
            throw std::domain_error("Zero quaternion cannot be normalized");

        return *this / length;
    }

    Quaternion conjugate() const { return Quaternion(-a, -b, -c, d); }

    Quaternion inverse() const
    {
        // The denominator is the squared norm, since q * conjugate(q) = |q|^2.
        const float normSquared = magnitudeSquared();
        if (normSquared == 0.0f)
            throw std::domain_error("Zero quaternion has no inverse");

        return conjugate() / normSquared;
    }

    static Quaternion fromAxisAngle(const Vec3 &axis, float angle)
    {
        const Vec3 unitAxis = axis.normalize();
        if (unitAxis.lengthSquared() == 0.0f)
            throw std::domain_error("Axis-angle rotation requires a nonzero axis");

        const float halfAngle = angle / 2.0f;
        const float s = std::sin(halfAngle);
        return Quaternion(unitAxis.x * s, unitAxis.y * s, unitAxis.z * s, std::cos(halfAngle));
    }

    static Quaternion slerp(const Quaternion &first, const Quaternion &second, float t)
    {
        const Quaternion q1 = first.normalize();
        Quaternion q2 = second.normalize();
        float dot = q1.Dot(q2);
        if (dot < 0.0f)
        {
            q2 = -q2;
            dot = -dot;
        }

        if (dot > 0.9995f)
            return lerp(q1, q2, t).normalize();

        const float theta = std::acos(std::clamp(dot, 0.0f, 1.0f));
        const float sinTheta = std::sin(theta);
        return q1 * (std::sin(theta * (1.0f - t)) / sinTheta) + q2 * (std::sin(theta * t) / sinTheta);
    }

    // Both rotation methods take a unit quaternion.
    Vec3 rotate(const Vec3 &point) const
    {
        const Quaternion pure(point.x, point.y, point.z, 0.0f);
        const Quaternion rotated = *this * pure * conjugate();
        return Vec3(rotated.a, rotated.b, rotated.c);
    }

    // PDF p. 113.
    Matrix toMatrix() const
    {
        float aa = a * a, ab = a * b, ac = a * c;
        float bb = b * b, bc = b * c, cc = c * c;
        float da = d * a, db = d * b, dc = d * c;
        Matrix m;
        m[0] = 1 - 2 * (bb + cc);
        m[1] = 2 * (ab - dc);
        m[2] = 2 * (ac + db);
        m[3] = 0;
        m[4] = 2 * (ab + dc);
        m[5] = 1 - 2 * (aa + cc);
        m[6] = 2 * (bc - da);
        m[7] = 0;
        m[8] = 2 * (ac - db);
        m[9] = 2 * (bc + da);
        m[10] = 1 - 2 * (aa + bb);
        m[11] = 0;
        m[12] = m[13] = m[14] = 0;
        m[15] = 1;
        return m;
    }
};

// PDF pp. 115-118.
class Colour
{
public:
    float r;
    float g;
    float b;
    float a;

    Colour() : Colour(0.0f, 0.0f, 0.0f) {}
    Colour(float r, float g, float b, float a = 1.0f) : r(r), g(g), b(b), a(a) {}
    Colour(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255)
        : Colour(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f) {}

    Colour operator+(const Colour &colour) const
    {
        return Colour(r + colour.r, g + colour.g, b + colour.b, a + colour.a);
    }

    Colour operator*(const Colour &colour) const
    {
        return Colour(r * colour.r, g * colour.g, b * colour.b, a * colour.a);
    }

    Colour operator*(const float a) const
    {
        return Colour(r * a, g * a, b * a, this->a * a);
    }

    Colour operator/(const float a) const
    {
        return Colour(r / a, g / a, b / a, this->a / a);
    }
};
