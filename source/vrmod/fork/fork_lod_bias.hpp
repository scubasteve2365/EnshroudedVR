#pragma once
// Fork (scubasteve2365) 2026-11-16: texture LOD bias for the shimmer on vegetation (coordinator: "a negative mip/LOD bias, if the
// game exposes one or we can"). The flat A/B showed the shimmer is the game's (RE_NOTES.md "Shimmer on vegetation"). DLSS asks for
// a texture bias of about log2(render width / output width) so the upscaled picture keeps the texture detail of the output size;
// whether the game sets it is logged here. Included in layer/diagnostic_layer.cpp (vkCreateSampler goes through intercept()).
//
// EVR_FORK_LOD_BIAS=<float> (the mod ini's [Environment]): added to the mipLodBias of each mipmapped sampler the game creates
// (maxLod above 0); not set or 0: the game's own samplers, unchanged. Only samplers created after the layer is in place, which is
// the game's start. The first 64 samplers and a summary are logged ("fork_sampler").
#include <atomic>
#include <cstdlib>
#include <string>

namespace evr::fork::lodbias {
inline float bias() {
    static const float b = [] { const char* v = std::getenv("EVR_FORK_LOD_BIAS"); const float f = v ? float(std::atof(v)) : 0.f; return f >= -3.f && f <= 3.f ? f : 0.f; }();
    return b;
}
inline std::atomic<unsigned> seen{0}, changed{0};
}  // namespace evr::fork::lodbias
