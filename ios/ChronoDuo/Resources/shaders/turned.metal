#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct D
{
    float4 f[8];
    int4 i[8];
};

struct W
{
    uint w[1];
};

struct main0_out
{
    float4 o [[color(0)]];
    uint gl_SampleMask [[sample_mask]];
};

struct main0_in
{
    float2 v_uv [[user(locn0)]];
    float4 v_colour [[user(locn1)]];
    float2 v_p [[user(locn2), center_no_perspective]];
};

static inline __attribute__((always_inline))
float2 nshvc_half(thread const float2& p, constant D& u)
{
    if ((int(u.f[1].z) & 32769) != 32769)
    {
        return float2(0.0);
    }
    float2 a = dfdx(p);
    float2 b = dfdy(p);
    return (float2x2(float2(b.y, -a.y), float2(-b.x, a.x)) * float2(-0.5, 0.0)) / float2((a.x * b.y) - (b.x * a.y));
}

static inline __attribute__((always_inline))
void sharp_at(thread const float2& t, thread const float2& span, thread int2& k, thread float2& w)
{
    float2 d = fast::max(span, float2(0.00390625));
    float2 b = floor(t + float2(0.5));
    w = fast::clamp(((t - b) / d) + float2(0.5), float2(0.0), float2(1.0));
    k = int2(b);
}

static inline __attribute__((always_inline))
void sharp(thread const float2& t, thread int2& k, thread float2& w)
{
    float2 param = t;
    float2 param_1 = fwidth(t);
    int2 param_2;
    float2 param_3;
    sharp_at(param, param_1, param_2, param_3);
    k = param_2;
    w = param_3;
}

static inline __attribute__((always_inline))
uint word(thread const int& k, const device W& data)
{
    return data.w[k];
}

static inline __attribute__((always_inline))
int row_palette(thread const float2& p, constant D& u, const device W& data)
{
    if (u.i[7].x > 0)
    {
        return u.i[7].x - 1;
    }
    int r = clamp(int(floor(p.y)), 0, int(u.f[1].y) - 1);
    int k = u.i[7].w + (r * 2);
    int param = k;
    int first = int(word(param, data));
    int param_1 = k + 1;
    int n = int(word(param_1, data));
    int param_2 = first + 1;
    int pal = int(word(param_2, data));
    for (int i = 1; i < n; i++)
    {
        int param_3 = first + (i * 2);
        if (p.x >= float(int(word(param_3, data))))
        {
            int param_4 = (first + (i * 2)) + 1;
            pal = int(word(param_4, data));
        }
    }
    return pal;
}

static inline __attribute__((always_inline))
float share(thread const float2& w, thread const int& i, thread const int& j)
{
    float _132;
    if (i == 0)
    {
        _132 = 1.0 - w.x;
    }
    else
    {
        _132 = w.x;
    }
    float _145;
    if (j == 0)
    {
        _145 = 1.0 - w.y;
    }
    else
    {
        _145 = w.y;
    }
    return _132 * _145;
}

static inline __attribute__((always_inline))
int cover_mask(thread const float& cover, constant D& u)
{
    int n = int((cover * u.f[0].z) + 0.5);
    int _888;
    if (n >= 31)
    {
        _888 = -1;
    }
    else
    {
        _888 = int((1u << uint(n)) - 1u);
    }
    return _888;
}

static inline __attribute__((always_inline))
bool nshvc_inside(thread const float2& p, constant D& u, const device W& data)
{
    int w = int(u.f[1].x);
    int h = int(u.f[1].y);
    int per = (w + 31) / 32;
    int x = clamp(int(p.x), 0, w - 1);
    int y = clamp(int(p.y), 0, h - 1);
    return ((data.w[data.w[u.i[7].w - 1] + uint((y * per) + (x >> 5))] >> uint(x & 31)) & 1u) != 0u;
}

static inline __attribute__((always_inline))
bool nshvc_region(thread const int& mode, thread const bool& inside)
{
    bool _204 = mode == 3;
    bool _214;
    if (!_204)
    {
        _214 = (mode == 1) && (!inside);
    }
    else
    {
        _214 = _204;
    }
    bool _223;
    if (!_214)
    {
        _223 = (mode == 2) && inside;
    }
    else
    {
        _223 = _214;
    }
    return _223;
}

