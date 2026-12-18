// Generated from identical PC SM6 lobe calculations.
// 9C1C84D1A7B8A9AF6A7F452619B4FFF2785207B8
// D38415DCA6AFF239BAF6A43DABB753779811FB4B
// 3189E422A4D4AC896DF794B48A080974E86314E7
// 2A8CE315E2932FD4830FC8245092645575F45DAD
// 16953D89F4C0F9B8DFA4822A5A16AA40EA29DEC6
float3 EvaluateAnisotropy(float2 mask, float3 base, float3 ts, float3 meshN, float3 T,
                           float3 B, float3 N, float3 L, float3 V)
{
    float _0 = (mask.x < 0.001000000047497451305389404296875f) ? 0.0f : 1.0f;
    float _1;
    float _2;
    float _3;
    float _4;
    float _5;
    float _6;
    float _7;
    float _8;
    float _9;
    float _10;
    float _11;
    float _12;
    float _13;
    float _14;
    float _15;
    if (_0 != 0.0f)
    {
        float _16 = (-0.0f) - (ts.x * AnisotropyNormal);
        float _17 = (-0.0f) - (ts.y * AnisotropyNormal);
        float _18 = rsqrt(dot(float3(1.0f, 0.0f, _16), float3(1.0f, 0.0f, _16)));
        float _19 = _18 * _16;
        float _20 = rsqrt(dot(float3(0.0f, 1.0f, _17), float3(0.0f, 1.0f, _17)));
        float _21 = _20 * _17;
        float _22 = mad(_19, meshN.x, _18 * T.x);
        float _23 = mad(_19, meshN.y, _18 * T.y);
        float _24 = mad(_19, meshN.z, _18 * T.z);
        float _25 = mad(_21, meshN.x, mad(_20, B.x, 0.0f));
        float _26 = mad(_21, meshN.y, mad(_20, B.y, 0.0f));
        float _27 = mad(_21, meshN.z, mad(_20, B.z, 0.0f));
        float _28 = L.x + V.x;
        float _29 = L.y + V.y;
        float _30 = L.z + V.z;
        float _31 = rsqrt(dot(float3(_28, _29, _30), float3(_28, _29, _30)));
        float _32 = _31 * _28;
        float _33 = _31 * _29;
        float _34 = _31 * _30;
        float _35 = clamp(dot(float3(_32, _33, _34), float3(N.x, N.y, N.z)), 0.0f, 1.0f);
        float _36 = clamp(dot(float3(V.x, V.y, V.z), float3(_32, _33, _34)), 0.0f, 1.0f);
        float _37 = ((mask.y * 2.0f) * AnisotropyDirection.x) - AnisotropyDirection.x;
        float _38 = ((base.x - HighlightTint.x) * HighlightBaseBlend) + HighlightTint.x;
        float _39 = ((base.y - HighlightTint.y) * HighlightBaseBlend) + HighlightTint.y;
        float _40 = ((base.z - HighlightTint.z) * HighlightBaseBlend) + HighlightTint.z;
        float _41 = max(AnisotropyRoughness.x * AnisotropyRoughness.x, 0.004999999888241291046142578125f);
        float _42 = max(_41 * (_37 + 1.0f), 0.001000000047497451305389404296875f);
        float _43 = max(_41 * (1.0f - _37), 0.001000000047497451305389404296875f);
        float _44 = dot(float3(_22, _23, _24), float3(_32, _33, _34));
        float _45 = dot(float3(_25, _26, _27), float3(_32, _33, _34));
        precise float _46 = _36 * ((((_44 * _44) / (_42 * _42)) + (_35 * _35)) + ((_45 * _45) / (_43 * _43)));
        precise float _47 = _46 * _46;
        float _48 = 0.025329999625682830810546875f / (((_42 * (AnisotropyRoughness.x + 0.5f)) * _43) * _47);
        float _49 = max(max(_38, _39), _40);
        float _50 = 1.0f / max(_49, 0.001000000047497451305389404296875f);
        float _51 = ((_49 < 0.001000000047497451305389404296875f) ? 0.0f : 1.0f) * HighlightSaturation.x;
        _1 = ((_51 * ((_50 * _38) + (-1.0f))) + 1.0f) * _48;
        _2 = ((_51 * ((_50 * _39) + (-1.0f))) + 1.0f) * _48;
        _3 = ((_51 * ((_50 * _40) + (-1.0f))) + 1.0f) * _48;
        _4 = _32;
        _5 = _33;
        _6 = _34;
        _7 = _35;
        _8 = _36;
        _9 = _37;
        _10 = _22;
        _11 = _23;
        _12 = _24;
        _13 = _25;
        _14 = _26;
        _15 = _27;
    }
    else
    {
        _1 = 0.0f;
        _2 = 0.0f;
        _3 = 0.0f;
        _4 = 0.0f;
        _5 = 0.0f;
        _6 = 0.0f;
        _7 = 0.0f;
        _8 = 0.0f;
        _9 = 0.0f;
        _10 = 0.0f;
        _11 = 0.0f;
        _12 = 0.0f;
        _13 = 0.0f;
        _14 = 0.0f;
        _15 = 0.0f;
    }
    float _52;
    float _53;
    float _54;
    if ((((AnisotropyIntensity < 0.100000001490116119384765625f) ? 0.0f : 1.0f) * _0) != 0.0f)
    {
        float _55 = min(max(AnisotropyOffset, -0.300000011920928955078125f), 0.300000011920928955078125f);
        float _56 = _55 * N.x;
        float _57 = _55 * N.y;
        float _58 = _55 * N.z;
        float _59 = _56 + _10;
        float _60 = _57 + _11;
        float _61 = _58 + _12;
        float _62 = rsqrt(dot(float3(_59, _60, _61), float3(_59, _60, _61)));
        float _63 = _56 + _13;
        float _64 = _57 + _14;
        float _65 = _58 + _15;
        float _66 = rsqrt(dot(float3(_63, _64, _65), float3(_63, _64, _65)));
        float _67 = ((mask.y * 2.0f) * AnisotropyDirection.y) - AnisotropyDirection.y;
        float _68 = ((base.x - HighlightTint2.x) * HighlightBaseBlend) + HighlightTint2.x;
        float _69 = ((base.y - HighlightTint2.y) * HighlightBaseBlend) + HighlightTint2.y;
        float _70 = ((base.z - HighlightTint2.z) * HighlightBaseBlend) + HighlightTint2.z;
        float _71 = max(AnisotropyRoughness.y * AnisotropyRoughness.y, 0.004999999888241291046142578125f);
        float _72 = max(_71 * (_67 + 1.0f), 0.001000000047497451305389404296875f);
        float _73 = max(_71 * (1.0f - _67), 0.001000000047497451305389404296875f);
        float _74 = dot(float3(_59 * _62, _60 * _62, _61 * _62), float3(_4, _5, _6));
        float _75 = dot(float3(_66 * _63, _66 * _64, _66 * _65), float3(_4, _5, _6));
        precise float _76 = _8 * ((((_74 * _74) / (_72 * _72)) + (_7 * _7)) + ((_75 * _75) / (_73 * _73)));
        precise float _77 = _76 * _76;
        float _78 = 0.02533029578626155853271484375f / (((_72 * (AnisotropyRoughness.y + 0.5f)) * _73) * _77);
        float _79 = max(max(_68, _69), _70);
        float _80 = 1.0f / max(_79, 0.001000000047497451305389404296875f);
        float _81 = ((_79 < 0.001000000047497451305389404296875f) ? 0.0f : 1.0f) * HighlightSaturation.y;
        _52 = ((_81 * ((_80 * _68) + (-1.0f))) + 1.0f) * _78;
        _53 = ((_81 * ((_80 * _69) + (-1.0f))) + 1.0f) * _78;
        _54 = ((_81 * ((_80 * _70) + (-1.0f))) + 1.0f) * _78;
    }
    else
    {
        _52 = 0.0f;
        _53 = 0.0f;
        _54 = 0.0f;
    }
    float _82 = (AnisotropyIntensity * _52) + _1;
    float _83 = (AnisotropyIntensity * _53) + _2;
    float _84 = (AnisotropyIntensity * _54) + _3;
    return float3(_82, _83, _84);
}
