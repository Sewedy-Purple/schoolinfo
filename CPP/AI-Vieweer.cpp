#include "framework.h"
#include "AI-Vieweer.h"

#include <vector>
#include <string>
#include <cmath>
#include <random>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <algorithm>
#include <thread>
#include <atomic>
#include <mutex>

#ifdef IN
#undef IN
#endif
#ifdef OUT
#undef OUT
#endif
#ifdef V
#undef V
#endif
#ifdef H1
#undef H1
#endif
#ifdef H2
#undef H2
#endif
#ifdef H3
#undef H3
#endif
#ifdef H4
#undef H4
#endif
#ifdef HV
#undef HV
#endif
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

#ifdef USE_CUDA
#include <cuda_runtime.h>
#pragma comment(lib, "cudart.lib")
#endif

static const int V = 32;
static const int IN = 32;
static const int H1 = 16;
static const int E1W = 16;
static const int E2W = 8;
static const int H2 = E1W + E2W;
static const int H3 = E1W + E2W;
static const int H4 = 8;
static const int HV = 16;
static const int OUT = 32;

#define MAX_LOADSTRING 100
#define IDC_INPUT_EDIT  2001
#define IDC_SUBMIT_BTN  2002

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

struct Mat {
    int r, c;
    std::vector<float> w, g, m, v;
    Mat() : r(0), c(0) {}
    Mat(int r_, int c_) : r(r_), c(c_),
        w((size_t)r_* c_, 0.f), g((size_t)r_* c_, 0.f),
        m((size_t)r_* c_, 0.f), v((size_t)r_* c_, 0.f) {
    }
    float& at(int i, int j) { return w[(size_t)i * c + j]; }
    const float& at(int i, int j) const { return w[(size_t)i * c + j]; }
    int n() const { return r * c; }
};

struct Vec {
    int cnt;
    std::vector<float> w, g, m, v;
    Vec() : cnt(0) {}
    Vec(int n_) : cnt(n_), w((size_t)n_, 0.f), g((size_t)n_, 0.f),
        m((size_t)n_, 0.f), v((size_t)n_, 0.f) {
    }
    int n() const { return cnt; }
};

struct Net {
    Mat W1;   Vec b1;
    Mat We1;  Vec be1;
    Mat We2;  Vec be2;
    Mat Wr2;  Vec br2;
    Mat Wf1;  Vec bf1;
    Mat Wf2;  Vec bf2;
    Mat Wr3;  Vec br3;
    Mat W4;   Vec b4;
    Mat Wv;   Vec bv;
    Mat Wo;   Vec bo;
    Mat Wpad; Vec bpad;

    Net() :
        W1(IN, H1), b1(H1),
        We1(H1, E1W), be1(E1W),
        We2(H1, E2W), be2(E2W),
        Wr2(H1, 2), br2(2),
        Wf1(H2, E1W), bf1(E1W),
        Wf2(H2, E2W), bf2(E2W),
        Wr3(H2, 2), br3(2),
        W4(H3, H4), b4(H4),
        Wv(H4, HV), bv(HV),
        Wo(HV, OUT), bo(OUT),
        Wpad(HV, OUT), bpad(OUT) {
    }

    int paramCount() const {
        return W1.n() + b1.n() + We1.n() + be1.n() + We2.n() + be2.n()
            + Wr2.n() + br2.n() + Wf1.n() + bf1.n() + Wf2.n() + bf2.n()
            + Wr3.n() + br3.n() + W4.n() + b4.n() + Wv.n() + bv.n()
            + Wo.n() + bo.n() + Wpad.n() + bpad.n();
    }
    void init(std::mt19937& rng);
    void zeroGrad();
    void adamStep(float lr, int t);
};

struct Cache {
    float x[V];
    float z1[H1], h1[H1];
    float r2[2];
    int   pick2;
    float gate2;
    float e1[E1W], e2[E2W], h2[H2];
    float r3[2];
    int   pick3;
    float gate3;
    float f1[E1W], f2[E2W], h3[H3];
    float z4[H4], h4[H4];
    float zv[HV], hv[HV];
    float logits[OUT], probs[OUT];
    int   target;

    Cache() : pick2(0), gate2(0.f), pick3(0), gate3(0.f), target(0) {
        std::memset(x, 0, sizeof(x));
        std::memset(z1, 0, sizeof(z1));
        std::memset(h1, 0, sizeof(h1));
        std::memset(r2, 0, sizeof(r2));
        std::memset(e1, 0, sizeof(e1));
        std::memset(e2, 0, sizeof(e2));
        std::memset(h2, 0, sizeof(h2));
        std::memset(r3, 0, sizeof(r3));
        std::memset(f1, 0, sizeof(f1));
        std::memset(f2, 0, sizeof(f2));
        std::memset(h3, 0, sizeof(h3));
        std::memset(z4, 0, sizeof(z4));
        std::memset(h4, 0, sizeof(h4));
        std::memset(zv, 0, sizeof(zv));
        std::memset(hv, 0, sizeof(hv));
        std::memset(logits, 0, sizeof(logits));
        std::memset(probs, 0, sizeof(probs));
    }
};

static inline float relu(float x) { return x > 0.f ? x : 0.f; }
static inline float drelu(float x) { return x > 0.f ? 1.f : 0.f; }

static void softmax2(float a, float b, float& pa, float& pb) {
    float m = a > b ? a : b;
    float ea = std::exp(a - m);
    float eb = std::exp(b - m);
    float s = ea + eb;
    pa = ea / s;
    pb = eb / s;
}

static void softmaxN(const float* z, int K, float* p) {
    float m = z[0];
    for (int i = 1; i < K; i++) if (z[i] > m) m = z[i];
    float s = 0.f;
    for (int i = 0; i < K; i++) { p[i] = std::exp(z[i] - m); s += p[i]; }
    for (int i = 0; i < K; i++) p[i] /= s;
}

void Net::init(std::mt19937& rng) {
    std::normal_distribution<float> d(0.f, 0.5f);
    auto fm = [&](Mat& M) { for (size_t k = 0; k < M.w.size(); k++) M.w[k] = d(rng); };
    auto fv = [&](Vec& Vv) { for (size_t k = 0; k < Vv.w.size(); k++) Vv.w[k] = 0.f; };
    fm(W1); fv(b1);
    fm(We1); fv(be1); fm(We2); fv(be2); fm(Wr2); fv(br2);
    fm(Wf1); fv(bf1); fm(Wf2); fv(bf2); fm(Wr3); fv(br3);
    fm(W4); fv(b4); fm(Wv); fv(bv); fm(Wo); fv(bo);
    for (size_t k = 0; k < Wpad.w.size(); k++) Wpad.w[k] = 0.f;
    for (size_t k = 0; k < bpad.w.size(); k++) bpad.w[k] = 0.f;
}

