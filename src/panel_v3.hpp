// Wabot panel 2.12.0: everything that changes at runtime. Static artwork is res/NTR_Wabot.svg.
// Coordinates are Rack pixels on a 14 HP panel (210 x 380).
#pragma once
#include <functional>
#include <string>

namespace v3 {

enum State { OFF = 0, BUSY = 1, READY = 2, CONNECTED = 3 };   // running: > BUSY
typedef std::function<State()> StateFn;          // returns OFF in the module browser

static const NVGcolor INK  = nvgRGB(0x11, 0x11, 0x10);
static const NVGcolor INK2 = nvgRGB(0x5c, 0x5b, 0x56);
static const NVGcolor LINE = nvgRGB(0xb3, 0xb3, 0xaf);   // ink 28 % on paper

inline void text(NVGcontext* vg, float x, float y, const std::string& s, float size, float track,
                 NVGcolor color, int align) {
    std::shared_ptr<window::Font> font =
        APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/NTR_Inter-SemiBold.ttf"));
    if (!font) return;
    nvgFontFaceId(vg, font->handle);
    nvgFontSize(vg, size);
    nvgTextLetterSpacing(vg, track);
    nvgFillColor(vg, color);
    nvgTextAlign(vg, align | NVG_ALIGN_BASELINE);
    nvgText(vg, x, y, s.c_str(), NULL);
}

// ── Status row: square + word on the left, port on the right ─────────────────
struct StatusRow : widget::TransparentWidget {
    StateFn state;
    std::string port;

    void draw(const DrawArgs& args) override {
        State s = state();
        nvgBeginPath(args.vg);
        if (s <= BUSY) {                                   // shape and word, not color alone
            nvgRect(args.vg, 16.5f, 232.5f, 7.f, 7.f);
            nvgStrokeColor(args.vg, INK); nvgStrokeWidth(args.vg, 1.f); nvgStroke(args.vg);
        } else {
            nvgRect(args.vg, 16.f, 232.f, 8.f, 8.f);
            nvgFillColor(args.vg, INK); nvgFill(args.vg);
        }
        static const char* WORD[] = {"OFF", "PORT BUSY", "READY", "CONNECTED"};
        text(args.vg, 32.f, 240.f, WORD[s], 11.f, .88f, INK, NVG_ALIGN_LEFT);
        text(args.vg, 194.f, 240.f, port, 13.f, 0.f, INK, NVG_ALIGN_RIGHT);
        float bounds[4];
        nvgTextBounds(args.vg, 0.f, 0.f, port.c_str(), NULL, bounds);
        text(args.vg, 194.f - (bounds[2] - bounds[0]) - 8.f, 240.f, "PORT", 11.f, .88f, INK2, NVG_ALIGN_RIGHT);
    }
};

// ── Start button: quiet "Running" once there is nothing left to press ────────
struct StartButton : app::Switch {
    StateFn state;

    StartButton() { momentary = true; box.size = math::Vec(178.f, 32.f); }

