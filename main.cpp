// Red-Black Tree Visualizer: FreeGLUT + OpenGL2 + Dear ImGui
#include <GL/freeglut.h>
#include "imgui.h"
#include "imgui_impl_glut.h"
#include "imgui_impl_opengl2.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

struct Node { int key, l, r, p; bool red; };
struct Step { std::string text; std::vector<Node> t; int root, focus, act, num; std::string action; };

static std::vector<Node> T = { {0, 0, 0, 0, false} };   // index 0 is the NIL sentinel
static int root = 0, current = -1;
static std::vector<Step> steps;
static std::map<int, ImVec2> shown;                     // animated node positions
static bool autoPlay = true;
static float delaySec = 1.2f, timer = 0;
static char input[256] = "";
static std::string action;
static int actId = 0, stepNum = 0, lastShown = -1;

static void step(int focus, const char *fmt, ...) {
    char buf[512];
    va_list a; va_start(a, fmt); vsnprintf(buf, sizeof buf, fmt, a); va_end(a);
    steps.push_back({buf, T, root, focus, actId, ++stepNum, action});
}

static void rotate(int x, bool left) {
    int y = left ? T[x].r : T[x].l;
    int b = left ? T[y].l : T[y].r;
    (left ? T[x].r : T[x].l) = b;
    if (b) T[b].p = x;
    int p = T[x].p;
    T[y].p = p;
    if (!p) root = y; else if (T[p].l == x) T[p].l = y; else T[p].r = y;
    (left ? T[y].l : T[y].r) = x;
    T[x].p = y;
    step(y, "%s-rotate at %d: %d moves up, %d moves down.", left ? "Left" : "Right", T[x].key, T[y].key, T[x].key);
}

static int find(int key, bool log) {
    int x = root;
    while (x && T[x].key != key) {
        if (log) step(x, "Compare %d with %d: go %s.", key, T[x].key, key < T[x].key ? "left" : "right");
        x = key < T[x].key ? T[x].l : T[x].r;
    }
    return x;
}

static void insertKey(int key) {
    if (find(key, false)) { step(find(key, false), "%d is already in the tree. Skipped.", key); return; }
    int p = 0;
    for (int x = root; x; x = key < T[x].key ? T[x].l : T[x].r) {
        p = x;
        step(x, "Insert %d: compare with %d, go %s.", key, T[x].key, key < T[x].key ? "left" : "right");
    }
    int z = (int)T.size();
    T.push_back({key, 0, 0, p, true});
    if (!p) root = z; else if (key < T[p].key) T[p].l = z; else T[p].r = z;
    step(z, "Place %d as a new RED node.", key);
    while (T[T[z].p].red) {
        int par = T[z].p, g = T[par].p;
        bool left = par == T[g].l;
        int u = left ? T[g].r : T[g].l;
        if (T[u].red) {
            T[par].red = T[u].red = false; T[g].red = true;
            step(g, "Red parent %d and red uncle %d: recolor both BLACK, grandparent %d RED.", T[par].key, T[u].key, T[g].key);
            z = g;
        } else {
            if (z == (left ? T[par].r : T[par].l)) {
                step(z, "Black uncle, zig-zag shape: rotate the parent to make a straight line.");
                z = par; rotate(z, left);
            }
            par = T[z].p;
            T[par].red = false; T[g].red = true;
            step(par, "Black uncle, straight line: %d becomes BLACK, %d becomes RED.", T[par].key, T[g].key);
            rotate(g, !left);
        }
    }
    if (T[root].red) { T[root].red = false; step(root, "The root must be BLACK: recolor %d.", T[root].key); }
    step(z, "Insert of %d complete. Tree is balanced.", key);
}

static void transplant(int u, int v) {
    int p = T[u].p;
    if (!p) root = v; else if (u == T[p].l) T[p].l = v; else T[p].r = v;
    T[v].p = p;
}