static inline __attribute__((always_inline))
uint3 nshvc_channels(thread const float3& c)
{
    return uint3((fast::clamp(c, float3(0.0), float3(1.0)) * 255.0) + float3(0.5));
}

static inline __attribute__((always_inline))
float4 nshvc_texel(texture2d<float> t, sampler tSmplr, thread const float2& f)
{
    return t.read(uint2(clamp(int2(floor(f)), int2(0), int2(t.get_width(), t.get_height()) - int2(1))), 0);
}

static inline __attribute__((always_inline))
uint3 nshvc_dim(thread const uint3& z, thread const uint& b, thread const bool3& fine)
{
    return select((((((z >> uint3(3u)) * uint3(b)) + uint3(7u)) * uint3(4370u)) >> uint3(16u)) << uint3(3u), (((z * uint3(b)) + uint3(7u)) * uint3(4370u)) >> uint3(16u), fine);
}

static inline __attribute__((always_inline))
float4 nshvc_maths(thread const float3& col, thread float& flag, thread const float2& p, thread const float2& hh, constant D& u, const device W& data, thread float4& gl_FragCoord, texture2d<float> taux, sampler tauxSmplr, texture2d<float> tsub, sampler tsubSmplr)
{
    int st = int(u.f[1].z);
    if ((st & 1) == 0)
    {
        return float4(col, flag);
    }
    bool _376 = (st & 48640) == 0;
    bool _384;
    if (_376)
    {
        _384 = (st & 24) != 16;
    }
    else
    {
        _384 = _376;
    }
    if (_384)
    {
        bool _391 = (st & 16384) != 0;
        bool _397;
        if (_391)
        {
            float2 param = p;
            _397 = nshvc_inside(param, u, data);
        }
        else
        {
            _397 = _391;
        }
        bool inside = _397;
        int param_1 = (st >> 5) & 3;
        bool param_2 = inside;
        bool clip = nshvc_region(param_1, param_2);
        uint3 _408;
        if (clip)
        {
            _408 = uint3(0u);
        }
        else
        {
            float3 param_3 = col;
            _408 = nshvc_channels(param_3);
        }
        uint3 c = _408;
        bool _422 = ((st & 16) == 0) || (flag < 0.5);
        bool _433;
        if (!_422)
        {
            int param_4 = (st >> 7) & 3;
            bool param_5 = inside;
            _433 = nshvc_region(param_4, param_5);
        }
        else
        {
            _433 = _422;
        }
        if (_433)
        {
            return float4(float3(c) / float3(255.0), 1.0);
        }
        int fixed_ = int(u.f[1].w);
        uint3 z = c - (c >> uint3(5u));
        uint3 y = uint3(uint(fixed_ & 31), uint((fixed_ >> 5) & 31), uint((fixed_ >> 10) & 31)) << uint3(3u);
        if ((st & 2) != 0)
        {
            z = uint3(z > y) * (z - y);
        }
        else
        {
            z += y;
        }
        if (((st & 4) != 0) && (!clip))
        {
            z = select((z >> uint3(4u)) << uint3(3u), z >> uint3(1u), ((c - (c >> uint3(5u))) & uint3(7u)) != uint3(0u));
        }
        z = min(z, uint3(248u));
        return float4(float3(z + (z >> uint3(5u))) / float3(255.0), 1.0);
    }
    bool subtract = (st & 2) != 0;
    bool half_ = (st & 4) != 0;
    bool use_fixed = (st & 8) != 0;
    bool hires = (st & 32768) != 0;
    bool even = (st & 8192) != 0;
    int bright = 15 - ((st >> 9) & 15);
    int fixed_1 = int(u.f[1].w);
    float2 f = gl_FragCoord.xy;
    float4 aux = float4(0.0);
    bool _579 = (st & 16384) != 0;
    bool _594;
    if (_579)
    {
        float2 _583;
        if (even)
        {
            _583 = p - float2(1.0, 0.0);
        }
        else
        {
            _583 = p;
        }
        float2 param_6 = _583;
        _594 = nshvc_inside(param_6, u, data);
    }
    else
    {
        _594 = _579;
    }
    bool inside_1 = _594;
    int param_7 = (st >> 5) & 3;
    bool param_8 = inside_1;
    bool clip_1 = nshvc_region(param_7, param_8);
    int param_9 = (st >> 7) & 3;
    bool param_10 = inside_1;
    bool prevent = nshvc_region(param_9, param_10);
    if (even)
    {
        float2 param_11 = f + hh;
        aux = nshvc_texel(taux, tauxSmplr, param_11);
        flag = aux.w;
    }
    bool maths = (((st & 16) != 0) && (flag >= 0.5)) && (!prevent);
    uint3 _634;
    if (clip_1)
    {
        _634 = uint3(0u);
    }
    else
    {
        float3 param_12 = col;
        _634 = nshvc_channels(param_12);
    }
    uint3 c_1 = _634;
    float4 other = float4(0.0);
    bool transparent = false;
    if ((!maths) && (bright == 15))
    {
        return float4(float3(c_1) / float3(255.0), 1.0);
    }
    if (maths && (!use_fixed))
    {
        if (even)
        {
            other = float4(aux.xyz, 1.0);
            float2 param_13 = f + (hh * 2.0);
            transparent = nshvc_texel(tsub, tsubSmplr, param_13).w < 0.5;
        }
        else
        {
            float2 _688;
            if (hires)
            {
                _688 = f + hh;
            }
            else
            {
                _688 = f;
            }
            float2 param_14 = _688;
            other = nshvc_texel(tsub, tsubSmplr, param_14);
            transparent = other.w < 0.5;
        }
    }
    uint3 z_1 = c_1 - (c_1 >> uint3(5u));
    bool3 fine = (z_1 & uint3(7u)) != uint3(0u);
    if (maths)
    {
        bool halve = half_ && (!clip_1);
        uint3 y_1;
        if (use_fixed)
        {
            y_1 = uint3(uint(fixed_1 & 31), uint((fixed_1 >> 5) & 31), uint((fixed_1 >> 10) & 31)) << uint3(3u);
        }
        else
        {
            if (transparent)
            {
                y_1 = uint3(uint(fixed_1 & 31), uint((fixed_1 >> 5) & 31), uint((fixed_1 >> 10) & 31)) << uint3(3u);
                halve = false;
            }
            else
            {
                float3 param_15 = other.xyz;
                uint3 oc = nshvc_channels(param_15);
                y_1 = oc - (oc >> uint3(5u));
                fine = (uint3(fine) | uint3((y_1 & uint3(7u)) != uint3(0u))) != uint3(0u);
            }
        }
        if (subtract)
        {
            z_1 = uint3(z_1 > y_1) * (z_1 - y_1);
        }
        else
        {
            z_1 += y_1;
        }
        if (halve)
        {
            z_1 = select((z_1 >> uint3(4u)) << uint3(3u), z_1 >> uint3(1u), fine);
        }
        z_1 = min(z_1, uint3(248u));
    }
    if (bright != 15)
    {
        uint sub = uint(st >> 16) & 255u;
        uint3 param_16 = z_1;
        uint param_17 = uint(bright);
        bool3 param_18 = fine;
        uint3 lo = nshvc_dim(param_16, param_17, param_18);
        if (sub != 0u)
        {
            uint3 _834;
            if (bright == 14)
            {
                _834 = z_1;
            }
            else
            {
                uint3 param_19 = z_1;
                uint param_20 = uint(bright) + 1u;
                bool3 param_21 = fine;
                _834 = nshvc_dim(param_19, param_20, param_21);
            }
            uint3 hi = _834;
            lo += ((((hi - lo) * uint3(sub)) + uint3(128u)) >> uint3(8u));
        }
        z_1 = lo;
    }
    uint3 r = z_1 + (z_1 >> uint3(5u));
    return float4(float3(r) / float3(255.0), 1.0);
}


