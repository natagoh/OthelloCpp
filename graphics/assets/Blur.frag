// Box blur: each pixel becomes the average of the (2*blurSize+1)^2 pixels around it.
uniform sampler2D texture; // texture being blurred
uniform int blurSize;      // blur radius in pixels
uniform vec2 texelSize;    // size of one pixel in texture coordinates: (1/width, 1/height)

void main() {
    vec2 center = gl_TexCoord[0].xy;

    vec3 rgb = vec3(0.0);
    float alphaSum = 0.0;
    float sampleCount = 0.0;

    for (int i = -blurSize; i <= blurSize; ++i) {
        for (int j = -blurSize; j <= blurSize; ++j) {
            // texture coordinates run 0..1, so step by whole pixels using texelSize
            vec4 texel = texture2D(texture, center + vec2(float(i), float(j)) * texelSize);

            // weight color by alpha so transparent pixels don't darken the result
            rgb += texel.rgb * texel.a;
            alphaSum += texel.a;
            sampleCount += 1.0;
        }
    }

    vec3 color = alphaSum > 0.0 ? rgb / alphaSum : vec3(0.0);
    gl_FragColor = vec4(color, alphaSum / sampleCount);
}