static void deleteKey(int key) {
    int z = find(key, true);
    if (!z) { step(0, "%d was not found. Nothing deleted.", key); return; }
    step(z, "Found %d. Removing it.", key);
    int y = z, x;
    bool removedRed = T[y].red;
    if (!T[z].l) { x = T[z].r; transplant(z, x); }
    else if (!T[z].r) { x = T[z].l; transplant(z, x); }
    else {
        y = T[z].r;
        while (T[y].l) y = T[y].l;
        removedRed = T[y].red; x = T[y].r;
        if (T[y].p == z) T[x].p = y;
        else { transplant(y, x); T[y].r = T[z].r; T[T[y].r].p = y; }
        transplant(z, y);
        T[y].l = T[z].l; T[T[y].l].p = y; T[y].red = T[z].red;
        step(y, "Successor %d takes the place and color of %d.", T[y].key, key);
    }
    if (!removedRed) {
        step(x, "A BLACK node was removed, so one path is short a black. Fixing.");
        while (x != root && !T[x].red) {
            int p = T[x].p;
            bool left = x == T[p].l;
            int w = left ? T[p].r : T[p].l;
            if (T[w].red) {
                T[w].red = false; T[p].red = true;
                step(w, "Sibling %d is RED: swap colors with parent and rotate.", T[w].key);
                rotate(p, left);
                w = left ? T[p].r : T[p].l;
            }
            if (!T[T[w].l].red && !T[T[w].r].red) {
                T[w].red = true; x = p;
                step(w, "Sibling %d has no red child: color it RED and move the problem up.", T[w].key);
            } else {
                if (!T[left ? T[w].r : T[w].l].red) {
                    T[left ? T[w].l : T[w].r].red = false; T[w].red = true;
                    step(w, "Sibling's near child is RED: recolor and rotate the sibling.");
                    rotate(w, !left);
                    w = left ? T[p].r : T[p].l;
                }
                T[w].red = T[p].red; T[p].red = false;
                T[left ? T[w].r : T[w].l].red = false;
                step(w, "Sibling's far child is RED: recolor, then rotate the parent.");
                rotate(p, left);
                x = root;
            }
        }
        if (T[x].red) { T[x].red = false; step(x, "Color %d BLACK to restore the black height.", T[x].key); }
    }
    T[0] = {0, 0, 0, 0, false};
    step(0, "Delete of %d complete.", key);
}

static void run(int op) {   // 0 insert, 1 delete, 2 search
    size_t before = steps.size();
    const char *s = input;
    while (*s) {
        char *end;
        long v = strtol(s, &end, 10);
        if (end == s) { s++; continue; }
        s = end;
        const char *names[] = {"INSERT", "DELETE", "SEARCH"};
        action = std::string(names[op]) + " " + std::to_string((int)v);
        actId++; stepNum = 0;
        if (op == 0) insertKey((int)v);
        else if (op == 1) deleteKey((int)v);
        else { int n = find((int)v, true); step(n, n ? "Found %d." : "%d is not in the tree.", (int)v); }
    }
    if (steps.size() > before) { current = (int)before; timer = 0; input[0] = 0; }
}

static void reset() { T.resize(1); root = 0; current = lastShown = -1; actId = 0; steps.clear(); shown.clear(); }

static void layout(const Step &s, int n, int depth, int &order, std::map<int, ImVec2> &out) {
    if (!n) return;
    layout(s, s.t[n].l, depth + 1, order, out);
    out[n] = ImVec2((float)order++, (float)depth);
    layout(s, s.t[n].r, depth + 1, order, out);
}

