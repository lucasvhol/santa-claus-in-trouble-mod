#pragma once
// v19.2: the game's camera as numbers (unit-tested; no game access). Row vectors: clip = p * view * projection.
#include <cmath>

namespace scit::rendering::cammath {

struct Mat { float m[16]; };

inline Mat Mul(const Mat& a, const Mat& b) {
    Mat r{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            for (int k = 0; k < 4; ++k) r.m[i * 4 + j] += a.m[i * 4 + k] * b.m[k * 4 + j];
    return r;
}

// The camera's place in the world as the game hands it to the renderer: right, up, ahead, position (3 floats each).
inline bool LookAt(const float eye[3], const float at[3], float place[12]) {
    float zx = at[0] - eye[0], zy = at[1] - eye[1], zz = at[2] - eye[2];
    const float zl = std::sqrt(zx * zx + zy * zy + zz * zz);
    if (!(zl > 0.05f) || !std::isfinite(zl)) return false;
    zx /= zl; zy /= zl; zz /= zl;
    float xx = zz, xz = -zx;             // (0, 1, 0) x ahead
    const float xl = std::sqrt(xx * xx + xz * xz);
    if (xl < 1e-4f) return false;        // straight up or down
    xx /= xl; xz /= xl;
    const float p[12] = { xx, 0.f, xz, zy * xz, zz * xx - zx * xz, -zy * xx, zx, zy, zz, eye[0], eye[1], eye[2] };
    for (int i = 0; i < 12; ++i) place[i] = p[i];
    return true;
}

// That place turned around: world -> camera.
inline Mat View(const float p[12]) {
    Mat v{};
    for (int axis = 0; axis < 3; ++axis) {
        const float* a = p + axis * 3;
        for (int i = 0; i < 3; ++i) v.m[i * 4 + axis] = a[i];
        v.m[12 + axis] = -(a[0] * p[9] + a[1] * p[10] + a[2] * p[11]);
    }
    v.m[15] = 1.f;
    return v;
}

// The game's projection (0x50FF30): the camera's FOV value is twice the vertical angle, so a quarter of it goes
// into the tangent.
inline Mat Projection(float fov, float aspect, float zNear = 0.1f, float zFar = 1000.f) {
    Mat q{};
    q.m[5] = 1.f / std::tan(fov * 0.25f);
    q.m[0] = q.m[5] / aspect;
    q.m[10] = zFar / (zFar - zNear);
    q.m[11] = 1.f;
    q.m[14] = -q.m[10] * zNear;
    return q;
}

// v102: the world as a picture `tanHalf` high (its half, as a tangent) and `aspect` as wide sees it: x to the right, y up,
// z ahead, in metres; three rows of four. Drawn with that same lens, everything lies exactly where the game draws it.
inline bool ViewSpace(const Mat& vp, const Mat& proj, float aspect, float tanHalf, float (&m)[3][4]) {
    if (!(std::fabs(proj.m[11]) > 1e-4f)) return false;
    const float s = 1.f / std::fabs(proj.m[11]);
    for (int j = 0; j < 4; ++j) {
        m[0][j] = vp.m[j * 4] * aspect * tanHalf * s;
        m[1][j] = vp.m[j * 4 + 1] * tanHalf * s;
        m[2][j] = vp.m[j * 4 + 3] * s;
    }
    return true;
}

// World point -> pixel of a W x H picture. False behind the camera.
inline bool ToScreen(const Mat& vp, const float p[3], float W, float H, float& x, float& y, bool* onScreen) {
    float c[4];
    for (int j = 0; j < 4; ++j) c[j] = p[0] * vp.m[j] + p[1] * vp.m[4 + j] + p[2] * vp.m[8 + j] + vp.m[12 + j];
    if (!std::isfinite(c[0] + c[1] + c[3]) || c[3] < 0.05f) return false;
    const float nx = c[0] / c[3], ny = c[1] / c[3];
    x = (nx * 0.5f + 0.5f) * W;
    y = (0.5f - ny * 0.5f) * H;
    if (onScreen) *onScreen = nx >= -1.f && nx <= 1.f && ny >= -1.f && ny <= 1.f;
    return true;
}

} // namespace scit::rendering::cammath
