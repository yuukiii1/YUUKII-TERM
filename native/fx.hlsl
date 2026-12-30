// Yuukii effects. `m` is the material of the quad, `col` its accent color, `a` = (a1, a2, a3, a4) from the app.
// Time is a.x * 16 s. Output is premultiplied.
float yk_hash(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float yk_noise(float2 p) {
    float2 i = floor(p), f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(yk_hash(i), yk_hash(i + float2(1, 0)), f.x), lerp(yk_hash(i + float2(0, 1)), yk_hash(i + float2(1, 1)), f.x), f.y);
}

float4 yk_material(uint m, float4 col, float4 a, float2 pt, float4 rect) {
    float2 uv = (pt - rect.xy) / max(rect.zw, float2(1.0, 1.0));
    float2 px = pt - rect.xy;
    float t = a.x * 16.0;
    float3 c = col.rgb;
    float o = 0.0;
    if (m == 3u) {
        // Old screen: scanlines, a soft roll and dark corners.
        float line_ = step(1.5, fmod(pt.y * scale, 3.0));
        float2 v = uv * 2.0 - 1.0;
        float dark = saturate(dot(v * v, v * v) * 0.45);
        float roll = exp(-abs(frac(uv.y - t / 4.0) - 0.5) * 30.0) * 0.03;
        float shade = saturate(line_ * 0.22 + dark);
        return float4(c * roll, saturate(shade + roll));
    } else if (m == 5u) {
        // Spotlight: dark away from the pointer (a.y, a.z).
        float d = length(px - a.yz * rect.zw);
        return float4(0, 0, 0, smoothstep(90.0, 320.0, d) * 0.6);
    } else if (m == 8u) {
        // Soft color: a.y = 0 is a glow inside the edges (the coloured shadow of the active cell), 1 a gradient from the left.
        if (a.y < 0.5) {
            float2 e = min(px, rect.zw - px);
            o = exp(-min(e.x, e.y) / 7.0) * 0.16;
        } else {
            o = pow(saturate(1.0 - uv.x * 1.6), 2.0) * 0.14;
        }
    } else if (m == 7u) {
        // Bell or failed command: a flash at the edges, a.w goes 0..1.
        float2 v = uv * 2.0 - 1.0;
        o = saturate(pow(max(abs(v.x), abs(v.y)), 5.0) + 0.08) * (1.0 - a.w) * 0.7;
    }
    o = saturate(o);
    return float4(c * o, o);
}
