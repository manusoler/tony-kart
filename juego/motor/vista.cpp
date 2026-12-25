#include "vista.h"
#include "modelos.h"
#include <zlib.h>
#include <cstddef>
extern "C" const unsigned char font_start[], font_end[];
namespace kart {
static const char* const worldVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec3 position;
layout(location=1) in vec4 paint;
layout(location=2) in vec4 normal;
layout(location=3) in vec2 st;
uniform mat4 vp;
uniform vec3 eye;
out highp vec3 pos;
out highp vec3 norm;
out highp vec2 uv;
out highp vec3 color;

flat out highp int kind;
void main(){
    gl_Position=vp*vec4(position,1.0);
    pos=position;
    norm=normal.xyz;
    color=paint.rgb;
    kind=int(paint.w*255.0+0.5);
    uv=st;

}
)";
static const char* const worldFrag = R"(#version 300 es
precision highp float;
precision highp sampler2DShadow;
in vec3 pos;
in vec3 norm;
in vec2 uv;
in vec3 color;

flat in int kind;
uniform sampler2D font;
uniform sampler2DShadow shadows;
uniform vec3 eye;
uniform float time;
uniform float dusk;
uniform float hasMap;
uniform float opacity;
// Centro proyectado del piloto y distancia límite de los objetos de primer plano.
// Un límite negativo marca los rivales que se dibujan con transparencia parcial.
uniform vec4 viewPort;
// Altura a partir de la cual un objeto cercano se recorta para no tapar al piloto.
uniform float low;
out vec4 outColor;
float grain(vec2 a) {
    vec3 p=fract(vec3(a.xyx)*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
void main() {
#ifndef SOLIDO
    if(viewPort.w*gl_FragCoord.w>1. && pos.y>low){
        vec2 st=(gl_FragCoord.xy-viewPort.xy)*viewPort.z;
        float d2=dot(st,st);
        if(d2<.84)discard;
    }
#endif
    float night=smoothstep(.55,1.,dusk);
    vec3 haze=mix(mix(vec3(.765,.915,1.),vec3(1.,.748,.567),smoothstep(.0,.62,dusk)),vec3(.246,.219,.46),night);
    float dist=length(pos-eye);
    float t=clamp(dist*.0046,0.,1.);
    float fog=t*(.17+.678*t);
    if(kind==7)fog=.49;
    if(kind==10)fog=.092;
    if(kind==5)fog=smoothstep(35.,351.,dist);
    vec3 c=color;
    vec3 N=norm;
    if(kind==11){
        vec2 st=abs(uv*2.-1.);
        float dark=1.-smoothstep(.41,1.,dot(st*st,st*st));
        outColor=vec4(c,dark*.48);
        return;
    }
#ifndef SOLIDO
    if(kind==6){
        if(texture(font,uv).r<.37)discard;
    }
#endif
    if(kind==5){
        vec2 a=pos.xz;
        float b=sin(a.x*1.637+time)*.245+sin(a.y*3.1+time*1.481)*.28+sin(a.x*.643+a.y*4.52-time*.46)*.26;
        float foam=.24+.11*sin(a.y*.048+a.x*.03);
        c=mix(vec3(.067,.553,.821),vec3(.141,.842,.862),.18+.75*foam+b*.255);
        c+=.39*smoothstep(.555,.721,b)+.32*smoothstep(.93,1.,foam+.15*b);
        c=mix(c,vec3(.337,.33,.61)+.47*smoothstep(.3,.81,b),dusk*.87);
    }else if(kind==10){
        c=mix(mix(vec3(.737,.901,1.),c,smoothstep(-.86,.47,N.y)),haze,.78*dusk);
    }else if(kind!=1 && kind!=6){
        const vec3 sun=vec3(-.413,.829,.377);
        float lit=max(dot(sun,N),0.);
        float shade=1.;
        if(hasMap>0. && kind!=7 && kind!=12){
            // Un texel mide 0,23 m: sobre una pared equivale a bastante altura y la pared se
            // daría sombra a rayas. La muestra se separa de ella por su normal.
            vec3 q=pos+N*.34*(1.-abs(N.y));
            vec2 st=(q.xz-vec2(-.5,.455)*q.y)/472.+.5;
            float depth=1.-(pos.y+2.+.128+.069*(1.-lit))/72.;
            shade=texture(shadows,vec3(st,depth));
        }
        if(kind==3||kind==4||kind==9||kind==13){
            vec2 a=pos.xz;
            float fade=clamp(1.-fog*6.66,0.,1.);
            c+=(grain(floor(a*15.28))-.5)*fade*(kind==3?.047:.031);
            if(kind==13){
                vec2 p=abs(fract(a*.554)-.5);
                c-=.094*smoothstep(.484,.497,max(p.x,p.y))*fade;
            }else if(kind==3){
                float lane=min(abs(mod(a.x,60.)-30.),abs(mod(a.y,60.)-30.));
                c+=.028*(1.-smoothstep(.2,2.,abs(lane-3.5)));
            }else if(kind==4){
                c+=.019*step(.5,fract((a.x+a.y*.365)/6.7));
            }
        }
        vec3 ambient=vec3(.716,.774,.867)+.061*N.y;
        vec3 light=ambient+vec3(.318,.286,.22)*lit*shade;
        light*=mix(vec3(.876,.921,.96),vec3(1.),shade);
        if(kind==12)light=vec3(.96)+.25*lit;
        if(kind==2||kind==8||kind==15){
            vec3 V=normalize(eye-pos);
            vec3 refl=reflect(-V,N);
            float rim=1.-abs(dot(N,V));
            float spec=pow(max(0.,dot(refl,sun)),36.);
            if(kind==2){
                float top=smoothstep(-.39,.855,refl.y);
                c=mix(c*.669,vec3(.43,.817,.988),top*.866);
                c+=.115*rim+.061*step(.883,fract((pos.x+pos.z+pos.y*.528)*.44));
                c*=.936+.15*shade;
            }
            if(kind==8){
                c+=vec3(.118,.157,.189)*(rim*rim+.42*max(refl.y,0.))+.55*spec*shade;
                light+=.082;
            }
            if(kind==15)c=mix(c,vec3(.246,.463,.613),smoothstep(.39,.66,-refl.y)*.65)+spec*.76;
        }
        light=mix(light,vec3(.59,.62,.86)+shade*lit*vec3(.54,.277,.163),smoothstep(0.,.61,dusk)*.9);
        light=mix(light,vec3(.526,.556,.79)+.18*lit,night);
        if(kind==8||kind==12)light=mix(light,vec3(1.),.55*night);
        c*=light;
        if(kind==7)c+=.031*N.y;
    }
    float alpha=opacity;
    if(viewPort.w<0.){
        vec2 st=(gl_FragCoord.xy-viewPort.xy)*viewPort.z;
        st.x*=1.24;
        alpha=mix(opacity,1.,smoothstep(.72,2.38,dot(st,st)));
        // Un rival pegado a la cámara se atenúa entero: -1-w es cuánto.
        alpha=min(alpha,2.+viewPort.w);
    }
    outColor=vec4(mix(c,haze,fog),alpha);
}
)";
static const char* const shadowVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec3 p;
void main(){
    gl_Position=vec4((p.xz-vec2(-.50,.455)*p.y)/236.,1.-2.*(p.y+2.)/72.,1.);
}
)";
static const char* const shadowFrag = R"(#version 300 es
precision mediump float;
void main(){}
)";
static const char* const skyVert = R"(#version 300 es
precision highp float;
uniform vec3 forward,side,up;
out highp vec3 ray;
void main(){
    vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
    ray=forward+p.x*side+p.y*up;
    gl_Position=vec4(p,.999,1.);
}
)";
static const char* const skyFrag = R"(#version 300 es
precision highp float;
in vec3 ray;
out vec4 outColor;
uniform float dusk;
void main(){
    vec3 d=normalize(ray);
    vec3 sky=mix(vec3(.817,.95,1.),vec3(.09,.676,1.),smoothstep(-.12,.484,d.y));
    sky=mix(sky,vec3(.087,.442,.958),smoothstep(.32,1.,d.y));
    vec3 sunset=mix(vec3(1.,.769,.57),vec3(.858,.419,.526),smoothstep(.0,.385,d.y));
    sunset=mix(sunset,vec3(.175,.246,.589),smoothstep(.13,.74,d.y));
    sky=mix(sky,sunset,smoothstep(0.,.65,dusk));
    float night=smoothstep(.59,1.,dusk);
    sky=mix(sky,mix(vec3(.296,.22,.52),vec3(.035,.076,.234),smoothstep(-.072,.42,d.y)),night);
    vec2 grid=d.xz/max(.075,d.y)*58.;
    float star=fract(sin(dot(floor(grid),vec2(12.9898,78.233)))*43758.5453);
    sky+=step(.985,star)*night*(1.-smoothstep(.025,.19,length(fract(grid)-.5)))*smoothstep(.08,.38,d.y);
    float a=dot(d,normalize(vec3(.65,.39-.28*dusk,.32)));
    sky+=vec3(1.,.844,.535)*(.224*pow(max(a,0.),16.)+smoothstep(.9957,.997,a));
    outColor=vec4(sky,1.);
}
)";
static const char* const overlayVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec2 position;
layout(location=1) in vec4 paint;
layout(location=2) in vec2 st;
uniform vec2 size;
out highp vec4 color;
out highp vec2 uv;
void main(){
    gl_Position=vec4(position*vec2(2.,-2.)/size+vec2(-1.,1.),0.,1.);
    uv=st;color=paint;
}
)";
static const char* const overlayFrag = R"(#version 300 es
precision highp float;
in vec4 color;
in vec2 uv;
uniform sampler2D font;
uniform sampler2D portraits;
out vec4 outColor;
void main(){
    outColor=color;
    if(uv.x>1.5){
        vec4 portrait=texture(portraits,uv-vec2(2.,0.));
        outColor.rgb*=portrait.rgb/max(.001,portrait.a);
        outColor.a*=portrait.a;
    }else if(uv.x>=0.)outColor.a*=texture(font,uv).r;
}
)";
static GLuint program(const char* vs, const char* fs) {
    auto compile = [](GLenum type, const char* str) {
        GLuint id = glCreateShader(type);
        glShaderSource(id, 1, &str, nullptr);
        glCompileShader(id);
        GLint ok;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char msg[2048]{};
            glGetShaderInfoLog(id, sizeof(msg), nullptr, msg);
            INFO("GLSL: %s", msg);
        }
        return id;
    };
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    GLuint id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[2048]{};
        glGetProgramInfoLog(id, sizeof(msg), nullptr, msg);
        INFO("GL: %s", msg);
        glDeleteProgram(id);
        return 0;
    }
    return id;
}
static void attr(GLuint index, GLint count, GLenum type, bool normalized, int step, size_t offset) {
    glVertexAttribPointer(index, count, type, normalized, step, reinterpret_cast<const void*>(offset));
    glEnableVertexAttribArray(index);
}
void Render::Batch::bind(const Mesh& m, bool dyn) {
    plain = m.indices.size();
    n = plain + m.texts.size();
    if (!n)
        return;
    if (!vao) {
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glGenBuffers(1, &ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        attr(0, 3, GL_FLOAT, false, sizeof(Vert), 0);
        attr(1, 4, GL_UNSIGNED_BYTE, true, sizeof(Vert), offsetof(Vert, color));
        attr(2, 4, GL_BYTE, true, sizeof(Vert), offsetof(Vert, nx));
        attr(3, 2, GL_UNSIGNED_SHORT, true, sizeof(Vert), offsetof(Vert, u));
    } else {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
    }
    GLenum how = dyn ? GL_STREAM_DRAW : GL_STATIC_DRAW;
    glBufferData(GL_ARRAY_BUFFER, m.vertices.size() * sizeof(Vert), m.vertices.data(), how);
    if (m.texts.empty())
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, n * sizeof(uint32_t), m.indices.data(), how);
    else {
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, n * sizeof(uint32_t), nullptr, how);
        glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, plain * sizeof(uint32_t), m.indices.data());
        glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, plain * sizeof(uint32_t), m.texts.size() * sizeof(uint32_t),
                        m.texts.data());
    }
}
void Render::Batch::draw() const {
    if (n) {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_INT, nullptr);
    }
}
void Render::Batch::range(int start, int count) const {
    if (count <= 0)
        return;
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT,
                   reinterpret_cast<const void*>(sizeof(uint32_t) * size_t(start)));
}
void Render::Heights::build(const Mesh& m, float minX, float minZ, float maxX, float maxZ) {
    cell = std::max(4.f, std::max(maxX - minX, maxZ - minZ) / 192);
    x0 = minX;
    z0 = minZ;
    w = std::max(1, int(ceilf((maxX - minX) / cell)));
    h = std::max(1, int(ceilf((maxZ - minZ) / cell)));
    top.assign(size_t(w) * h, -1e9f);
    for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
        const V3 a = m.vertices[m.indices[t]].p, b = m.vertices[m.indices[t + 1]].p,
                 c = m.vertices[m.indices[t + 2]].p;
        const float high = std::max({a.y, b.y, c.y}), under = std::min({a.y, b.y, c.y});
        const int i0 = std::max(0, int(floorf((std::min({a.x, b.x, c.x}) - x0) / cell))),
                  i1 = std::min(w - 1, int(floorf((std::max({a.x, b.x, c.x}) - x0) / cell))),
                  j0 = std::max(0, int(floorf((std::min({a.z, b.z, c.z}) - z0) / cell))),
                  j1 = std::min(h - 1, int(floorf((std::max({a.z, b.z, c.z}) - z0) / cell)));
        // En un triángulo grande e inclinado la altura de cada celda sale de su plano.
        const V3 n = cross(b - a, c - a);
        const bool sloped = fabsf(n.y) > 1e-4f * n.len() && (i1 > i0 || j1 > j0);
        for (int j = j0; j <= j1; j++)
            for (int i = i0; i <= i1; i++) {
                float y = high;
                if (sloped) {
                    y = under;
                    for (int k = 0; k < 4; k++) {
                        const float x = x0 + (i + (k & 1)) * cell, z = z0 + (j + (k >> 1)) * cell;
                        y = std::max(y, a.y - (n.x * (x - a.x) + n.z * (z - a.z)) / n.y);
                    }
                    y = std::min(y, high);
                }
                float& cellTop = top[size_t(j) * w + i];
                cellTop = std::max(cellTop, y);
            }
    }
}
float Render::Heights::above(V3 from, V3 to) const {
    float y = -1e9f;
    for (int k = 0; k <= 4; k++) {
        const V3 p = mix(from, to, k / 4.f);
        const int i0 = int(floorf((p.x - 3.5f - x0) / cell)), i1 = int(floorf((p.x + 3.5f - x0) / cell)),
                  j0 = int(floorf((p.z - 3.5f - z0) / cell)), j1 = int(floorf((p.z + 3.5f - z0) / cell));
        // Fuera de la zona medida no se sabe nada: se supone que hay algo alto.
        if (i0 < 0 || j0 < 0 || i1 >= w || j1 >= h)
            return 1e9f;
        for (int j = j0; j <= j1; j++)
            for (int i = i0; i <= i1; i++)
                y = std::max(y, top[size_t(j) * w + i]);
    }
    return y;
}
// Las secciones de fondo se miden donde puede estar la cámara: alrededor de las de pista.
void Render::measure(Scene& land) {
    float minX = 1e9f, minZ = 1e9f, maxX = -1e9f, maxZ = -1e9f;
    for (auto& s : land.scenes)
        if (s.extent > 0 && s.extent < 110) {
            minX = std::min(minX, s.center.x - s.extent - 24);
            maxX = std::max(maxX, s.center.x + s.extent + 24);
            minZ = std::min(minZ, s.center.z - s.extent - 24);
            maxZ = std::max(maxZ, s.center.z + s.extent + 24);
        }
    for (size_t i = 0; i < land.scenes.size(); i++) {
        auto& s = land.scenes[i];
        parts[i].heights = {};
        if (maxX > minX && !(s.extent > 0 && s.extent < 110))
            parts[i].heights.build(s.mesh, minX, minZ, maxX, maxZ);
    }
}
void Render::lightMap() {
    shadowRes = 0;
    int maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    GLuint fb;
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glGenTextures(1, &map);
    glBindTexture(GL_TEXTURE_2D, map);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    for (int res : {2048, 1024, 1}) {
        if (res > maxSize)
            continue;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, res, res, 0, GL_DEPTH_COMPONENT,
                     GL_UNSIGNED_SHORT, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, map, 0);
        GLenum none = GL_NONE;
        glDrawBuffers(1, &none);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
            shadowRes = res;
            break;
        }
    }
    if (shadowRes > 1 && shadow) {
        glUseProgram(shadow);
        glViewport(0, 0, shadowRes, shadowRes);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glClearDepthf(1);
        glClear(GL_DEPTH_BUFFER_BIT);
        for (auto& part : parts)
            if (part.radius > 0)
                part.data.draw();
    } else
        shadowRes = 0;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fb);
}
// Compartir los búferes entre pistas. Retirar las piezas sobrantes de la pista anterior.
void Render::reload(Scene& land) {
    GLint oldFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFbo);
    glActiveTexture(GL_TEXTURE0);
    for (size_t i = land.scenes.size(); i < parts.size(); ++i) {
        auto& b = parts[i].data;
        glDeleteBuffers(1, &b.vbo);
        glDeleteBuffers(1, &b.ibo);
        glDeleteVertexArrays(1, &b.vao);
    }
    parts.resize(land.scenes.size());
    measure(land);
    for (size_t i = 0; i < land.scenes.size(); i++) {
        auto& s = land.scenes[i];
        parts[i].center = s.center;
        parts[i].radius = s.extent;
        parts[i].covers = std::move(s.mesh.covers);
        parts[i].data.bind(s.mesh);
        s.mesh.free();
    }
    dusk = land.theme;
    if (map)
        glDeleteTextures(1, &map);
    map = 0;
    lightMap();
    for (GLuint p : {solid, world}) {
        glUseProgram(p);
        glUniform1f(glGetUniformLocation(p, "hasMap"), shadowRes ? 1 : 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, oldFbo);
}
bool Render::init(Scene& land) {
    // Esta función se ejecuta una vez por contexto EGL.
    *this = Render();
    INFO("GL %s, %s", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    world = program(worldVert, worldFrag);
    // La misma luz sin los dos descartes: con ella la GPU puede rechazar por profundidad
    // los píxeles tapados antes de sombrearlos.
    std::string plainFrag = worldFrag;
    plainFrag.insert(plainFrag.find('\n') + 1, "#define SOLIDO 1\n");
    solid = program(worldVert, plainFrag.c_str());
    if (!solid)
        solid = world;
    sky = program(skyVert, skyFrag);
    overlay = program(overlayVert, overlayFrag);
    shadow = program(shadowVert, shadowFrag);
    if (!world || !sky || !overlay)
        return false;
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_DITHER);
    vector<uint8_t> bytes(2048 * 1024);
    unsigned long n = bytes.size();
    if (uncompress(bytes.data(), &n, font_start, (uintptr_t)font_end - (uintptr_t)font_start) != Z_OK)
        return false;
    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 2048, 1024, 0, GL_RED, GL_UNSIGNED_BYTE, bytes.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);
    dusk = land.theme;
    for (auto& s : land.scenes)
        parts.push_back({{}, s.center, s.extent, std::move(s.mesh.covers), {}});
    measure(land);
    for (size_t i = 0; i < parts.size(); i++) {
        parts[i].data.bind(land.scenes[i].mesh);
        land.scenes[i].mesh.free();
    }
    lightMap();
    glGenVertexArrays(1, &hudVao);
    glBindVertexArray(hudVao);
    glGenBuffers(1, &hudVbo);
    glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
    attr(0, 2, GL_FLOAT, false, sizeof(Pixel), 0);
    attr(1, 4, GL_UNSIGNED_BYTE, true, sizeof(Pixel), offsetof(Pixel, color));
    attr(2, 2, GL_FLOAT, false, sizeof(Pixel), offsetof(Pixel, u));
    for (GLuint p : {solid, world}) {
        glUseProgram(p);
        glUniform1i(glGetUniformLocation(p, "font"), 0);
        glUniform1i(glGetUniformLocation(p, "shadows"), 1);
        glUniform1f(glGetUniformLocation(p, "hasMap"), shadowRes ? 1 : 0);
        glUniform1f(glGetUniformLocation(p, "opacity"), 1);
    }
    glUseProgram(overlay);
    glUniform1i(glGetUniformLocation(overlay, "font"), 0);
    glUniform1i(glGetUniformLocation(overlay, "portraits"), 2);
    makePortraits();
    glBindVertexArray(0);
    return true;
}
static void uniform3(GLuint prog, const char* key, V3 value) {
    glUniform3f(glGetUniformLocation(prog, key), value.x, value.y, value.z);
}
// Miniaturas del garaje, una vez por contexto.
void Render::makePortraits() {
    constexpr int tile = 192, side = tile * 4;
    GLuint fb, depth;
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glGenRenderbuffers(1, &depth);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, side, side);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    glActiveTexture(GL_TEXTURE2);
    glGenTextures(1, &portraits);
    glBindTexture(GL_TEXTURE_2D, portraits);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, side, side, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, portraits, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
        glClearColor(0, 0, 0, 0);
        glDepthMask(GL_TRUE);
        glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glUseProgram(world);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, map);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, atlas);
        glUniform1f(glGetUniformLocation(world, "hasMap"), 0);
        glUniform1f(glGetUniformLocation(world, "opacity"), 1);
        Mesh hero;
        for (int i = 0; i < pilots + cars; ++i) {
            hero.clear();
            hero.pose = Pose{}.yaw(PI - (i < pilots ? .26f : .72f));
            Motion pose;
            pose.time = 1.56f;
            if (i < pilots)
                driver(hero, i, pose);
            else
                vehicle(hero, 0, i - pilots, 0, pose);
            moving.bind(hero, true);
            glViewport((i % 4) * tile, (i / 4) * tile, tile, tile);
            // Un margen transparente evita que al reducir se cuele el retrato vecino.
            glEnable(GL_SCISSOR_TEST);
            glScissor((i % 4) * tile + 4, (i / 4) * tile + 4, tile - 8, tile - 8);
            float zoom = i >= pilots ? 33.f : i == 6 ? 26.f : i == 2 || i == 7 ? 22.5f : 20.8f;
            V3 eye = i < pilots ? V3{0, 1.8f, 4.25f} : V3{0, 3.8f, 6.17f};
            V3 aim = i < pilots ? V3{0, i == 6 ? 1.77f : 1.55f, 0} : V3{0, 1.06f, 0};
            Mat vp = Mat::perspective(tanf(zoom * DEG * .5f), 1) * Mat::view(eye, aim - eye);
            glUniformMatrix4fv(glGetUniformLocation(world, "vp"), 1, GL_FALSE, vp.v);
            uniform3(world, "eye", eye);
            moving.draw();
        }
        glDisable(GL_SCISSOR_TEST);
        glUniform1f(glGetUniformLocation(world, "hasMap"), shadowRes ? 1 : 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteRenderbuffers(1, &depth);
    glDeleteFramebuffers(1, &fb);
    glActiveTexture(GL_TEXTURE2);
    glGenerateMipmap(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}
void Render::frame(Camera cam, Screen s, const Mesh& m, const Mesh& shadows, const Canvas& ui, float time,
                   const Mesh* ghost) {
    cam.aspect = s.w / s.h;
    glViewport(0, 0, s.width, s.height);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    V3 f = cam.front(), r = cam.right(), up = cross(r, f);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(sky);
    uniform3(sky, "forward", f);
    uniform3(sky, "side", r * (cam.aspect * cam.tangent()));
    uniform3(sky, "up", up * cam.tangent());
    glUniform1f(glGetUniformLocation(sky, "dusk"), dusk);
    glBindVertexArray(0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glUseProgram(world);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    // La geometría opaca no sombrea las caras que miran hacia el otro lado.
    if (cullBack) {
        glEnable(GL_CULL_FACE);
        glFrontFace(GL_CCW);
    }
    auto projection = Mat::perspective(cam.tangent(), cam.aspect);
    projection.v[8] = -cam.offset;
    Mat vp = projection * Mat::view(cam.p, f);
    for (GLuint p : {solid, world}) {
        glUseProgram(p);
        glUniformMatrix4fv(glGetUniformLocation(p, "vp"), 1, GL_FALSE, vp.v);
        uniform3(p, "eye", cam.p);
        glUniform1f(glGetUniformLocation(p, "dusk"), dusk);
        glUniform1f(glGetUniformLocation(p, "time"), time);
    }
    // Nunca por debajo del umbral fijo anterior: el recorte solo puede quitar menos.
    const float low = std::max(.39f, cam.floor + .39f);
    glUniform1f(glGetUniformLocation(world, "low"), low);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, map);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas);
    V3 left = (f * (cam.tangent() * cam.aspect * (1 + cam.offset)) + r).unit(),
       right = (f * (cam.tangent() * cam.aspect * (1 - cam.offset)) - r).unit();
    struct Near {
        const Batch* data;
        int first, count;
        float alpha;
        float whole = 0;
    };
    array<Near, 32> fronts{};
    int nfronts = 0;
    GLint alpha = glGetUniformLocation(world, "opacity");
    glUniform1f(alpha, 1);
    GLint cut = glGetUniformLocation(world, "viewPort");
    V screenPos;
    // El recorte alrededor del piloto se mide con el lado corto de una pantalla 16:9: en
    // ventanas cuadradas o verticales la altura lo agrandaría hasta comerse la calzada.
    const float guardSize = std::min(float(s.height), s.width / 1.778f);
    const bool protect = cam.guard > 0 && cam.project(cam.subject, screenPos, s);
    if (protect) {
        glUniform4f(cut, screenPos.x * s.px, (s.h - screenPos.z) * s.px, 1.f / (cam.guard * guardSize),
                    dot(f, cam.subject - cam.p) - .207f);
    } else
        glUniform4f(cut, 0, 0, 0, 0);
    // Solo necesitan el sombreador con recorte las secciones que pueden caer entre la
    // cámara y el piloto; los rótulos de las demás se dibujan al final.
    lettered.clear();
    GLuint current = world;
    for (auto& b : parts) {
        const bool local = b.radius > 0 && b.radius < 110;
        const bool close = local ? (b.center - cam.p.flat()).len2() < sq(b.radius + 18.f)
                                 : b.heights.above(cam.p, cam.subject) > low;
        const GLuint wanted = !twoShaders || (protect && close) ? world : solid;
        if (local) {
            V3 delta = at(b.center, 13.8f) - cam.p;
            if (delta.len2() > sq(257 + b.radius))
                continue;
            if (dot(delta, left) < -b.radius - 14 || dot(delta, right) < -b.radius - 14)
                continue;
        }
        if (wanted != current)
            glUseProgram(current = wanted);
        int start = 0;
        if (cam.guard > 0 && (b.center - cam.p.flat()).len2() < sq(b.radius + 18.f)) {
            for (const auto& item : b.covers) {
                if (nfronts >= int(fronts.size()) || (item.center - cam.p).len2() > sq(27.f))
                    continue;
                // Distancia de la línea de visión a la copa, sombrilla o toldo.
                float d = 2.54f;
                for (int i = 0; i < 14; i++) {
                    V3 p = mix(cam.p, cam.subject, i / 14.f) - item.center;
                    float gap = std::max(
                        {fabsf(p.x) - item.half.x, fabsf(p.y) - item.half.y, fabsf(p.z) - item.half.z});
                    d = std::min(d, gap);
                }
                if (d > 1.17f)
                    continue;
                b.data.range(start, item.first - start);
                start = item.first + item.count;
                fronts[nfronts++] = {&b.data, item.first, item.count,
                                     .105f + .895f * smooth((d - .062f) / 1.108f)};
            }
        }
        b.data.range(start, b.data.plain - start);
        if (b.data.n > b.data.plain) {
            if (current == world)
                b.data.range(b.data.plain, b.data.n - b.data.plain);
            else
                lettered.push_back(&b.data);
        }
    }
    if (current != world)
        glUseProgram(world);
    for (auto b : lettered)
        b->range(b->plain, b->n - b->plain);
    glUniform4f(cut, 0, 0, 0, 0);
    moving.bind(m, true);
    // Hacer translúcidos únicamente los rivales que quedan
    // entre el jugador y la cámara de seguimiento.
    int from = 0;
    const int staticCount = nfronts;
    if (protect) {
        const float distance = std::max(.1f, dot(cam.subject - cam.p, f));
        for (const auto& item : m.covers) {
            if (nfronts == int(fronts.size()))
                break;
            const V3 d = item.center - cam.subject;
            const float ahead = -dot(d, f);
            if (ahead <= 0)
                continue;
            const float scale = sat(1 - ahead / distance);
            const float side = item.half.x + .94f * scale - fabsf(dot(d, r));
            const float height = item.half.y + 1.29f * scale - fabsf(dot(d, up));
            // Además del solape con el piloto, un rival pegado a la cámara tapa media pantalla.
            const float near = smooth((ahead / distance - .12f) / .3f) *
                               smooth((item.half.x + 3.6f - fabsf(dot(d, r))) / 1.2f);
            const float overlap = smooth(ahead / .87f) * smooth(std::min(side, height) / .84f);
            if (overlap < .004f && near < .004f)
                continue;
            moving.range(from, item.first - from);
            from = item.first + item.count;
            fronts[nfronts++] = {&moving, item.first, item.count, 1.f - .853f * overlap, .78f * near};
        }
    }
    moving.range(from, moving.n - from);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    shades.bind(shadows, true);
    shades.draw();
    if (nfronts) {
        // Una sola cara por píxel, incluso en las copas con muchas hojas.
        glDepthMask(GL_TRUE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        for (int i = 0; i < nfronts; i++)
            fronts[i].data->range(fronts[i].first, fronts[i].count);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_EQUAL);
        for (int i = 0; i < nfronts; i++) {
            const auto& c = fronts[i];
            if (i >= staticCount)
                glUniform4f(cut, screenPos.x * s.px, (s.h - screenPos.z) * s.px,
                            1.f / (cam.guard * guardSize), -1.f - c.whole);
            glUniform1f(alpha, c.alpha);
            c.data->range(c.first, c.count);
        }
        glDepthFunc(GL_LEQUAL);
    }
    if (ghost && !ghost->indices.empty()) {
        glUniform4f(cut, 0, 0, 0, 0);
        glUniform1f(alpha, .435f * ghost->veil);
        moving.bind(*ghost, true);
        // Solo mezclar una vez por píxel del coche fantasma.
        glDepthMask(GL_TRUE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        moving.draw();
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_EQUAL);
        moving.draw();
        glDepthFunc(GL_LEQUAL);
        glUniform1f(alpha, 1);
    }
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    if (!ui.points.empty()) {
        glUseProgram(overlay);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, portraits);
        glActiveTexture(GL_TEXTURE0);
        glUniform2f(glGetUniformLocation(overlay, "size"), s.w, s.h);
        glBindVertexArray(hudVao);
        glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(Pixel) * ui.points.size(), ui.points.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, ui.points.size());
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
} // namespace kart
