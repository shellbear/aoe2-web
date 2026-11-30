// WebGL 2 for the browser's Direct3D 9 (platform/web/d3d9.cpp, d3d9web.h):
// the textures the device draws with and into, its draws with the GLSL
// translations of the effects' shaders, Present on the page's canvas, and
// the device's mouse cursor. Linked with --js-library (tools/build_web.py).
//
// A texture holds the bytes as Direct3D lays them out: an A8R8G8B8 pixel's
// bytes blue, green, red, alpha are the texture's red, green, blue, alpha
// (an A8 texture is a texture of alpha only, which samples as (0, 0, 0, a)
// as in Direct3D). So the memory goes to WebGL and back as it is, and the
// programs read and write colours swizzled (.bgra); blending works on each
// channel alone, so it does not mind. Row 0 of a texture is Direct3D's top
// row: the device draws into textures without turning them upside down, and
// only Present, which shows the back buffer, turns it.
//
// Under Node there is no canvas: WebGLStart says so, and the device draws
// nothing.

addToLibrary({
    $WebGL: {
        gl: null,
        generation: 1,      // counted up with each context the page gives back
        lost: false,        // the page took the context away
        restored: false,    // and gave it back: the device wants a Reset
        textures: {},       // the device's textures by number: {texture, framebuffer, width, height, alphaOnly}
        nextTexture: 1,     // never used twice, so a texture of a lost context is never another one
        buffers: {},        // the device's vertex and index buffers by number (WebGL buffers)
        nextBuffer: 1,
        programs: {},       // by name: {program, uniforms}, null when it does not compile
        current: null,      // the program of the draw being set up
        alphaTest: [0, 8, 0],
        cursor: null,       // the device's cursor as CSS, and the bytes it was made from
        cursorBytes: null,
        cursorShown: false,

        // Transformed vertices (POSITIONT): x and y in pixels of the render
        // target, Direct3D's pixel centres at whole numbers (hence the half
        // pixel), z in 0..1, then 1/w; they are not run through the
        // effect's vertex shader, as in Direct3D.
        transformed: [
            'in vec4 position;',
            'in vec2 texcoord;',
            'uniform vec2 web_targetSize;',
            'out vec2 t0;',
            'void main() {',
            '    float w = 1.0 / position.w;',
            '    vec2 xy = (position.xy + 0.5) / web_targetSize * 2.0 - 1.0;',
            '    gl_Position = vec4(xy * w, (position.z * 2.0 - 1.0) * w, w);',
            '    t0 = texcoord;',
            '}'].join('\n'),

        // What every pixel shader's translation shares: its texture
        // coordinate t0, tex() (a sample as Direct3D gives it), and the alpha
        // test Direct3D does after it (D3DRS_ALPHATESTENABLE, ALPHAFUNC,
        // ALPHAREF), on the colour as it is written: 8 bits.
        prelude: [
            'precision highp float;',
            'in vec2 t0;',
            'out vec4 web_colour;',
            'uniform vec3 web_alphaTest;',
            'vec4 tex(sampler2D s, vec2 uv) { return texture(s, uv).bgra; }',
            'vec4 effect();',
            'bool alphaPasses(float alpha) {',
            '    float a = floor(clamp(alpha, 0.0, 1.0) * 255.0 + 0.5);',
            '    float reference = web_alphaTest.z;',
            '    int comparison = int(web_alphaTest.y);',
            '    if (comparison == 1) return false;',
            '    if (comparison == 2) return a < reference;',
            '    if (comparison == 3) return a == reference;',
            '    if (comparison == 4) return a <= reference;',
            '    if (comparison == 5) return a > reference;',
            '    if (comparison == 6) return a != reference;',
            '    if (comparison == 7) return a >= reference;',
            '    return true;',
            '}',
            'void main() {',
            '    vec4 colour = effect();',
            '    if (web_alphaTest.x != 0.0 && !alphaPasses(colour.a))',
            '        discard;',
            '    web_colour = colour.bgra;',
            '}'].join('\n'),

        // What the translations of the vertex shaders of the mesh (the
        // terrain's vertices: position, normal, two texture coordinates;
        // terrainrenderer.cpp) share: their inputs, the outputs the pixel
        // shaders read (Direct3D's t0 to t3), and web_position(), which
        // turns Direct3D's clip space into WebGL's for the viewport: y turned
        // (row 0 of a texture is Direct3D's top), z from 0..w to -w..w, and
        // the half pixel Direct3D 9's pixel centres are off by.
        meshVertexPrelude: [
            'in vec3 position;',
            'in vec2 texcoord;',
            'in vec3 normal;',
            'in vec2 texcoord1;',
            'uniform vec2 web_viewSize;',
            'out vec2 t0;',
            'out vec2 t1;',
            'out vec2 t2;',
            'out vec3 t3;',
            'vec4 web_position(vec4 p) {',
            '    return vec4(p.x + p.w / web_viewSize.x, -p.y + p.w / web_viewSize.y, p.z * 2.0 - p.w, p.w);',
            '}'].join('\n'),

        // The vertex shaders of the mesh, translated from their bytecode
        // (the effects' .fxo files, disassembled). g_mWorldViewProjection is the
        // effect's matrix as SetMatrix keeps it (rows one after the other)
        // given to WebGL as it is, so WebGL's columns are its rows and m * v
        // is Direct3D's v * m. A preshader gives the shaders 1 / g_mapWidth
        // and 1 / g_mapHeight (c4.x, c5.x): computed here.
        vertexSources: {
            // Terrain.fxo, all techniques but BlendTiles (vs_2_0): t0 the
            // tile's uv, t1 the place on the map in 0..1.
            'Terrain.Vertex': [
                'uniform mat4 g_mWorldViewProjection;',
                'uniform vec4 g_mapWidth;',
                'uniform vec4 g_mapHeight;',
                'void main() {',
                '    gl_Position = web_position(g_mWorldViewProjection * vec4(position, 1.0));',
                '    t1 = position.xy * vec2(1.0 / g_mapWidth.x, 1.0 / g_mapHeight.x);',
                '    t0 = texcoord;',
                '    t2 = vec2(0.0);',
                '    t3 = vec3(0.0);',
                '}'].join('\n'),
            // BlendTiles (vs_2_0): and t2 the blend's uv.
            'Terrain.BlendVertex': [
                'uniform mat4 g_mWorldViewProjection;',
                'uniform vec4 g_mapWidth;',
                'uniform vec4 g_mapHeight;',
                'void main() {',
                '    gl_Position = web_position(g_mWorldViewProjection * vec4(position, 1.0));',
                '    t1 = position.xy * vec2(1.0 / g_mapWidth.x, 1.0 / g_mapHeight.x);',
                '    t0 = texcoord;',
                '    t2 = texcoord1;',
                '    t3 = vec3(0.0);',
                '}'].join('\n'),
            // Water.fxo, Default (vs_2_0): t0 and t1 the place scaled and
            // scrolled for the two pairs of normal maps, t2 the place on the
            // map in 0..1, t3 the direction from the eye.
            'Water.Vertex': [
                'uniform mat4 g_mWorldViewProjection;',
                'uniform vec4 g_mapWidth;',
                'uniform vec4 g_mapHeight;',
                'uniform vec4 g_EyePos;',
                'uniform vec4 g_ScaleOffsetA;',
                'uniform vec4 g_ScaleOffsetB;',
                'void main() {',
                '    gl_Position = web_position(g_mWorldViewProjection * vec4(position, 1.0));',
                '    vec3 d = position - g_EyePos.xyz;',
                '    t3 = d * inversesqrt(dot(d, d));',
                '    t0 = position.xy * g_ScaleOffsetA.z + g_ScaleOffsetA.xy;',
                '    t1 = position.xy * g_ScaleOffsetB.z + g_ScaleOffsetB.xy;',
                '    t2 = position.xy * vec2(1.0 / g_mapWidth.x, 1.0 / g_mapHeight.x);',
                '}'].join('\n'),
        },

        // The pixel shaders of the mesh: as the others (the prelude), with
        // the four inputs of the mesh's vertex shaders.
        meshSources: {
            // Terrain.fxo, SolidTiles (ps_2_0): the tile's texture, its
            // alpha 0.
            'Terrain.SolidTiles': [
                'uniform sampler2D TerrainTextureSampler;',
                'vec4 effect() { return vec4(tex(TerrainTextureSampler, t0).rgb, 0.0); }'].join('\n'),
            // BlendTiles (ps_2_0): the tile's texture, its alpha the blend
            // mask's (an 8-bit luminance: its red); blended SRCALPHA,
            // INVSRCALPHA over what is drawn, alpha not written.
            'Terrain.BlendTiles': [
                'uniform sampler2D TerrainTextureSampler;',
                'uniform sampler2D BlendTextureSampler;',
                'vec4 effect() {',
                '    return vec4(tex(TerrainTextureSampler, t0).rgb, tex(BlendTextureSampler, t2).r);',
                '}'].join('\n'),
            // Selected (ps_2_0): a preshader's constant, (0.5, 0.2, 0, 0.8)
            // times g_SelectionIntensity, added (ONE, ONE).
            'Terrain.Selected': [
                'uniform vec4 g_SelectionIntensity;',
                'vec4 effect() { return g_SelectionIntensity.x * vec4(0.5, 0.2, 0.0, 0.8); }'].join('\n'),
            // DebugLightmap (ps_2_0): grey.
            'Terrain.DebugLightmap': 'vec4 effect() { return vec4(0.5); }',
            // Wireframe (ps_2_0): a colour (the fill mode is not kept: solid).
            'Terrain.Wireframe': 'vec4 effect() { return vec4(1.0, 0.6, 1.0, 0.8); }',
            // Attributes (ps_2_0): into the attribute surface, what
            // CombineTerrainSprite reads: x seen, y not fogged (the
            // visibility's x and y pushed apart from 0.5, by 2 and 5), z and w
            // the light map's diffuse and ambient.
            'Terrain.Attributes': [
                'uniform sampler2D VisibilityTextureSampler;',
                'uniform sampler2D LightmapSampler;',
                'vec4 effect() {',
                '    vec4 light = tex(LightmapSampler, t1);',
                '    vec2 seen = tex(VisibilityTextureSampler, t1).xy - 0.5;',
                '    return vec4(clamp(seen.x * 2.0 + 0.5, 0.0, 1.0), clamp(seen.y * 5.0 + 0.5, 0.0, 1.0), light.x,',
                '                light.y);',
                '}'].join('\n'),
            // Water.fxo, Default (ps_2_0): two normals, each of a pair of
            // normal maps mixed by the water's depth, added, scaled by the
            // visibility's w and halved; the eye's direction reflected on
            // them picks the sky's colour, darkened by the visibility's z,
            // added (ONE, ONE) to the colour drawn. The normal maps are V8U8
            // in Direct3D (signed); the browser keeps the file's bytes, read
            // here as Direct3D's conversion makes them (0..1 to -1..1).
            'Water.Default': [
                'uniform sampler2D NormalMapSamplerA;',
                'uniform sampler2D NormalMapSamplerB;',
                'uniform sampler2D NormalMapSamplerC;',
                'uniform sampler2D NormalMapSamplerD;',
                'uniform sampler2D SkyHemisphereSampler;',
                'uniform sampler2D VisibilityTextureSampler;',
                'uniform sampler2D WaterDepthTextureSampler;',
                'vec2 normalAt(sampler2D s, vec2 uv) { return tex(s, uv).rg * 2.0 - 1.0; }',
                'vec4 effect() {',
                '    float depth = tex(WaterDepthTextureSampler, t2).a;',
                '    vec4 seen = tex(VisibilityTextureSampler, t2);',
                '    vec2 b = mix(normalAt(NormalMapSamplerD, t1), normalAt(NormalMapSamplerB, t1), depth);',
                '    vec2 a = mix(normalAt(NormalMapSamplerC, t0), normalAt(NormalMapSamplerA, t0), depth);',
                '    vec2 n = b * inversesqrt(dot(b, b)) + a * inversesqrt(dot(a, a));',
                '    n = n * seen.w * 0.5;',
                '    vec3 normal = vec3(n, 1.0 - length(n));',
                '    vec3 eye = normalize(t3);',
                '    vec2 reflected = n * -(2.0 * dot(eye, normal)) + eye.xy;',
                '    vec3 sky = tex(SkyHemisphereSampler, (reflected + 1.0) * 0.5).rgb;',
                '    return vec4(sky * seen.z, 0.0);',
                '}'].join('\n'),
        },

        // The effects' pixel shaders, translated from their bytecode
        // (the effects' .fxo files, disassembled). Constants are the
        // effect's parameters by name, each a
        // register of four floats; samplers are named as in the shader's
        // constant table.
        sources: {
            // CopyDirect.fxo, RenderScene (ps_2_0): the texture, each colour
            // channel raised to g_fGamma (exp(log(|c|) * gamma); 1 unless the
            // game sets it).
            'CopyDirect': [
                'uniform sampler2D TextureSampler;',
                'uniform vec4 g_fGamma;',
                'vec4 effect() {',
                '    vec4 c = tex(TextureSampler, t0);',
                '    return vec4(pow(abs(c.rgb), vec3(g_fGamma.x)), c.a);',
                '}'].join('\n'),

            // UIOverlay.fxo, RenderScene (ps_2_0): the UI composition
            // buffer as it is; the pass's states do the rest (its alpha is a
            // transparency: 255 discarded, the others blended ONE, SRCALPHA).
            'UIOverlay': [
                'uniform sampler2D TextureSampler;',
                'vec4 effect() { return tex(TextureSampler, t0); }'].join('\n'),
        },

        // CombineTerrainSprite.fxo: the terrain lit, the sprites of the
        // 8-bit sprite buffer through the palettes, the fog and the black of
        // the unexplored. What its four techniques share.
        combine: [
            'uniform sampler2D TerrainTextureSampler;',     // the terrain as drawn
            'uniform sampler2D TerrainAttributeSampler;',   // x seen, y not fogged, z diffuse light, w ambient
            'uniform sampler2D SpriteTextureSampler;',      // the sprite buffer: palette indices (A8)
            'uniform sampler2D AttributeTextureSampler;',   // its attribute bytes (A8)
            'uniform sampler2D PaletteSampler;',            // 256 x 16: the game's palette, the players'
            'uniform vec4 g_ShadowScalar;',
            'uniform vec4 g_SpriteBufferSize;',
            'uniform vec4 g_FogWeakness;',
            'uniform vec4 g_Shadows;',
            'uniform vec4 vLightColorDiffuse;',
            'uniform vec4 vLightColorAmbient;',
            'uniform vec4 vLightColorBase;',
            // The attribute byte at a place: bits 0-3 the palette row (the
            // player), 0x20 shadow, 0x40 a sprite, 0x80 the sprite says itself
            // whether it is fogged (0x40 then).
            'float attributeAt(vec2 uv) { return floor(tex(AttributeTextureSampler, uv).a * 255.0 + 0.5); }',
            // Whether a bit of it is set, tested as the shaders test it.
            'bool has(float a, float bit) { return fract(a / (2.0 * bit)) >= 0.5; }',
            // The sprite's colour: its index in its player's row of the
            // palette, darker under a shadow.
            'vec3 spriteColour(float a) {',
            '    vec3 colour = tex(PaletteSampler, vec2(tex(SpriteTextureSampler, t0).a, fract(a / 16.0))).rgb;',
            '    return has(a, 32.0) ? colour * g_ShadowScalar.x : colour;',
            '}',
            // The terrain lit (with the ambient weight of its attributes
            // when g_Shadows is set), fogged by g_FogWeakness (always the
            // first lighting), or the sprite's colour where there is a sprite;
            // the fog and the black of the unexplored from the terrain's
            // attributes, or the sprite's own.
            'vec4 compose(float a, vec3 diffuse, vec4 terrainAttribute) {',
            '    vec3 terrain = tex(TerrainTextureSampler, t0).rgb;',
            '    vec3 lit = terrain * (diffuse + vLightColorAmbient.rgb + vLightColorBase.rgb);',
            '    vec3 fogged = lit * g_FogWeakness.x;',
            '    if (g_Shadows.x > 0.0)',
            '        lit = terrain * (vLightColorAmbient.rgb * terrainAttribute.w + diffuse + vLightColorBase.rgb);',
            '    if (a >= 64.0) {',
            '        lit = spriteColour(a);',
            '        fogged = lit * g_FogWeakness.x;',
            '    }',
            '    float clear = terrainAttribute.y;',
            '    float seen = terrainAttribute.x;',
            '    if (a >= 128.0) {',
            '        clear = has(a, 64.0) ? 0.0 : 1.0;',
            '        seen = 1.0;',
            '    }',
            '    return vec4(seen * mix(fogged, lit, clear), 1.0);',
            '}'].join('\n'),

        combineTechniques: {
            // Default (ps_3_0): the shadow's edge softened along the line:
            // the light the diffuse keeps depends on the attribute bytes one
            // texel left and right (a preshader gives 1 / g_SpriteBufferSize.x).
            'CombineTerrainSprite.Default': [
                'vec4 effect() {',
                '    float texelWidth = 1.0 / g_SpriteBufferSize.x;',
                '    float left = attributeAt(t0 - vec2(texelWidth, 0.0));',
                '    float right = attributeAt(t0 + vec2(texelWidth, 0.0));',
                '    float a = attributeAt(t0);',
                '    float shade = a >= 32.0',
                '        ? (left >= 32.0 ? (right >= 32.0 ? 1.0 : 0.7) : (right >= 32.0 ? 0.7 : 0.4))',
                '        : (has(left, 32.0) ? (has(right, 32.0) ? 0.6 : 0.3) : (has(right, 32.0) ? 0.3 : 0.0));',
                '    vec4 terrainAttribute = tex(TerrainAttributeSampler, t0);',
                '    vec3 diffuse = terrainAttribute.z * vLightColorDiffuse.rgb * (1.0 - shade);',
                '    return compose(a, diffuse, terrainAttribute);',
                '}'].join('\n'),
            // NoShadowAA (ps_2_0): no diffuse light in a shadow.
            'CombineTerrainSprite.NoShadowAA': [
                'vec4 effect() {',
                '    float a = attributeAt(t0);',
                '    vec4 terrainAttribute = tex(TerrainAttributeSampler, t0);',
                '    vec3 diffuse = a >= 32.0 ? vec3(0.0) : terrainAttribute.z * vLightColorDiffuse.rgb;',
                '    return compose(a, diffuse, terrainAttribute);',
                '}'].join('\n'),
            // AllVisible (ps_2_0): as NoShadowAA without fog or black.
            'CombineTerrainSprite.AllVisible': [
                'vec4 effect() {',
                '    float a = attributeAt(t0);',
                '    vec4 terrainAttribute = tex(TerrainAttributeSampler, t0);',
                '    vec3 terrain = tex(TerrainTextureSampler, t0).rgb;',
                '    vec3 diffuse = a >= 32.0 ? vec3(0.0) : terrainAttribute.z * vLightColorDiffuse.rgb;',
                '    vec3 lit = g_Shadows.x > 0.0',
                '        ? terrain * (vLightColorAmbient.rgb * terrainAttribute.w + diffuse + vLightColorBase.rgb)',
                '        : terrain * (diffuse + vLightColorAmbient.rgb + vLightColorBase.rgb);',
                '    return vec4(a >= 64.0 ? spriteColour(a) : lit, 1.0);',
                '}'].join('\n'),
            // DebugAttribute (ps_2_0): the attribute bits as colours: red
            // 0x80, green a hash of the player (fract(a * 11 / 16)), blue
            // 0x40; at 0.3 under a shadow, grey for a shadow on the terrain.
            'CombineTerrainSprite.DebugAttribute': [
                'vec4 effect() {',
                '    float a = attributeAt(t0);',
                '    vec3 bits = vec3(a >= 128.0 ? 1.0 : 0.0, fract(a * 0.6875), has(a, 64.0) ? 1.0 : 0.0);',
                '    vec3 shadowed = a >= 64.0 ? bits * 0.3 : vec3(0.3);',
                '    return vec4(has(a, 32.0) ? shadowed : bits, 1.0);',
                '}'].join('\n'),
        },

        // The program of a name, made the first time: a pixel shader's
        // translation with the transformed vertices', or "vertex+pixel", a
        // mesh's vertex shader's and pixel shader's.
        program: function(name) {
            if (name in WebGL.programs)
                return WebGL.programs[name];
            var made = null;
            var parts = name.split('+');
            if (parts.length == 2) {
                var vertex = WebGL.vertexSources[parts[0]], pixel = WebGL.meshSources[parts[1]];
                if (vertex !== undefined && pixel !== undefined)
                    made = WebGL.link(WebGL.meshVertexPrelude + '\n' + vertex,
                                      WebGL.meshPrelude() + '\n' + pixel,
                                      ['position', 'texcoord', 'normal', 'texcoord1'], name);
                else
                    err('webgl.js: no translation of ' + name);
            }
            else {
                var source = WebGL.sources[name];
                if (source === undefined && name in WebGL.combineTechniques)
                    source = WebGL.combine + '\n' + WebGL.combineTechniques[name];
                if (source !== undefined)
                    made = WebGL.link(WebGL.transformed, WebGL.prelude + '\n' + source, ['position', 'texcoord'],
                                      name);
            }
            WebGL.programs[name] = made;
            return made;
        },

        meshPrelude: function() {
            return WebGL.prelude.replace('in vec2 t0;', 'in vec2 t0;\nin vec2 t1;\nin vec2 t2;\nin vec3 t3;');
        },

        link: function(vertexSource, fragmentSource, attributes, name) {
            var gl = WebGL.gl;
            var version = '#version 300 es\n';
            var shader = (type, source) => {
                var made = gl.createShader(type);
                gl.shaderSource(made, version + source);
                gl.compileShader(made);
                if (!gl.getShaderParameter(made, gl.COMPILE_STATUS))
                    err('webgl.js: ' + name + ': ' + gl.getShaderInfoLog(made));
                return made;
            };
            var program = gl.createProgram();
            gl.attachShader(program, shader(gl.VERTEX_SHADER, vertexSource));
            gl.attachShader(program, shader(gl.FRAGMENT_SHADER, fragmentSource));
            attributes.forEach((attribute, index) => gl.bindAttribLocation(program, index, attribute));
            gl.linkProgram(program);
            if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
                err('webgl.js: ' + name + ' does not link: ' + gl.getProgramInfoLog(program));
                return null;
            }
            return {program: program, uniforms: {}};
        },

        uniform: function(entry, name) {
            if (!(name in entry.uniforms))
                entry.uniforms[name] = WebGL.gl.getUniformLocation(entry.program, name);
            return entry.uniforms[name];
        },

        // The framebuffer that draws into a texture.
        framebuffer: function(entry) {
            var gl = WebGL.gl;
            if (!entry.framebuffer) {
                entry.framebuffer = gl.createFramebuffer();
                gl.bindFramebuffer(gl.FRAMEBUFFER, entry.framebuffer);
                gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, entry.texture, 0);
            }
            gl.bindFramebuffer(gl.FRAMEBUFFER, entry.framebuffer);
        },

        // The buffers and programs of a new context.
        setUp: function() {
            var gl = WebGL.gl;
            WebGL.textures = {};
            WebGL.buffers = {};
            WebGL.programs = {};
            WebGL.current = null;
            WebGL.vertices = gl.createBuffer();
            WebGL.corners = gl.createBuffer();
            gl.bindBuffer(gl.ARRAY_BUFFER, WebGL.corners);
            gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([0, 0, 1, 0, 0, 1, 1, 1]), gl.STATIC_DRAW);
            gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
            gl.pixelStorei(gl.PACK_ALIGNMENT, 1);
            gl.disable(gl.DEPTH_TEST);
            gl.disable(gl.DITHER);
            // Present: the back buffer, upside down (row 0 is its top), its
            // colours unswizzled, opaque as the screen is.
            WebGL.present = WebGL.link([
                'in vec2 corner;',
                'out vec2 uv;',
                'void main() {',
                '    uv = vec2(corner.x, 1.0 - corner.y);',
                '    gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);',
                '}'].join('\n'), [
                'precision highp float;',
                'in vec2 uv;',
                'uniform sampler2D backBuffer;',
                'out vec4 colour;',
                'void main() { colour = vec4(texture(backBuffer, uv).bgr, 1.0); }'].join('\n'), ['corner'], 'Present');
        },

        filter: function(value) {
            return value >= 2 ? WebGL.gl.LINEAR : WebGL.gl.NEAREST;    // D3DTEXF_LINEAR and better; one level only
        },

        address: function(value) {
            var gl = WebGL.gl;
            switch (value) {
            case 2: case 5: return gl.MIRRORED_REPEAT;     // MIRROR, MIRRORONCE
            case 3: case 4: return gl.CLAMP_TO_EDGE;       // CLAMP, BORDER (no border colour in WebGL)
            default: return gl.REPEAT;                     // WRAP
            }
        },

        blendFactor: function(value) {
            var gl = WebGL.gl;
            return [gl.ONE, gl.ZERO, gl.ONE, gl.SRC_COLOR, gl.ONE_MINUS_SRC_COLOR, gl.SRC_ALPHA,
                    gl.ONE_MINUS_SRC_ALPHA, gl.DST_ALPHA, gl.ONE_MINUS_DST_ALPHA, gl.DST_COLOR,
                    gl.ONE_MINUS_DST_COLOR, gl.SRC_ALPHA_SATURATE][value] || gl.ONE;
        },

        blendOperation: function(value) {
            var gl = WebGL.gl;
            return [gl.FUNC_ADD, gl.FUNC_ADD, gl.FUNC_SUBTRACT, gl.FUNC_REVERSE_SUBTRACT, gl.MIN, gl.MAX][value]
                || gl.FUNC_ADD;
        },

        applyCursor: function() {
            var canvas = Module['canvas'];
            if (canvas && canvas.style)
                canvas.style.cursor = WebGL.cursorShown ? (WebGL.cursor || 'default') : 'none';
            // The same picture for the pointer the page draws while the
            // canvas holds it (window.cpp, WebListen).
            if (typeof Module['pointerLook'] === 'function')
                Module['pointerLook']();
        },

        // A check of what the game's colours come from, written once to the
        // page's log a few seconds into the first game ("graphics check:"
        // lines): the browser and its graphics, the errors WebGL has kept,
        // the palette files as the game read them, and the palette texture
        // read back. A player whose sprites come out black (the palette's
        // colours all black) sends these lines, and they say whether the
        // files, the texture or the drawing is at fault.
        check: function() {
            var gl = WebGL.gl;
            var say = function(text) { out('graphics check: ' + text); };
            try {
                say(navigator.userAgent);
                var info = gl.getExtension('WEBGL_debug_renderer_info');
                say(gl.getParameter(gl.VERSION) + '; ' +
                    (info ? gl.getParameter(info.UNMASKED_RENDERER_WEBGL) : gl.getParameter(gl.RENDERER)));
                var names = {};
                names[gl.INVALID_ENUM] = 'INVALID_ENUM'; names[gl.INVALID_VALUE] = 'INVALID_VALUE';
                names[gl.INVALID_OPERATION] = 'INVALID_OPERATION'; names[gl.OUT_OF_MEMORY] = 'OUT_OF_MEMORY';
                names[gl.INVALID_FRAMEBUFFER_OPERATION] = 'INVALID_FRAMEBUFFER_OPERATION';
                names[gl.CONTEXT_LOST_WEBGL] = 'CONTEXT_LOST';
                var errors = [];
                for (var e = gl.getError(), n = 0; e !== gl.NO_ERROR && n < 8; e = gl.getError(), n++)
                    errors.push(names[e] || e);
                say('WebGL errors so far: ' + (errors.join(', ') || 'none'));
                // The palette files, as the game's own reads see them.
                var root = Module.resourcesRoot;
                var files = ['_common/drs/interface/50500.bina'];
                try {
                    FS.readdir(root + '/_common/dat').forEach(function(name) {
                        if (/\.pal$/i.test(name)) files.push('_common/dat/' + name);
                    });
                } catch (error) { say('no _common/dat folder: ' + error); }
                files.forEach(function(path) {
                    try {
                        var bytes = FS.readFile(root + '/' + path);
                        var sum = 0, lines = 0;
                        for (var i = 0; i < bytes.length; i++) {
                            sum = (sum + bytes[i] * (i % 251 + 1)) >>> 0;
                            if (bytes[i] === 10) lines++;
                        }
                        var head = '';
                        for (var j = 0; j < Math.min(20, bytes.length); j++)
                            head += bytes[j] >= 32 && bytes[j] < 127 ? String.fromCharCode(bytes[j]) : '\\x' + ('0' + bytes[j].toString(16)).slice(-2);
                        say(path + ': ' + bytes.length + ' bytes, ' + lines + ' lines, sum ' + sum.toString(16) + ', starts "' + head + '"');
                    } catch (error) { say(path + ': NOT READ (' + error + ')'); }
                });
                // The palette texture (256 by 16: the game's palette, then the
                // players'), read back from the graphics card.
                var found = 0;
                Object.keys(WebGL.textures).forEach(function(id) {
                    var entry = WebGL.textures[id];
                    if (entry.width !== 256 || entry.height !== 16 || entry.alphaOnly)
                        return;
                    found++;
                    var before = gl.getParameter(gl.FRAMEBUFFER_BINDING);
                    var framebuffer = gl.createFramebuffer();
                    gl.bindFramebuffer(gl.FRAMEBUFFER, framebuffer);
                    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, entry.texture, 0);
                    var pixels = new Uint8Array(256 * 16 * 4);
                    var complete = gl.checkFramebufferStatus(gl.FRAMEBUFFER) === gl.FRAMEBUFFER_COMPLETE;
                    if (complete)
                        gl.readPixels(0, 0, 256, 16, gl.RGBA, gl.UNSIGNED_BYTE, pixels);
                    gl.bindFramebuffer(gl.FRAMEBUFFER, before);
                    gl.deleteFramebuffer(framebuffer);
                    if (!complete) { say('palette texture ' + id + ': could not be read back'); return; }
                    var rows = [];
                    for (var row = 0; row < 16; row++) {
                        var lit = 0;
                        for (var x = 0; x < 256; x++) {
                            var at = (row * 256 + x) * 4;
                            if (pixels[at] || pixels[at + 1] || pixels[at + 2]) lit++;
                        }
                        rows.push(lit);
                    }
                    var hex = function(x) {
                        return '#' + [0, 1, 2].map(function(c) { return ('0' + pixels[x * 4 + c].toString(16)).slice(-2); }).join('');
                    };
                    say('palette texture ' + id + ': colours that are not black, by row: ' + rows.join(' ') +
                        '; entries 1, 16, 100, 254 of row 0: ' + [1, 16, 100, 254].map(hex).join(' '));
                    if (rows[0] < 16)
                        say('THE PALETTE IS BLACK: every sprite, icon and the small map will be drawn black');
                });
                if (!found) say('no palette texture was made');
                var missing = Module.missingFiles || [];
                var likely = missing.filter(function(name) { return /\\.(pal|bina|col|icm|dat)$|palette/i.test(name); });
                say(missing.length + ' files asked for and not found; of a palette\'s or a table\'s kind: ' +
                    (likely.slice(0, 10).join(', ') || 'none'));
            } catch (error) {
                say('failed: ' + error);
            }
        },
    },

    // Makes the WebGL 2 context of the page's canvas; 0 when there is none.
    WebGLStart__deps: ['$WebGL'],
    WebGLStart: () => {
        var canvas = Module['canvas'];
        if (typeof document === 'undefined' || !canvas || !canvas.getContext)
            return 0;
        var gl = canvas.getContext('webgl2', {alpha: false, antialias: false, depth: false, stencil: false,
                                              premultipliedAlpha: false, preserveDrawingBuffer: false});
        if (!gl)
            return 0;
        WebGL.gl = gl;
        canvas.addEventListener('webglcontextlost', (event) => {
            event.preventDefault();
            WebGL.lost = true;
        });
        canvas.addEventListener('webglcontextrestored', () => {
            WebGL.lost = false;
            WebGL.restored = true;
        });
        WebGL.setUp();
        return 1;
    },

    // 0 ready, 1 lost, 2 given back and waiting for the device's Reset.
    WebGLStatus__deps: ['$WebGL'],
    WebGLStatus: () => WebGL.lost ? 1 : WebGL.restored ? 2 : 0,

    // Starts over in the context the page gave back; returns its generation.
    WebGLRestart__deps: ['$WebGL'],
    WebGLRestart: () => {
        WebGL.restored = false;
        WebGL.setUp();
        return ++WebGL.generation;
    },

    WebGLCreateTexture__deps: ['$WebGL'],
    WebGLCreateTexture: (width, height, alphaOnly, bits, pitch) => {
        var gl = WebGL.gl;
        var texture = gl.createTexture();
        var format = alphaOnly ? gl.ALPHA : gl.RGBA;
        gl.bindTexture(gl.TEXTURE_2D, texture);
        gl.pixelStorei(gl.UNPACK_ROW_LENGTH, alphaOnly ? pitch : pitch >> 2);
        gl.texImage2D(gl.TEXTURE_2D, 0, format, width, height, 0, format, gl.UNSIGNED_BYTE,
                      bits ? HEAPU8.subarray(bits, bits + pitch * height) : null);
        gl.pixelStorei(gl.UNPACK_ROW_LENGTH, 0);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
        var id = WebGL.nextTexture++;
        WebGL.textures[id] = {texture: texture, framebuffer: null, width: width, height: height,
                              alphaOnly: alphaOnly};
        return id;
    },

    // A rectangle of memory (rows `pitch` bytes apart) into a texture.
    WebGLUpload__deps: ['$WebGL'],
    WebGLUpload: (id, x, y, width, height, alphaOnly, bits, pitch) => {
        var gl = WebGL.gl;
        var entry = WebGL.textures[id];
        if (!entry)
            return;
        var format = alphaOnly ? gl.ALPHA : gl.RGBA;
        var end = bits + pitch * (height - 1) + width * (alphaOnly ? 1 : 4);
        gl.bindTexture(gl.TEXTURE_2D, entry.texture);
        gl.pixelStorei(gl.UNPACK_ROW_LENGTH, alphaOnly ? pitch : pitch >> 2);
        gl.texSubImage2D(gl.TEXTURE_2D, 0, x, y, width, height, format, gl.UNSIGNED_BYTE, HEAPU8.subarray(bits, end));
        gl.pixelStorei(gl.UNPACK_ROW_LENGTH, 0);
    },

    // A texture WebGL drew into, back into memory.
    WebGLRead__deps: ['$WebGL'],
    WebGLRead: (id, width, height, bits, pitch) => {
        var gl = WebGL.gl;
        var entry = WebGL.textures[id];
        if (!entry || entry.alphaOnly)
            return;
        WebGL.framebuffer(entry);
        gl.pixelStorei(gl.PACK_ROW_LENGTH, pitch >> 2);
        gl.readPixels(0, 0, width, height, gl.RGBA, gl.UNSIGNED_BYTE, HEAPU8.subarray(bits, bits + pitch * height));
        gl.pixelStorei(gl.PACK_ROW_LENGTH, 0);
    },

    WebGLDeleteTexture__deps: ['$WebGL'],
    WebGLDeleteTexture: (id) => {
        var entry = WebGL.textures[id];
        if (!entry)
            return;
        WebGL.gl.deleteTexture(entry.texture);
        if (entry.framebuffer)
            WebGL.gl.deleteFramebuffer(entry.framebuffer);
        delete WebGL.textures[id];
    },

    // Fills a rectangle of a texture with a colour given in its byte order.
    WebGLFill__deps: ['$WebGL'],
    WebGLFill: (id, x, y, width, height, b, g, r, a) => {
        var gl = WebGL.gl;
        var entry = WebGL.textures[id];
        if (!entry)
            return;
        WebGL.framebuffer(entry);
        gl.viewport(0, 0, entry.width, entry.height);
        gl.enable(gl.SCISSOR_TEST);
        gl.scissor(x, y, width, height);
        gl.colorMask(true, true, true, true);
        gl.clearColor(b / 255, g / 255, r / 255, a / 255);
        gl.clear(gl.COLOR_BUFFER_BIT);
        gl.disable(gl.SCISSOR_TEST);
    },

    // The program of the next draw: 0 when it does not exist or compile.
    WebGLUseProgram__deps: ['$WebGL', '$UTF8ToString'],
    WebGLUseProgram: (name) => {
        var entry = WebGL.program(UTF8ToString(name));
        WebGL.current = entry;
        if (!entry)
            return 0;
        WebGL.gl.useProgram(entry.program);
        return 1;
    },

    // A sampler of the program: a texture on a unit, its filters and
    // addressing (Direct3D's D3DTEXF and D3DTADDRESS values).
    WebGLSampler__deps: ['$WebGL', '$UTF8ToString'],
    WebGLSampler: (name, unit, id, minFilter, magFilter, addressU, addressV) => {
        var gl = WebGL.gl;
        var entry = WebGL.textures[id];
        gl.activeTexture(gl.TEXTURE0 + unit);
        gl.bindTexture(gl.TEXTURE_2D, entry ? entry.texture : null);
        if (entry) {
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, WebGL.filter(minFilter));
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, WebGL.filter(magFilter));
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, WebGL.address(addressU));
            gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, WebGL.address(addressV));
        }
        var location = WebGL.uniform(WebGL.current, UTF8ToString(name));
        if (location)
            gl.uniform1i(location, unit);
        gl.activeTexture(gl.TEXTURE0);
    },

    // A constant of the program: a parameter of the effect, by its name;
    // four floats, or sixteen for a matrix (its rows one after the other).
    WebGLConstant__deps: ['$WebGL', '$UTF8ToString'],
    WebGLConstant: (name, values, count) => {
        var location = WebGL.uniform(WebGL.current, UTF8ToString(name));
        if (!location)
            return;
        var floats = HEAPF32.subarray(values >> 2, (values >> 2) + count);
        if (count == 16)
            WebGL.gl.uniformMatrix4fv(location, false, floats);
        else
            WebGL.gl.uniform4f(location, floats[0], floats[1], floats[2], floats[3]);
    },

    // Direct3D's blending states (D3DBLEND, D3DBLENDOP) and the channels
    // written (D3DCOLORWRITEENABLE: 1 red, 2 green, 4 blue, 8 alpha; the
    // texture's red is Direct3D's blue).
    WebGLBlend__deps: ['$WebGL'],
    WebGLBlend: (enable, source, destination, operation, separate, sourceAlpha, destinationAlpha, operationAlpha,
                 writeMask) => {
        var gl = WebGL.gl;
        if (enable) {
            gl.enable(gl.BLEND);
            if (!separate) {
                sourceAlpha = source;
                destinationAlpha = destination;
                operationAlpha = operation;
            }
            gl.blendFuncSeparate(WebGL.blendFactor(source), WebGL.blendFactor(destination),
                                 WebGL.blendFactor(sourceAlpha), WebGL.blendFactor(destinationAlpha));
            gl.blendEquationSeparate(WebGL.blendOperation(operation), WebGL.blendOperation(operationAlpha));
        }
        else
            gl.disable(gl.BLEND);
        gl.colorMask(!!(writeMask & 4), !!(writeMask & 2), !!(writeMask & 1), !!(writeMask & 8));
    },

    WebGLAlphaTest__deps: ['$WebGL'],
    WebGLAlphaTest: (enable, comparison, reference) => {
        WebGL.alphaTest = [enable ? 1 : 0, comparison, reference];
    },

    // Draws transformed vertices (x, y, z, 1/w, u, v each) into a texture,
    // with the program, samplers, constants and states set before. The cull
    // mode is Direct3D's: as the texture is not turned, Direct3D's
    // counter-clockwise is WebGL's clockwise.
    WebGLDraw__deps: ['$WebGL'],
    WebGLDraw: (id, width, height, primitive, vertices, count, cull) => {
        var gl = WebGL.gl;
        var entry = WebGL.textures[id];
        var program = WebGL.current;
        if (!entry || !program)
            return;
        WebGL.framebuffer(entry);
        gl.viewport(0, 0, width, height);
        var location = WebGL.uniform(program, 'web_targetSize');
        if (location)
            gl.uniform2f(location, width, height);
        location = WebGL.uniform(program, 'web_alphaTest');
        if (location)
            gl.uniform3f(location, WebGL.alphaTest[0], WebGL.alphaTest[1], WebGL.alphaTest[2]);
        if (cull == 2 || cull == 3) {           // D3DCULL_CW, D3DCULL_CCW
            gl.enable(gl.CULL_FACE);
            gl.frontFace(gl.CCW);
            gl.cullFace(cull == 3 ? gl.BACK : gl.FRONT);
        }
        else
            gl.disable(gl.CULL_FACE);
        gl.bindBuffer(gl.ARRAY_BUFFER, WebGL.vertices);
        gl.bufferData(gl.ARRAY_BUFFER, HEAPF32.subarray(vertices >> 2, (vertices >> 2) + count * 6), gl.STREAM_DRAW);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 4, gl.FLOAT, false, 24, 0);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 2, gl.FLOAT, false, 24, 16);
        var modes = [gl.TRIANGLES, gl.POINTS, gl.LINES, gl.LINE_STRIP, gl.TRIANGLES, gl.TRIANGLE_STRIP,
                     gl.TRIANGLE_FAN];
        gl.drawArrays(modes[primitive] || gl.TRIANGLES, 0, count);
        gl.disable(gl.CULL_FACE);
        gl.disable(gl.BLEND);
        gl.colorMask(true, true, true, true);
    },

    // A vertex or index buffer of the device.
    WebGLCreateBuffer__deps: ['$WebGL'],
    WebGLCreateBuffer: () => {
        var id = WebGL.nextBuffer++;
        WebGL.buffers[id] = {buffer: WebGL.gl.createBuffer()};
        return id;
    },

    // Its bytes, all of them (an index buffer is bound only as one: WebGL
    // keeps a buffer to one kind).
    WebGLBufferData__deps: ['$WebGL'],
    WebGLBufferData: (id, indices, bytes, size) => {
        var gl = WebGL.gl;
        var entry = WebGL.buffers[id];
        if (!entry)
            return;
        var target = indices ? gl.ELEMENT_ARRAY_BUFFER : gl.ARRAY_BUFFER;
        gl.bindBuffer(target, entry.buffer);
        gl.bufferData(target, HEAPU8.subarray(bytes, bytes + size), gl.STATIC_DRAW);
    },

    WebGLDeleteBuffer__deps: ['$WebGL'],
    WebGLDeleteBuffer: (id) => {
        var entry = WebGL.buffers[id];
        if (!entry)
            return;
        WebGL.gl.deleteBuffer(entry.buffer);
        delete WebGL.buffers[id];
    },

    // Draws vertices a vertex shader transforms (a mesh: its position,
    // texture coordinate, normal and second texture coordinate at those
    // offsets of each vertex, -1 for none) into the viewport of a texture,
    // with the program, samplers, constants and states set before: `count`
    // indices from index `first` of an index buffer, or `count` vertices
    // from vertex `first` without one. Culling as WebGLDraw's: the
    // viewport's rows are the texture's, Direct3D's top first.
    WebGLDrawMesh__deps: ['$WebGL'],
    WebGLDrawMesh: (id, x, y, width, height, primitive, vertexBuffer, stride, position, positionSize, texcoord,
                    normal, texcoord1, indexBuffer, index32, first, count, cull) => {
        var gl = WebGL.gl;
        var entry = WebGL.textures[id];
        var program = WebGL.current;
        var vertices = WebGL.buffers[vertexBuffer];
        var indices = indexBuffer ? WebGL.buffers[indexBuffer] : null;
        if (!entry || !program || !vertices || (indexBuffer && !indices))
            return;
        WebGL.framebuffer(entry);
        gl.viewport(x, y, width, height);
        var location = WebGL.uniform(program, 'web_viewSize');
        if (location)
            gl.uniform2f(location, width, height);
        location = WebGL.uniform(program, 'web_alphaTest');
        if (location)
            gl.uniform3f(location, WebGL.alphaTest[0], WebGL.alphaTest[1], WebGL.alphaTest[2]);
        if (cull == 2 || cull == 3) {           // D3DCULL_CW, D3DCULL_CCW
            gl.enable(gl.CULL_FACE);
            gl.frontFace(gl.CCW);
            gl.cullFace(cull == 3 ? gl.BACK : gl.FRONT);
        }
        else
            gl.disable(gl.CULL_FACE);
        gl.bindBuffer(gl.ARRAY_BUFFER, vertices.buffer);
        [[position, positionSize], [texcoord, 2], [normal, 3], [texcoord1, 2]].forEach((attribute, index) => {
            if (attribute[0] >= 0) {
                gl.enableVertexAttribArray(index);
                gl.vertexAttribPointer(index, attribute[1], gl.FLOAT, false, stride, attribute[0]);
            }
            else
                gl.disableVertexAttribArray(index);
        });
        var modes = [gl.TRIANGLES, gl.POINTS, gl.LINES, gl.LINE_STRIP, gl.TRIANGLES, gl.TRIANGLE_STRIP,
                     gl.TRIANGLE_FAN];
        if (indices) {
            gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, indices.buffer);
            gl.drawElements(modes[primitive] || gl.TRIANGLES, count, index32 ? gl.UNSIGNED_INT : gl.UNSIGNED_SHORT,
                            first * (index32 ? 4 : 2));
        }
        else
            gl.drawArrays(modes[primitive] || gl.TRIANGLES, first, count);
        gl.disableVertexAttribArray(2);
        gl.disableVertexAttribArray(3);
        gl.disable(gl.CULL_FACE);
        gl.disable(gl.BLEND);
        gl.colorMask(true, true, true, true);
    },

    // Shows a texture (the back buffer) on the canvas, stretched to it.
    WebGLPresent__deps: ['$WebGL'],
    WebGLPresent: (id, width, height) => {
        var gl = WebGL.gl;
        var entry = WebGL.textures[id];
        if (!entry || !WebGL.present)
            return;
        // Once, some frames into the first game: the graphics check.
        if (Module.inGame && !WebGL.checked && (WebGL.gameFrames = (WebGL.gameFrames || 0) + 1) === 150) {
            WebGL.checked = true;
            WebGL.check();
        }
        gl.bindFramebuffer(gl.FRAMEBUFFER, null);
        var canvasWidth = gl.drawingBufferWidth, canvasHeight = gl.drawingBufferHeight;
        gl.viewport(0, 0, canvasWidth, canvasHeight);
        gl.disable(gl.BLEND);
        gl.disable(gl.SCISSOR_TEST);
        gl.disable(gl.CULL_FACE);
        gl.colorMask(true, true, true, true);
        gl.useProgram(WebGL.present.program);
        gl.activeTexture(gl.TEXTURE0);
        gl.bindTexture(gl.TEXTURE_2D, entry.texture);
        var filter = width == canvasWidth && height == canvasHeight ? gl.NEAREST : gl.LINEAR;
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, filter);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, filter);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
        gl.uniform1i(WebGL.uniform(WebGL.present, 'backBuffer'), 0);
        gl.bindBuffer(gl.ARRAY_BUFFER, WebGL.corners);
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 8, 0);
        gl.disableVertexAttribArray(1);
        gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
        // The frame is on the canvas until the page next paints: the
        // page's recorder (demo/record.js) copies it now.
        if (typeof Module['afterPresent'] === 'function')
            Module['afterPresent']();
    },

    // The device's cursor (IDirect3DDevice9::SetCursorProperties): the
    // surface's picture as the canvas's CSS cursor, its hot spot where the
    // game says.
    WebCursorImage__deps: ['$WebGL'],
    WebCursorImage: (bits, width, height, pitch, hotX, hotY) => {
        if (typeof document === 'undefined')
            return;
        var bytes = HEAPU8.slice(bits, bits + pitch * height);
        var same = WebGL.cursorBytes && WebGL.cursorBytes.length == bytes.length
            && WebGL.cursorBytes.every((value, index) => value == bytes[index]) && WebGL.cursorHot == hotX + ',' + hotY;
        if (!same) {
            var picture = document.createElement('canvas');
            picture.width = width;
            picture.height = height;
            var context = picture.getContext('2d');
            var image = context.createImageData(width, height);
            for (var y = 0; y < height; y++) {
                for (var x = 0; x < width; x++) {
                    var from = y * pitch + x * 4, to = (y * width + x) * 4;
                    image.data[to] = bytes[from + 2];
                    image.data[to + 1] = bytes[from + 1];
                    image.data[to + 2] = bytes[from];
                    image.data[to + 3] = bytes[from + 3];
                }
            }
            context.putImageData(image, 0, 0);
            var address = picture.toDataURL();
            WebGL.cursor = 'url(' + address + ') ' + hotX + ' ' + hotY + ', default';
            Module['cursorPicture'] = [address, hotX, hotY];
            WebGL.cursorBytes = bytes;
            WebGL.cursorHot = hotX + ',' + hotY;
        }
        if (WebGL.cursorShown)
            WebGL.applyCursor();
    },

    WebCursorShow__deps: ['$WebGL'],
    WebCursorShow: (show) => {
        WebGL.cursorShown = !!show;
        WebGL.applyCursor();
    },
});