static inline float nshvc_input(int idx, constant D& u)
{
    return u.f[4 + (idx / 4)][idx % 4];
}

static inline float4 nshvc_image(int2 p, int prow, float4 v_colour, constant D& u,
                                 texture2d<float> tc0, texture2d<float> tc1, texture2d<uint> ti0)
{
    if (u.i[0].w == 0)
        return v_colour;
    p = clamp(p, int2(0), u.i[0].yz - int2(1));
    if (u.i[1].x != 0) {
        uint x = ti0.read(uint2(p), 0).x;
        return x != 0u ? float4(tc1.read(uint2(int2(int(x), prow)), 0).xyz, 1.0) : float4(0.0);
    }
    return tc0.read(uint2(p), 0);
}

static inline float4 dot_at(int2 p, int prow, float4 v_colour, constant D& u,
                            texture2d<float> tc0, texture2d<float> tc1, texture2d<uint> ti0)
{
    int2 first = int2(int(nshvc_input(1, u)), int(nshvc_input(2, u)));
    int2 size  = int2(int(nshvc_input(3, u)), int(nshvc_input(4, u)));
    int outside = int(nshvc_input(0, u) + 0.5);

    if (p.x < 0 || p.y < 0 || p.x >= size.x || p.y >= size.y) {
        if (outside == 1)
            return float4(0.0);
        size = outside == 2 ? int2(8) : size;
        p -= int2(floor(float2(p) / float2(size))) * size;
        p = clamp(p, int2(0), size - int2(1));
    }
    return nshvc_image(first + p, prow, v_colour, u, tc0, tc1, ti0);
}