    void draw(const DrawArgs& args) override {
        bool running = state && state() > BUSY;
        nvgBeginPath(args.vg);
        nvgRect(args.vg, .5f, .5f, box.size.x - 1.f, box.size.y - 1.f);
        nvgStrokeColor(args.vg, running ? LINE : INK); nvgStrokeWidth(args.vg, 1.f); nvgStroke(args.vg);
        text(args.vg, box.size.x * .5f, 21.f, running ? "Running" : "Start", 13.f, 0.f,
             running ? INK2 : INK, NVG_ALIGN_CENTER);
    }
};

// ── Wordmark: underline on hover. The click itself is handled by the module widget,
// which can tell a click from dragging the module. ───────────────────────────
inline void openWebsite() { system::openBrowser("https://nevertrustrobots.com"); }

struct WordmarkLink : widget::OpaqueWidget {
    bool hovered = false;
    void onButton(const ButtonEvent& e) override {}      // not consumed: the module gets it
    void onHover(const HoverEvent& e) override { e.consume(this); }
    void onEnter(const EnterEvent& e) override { hovered = true; }
    void onLeave(const LeaveEvent& e) override { hovered = false; }
    void draw(const DrawArgs& args) override {
        if (!hovered) return;
        nvgBeginPath(args.vg);
        nvgRect(args.vg, 0.f, box.size.y - 1.f, box.size.x, 1.f);
        nvgFillColor(args.vg, INK); nvgFill(args.vg);
    }
};

// ── Sphere: dark while off, fluid moves only while connected ────────────────
static const char* SPHERE_VS = "void main(){ gl_Position = gl_Vertex; }";
static const char* SPHERE_FS = R"GLSL(
uniform vec2  u_res;
uniform float u_time;
uniform float u_amp;
uniform float u_on;
const vec3 RED  = vec3(0.851, 0.161, 0.110);
const vec3 DEEP = vec3(0.360, 0.010, 0.020);
const vec3 GLOW = vec3(1.000, 0.520, 0.360);
float hash(vec3 p) {
    p = fract(p * 0.3183099 + 0.1);
    p *= 17.0;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}
float noise(vec3 x) {
    vec3 i = floor(x), f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(hash(i + vec3(0.0,0.0,0.0)), hash(i + vec3(1.0,0.0,0.0)), f.x),
                   mix(hash(i + vec3(0.0,1.0,0.0)), hash(i + vec3(1.0,1.0,0.0)), f.x), f.y),
               mix(mix(hash(i + vec3(0.0,0.0,1.0)), hash(i + vec3(1.0,0.0,1.0)), f.x),
                   mix(hash(i + vec3(0.0,1.0,1.0)), hash(i + vec3(1.0,1.0,1.0)), f.x), f.y), f.z);
}
float sheet(float f, float w) { float x = (f - 0.5) / w; return exp(-x * x); }
// the fluid: thin folded layers where warped noise crosses one half
vec2 fluid(vec3 p, float t) {
    vec3 w = vec3(noise(p * 1.5 + vec3(0.0, t * 0.21, 0.0)),
                  noise(p * 1.5 + vec3(5.2, 1.3, t * 0.17)),
                  noise(p * 1.5 + vec3(2.8, -t * 0.15, 4.1))) - 0.5;
    p += 1.25 * w;
    float f = noise(p * 1.9 + vec3(t * 0.09, 0.0, 0.0));
    float g = noise(p * 2.9 - vec3(0.0, t * 0.12, 7.0));
    return vec2(sheet(f, 0.055), sheet(g, 0.028));
}
void main() {
    vec2 q = (2.0 * gl_FragCoord.xy - u_res) / min(u_res.x, u_res.y) / 0.72;
    float d = length(q);
    float px = 2.0 / (min(u_res.x, u_res.y) * 0.72);
    float alpha = 1.0 - smoothstep(1.0 - px, 1.0 + px, d);
    float beat = u_amp * (0.5 - 0.5 * cos(fract(u_time / 3.8) * 6.28318));
    float halo = u_on * 0.26 * exp(-max(d - 1.0, 0.0) * 8.0) * (1.0 - smoothstep(1.18, 1.38, d));
    if (d > 1.0 + px) { gl_FragColor = vec4(RED * halo, halo); return; }
    vec3 n = vec3(q / max(d, 1.0), sqrt(max(0.0, 1.0 - dot(q, q))));

    // the view ray breaks at the glass and marches through the volume
    vec3 V = vec3(0.0, 0.0, -1.0);
    vec3 rd = refract(V, n, 0.75);
    float len = max(0.0, -2.0 * dot(n, rd));
    float ds = len / 48.0;
    float jit = 0.25 + 0.5 * hash(vec3(gl_FragCoord.xy, 0.0));
    float ca = cos(u_time * 0.11), sa = sin(u_time * 0.11);
    mat2 spin = mat2(ca, sa, -sa, ca);
    vec3 col = vec3(0.0);
    float T = 1.0;
    for (int i = 0; i < 48; i++) {
        vec3 p = n + rd * ds * (float(i) + jit);
        float r = length(p);
        vec3 m = p; m.xz = spin * m.xz;
        vec2 f = fluid(m * (1.06 - 0.05 * beat), u_time);
        float shell = 1.0 - smoothstep(0.74, 0.97, r);
        float core = exp(-r * r * (15.0 - 6.0 * beat));
        vec3 emit = (RED * f.x * 2.3 + GLOW * f.y * 3.8) * shell
                  + mix(RED, GLOW, 0.60) * core * (3.4 + 2.6 * beat)
                  + RED * 0.16;                                              // the liquid itself glows
        col += T * emit * (0.45 + 0.55 * smoothstep(-0.8, 0.8, p.z)) * ds;   // nearer is brighter
        T *= exp(-ds * (0.40 + 1.5 * (f.x + f.y) * shell));
    }
    // behind the fluid: dark red glass, lit from the side opposite the window
    vec3 ex = n + rd * len;
    float back = pow(max(dot(ex, normalize(vec3(0.45, -0.75, -0.50))), 0.0), 4.0);
    col += T * (mix(DEEP, RED, 0.30) + vec3(1.0, 0.34, 0.18) * back * (0.90 + 0.30 * beat));
    col = mix(col, 1.0 - 0.2 * exp(-(col - 0.8) * 5.0), step(0.8, col));     // soft highlights

    col = mix(col * vec3(0.20, 0.10, 0.11), col * vec3(0.82, 0.62, 0.66), u_on);      // on: deep, sombre red

    // glass surface: mirrors a studio window and a narrow strip light
    vec3 R = reflect(V, n);
    float fres = pow(1.0 - n.z, 3.0);
    col = mix(col, vec3(1.0, 0.74, 0.70), fres * (0.28 + 0.30 * max(0.0, R.y)));
    float win = smoothstep(0.34, 0.50, R.y) * (1.0 - smoothstep(0.76, 0.92, R.y))
              * smoothstep(-0.86, -0.70, R.x) * (1.0 - smoothstep(-0.22, -0.04, R.x));
    col = mix(col, vec3(1.0, 0.95, 0.92), win * 0.46 * smoothstep(0.34, 0.80, R.y));
    float strip = smoothstep(0.80, 0.87, R.x) * (1.0 - smoothstep(0.92, 0.98, R.x))
                * smoothstep(-0.55, -0.1, R.y) * (1.0 - smoothstep(0.1, 0.5, R.y));
    col = mix(col, vec3(1.0, 0.82, 0.76), strip * 0.45);
    vec2 g = q - vec2(-0.40, 0.46);
    col = mix(col, vec3(1.0), exp(-dot(g, g) * 700.0) * 0.9);                // glint
    col *= 1.0 - 0.22 * smoothstep(1.0 - 3.0 * px, 1.0, d);                  // contour
    col += (hash(vec3(gl_FragCoord.xy, 1.0)) - 0.5) / 255.0;                 // no banding

    vec3 rgb = clamp(col, 0.0, 1.0) * alpha + RED * halo * (1.0 - alpha);
    gl_FragColor = vec4(rgb, alpha + halo * (1.0 - alpha));
}
)GLSL";