void Net::zeroGrad() {
    auto M = [&](Mat& X) { std::fill(X.g.begin(), X.g.end(), 0.f); };
    auto Vv = [&](Vec& X) { std::fill(X.g.begin(), X.g.end(), 0.f); };
    M(W1); Vv(b1); M(We1); Vv(be1); M(We2); Vv(be2); M(Wr2); Vv(br2);
    M(Wf1); Vv(bf1); M(Wf2); Vv(bf2); M(Wr3); Vv(br3);
    M(W4); Vv(b4); M(Wv); Vv(bv); M(Wo); Vv(bo);
}

static inline void adam(float& w, float& g, float& m, float& v, float lr, int t) {
    const float b1 = 0.9f;
    const float b2 = 0.999f;
    const float eps = 1e-8f;
    m = b1 * m + (1.f - b1) * g;
    v = b2 * v + (1.f - b2) * g * g;
    float mh = m / (1.f - std::pow(b1, (float)t));
    float vh = v / (1.f - std::pow(b2, (float)t));
    w -= lr * mh / (std::sqrt(vh) + eps);
}

void Net::adamStep(float lr, int t) {
    auto M = [&](Mat& X) { for (int k = 0; k < X.n(); k++) adam(X.w[k], X.g[k], X.m[k], X.v[k], lr, t); };
    auto Vv = [&](Vec& X) { for (int k = 0; k < X.n(); k++) adam(X.w[k], X.g[k], X.m[k], X.v[k], lr, t); };
    M(W1); Vv(b1); M(We1); Vv(be1); M(We2); Vv(be2); M(Wr2); Vv(br2);
    M(Wf1); Vv(bf1); M(Wf2); Vv(bf2); M(Wr3); Vv(br3);
    M(W4); Vv(b4); M(Wv); Vv(bv); M(Wo); Vv(bo);
}

// ---------- CUDA path (optional, guarded) ----------
#ifdef USE_CUDA
struct CudaNet {
    float* d_W1; float* d_b1;
    float* d_We1; float* d_be1; float* d_We2; float* d_be2;
    float* d_Wr2; float* d_br2;
    float* d_Wf1; float* d_bf1; float* d_Wf2; float* d_bf2;
    float* d_Wr3; float* d_br3;
    float* d_W4; float* d_b4;
    float* d_Wv; float* d_bv;
    float* d_Wo; float* d_bo;

    float* d_W1g; float* d_b1g;
    float* d_We1g; float* d_be1g; float* d_We2g; float* d_be2g;
    float* d_Wr2g; float* d_br2g;
    float* d_Wf1g; float* d_bf1g; float* d_Wf2g; float* d_bf2g;
    float* d_Wr3g; float* d_br3g;
    float* d_W4g; float* d_b4g;
    float* d_Wvg; float* d_bvg;
    float* d_Wog; float* d_bog;

    float* d_x;
    float* d_z1; float* d_h1;
    float* d_r2;
    float* d_e1; float* d_e2; float* d_h2;
    float* d_r3;
    float* d_f1; float* d_f2; float* d_h3;
    float* d_z4; float* d_h4;
    float* d_zv; float* d_hv;
    float* d_logits; float* d_probs;
    int* d_pick2; float* d_gate2;
    int* d_pick3; float* d_gate3;
    int    target;

    bool ok;

    CudaNet() : ok(false),
        d_W1(nullptr), d_b1(nullptr), d_We1(nullptr), d_be1(nullptr),
        d_We2(nullptr), d_be2(nullptr), d_Wr2(nullptr), d_br2(nullptr),
        d_Wf1(nullptr), d_bf1(nullptr), d_Wf2(nullptr), d_bf2(nullptr),
        d_Wr3(nullptr), d_br3(nullptr), d_W4(nullptr), d_b4(nullptr),
        d_Wv(nullptr), d_bv(nullptr), d_Wo(nullptr), d_bo(nullptr),
        d_W1g(nullptr), d_b1g(nullptr), d_We1g(nullptr), d_be1g(nullptr),
        d_We2g(nullptr), d_be2g(nullptr), d_Wr2g(nullptr), d_br2g(nullptr),
        d_Wf1g(nullptr), d_bf1g(nullptr), d_Wf2g(nullptr), d_bf2g(nullptr),
        d_Wr3g(nullptr), d_br3g(nullptr), d_W4g(nullptr), d_b4g(nullptr),
        d_Wvg(nullptr), d_bvg(nullptr), d_Wog(nullptr), d_bog(nullptr),
        d_x(nullptr), d_z1(nullptr), d_h1(nullptr), d_r2(nullptr),
        d_e1(nullptr), d_e2(nullptr), d_h2(nullptr), d_r3(nullptr),
        d_f1(nullptr), d_f2(nullptr), d_h3(nullptr), d_z4(nullptr),
        d_h4(nullptr), d_zv(nullptr), d_hv(nullptr),
        d_logits(nullptr), d_probs(nullptr),
        d_pick2(nullptr), d_gate2(nullptr), d_pick3(nullptr), d_gate3(nullptr),
        target(0) {
    }