static void drawTree(float width) {
    if (current < 0) return;
    const Step &s = steps[current];
    std::map<int, ImVec2> pos;
    int count = 0;
    layout(s, s.root, 0, count, pos);
    float dx = std::min(70.0f, width / (count + 1)), r = std::min(22.0f, dx * 0.6f);
    float k = std::min(1.0f, ImGui::GetIO().DeltaTime * 8.0f);
    for (auto &e : pos) {
        ImVec2 goal((width - dx * (count - 1)) / 2 + e.second.x * dx, 70 + e.second.y * 75);
        ImVec2 &c = shown.emplace(e.first, ImVec2(goal.x, goal.y - 40)).first->second;
        c.x += (goal.x - c.x) * k; c.y += (goal.y - c.y) * k;
    }
    ImDrawList *d = ImGui::GetBackgroundDrawList();
    for (auto &e : pos)
        for (int child : {s.t[e.first].l, s.t[e.first].r})
            if (child) d->AddLine(shown[e.first], shown[child], IM_COL32(150, 20, 35, 255), 2.5f);
    for (auto &e : pos) {
        const Node &n = s.t[e.first];
        ImVec2 c = shown[e.first];
        if (e.first == s.focus) d->AddCircle(c, r + 6, IM_COL32(255, 30, 50, 255), 0, 3.5f);
        d->AddCircleFilled(c, r, n.red ? IM_COL32(215, 10, 35, 255) : IM_COL32(8, 8, 8, 255));
        d->AddCircle(c, r, n.red ? IM_COL32(255, 90, 100, 255) : IM_COL32(200, 25, 45, 255), 0, 1.5f);
        std::string label = std::to_string(n.key);
        ImVec2 size = ImGui::CalcTextSize(label.c_str());
        d->AddText(ImVec2(c.x - size.x / 2, c.y - size.y / 2), IM_COL32_WHITE, label.c_str());
    }
}

// Gradient button with a pulsing red glow on hover
static bool fancy(const char *label, float w) {
    ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + w, a.y + 36);
    bool hit = ImGui::InvisibleButton(label, ImVec2(w, 36));
    bool over = ImGui::IsItemHovered(), down = ImGui::IsItemActive();
    ImDrawList *d = ImGui::GetWindowDrawList();
    if (over) {
        float pulse = 0.7f + 0.3f * sinf((float)ImGui::GetTime() * 6);
        for (int i = 1; i <= 5; i++)
            d->AddRect(ImVec2(a.x - i, a.y - i), ImVec2(b.x + i, b.y + i), IM_COL32(255, 20, 40, (int)(pulse * (120 - i * 20))), 4, 0, 2);
    }
    ImU32 top = over ? IM_COL32(255, 45, 60, 255) : IM_COL32(190, 15, 35, 255);
    ImU32 bottom = down ? IM_COL32(150, 0, 20, 255) : IM_COL32(35, 0, 5, 255);
    d->AddRectFilledMultiColor(a, b, top, top, bottom, bottom);
    d->AddRect(a, b, IM_COL32(255, 60, 70, 255), 0, 0, 1.5f);
    ImVec2 t = ImGui::CalcTextSize(label);
    d->AddText(ImVec2(a.x + (w - t.x) / 2, a.y + (36 - t.y) / 2 + (down ? 1 : 0)), IM_COL32_WHITE, label);
    return hit;
}

static void theme() {
    ImGuiStyle &st = ImGui::GetStyle();
    st.WindowBorderSize = st.FrameBorderSize = 1;
    st.ItemSpacing = ImVec2(8, 10);
    ImVec4 red(0.80f, 0.04f, 0.12f, 1), dark(0.22f, 0.0f, 0.03f, 1), black(0.03f, 0.0f, 0.0f, 1);
    ImVec4 *c = st.Colors;
    c[ImGuiCol_WindowBg] = c[ImGuiCol_ScrollbarBg] = black;
    c[ImGuiCol_Border] = c[ImGuiCol_SliderGrab] = c[ImGuiCol_CheckMark] = c[ImGuiCol_ScrollbarGrab] = red;
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_FrameBg] = dark;
    c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_FrameBgActive] = c[ImGuiCol_ScrollbarGrabHovered] = c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.45f, 0.02f, 0.07f, 1);
    c[ImGuiCol_SliderGrabActive] = c[ImGuiCol_TextSelectedBg] = red;
}