struct Sphere : widget::OpenGlWidget {
    StateFn state;
    GLuint program = 0;
    bool failed = false;
    float t = 3.f, amp = 0.f, on = 0.f, since = 0.f;

    void step() override {
        float dt = std::min(.05f, (float)APP->window->getLastFrameDuration());
        float goal = state && state() == CONNECTED ? 1.f : 0.f;
        float lit = state && state() > BUSY ? 1.f : 0.f;
        float oldAmp = amp, oldOn = on;
        amp += math::clamp(goal - amp, -dt / .6f, dt / .6f);
        on  += math::clamp(lit - on, -dt / .6f, dt / .6f);
        t += dt * amp;
        since += dt;                                // 30 fps are enough for this slow fluid
        if (amp != oldAmp || on != oldOn || (amp > 0.f && since >= 1.f / 31.f)) { dirty = true; since = 0.f; }
        FramebufferWidget::step();                  // not OpenGlWidget's: that redraws every frame
    }

    static GLuint compile(GLenum kind, const char* src) {
        GLuint sh = glCreateShader(kind);
        glShaderSource(sh, 1, &src, NULL);
        glCompileShader(sh);
        GLint ok = 0; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[1024] = {}; glGetShaderInfoLog(sh, sizeof(log) - 1, NULL, log);
            WARN("Wabot sphere shader: %s", log);
        }
        return sh;
    }

    void build() {
        GLuint vs = compile(GL_VERTEX_SHADER, SPHERE_VS), fs = compile(GL_FRAGMENT_SHADER, SPHERE_FS);
        program = glCreateProgram();
        glAttachShader(program, vs); glAttachShader(program, fs); glLinkProgram(program);
        glDeleteShader(vs); glDeleteShader(fs);
        GLint ok = 0; glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) { glDeleteProgram(program); program = 0; failed = true; }
    }

    static void disc(NVGcontext* vg, float x, float y, float r, const NVGpaint& paint) {
        nvgBeginPath(vg);
        nvgCircle(vg, x, y, r);
        nvgFillPaint(vg, paint);
        nvgFill(vg);
    }

    // A lit sphere without OpenGL: glow, glass body, highlight.
    void drawStill(NVGcontext* vg) {
        float c = box.size.x * .5f, r = box.size.x * .36f;                           // 72 px visible
        disc(vg, c, c, box.size.x * .5f, nvgRadialGradient(vg, c, c, r, box.size.x * .5f,
             nvgRGBA(0xd8, 0x2a, 0x1e, 0x60), nvgRGBA(0xd8, 0x2a, 0x1e, 0)));
        disc(vg, c, c, r, nvgRadialGradient(vg, c - r * .15f, c - r * .1f, r * .1f, r * 1.1f,
             nvgRGB(0xff, 0x6a, 0x4a), nvgRGB(0x8c, 0x12, 0x0c)));
        float hx = c - r * .42f, hy = c - r * .45f;
        disc(vg, hx, hy, r * .3f, nvgRadialGradient(vg, hx, hy, 0.f, r * .3f,
             nvgRGBA(0xff, 0xff, 0xff, 0xd0), nvgRGBA(0xff, 0xff, 0xff, 0)));
    }

    void draw(const DrawArgs& args) override {
        // Module browser and library screenshots draw into a framebuffer of their own,
        // where this nested OpenGL framebuffer stays empty.
        if (!failed && !args.fb) { FramebufferWidget::draw(args); return; }
        if (args.fb) { drawStill(args.vg); return; }
        nvgBeginPath(args.vg);
        nvgCircle(args.vg, box.size.x * .5f, box.size.y * .5f, box.size.x * .36f);
        nvgFillColor(args.vg, on > .5f ? nvgRGB(0xa8, 0x22, 0x1a) : nvgRGB(0x2a, 0x08, 0x08));
        nvgFill(args.vg);
    }

    void drawFramebuffer() override {
        math::Vec size = getFramebufferSize();
        glViewport(0, 0, (GLsizei)size.x, (GLsizei)size.y);
        glClearColor(0.f, 0.f, 0.f, 0.f);
        glClear(GL_COLOR_BUFFER_BIT);
        if (!program && !failed) build();
        if (!program) return;
        glUseProgram(program);
        glUniform2f(glGetUniformLocation(program, "u_res"), size.x, size.y);
        glUniform1f(glGetUniformLocation(program, "u_time"), t);
        glUniform1f(glGetUniformLocation(program, "u_amp"), amp);
        glUniform1f(glGetUniformLocation(program, "u_on"), on);
        glBegin(GL_TRIANGLES);
        glVertex2f(-1.f, -1.f); glVertex2f(3.f, -1.f); glVertex2f(-1.f, 3.f);
        glEnd();
        glUseProgram(0);
    }

    void onContextDestroy(const ContextDestroyEvent& e) override {
        if (program) glDeleteProgram(program);
        program = 0; failed = false;
        OpenGlWidget::onContextDestroy(e);
    }
};

}  // namespace v3