    void alloc(int r, int c, float** d, float** dg) {
        cudaMalloc((void**)d, (size_t)r * c * sizeof(float));
        cudaMalloc((void**)dg, (size_t)r * c * sizeof(float));
    }
    void allocV(int n, float** d, float** dg) {
        cudaMalloc((void**)d, (size_t)n * sizeof(float));
        cudaMalloc((void**)dg, (size_t)n * sizeof(float));
    }
    bool initFrom(Net& n) {
        cudaError_t e = cudaSuccess;
        e = cudaMalloc((void**)&d_x, (size_t)V * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_z1, (size_t)H1 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_h1, (size_t)H1 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_r2, (size_t)2 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_e1, (size_t)E1W * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_e2, (size_t)E2W * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_h2, (size_t)H2 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_r3, (size_t)2 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_f1, (size_t)E1W * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_f2, (size_t)E2W * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_h3, (size_t)H3 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_z4, (size_t)H4 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_h4, (size_t)H4 * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_zv, (size_t)HV * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_hv, (size_t)HV * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_logits, (size_t)OUT * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_probs, (size_t)OUT * sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_pick2, sizeof(int)); if (e) return false;
        e = cudaMalloc((void**)&d_pick3, sizeof(int)); if (e) return false;
        e = cudaMalloc((void**)&d_gate2, sizeof(float)); if (e) return false;
        e = cudaMalloc((void**)&d_gate3, sizeof(float)); if (e) return false;

        alloc(n.W1.r, n.W1.c, &d_W1, &d_W1g); allocV(n.b1.cnt, &d_b1, &d_b1g);
        alloc(n.We1.r, n.We1.c, &d_We1, &d_We1g); allocV(n.be1.cnt, &d_be1, &d_be1g);
        alloc(n.We2.r, n.We2.c, &d_We2, &d_We2g); allocV(n.be2.cnt, &d_be2, &d_be2g);
        alloc(n.Wr2.r, n.Wr2.c, &d_Wr2, &d_Wr2g); allocV(n.br2.cnt, &d_br2, &d_br2g);
        alloc(n.Wf1.r, n.Wf1.c, &d_Wf1, &d_Wf1g); allocV(n.bf1.cnt, &d_bf1, &d_bf1g);
        alloc(n.Wf2.r, n.Wf2.c, &d_Wf2, &d_Wf2g); allocV(n.bf2.cnt, &d_bf2, &d_bf2g);
        alloc(n.Wr3.r, n.Wr3.c, &d_Wr3, &d_Wr3g); allocV(n.br3.cnt, &d_br3, &d_br3g);
        alloc(n.W4.r, n.W4.c, &d_W4, &d_W4g); allocV(n.b4.cnt, &d_b4, &d_b4g);
        alloc(n.Wv.r, n.Wv.c, &d_Wv, &d_Wvg); allocV(n.bv.cnt, &d_bv, &d_bvg);
        alloc(n.Wo.r, n.Wo.c, &d_Wo, &d_Wog); allocV(n.bo.cnt, &d_bo, &d_bog);

        cudaMemcpy(d_W1, n.W1.w.data(), n.W1.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_b1, n.b1.w.data(), n.b1.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_We1, n.We1.w.data(), n.We1.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_be1, n.be1.w.data(), n.be1.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_We2, n.We2.w.data(), n.We2.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_be2, n.be2.w.data(), n.be2.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_Wr2, n.Wr2.w.data(), n.Wr2.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_br2, n.br2.w.data(), n.br2.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_Wf1, n.Wf1.w.data(), n.Wf1.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_bf1, n.bf1.w.data(), n.bf1.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_Wf2, n.Wf2.w.data(), n.Wf2.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_bf2, n.bf2.w.data(), n.bf2.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_Wr3, n.Wr3.w.data(), n.Wr3.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_br3, n.br3.w.data(), n.br3.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_W4, n.W4.w.data(), n.W4.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_b4, n.b4.w.data(), n.b4.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_Wv, n.Wv.w.data(), n.Wv.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_bv, n.bv.w.data(), n.bv.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_Wo, n.Wo.w.data(), n.Wo.w.size() * sizeof(float), cudaMemcpyHostToDevice);
        cudaMemcpy(d_bo, n.bo.w.data(), n.bo.w.size() * sizeof(float), cudaMemcpyHostToDevice);

        ok = true;
        return true;
    }
    ~CudaNet() {
        cudaFree(d_W1); cudaFree(d_b1);
        cudaFree(d_We1); cudaFree(d_be1); cudaFree(d_We2); cudaFree(d_be2);
        cudaFree(d_Wr2); cudaFree(d_br2);
        cudaFree(d_Wf1); cudaFree(d_bf1); cudaFree(d_Wf2); cudaFree(d_bf2);
        cudaFree(d_Wr3); cudaFree(d_br3);
        cudaFree(d_W4); cudaFree(d_b4);
        cudaFree(d_Wv); cudaFree(d_bv);
        cudaFree(d_Wo); cudaFree(d_bo);
        cudaFree(d_W1g); cudaFree(d_b1g);
        cudaFree(d_We1g); cudaFree(d_be1g); cudaFree(d_We2g); cudaFree(d_be2g);
        cudaFree(d_Wr2g); cudaFree(d_br2g);
        cudaFree(d_Wf1g); cudaFree(d_bf1g); cudaFree(d_Wf2g); cudaFree(d_bf2g);
        cudaFree(d_Wr3g); cudaFree(d_br3g);
        cudaFree(d_W4g); cudaFree(d_b4g);
        cudaFree(d_Wvg); cudaFree(d_bvg);
        cudaFree(d_Wog); cudaFree(d_bog);
        cudaFree(d_x); cudaFree(d_z1); cudaFree(d_h1);
        cudaFree(d_r2);
        cudaFree(d_e1); cudaFree(d_e2); cudaFree(d_h2);
        cudaFree(d_r3);
        cudaFree(d_f1); cudaFree(d_f2); cudaFree(d_h3);
        cudaFree(d_z4); cudaFree(d_h4);
        cudaFree(d_zv); cudaFree(d_hv);
        cudaFree(d_logits); cudaFree(d_probs);
        cudaFree(d_pick2); cudaFree(d_gate2);
        cudaFree(d_pick3); cudaFree(d_gate3);
    }
};
#endif