static void drawUI() {
    ImGuiIO &io = ImGui::GetIO();
    float W = io.DisplaySize.x, H = io.DisplaySize.y, side = 450;
    ImGuiWindowFlags fixed = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;

    ImGui::SetNextWindowPos(ImVec2(W - side, 0));
    ImGui::SetNextWindowSize(ImVec2(side, 270));
    ImGui::Begin("Input console", nullptr, fixed);
    float full = ImGui::GetContentRegionAvail().x, third = (full - 16) / 3, half = (full - 8) / 2;
    ImGui::TextUnformatted("Numbers (e.g. 10 20 30), Enter inserts");
    ImGui::SetNextItemWidth(full);
    bool enter = ImGui::InputText("##in", input, sizeof input, ImGuiInputTextFlags_EnterReturnsTrue);
    if (fancy("INSERT", third) || enter) run(0);
    ImGui::SameLine(); if (fancy("DELETE", third)) run(1);
    ImGui::SameLine(); if (fancy("SEARCH", third)) run(2);
    if (fancy("PLAY DEMO", half)) { reset(); snprintf(input, sizeof input, "10 20 30 15 25 5 1"); run(0); autoPlay = true; }
    ImGui::SameLine(); if (fancy("RESET", half)) reset();
    int last = (int)steps.size() - 1;
    if (fancy("< PREV", third) && current > 0) { current--; autoPlay = false; }
    ImGui::SameLine(); if (fancy(autoPlay ? "PAUSE" : "AUTO PLAY", third)) autoPlay = !autoPlay;
    ImGui::SameLine(); if (fancy("NEXT >", third) && current < last) { current++; autoPlay = false; }
    ImGui::SliderFloat("sec / step", &delaySec, 0.2f, 3.0f, "%.1f");
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(W - side, 270));
    ImGui::SetNextWindowSize(ImVec2(side, H - 270));
    ImGui::Begin("Log console", nullptr, fixed);
    for (int i = 0; i <= current; i++) {
        const Step &e = steps[i];
        if (i == 0 || e.act != steps[i - 1].act)
            ImGui::TextColored(ImVec4(1.0f, 0.15f, 0.2f, 1), "\n============= %s =============", e.action.c_str());
        ImGui::TextColored(ImVec4(0.75f, 0.1f, 0.15f, 1), "===========step-%d===========", e.num);
        ImGui::TextWrapped("%s", e.text.c_str());
    }
    if (current != lastShown) { ImGui::SetScrollHereY(1.0f); lastShown = current; }
    ImGui::End();

    drawTree(W - side);
}

static void display() {
    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplGLUT_NewFrame();
    ImGui::NewFrame();
    if (autoPlay && current + 1 < (int)steps.size() && (timer += ImGui::GetIO().DeltaTime) >= delaySec) { current++; timer = 0; }
    drawUI();
    ImGui::Render();
    ImGuiIO &io = ImGui::GetIO();
    glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
    glClearColor(0.06f, 0.0f, 0.01f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
    glutSwapBuffers();
    glutPostRedisplay();
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_MULTISAMPLE);
    glutInitWindowSize(1400, 800);
    glutCreateWindow("Red-Black Tree Visualizer");
    glutDisplayFunc(display);
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    theme();
    if (FILE *f = fopen("C:/Windows/Fonts/consolab.ttf", "rb")) {   // bigger bold font on Windows
        fclose(f);
        ImGui::GetIO().Fonts->AddFontFromFileTTF("C:/Windows/Fonts/consolab.ttf", 17);
    }
    ImGui_ImplGLUT_Init();
    ImGui_ImplOpenGL2_Init();
    ImGui_ImplGLUT_InstallFuncs();
    glutMainLoop();
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGLUT_Shutdown();
    ImGui::DestroyContext();
}