fragment main0_out main0(main0_in in [[stage_in]],
                         constant D& u [[buffer(0)]],
                         const device W& data [[buffer(1)]],
                         texture2d<float> tc0 [[texture(2)]],
                         texture2d<float> tc1 [[texture(3)]],
                         texture2d<uint> ti0 [[texture(5)]],
                         texture2d<float> tsub [[texture(11)]],
                         texture2d<float> taux [[texture(12)]],
                         sampler tc0Smplr [[sampler(2)]],
                         sampler tc1Smplr [[sampler(3)]],
                         sampler ti0Smplr [[sampler(5)]],
                         sampler tsubSmplr [[sampler(11)]],
                         sampler tauxSmplr [[sampler(12)]],
                         float4 gl_FragCoord [[position]])
{
    main0_out out = {};
    float2 param = in.v_p;
    float2 hh = nshvc_half(param, u);
    int prow = (u.i[0].w != 0 && u.i[1].x != 0) ? row_palette(param, u, data) : 0;

    float2 uv = in.v_uv;
    float2 right = dfdx(uv);
    float2 down  = dfdy(uv);
    float2 span  = max(abs(right) + abs(down), float2(1.0 / 256.0));
    float4 sum   = float4(0.0);

    if (max(span.x, span.y) <= 1.0) {
        float2 edge = floor(uv + 0.5);
        float2 past = clamp((uv - edge) / span + 0.5, float2(0.0), float2(1.0));
        for (int j = 0; j < 2; j++) {
            for (int i = 0; i < 2; i++) {
                float4 c = dot_at(int2(edge) - int2(1) + int2(i, j), prow, in.v_colour, u, tc0, tc1, ti0);
                sum += float4(c.rgb * c.a, c.a) * (i == 0 ? 1.0 - past.x : past.x) * (j == 0 ? 1.0 - past.y : past.y);
            }
        }
    } else {
        int across = int(clamp(ceil(2.0 * length(right)), 2.0, 10.0));
        int along  = int(clamp(ceil(2.0 * length(down)),  2.0, 10.0));
        for (int j = 0; j < along; j++) {
            for (int i = 0; i < across; i++) {
                float2 at = uv + right * ((float(i) + 0.5) / float(across) - 0.5)
                               + down  * ((float(j) + 0.5) / float(along)  - 0.5);
                float4 c = dot_at(int2(floor(at)), prow, in.v_colour, u, tc0, tc1, ti0);
                sum += float4(c.rgb * c.a, c.a);
            }
        }
        sum /= float(across * along);
    }
    float4 c = sum.a > 0.0 ? float4(sum.rgb / sum.a, sum.a) : float4(0.0);

    int n = int(clamp(c.a, 0.0, 1.0) * u.f[0].z + 0.5);
    if (n <= 0)
        discard_fragment();
    out.gl_SampleMask = (n >= 31) ? 0xFFFFFFFFu : ((1u << uint(n)) - 1u);

    float3 col3 = c.xyz;
    float flag = u.f[3].x;
    float2 p2 = in.v_p;
    float2 hh2 = hh;
    out.o = nshvc_maths(col3, flag, p2, hh2, u, data, gl_FragCoord, taux, tauxSmplr, tsub, tsubSmplr);
    return out;
}