static void forward(Net& n, const float* x, Cache& c, int target) {
    for (int i = 0; i < V; i++) c.x[i] = x[i];
    for (int j = 0; j < H1; j++) {
        float s = n.b1.w[j];
        for (int i = 0; i < IN; i++) s += c.x[i] * n.W1.at(i, j);
        c.z1[j] = s;
        c.h1[j] = relu(s);
    }
    for (int k = 0; k < 2; k++) {
        float s = n.br2.w[k];
        for (int i = 0; i < H1; i++) s += c.h1[i] * n.Wr2.at(i, k);
        c.r2[k] = s;
    }
    {
        float p0 = 0.f, p1 = 0.f;
        softmax2(c.r2[0], c.r2[1], p0, p1);
        c.pick2 = (p0 >= p1) ? 0 : 1;
        c.gate2 = c.pick2 == 0 ? p0 : p1;
    }
    for (int j = 0; j < E1W; j++) {
        float s = n.be1.w[j];
        for (int i = 0; i < H1; i++) s += c.h1[i] * n.We1.at(i, j);
        c.e1[j] = relu(s);
    }
    for (int j = 0; j < E2W; j++) {
        float s = n.be2.w[j];
        for (int i = 0; i < H1; i++) s += c.h1[i] * n.We2.at(i, j);
        c.e2[j] = relu(s);
    }
    for (int j = 0; j < E1W; j++) c.h2[j] = c.pick2 == 0 ? c.e1[j] * c.gate2 : 0.f;
    for (int j = 0; j < E2W; j++) c.h2[E1W + j] = c.pick2 == 1 ? c.e2[j] * c.gate2 : 0.f;
    for (int k = 0; k < 2; k++) {
        float s = n.br3.w[k];
        for (int i = 0; i < H2; i++) s += c.h2[i] * n.Wr3.at(i, k);
        c.r3[k] = s;
    }
    {
        float p0 = 0.f, p1 = 0.f;
        softmax2(c.r3[0], c.r3[1], p0, p1);
        c.pick3 = (p0 >= p1) ? 0 : 1;
        c.gate3 = c.pick3 == 0 ? p0 : p1;
    }
    for (int j = 0; j < E1W; j++) {
        float s = n.bf1.w[j];
        for (int i = 0; i < H2; i++) s += c.h2[i] * n.Wf1.at(i, j);
        c.f1[j] = relu(s);
    }
    for (int j = 0; j < E2W; j++) {
        float s = n.bf2.w[j];
        for (int i = 0; i < H2; i++) s += c.h2[i] * n.Wf2.at(i, j);
        c.f2[j] = relu(s);
    }
    for (int j = 0; j < E1W; j++) c.h3[j] = c.pick3 == 0 ? c.f1[j] * c.gate3 : 0.f;
    for (int j = 0; j < E2W; j++) c.h3[E1W + j] = c.pick3 == 1 ? c.f2[j] * c.gate3 : 0.f;
    for (int j = 0; j < H4; j++) {
        float s = n.b4.w[j];
        for (int i = 0; i < H3; i++) s += c.h3[i] * n.W4.at(i, j);
        c.z4[j] = s;
        c.h4[j] = relu(s);
    }
    for (int j = 0; j < HV; j++) {
        float s = n.bv.w[j];
        for (int i = 0; i < H4; i++) s += c.h4[i] * n.Wv.at(i, j);
        c.zv[j] = s;
        c.hv[j] = relu(s);
    }
    for (int j = 0; j < OUT; j++) {
        float s = n.bo.w[j];
        for (int i = 0; i < HV; i++) s += c.hv[i] * n.Wo.at(i, j);
        c.logits[j] = s;
    }
    softmaxN(c.logits, OUT, c.probs);
    c.target = target;
}

static float backward(Net& n, Cache& c) {
    n.zeroGrad();
    float loss = -std::log(std::max(c.probs[c.target], 1e-9f));
    float dlog[OUT];
    for (int i = 0; i < OUT; i++) dlog[i] = c.probs[i] - (i == c.target ? 1.f : 0.f);
    float dhv[HV];
    for (int i = 0; i < HV; i++) dhv[i] = 0.f;
    for (int i = 0; i < HV; i++) {
        for (int j = 0; j < OUT; j++) {
            n.Wo.g[(size_t)i * OUT + j] += c.hv[i] * dlog[j];
            dhv[i] += n.Wo.at(i, j) * dlog[j];
        }
    }
    for (int j = 0; j < OUT; j++) n.bo.g[j] += dlog[j];
    float dzv[HV];
    for (int i = 0; i < HV; i++) dzv[i] = dhv[i] * drelu(c.zv[i]);
    float dh4[H4];
    for (int i = 0; i < H4; i++) dh4[i] = 0.f;
    for (int i = 0; i < H4; i++) {
        for (int j = 0; j < HV; j++) {
            n.Wv.g[(size_t)i * HV + j] += c.h4[i] * dzv[j];
            dh4[i] += n.Wv.at(i, j) * dzv[j];
        }
    }
    for (int j = 0; j < HV; j++) n.bv.g[j] += dzv[j];
    float dz4[H4];
    for (int i = 0; i < H4; i++) dz4[i] = dh4[i] * drelu(c.z4[i]);
    float dh3[H3];
    for (int i = 0; i < H3; i++) dh3[i] = 0.f;
    for (int i = 0; i < H3; i++) {
        for (int j = 0; j < H4; j++) {
            n.W4.g[(size_t)i * H4 + j] += c.h3[i] * dz4[j];
            dh3[i] += n.W4.at(i, j) * dz4[j];
        }
    }
    for (int j = 0; j < H4; j++) n.b4.g[j] += dz4[j];
    float df1[E1W], df2[E2W];
    for (int j = 0; j < E1W; j++) df1[j] = c.pick3 == 0 ? dh3[j] * c.gate3 * drelu(c.f1[j]) : 0.f;
    for (int j = 0; j < E2W; j++) df2[j] = c.pick3 == 1 ? dh3[E1W + j] * c.gate3 * drelu(c.f2[j]) : 0.f;
    float dh2[H2];
    for (int i = 0; i < H2; i++) dh2[i] = 0.f;
    for (int i = 0; i < H2; i++) {
        for (int j = 0; j < E1W; j++) {
            n.Wf1.g[(size_t)i * E1W + j] += c.h2[i] * df1[j];
            dh2[i] += n.Wf1.at(i, j) * df1[j];
        }
    }
    for (int j = 0; j < E1W; j++) n.bf1.g[j] += df1[j];
    for (int i = 0; i < H2; i++) {
        for (int j = 0; j < E2W; j++) {
            n.Wf2.g[(size_t)i * E2W + j] += c.h2[i] * df2[j];
            dh2[i] += n.Wf2.at(i, j) * df2[j];
        }
    }
    for (int j = 0; j < E2W; j++) n.bf2.g[j] += df2[j];
    float de1[E1W], de2[E2W];
    for (int j = 0; j < E1W; j++) de1[j] = c.pick2 == 0 ? dh2[j] * c.gate2 * drelu(c.e1[j]) : 0.f;
    for (int j = 0; j < E2W; j++) de2[j] = c.pick2 == 1 ? dh2[E1W + j] * c.gate2 * drelu(c.e2[j]) : 0.f;
    float dh1[H1];
    for (int i = 0; i < H1; i++) dh1[i] = 0.f;
    for (int i = 0; i < H1; i++) {
        for (int j = 0; j < E1W; j++) {
            n.We1.g[(size_t)i * E1W + j] += c.h1[i] * de1[j];
            dh1[i] += n.We1.at(i, j) * de1[j];
        }
    }
    for (int j = 0; j < E1W; j++) n.be1.g[j] += de1[j];
    for (int i = 0; i < H1; i++) {
        for (int j = 0; j < E2W; j++) {
            n.We2.g[(size_t)i * E2W + j] += c.h1[i] * de2[j];
            dh1[i] += n.We2.at(i, j) * de2[j];
        }
    }
    for (int j = 0; j < E2W; j++) n.be2.g[j] += de2[j];
    float dz1[H1];
    for (int i = 0; i < H1; i++) dz1[i] = dh1[i] * drelu(c.z1[i]);
    for (int i = 0; i < IN; i++) {
        for (int j = 0; j < H1; j++) {
            n.W1.g[(size_t)i * H1 + j] += c.x[i] * dz1[j];
        }
    }
    for (int j = 0; j < H1; j++) n.b1.g[j] += dz1[j];
    return loss;
}

