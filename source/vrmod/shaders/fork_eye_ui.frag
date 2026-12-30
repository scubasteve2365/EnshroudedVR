#version 450
// Fork (scubasteve2365), Picture Steady (R2): a part of the mod's UI image drawn into an eye's image, on the plane where the
// quad would stand. Same homography as momotori's eye_panel.frag (h maps this eye's pixel to the part's (u, v) 0..1); rect
// picks the part out of the whole UI image (offset xy, size zw, in 0..1 of the image). The UI image holds premultiplied
// colour (momotori's UI transfer), so the result is drawn with ONE, ONE_MINUS_SRC_ALPHA.
layout(push_constant) uniform Panel {
    vec4 h0, h1, h2;  // the rows of h (xyz)
    vec4 rect;        // the part in the UI image: offset xy, size zw
} pc;
layout(set = 0, binding = 0) uniform sampler2D picture;
layout(location = 0) out vec4 outColor;
void main() {
    vec3 p = vec3(gl_FragCoord.xy, 1.0);
    vec3 q = vec3(dot(pc.h0.xyz, p), dot(pc.h1.xyz, p), dot(pc.h2.xyz, p));
    if (q.z <= 0.0) discard;
    vec2 uv = q.xy / q.z;
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) discard;
    outColor = texture(picture, pc.rect.xy + uv * pc.rect.zw);
}
