#ifndef MIKU_TEMPORAL_VELOCITY
#define MIKU_TEMPORAL_VELOCITY

// Signed square-root encoding of current minus previous unjittered NDC.
// Zero motion maps to 32767 in UNORM16. An empty texture has a separate zero sentinel.
float2 EncodeVelocity(float2 ndc)
{
    return sign(ndc) * sqrt(abs(ndc)) * 0.35284629464 + 0.49999237061;
}

float2 DecodeVelocity(float2 encoded)
{
    float2 v = encoded * 4.00801610947 - 2.00397753716;
    return (encoded * 2.00400805473 - 1.00198876858) * abs(v);
}

#endif