struct Trainer {
    Net net;
    Cache cache;
    std::mt19937 rng;
    std::string corpus;
    int pos;
    int step;
    int epoch;
    float lastLoss;
    float lossEMA;
    std::vector<float> lossHistory;
    std::vector<std::string> log;
    std::string lastSample;
    bool converged;
    std::string userSentence;
    bool hasUserSentence;

    Trainer() :
        net(), cache(), rng(12345),
        pos(0), step(0), epoch(0),
        lastLoss(0.f), lossEMA(0.f), converged(false),
        hasUserSentence(false) {
        net.init(rng);
        log.push_back("init params=" + std::to_string(net.paramCount()));
        log.push_back("waiting for user sentence...");
    }

    void setUserSentence(const std::string& s) {
        userSentence = s;
        hasUserSentence = true;
        corpus = userSentence;
        pos = 0;
        step = 0;
        epoch = 0;
        lossEMA = 0.f;
        converged = false;
        lossHistory.clear();
        log.clear();
        log.push_back("user sentence: " + s);
        log.push_back("training begins.");
    }

    static int ch2id(char c) {
        if (c >= 'a' && c <= 'z') return c - 'a';
        if (c == ' ') return 26;
        if (c == '.') return 27;
        if (c == '?') return 28;
        if (c == ',') return 29;
        if (c == '<') return 30;
        return 31;
    }
    static char id2ch(int i) {
        const char* m = "abcdefghijklmnopqrstuvwxyz .?,<>";
        return (i >= 0 && i < V) ? m[i] : ' ';
    }

    void tick() {
        if (!hasUserSentence) return;
        if (converged) return;
        if ((int)corpus.size() < 2) return;
        int L = (int)corpus.size() - 1;
        if (pos >= L) { pos = 0; epoch++; }
        int start = pos % L;
        pos++;
        float x[V];
        for (int i = 0; i < V; i++) x[i] = 0.f;
        x[ch2id(corpus[(size_t)start])] = 1.f;
        int target = ch2id(corpus[(size_t)start + 1]);
        forward(net, x, cache, target);
        lastLoss = backward(net, cache);
        net.adamStep(0.05f, ++step);
        if (lossEMA == 0.f) lossEMA = lastLoss;
        else lossEMA = 0.99f * lossEMA + 0.01f * lastLoss;
        lossHistory.push_back(lastLoss);
        if (lossHistory.size() > 800) lossHistory.erase(lossHistory.begin());
        if (step % 200 == 0) {
            lastSample = sample(24);
            log.push_back("step " + std::to_string(step) +
                " loss=" + fmt(lastLoss) +
                " ema=" + fmt(lossEMA) +
                " sample=\"" + lastSample + "\"");
            if (log.size() > 40) log.erase(log.begin());
        }
        if (lossEMA < 0.05f && step > 500) {
            converged = true;
            log.push_back("CONVERGED at step " + std::to_string(step));
        }
    }

    std::string sample(int n) {
        std::string out;
        int cur = ch2id('t');
        float x[V];
        Cache c;
        for (int k = 0; k < n; k++) {
            for (int i = 0; i < V; i++) x[i] = 0.f;
            x[cur] = 1.f;
            forward(net, x, c, 0);
            int best = 0;
            for (int i = 1; i < OUT; i++) if (c.probs[i] > c.probs[best]) best = i;
            out.push_back(id2ch(best));
            cur = best;
        }
        return out;
    }

    // per-position guess: for each char in userSentence, what does the model
    // predict next, and with what confidence. Shows learning progress.
    std::string guessReport() {
        if (!hasUserSentence) return "(waiting)";
        std::string out;
        float x[V];
        Cache c;
        int n = (int)userSentence.size();
        if (n > 48) n = 48;
        for (int k = 0; k < n - 1; k++) {
            for (int i = 0; i < V; i++) x[i] = 0.f;
            int cur = ch2id(userSentence[(size_t)k]);
            x[cur] = 1.f;
            forward(net, x, c, 0);
            int best = 0;
            for (int i = 1; i < OUT; i++) if (c.probs[i] > c.probs[best]) best = i;
            char want = userSentence[(size_t)k + 1];
            char got = id2ch(best);
            out.push_back(userSentence[(size_t)k]);
            out.push_back('>');
            out.push_back(got);
            out.push_back(want == got ? '+' : '-');
            if (k % 8 == 7) out.push_back('\n');
            else out.push_back(' ');
        }
        return out;
    }

    static std::string fmt(float v) {
        char b[32];
        snprintf(b, sizeof(b), "%.5f", v);
        return std::string(b);
    }
};

static Trainer* g_trainer = nullptr;
static std::thread g_worker;
static std::atomic<bool> g_stopWorker(false);
static std::mutex g_trainerMutex;
static bool g_running = true;
static int  g_tickMs = 1;
static HDC  g_memDC = nullptr;
static HBITMAP g_memBmp = nullptr;
static int  g_memW = 0;
static int  g_memH = 0;
static HFONT g_fontMono = nullptr;
static HFONT g_fontUI = nullptr;
static HWND g_hEditInput = nullptr;
static HWND g_hBtnSubmit = nullptr;
static std::wstring g_guessText;
static std::mutex g_guessMutex;

ATOM MyRegisterClass(HINSTANCE);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);

static void ensureFonts() {
    if (!g_fontMono) {
        g_fontMono = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            FIXED_PITCH | FF_MODERN, L"Consolas");
    }
    if (!g_fontUI) {
        g_fontUI = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, ANSI_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    }
}

static void ensureBackbuffer(HWND hWnd, int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (g_memDC && g_memW == w && g_memH == h) return;
    HDC hdc = GetDC(hWnd);
    if (g_memDC) { DeleteDC(g_memDC); g_memDC = nullptr; }
    if (g_memBmp) { DeleteObject(g_memBmp); g_memBmp = nullptr; }
    g_memDC = CreateCompatibleDC(hdc);
    g_memBmp = CreateCompatibleBitmap(hdc, w, h);
    SelectObject(g_memDC, g_memBmp);
    ReleaseDC(hWnd, hdc);
    g_memW = w;
    g_memH = h;
}

struct Painter {
    HDC dc;
    int x, y;
    int lineH;
    void set(int X, int Y, int LH) { x = X; y = Y; lineH = LH; }
    void line(const std::wstring& s) { TextOutW(dc, x, y, s.c_str(), (int)s.size()); y += lineH; }
    void sep() { y += lineH / 2; }
};

static std::wstring wf(float v) {
    wchar_t b[40];
    swprintf_s(b, 40, L"% .4f", v);
    return std::wstring(b);
}
static std::wstring wi(int v) { return std::to_wstring(v); }
static std::wstring ws(const std::string& s) {
    std::wstring w;
    w.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) w.push_back((wchar_t)s[i]);
    return w;
}

static void drawWeightGrid(HDC dc, int px, int py, int pw, int ph, Trainer& t) {
    struct Ref { int rows, cols; const std::vector<float>* w; const char* name; };
    std::vector<Ref> refs;
    auto addM = [&](const Mat& M, const char* nm) { Ref r; r.rows = M.r; r.cols = M.c; r.w = &M.w; r.name = nm; refs.push_back(r); };
    auto addV = [&](const Vec& Vv, const char* nm) { Ref r; r.rows = 1; r.cols = Vv.cnt; r.w = &Vv.w; r.name = nm; refs.push_back(r); };
    addM(t.net.W1, "W1"); addV(t.net.b1, "b1");
    addM(t.net.We1, "We1"); addV(t.net.be1, "be1");
    addM(t.net.We2, "We2"); addV(t.net.be2, "be2");
    addM(t.net.Wr2, "Wr2"); addV(t.net.br2, "br2");
    addM(t.net.Wf1, "Wf1"); addV(t.net.bf1, "bf1");
    addM(t.net.Wf2, "Wf2"); addV(t.net.bf2, "bf2");
    addM(t.net.Wr3, "Wr3"); addV(t.net.br3, "br3");
    addM(t.net.W4, "W4"); addV(t.net.b4, "b4");
    addM(t.net.Wv, "Wv"); addV(t.net.bv, "bv");
    addM(t.net.Wo, "Wo"); addV(t.net.bo, "bo");
    addM(t.net.Wpad, "padW"); addV(t.net.bpad, "padb");
    int totalRows = 0;
    for (size_t i = 0; i < refs.size(); i++) totalRows += refs[i].rows + 1;
    if (totalRows <= 0) return;
    int cellH = std::max(2, ph / (totalRows + 4));
    int cellW = cellH;
    int cx = px, cy = py;
    for (size_t r = 0; r < refs.size(); r++) {
        SetTextColor(dc, RGB(60, 60, 60));
        TextOutA(dc, cx, cy, refs[r].name, (int)strlen(refs[r].name));
        cy += cellH + 2;
        for (int i = 0; i < refs[r].rows && cy + cellH < py + ph; i++) {
            cx = px;
            for (int j = 0; j < refs[r].cols && cx + cellW < px + pw; j++) {
                float v = (*refs[r].w)[(size_t)i * refs[r].cols + j];
                float m = std::min(1.f, std::abs(v));
                int bright = (int)(m * 255);
                COLORREF col = v >= 0
                    ? RGB(255 - bright, 255 - bright / 2, 255 - bright / 2)
                    : RGB(255 - bright / 2, 255 - bright / 2, 255 - bright);
                HBRUSH br = CreateSolidBrush(col);
                RECT rc = { cx, cy, cx + cellW - 1, cy + cellH - 1 };
                FillRect(dc, &rc, br);
                DeleteObject(br);
                cx += cellW;
            }
            cy += cellH;
        }
        cy += 3;
    }
}

static void drawLossSpark(HDC dc, int px, int py, int pw, int ph, Trainer& t) {
    Rectangle(dc, px, py, px + pw, py + ph);
    int N = (int)t.lossHistory.size();
    if (N < 2) return;
    float mn = 1e9f, mx = -1e9f;
    for (size_t i = 0; i < t.lossHistory.size(); i++) {
        float v = t.lossHistory[i];
        if (v < mn) mn = v;
        if (v > mx) mx = v;
    }
    if (mx - mn < 1e-6f) mx = mn + 1e-6f;
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 80, 200));
    HGDIOBJ old = SelectObject(dc, pen);
    bool first = true;
    for (int i = 0; i < N; i++) {
        float v = t.lossHistory[(size_t)i];
        int x = px + (int)((float)i / (float)(N - 1) * (float)(pw - 2)) + 1;
        int y = py + ph - 1 - (int)((v - mn) / (mx - mn) * (float)(ph - 4)) - 1;
        if (first) { MoveToEx(dc, x, y, nullptr); first = false; }
        else LineTo(dc, x, y);
    }
    SelectObject(dc, old);
    DeleteObject(pen);
    wchar_t b[64];
    swprintf_s(b, 64, L"loss %.4f..%.4f  steps %d", mn, mx, N);
    SetTextColor(dc, RGB(40, 40, 40));
    TextOutW(dc, px + 4, py + 2, b, (int)wcslen(b));
}

static void drawActivationBars(HDC dc, int px, int py, int pw, int ph,
    const float* v, int n, const wchar_t* label, COLORREF col) {
    SetTextColor(dc, RGB(40, 40, 40));
    TextOutW(dc, px, py, label, (int)wcslen(label));
    int top = py + 18;
    int bw = (pw - 4) / std::max(1, n);
    int y0 = top + (ph - 24) / 2;
    for (int i = 0; i < n; i++) {
        float a = v[i];
        float mag = std::min(1.f, std::abs(a));
        int h = (int)(mag * (float)(ph - 24));
        int x = px + 2 + i * bw;
        if (a >= 0) {
            RECT rc = { x, y0 - h, x + bw - 2, y0 };
            HBRUSH br = CreateSolidBrush(col);
            FillRect(dc, &rc, br);
            DeleteObject(br);
        }
        else {
            RECT rc = { x, y0, x + bw - 2, y0 + h };
            HBRUSH br = CreateSolidBrush(RGB(200, 60, 60));
            FillRect(dc, &rc, br);
            DeleteObject(br);
        }
    }
}

static void render(HWND hWnd, HDC dc) {
    RECT rc;
    GetClientRect(hWnd, &rc);
    int W = rc.right - rc.left;
    int H = rc.bottom - rc.top;
    ensureBackbuffer(hWnd, W, H);
    HDC mem = g_memDC;
    FillRect(mem, &rc, (HBRUSH)(COLOR_WINDOW + 1));
    HFONT oldF = (HFONT)SelectObject(mem, g_fontMono);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, RGB(20, 20, 20));
    if (!g_trainer) { SelectObject(mem, oldF); return; }

    g_trainerMutex.lock();
    Trainer& t = *g_trainer;
    bool hasUser = t.hasUserSentence;
    std::string guess = t.guessReport();
    g_trainerMutex.unlock();

    {
        HFONT prev = (HFONT)SelectObject(mem, g_fontUI);
        wchar_t hdr[512];
        swprintf_s(hdr, 512,
            L"AI-Vieweer  |  params=%d  step=%d  epoch=%d  tick=%dms  |  SPACE=pause  +/-=speed  R=reset  S=snapshot",
            t.net.paramCount(), t.step, t.epoch, g_tickMs);
        SetTextColor(mem, RGB(0, 0, 0));
        TextOutW(mem, 12, 10, hdr, (int)wcslen(hdr));
        SelectObject(mem, prev);
    }

    int top = 70;
    int leftW = W * 3 / 5;
    int rightX = leftW + 8;
    int rightW = W - rightX - 8;

    Painter p;
    p.dc = mem;
    p.set(12, top, 15);
    auto put = [&](const std::wstring& s) { if (p.y < H - 20) p.line(s); };

    put(L"[ STATE ]");
    if (!hasUser) {
        put(L"waiting for user sentence (type in box below, press Enter).");
        put(L"training is blocked until then.");
    }
    else {
        put(L"step = " + wi(t.step) + L"   epoch=" + wi(t.epoch));
        put(L"loss = " + wf(t.lastLoss) + L"   ema=" + wf(t.lossEMA));
        put(L"pick2 = " + wi(t.cache.pick2) + L"  gate2=" + wf(t.cache.gate2));
        put(L"pick3 = " + wi(t.cache.pick3) + L"  gate3=" + wf(t.cache.gate3));
    }
    p.sep();

    if (hasUser) {
        put(L"[ FORWARD MATH ]");
        put(L"z1[0]=" + wf(t.cache.z1[0]) + L"  h1[0]=" + wf(t.cache.h1[0]));
        put(L"r2 = [" + wf(t.cache.r2[0]) + L", " + wf(t.cache.r2[1]) + L"]");
        put(L"e1[0]=" + wf(t.cache.e1[0]) + L"  e2[0]=" + wf(t.cache.e2[0]));
        put(L"r3 = [" + wf(t.cache.r3[0]) + L", " + wf(t.cache.r3[1]) + L"]");
        put(L"f1[0]=" + wf(t.cache.f1[0]) + L"  f2[0]=" + wf(t.cache.f2[0]));
        put(L"h4[0]=" + wf(t.cache.h4[0]) + L"  hv[0]=" + wf(t.cache.hv[0]));
        put(L"p[target]=" + wf(t.cache.probs[t.cache.target]) + L"  loss=" + wf(t.lastLoss));
        p.sep();
        put(L"[ W1 rows 0..3 ]");
        for (int i = 0; i < 4; i++) {
            std::wstring s;
            for (int j = 0; j < 8; j++) { s += wf(t.net.W1.at(i, j)); s += L" "; }
            put(s);
        }
        p.sep();
        put(L"[ gradients W1 row0 ]");
        {
            std::wstring s;
            for (int j = 0; j < 8; j++) { s += wf(t.net.W1.g[(size_t)j]); s += L" "; }
            put(s);
        }
        p.sep();
    }

    put(L"[ log ]");
    for (size_t i = 0; i < t.log.size(); i++) {
        if (p.y >= H - 20) break;
        put(ws(t.log[i]));
    }

    int ry = top;
    int gridH = (H - top - 260) * 3 / 5;
    drawWeightGrid(mem, rightX, ry, rightW, gridH, t);
    ry += gridH + 8;
    drawLossSpark(mem, rightX, ry, rightW, 50, t);
    ry += 58;

    drawActivationBars(mem, rightX, ry, rightW, 50, t.cache.h1, H1, L"h1", RGB(0, 140, 0));
    ry += 56;
    drawActivationBars(mem, rightX, ry, rightW, 50, t.cache.h2, H2, L"h2 (MoE2)", RGB(0, 140, 0));
    ry += 56;
    drawActivationBars(mem, rightX, ry, rightW, 50, t.cache.h3, H3, L"h3 (MoE3)", RGB(0, 140, 0));
    ry += 56;
    drawActivationBars(mem, rightX, ry, rightW, 50, t.cache.probs, OUT, L"softmax", RGB(0, 80, 180));
    ry += 58;

    // AI GUESSES pane
    Rectangle(mem, rightX, ry, rightX + rightW, H - 8);
    SetTextColor(mem, RGB(0, 0, 60));
    TextOutW(mem, rightX + 6, ry + 4, L"AI GUESSES  (char>guess+ or -)  real-time", 38);
    SetTextColor(mem, RGB(20, 20, 20));
    int gy = ry + 24;
    size_t start = 0;
    while (start < guess.size() && gy < H - 20) {
        size_t end = guess.find('\n', start);
        if (end == std::string::npos) end = guess.size();
        std::wstring line = ws(guess.substr(start, end - start));
        TextOutW(mem, rightX + 6, gy, line.c_str(), (int)line.size());
        gy += 16;
        start = end + 1;
        if (start >= guess.size()) break;
    }

    SelectObject(mem, oldF);
    BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
}

static void startWorker() {
    g_stopWorker = false;
    g_worker = std::thread([]() {
        while (!g_stopWorker) {
            if (g_running) {
                g_trainerMutex.lock();
                if (g_trainer) g_trainer->tick();
                g_trainerMutex.unlock();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(g_tickMs));
        }
        });
}
static void stopWorker() {
    g_stopWorker = true;
    if (g_worker.joinable()) g_worker.join();
}

static void doReset() {
    g_trainerMutex.lock();
    delete g_trainer;
    g_trainer = new Trainer();
    g_trainerMutex.unlock();
    g_running = true;
}

static void doSnapshot() {
    g_trainerMutex.lock();
    if (!g_trainer) { g_trainerMutex.unlock(); return; }
    FILE* f = nullptr;
    fopen_s(&f, "ai_vieweer_snapshot.txt", "w");
    if (!f) { g_trainerMutex.unlock(); return; }
    Trainer& t = *g_trainer;
    fprintf(f, "params=%d step=%d epoch=%d\n", t.net.paramCount(), t.step, t.epoch);
    fprintf(f, "loss=%.6f ema=%.6f\n", t.lastLoss, t.lossEMA);
    fprintf(f, "sample=%s\n", t.lastSample.c_str());
    auto dumpM = [&](const char* nm, const Mat& M) {
        fprintf(f, "%s %dx%d\n", nm, M.r, M.c);
        for (int i = 0; i < M.r; i++) {
            for (int j = 0; j < M.c; j++) fprintf(f, "%.6f ", M.at(i, j));
            fprintf(f, "\n");
        }
        };
    auto dumpV = [&](const char* nm, const Vec& Vv) {
        fprintf(f, "%s 1x%d\n", nm, Vv.cnt);
        for (int i = 0; i < Vv.cnt; i++) fprintf(f, "%.6f ", Vv.w[(size_t)i]);
        fprintf(f, "\n");
        };
    dumpM("W1", t.net.W1); dumpV("b1", t.net.b1);
    dumpM("We1", t.net.We1); dumpV("be1", t.net.be1);
    dumpM("We2", t.net.We2); dumpV("be2", t.net.be2);
    dumpM("Wr2", t.net.Wr2); dumpV("br2", t.net.br2);
    dumpM("Wf1", t.net.Wf1); dumpV("bf1", t.net.bf1);
    dumpM("Wf2", t.net.Wf2); dumpV("bf2", t.net.bf2);
    dumpM("Wr3", t.net.Wr3); dumpV("br3", t.net.br3);
    dumpM("W4", t.net.W4); dumpV("b4", t.net.b4);
    dumpM("Wv", t.net.Wv); dumpV("bv", t.net.bv);
    dumpM("Wo", t.net.Wo); dumpV("bo", t.net.bo);
    fclose(f);
    g_trainerMutex.unlock();
}

static void onSubmitSentence(HWND hWnd) {
    wchar_t buf[512];
    GetWindowTextW(g_hEditInput, buf, 512);
    std::string s;
    for (int i = 0; buf[i]; i++) {
        wchar_t ch = buf[i];
        if (ch >= L'A' && ch <= L'Z') s.push_back((char)('a' + (ch - L'A')));
        else if (ch >= L'a' && ch <= L'z') s.push_back((char)ch);
        else if (ch == L' ' || ch == L'.' || ch == L'?' || ch == L',') s.push_back((char)ch);
    }
    if (s.size() < 4) return;
    g_trainerMutex.lock();
    if (g_trainer) g_trainer->setUserSentence(s);
    g_trainerMutex.unlock();
    InvalidateRect(hWnd, nullptr, FALSE);
}

ATOM MyRegisterClass(HINSTANCE hInstance) {
    WNDCLASSEXW wcex;
    std::memset(&wcex, 0, sizeof(wcex));
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_AIVIEWEER));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_AIVIEWEER);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow) {
    hInst = hInstance;
    HWND hWnd = CreateWindowW(szWindowClass, szTitle,
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, 0, 1400, 900,
        nullptr, nullptr, hInstance, nullptr);
    if (!hWnd) return FALSE;
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    return TRUE;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message) {
    case WM_INITDIALOG: return (INT_PTR)TRUE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        ensureFonts();
        g_trainer = new Trainer();
        g_hEditInput = CreateWindowW(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            12, 36, 500, 24, hWnd, (HMENU)IDC_INPUT_EDIT, hInst, nullptr);
        g_hBtnSubmit = CreateWindowW(L"BUTTON", L"Train on this",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            520, 36, 120, 24, hWnd, (HMENU)IDC_SUBMIT_BTN, hInst, nullptr);
        SendMessageW(g_hEditInput, WM_SETFONT, (WPARAM)g_fontUI, TRUE);
        SendMessageW(g_hBtnSubmit, WM_SETFONT, (WPARAM)g_fontUI, TRUE);
        startWorker();
        SetTimer(hWnd, 1, 33, nullptr);
        return 0;

    case WM_TIMER:
        if (g_trainerMutex.try_lock()) {
            g_trainerMutex.unlock();
            InvalidateRect(hWnd, nullptr, FALSE);
        }
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_SPACE && GetFocus() != g_hEditInput) {
            g_running = !g_running;
            InvalidateRect(hWnd, nullptr, FALSE);
        }
        if (wParam == VK_ADD || wParam == VK_OEM_PLUS) {
            if (g_tickMs < 200) g_tickMs++;
            InvalidateRect(hWnd, nullptr, FALSE);
        }
        if (wParam == VK_SUBTRACT || wParam == VK_OEM_MINUS) {
            if (g_tickMs > 1) g_tickMs--;
            InvalidateRect(hWnd, nullptr, FALSE);
        }
        if (wParam == 'R') { doReset(); InvalidateRect(hWnd, nullptr, FALSE); }
        if (wParam == 'S') { doSnapshot(); }
        return 0;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_SUBMIT_BTN) { onSubmitSentence(hWnd); return 0; }
        if (LOWORD(wParam) == IDM_ABOUT) {
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            return 0;
        }
        if (LOWORD(wParam) == IDM_EXIT) { DestroyWindow(hWnd); return 0; }
        if (HIWORD(wParam) == EN_UPDATE && (HWND)lParam == g_hEditInput) {
            return 0;
        }
        return DefWindowProc(hWnd, message, wParam, lParam);

    case WM_SIZE:
        InvalidateRect(hWnd, nullptr, FALSE);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        render(hWnd, hdc);
        EndPaint(hWnd, &ps);
    }
    return 0;

    case WM_DESTROY:
        KillTimer(hWnd, 1);
        stopWorker();
        delete g_trainer; g_trainer = nullptr;
        if (g_memDC) { DeleteDC(g_memDC); g_memDC = nullptr; }
        if (g_memBmp) { DeleteObject(g_memBmp); g_memBmp = nullptr; }
        if (g_fontMono) { DeleteObject(g_fontMono); g_fontMono = nullptr; }
        if (g_fontUI) { DeleteObject(g_fontUI); g_fontUI = nullptr; }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_AIVIEWEER, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);
    if (!InitInstance(hInstance, nCmdShow)) return FALSE;
    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_AIVIEWEER));
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int)msg.wParam;
}