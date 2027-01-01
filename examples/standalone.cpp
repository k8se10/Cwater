// Cwater by itself: no game and no window. A small yard with a tub and some steps is drawn by hand, a fluid is poured into it for a few seconds, and the last picture is written to a file. What a game has to do is exactly this:
// say what the world is made of (1), open it on its own Vulkan device (2), and for every picture say where it is seen from (3), hand over the picture and its distances (4) and take the picture back (5).
//     standalone [fluid] [seconds] [file.ppm] [jet|fall|ball|rain] [part of a graphics card's name]          for example: standalone honey 4 honey.ppm jet AMD
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include "cwater/session.hpp"
using namespace cwater;

// (1) The world: boxes in metres. The colour's top byte is what it is made of (ground::kMaterials: 0 concrete, 6 stone, 7 tile)
constexpr unsigned Tile = 7u << 24, Stone = 6u << 24;
static const ground::Solid kYard[] = {
    { Tile | 0x9fa6a8, false, { -4, -4, -3, 24, 20, 0 } }, { Stone | 0x86929e, false, { -4, 15, -3, 24, 16, 6 } },                         // the floor and a wall (0xBBGGRR)
    { Tile | 0xb9bfc0, false, { 6, 6, -3, 14, 6.5f, .55f } }, { Tile | 0xb9bfc0, false, { 6, 11.5f, -3, 14, 12, .55f } }, { Tile | 0xb9bfc0, false, { 6, 6.5f, -3, 6.5f, 11.5f, .55f } }, { Tile | 0xb9bfc0, false, { 13.5f, 6.5f, -3, 14, 11.5f, .55f } }, // a tub
    { Stone | 0x6f7f8e, false, { 14.8f, 12, -3, 20, 15, .5f } }, { Stone | 0x7c8c9a, false, { 14.8f, 13, -3, 20, 15, 1 } }, { Stone | 0x8a98a6, false, { 14.8f, 14, -3, 20, 15, 1.5f } } }; // steps
static const ground::Field kPools[] = { { "yard", { 0, 2, 22, 15 }, .013f, 0, 99, -99, 1e6f, false, {}, 0, 0, {}, {} } }; // where fluids are calculated

struct Hit { float t = 1e9f, n[3] = {}; unsigned colour = 0; };
static Hit Look(const float* o, const float* d) { Hit h; for (const auto& s : kYard) { float a = 1e-3f, b = h.t; int axis = -1; bool low = false; for (int i = 0; i < 3 && a < b; ++i) { const float q = std::fabs(d[i]) < 1e-9f ? 1e9f : 1 / d[i]; float t0 = (s.box[i] - o[i]) * q, t1 = (s.box[i + 3] - o[i]) * q; const bool turn = t0 > t1; if (turn) std::swap(t0, t1); if (t0 > a) a = t0, axis = i, low = !turn; b = std::min(b, t1); } if (axis < 0 || a >= b) continue; h.t = a; h.n[0] = h.n[1] = h.n[2] = 0; h.n[axis] = low ? -1.f : 1.f; h.colour = s.colour; } return h; }

int main(int argc, char** argv)
{
    const char *want = argc > 1 ? argv[1] : "water", *out = argc > 3 ? argv[3] : "cwater.ppm", *how = argc > 4 ? argv[4] : "jet"; const char* card = argc > 5 ? argv[5] : nullptr; const float seconds = argc > 2 ? float(atof(argv[2])) : 4; const uint32_t W = 1600, H = 1000;
    for (int i = 0; i < fluid::kFluidCount; ++i) if (!strcmp(fluid::kFluids[i].name, want)) g_set.liquid = i; g_set.dirt = 0; // (no leaves in it)
#ifdef _WIN32
    HMODULE lib = LoadLibraryA("vulkan-1.dll"); const auto get = lib ? reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(lib, "vkGetInstanceProcAddr")) : nullptr;
#else
    void* lib = dlopen("libvulkan.so.1", RTLD_NOW); const auto get = lib ? reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(lib, "vkGetInstanceProcAddr")) : nullptr;
#endif
    if (!get) return printf("no Vulkan\n"), 1;
    VkApplicationInfo app{ VK_STRUCTURE_TYPE_APPLICATION_INFO }; app.apiVersion = VK_API_VERSION_1_2; VkInstanceCreateInfo ii{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ii.pApplicationInfo = &app; VkInstance inst; if (reinterpret_cast<PFN_vkCreateInstance>(get(nullptr, "vkCreateInstance"))(&ii, nullptr, &inst)) return printf("no instance\n"), 1;
#define F(n) const auto n = reinterpret_cast<PFN_vk##n>(get(inst, "vk" #n))
    F(EnumeratePhysicalDevices); F(GetPhysicalDeviceProperties); F(GetPhysicalDeviceQueueFamilyProperties); F(CreateDevice); F(GetDeviceQueue); F(CreateCommandPool); F(AllocateCommandBuffers); F(BeginCommandBuffer); F(EndCommandBuffer); F(QueueSubmit); F(CreateFence); F(WaitForFences); F(ResetFences); F(ResetCommandBuffer); F(CmdCopyBuffer); F(DeviceWaitIdle);
    uint32_t n = 8; VkPhysicalDevice cards[8]; EnumeratePhysicalDevices(inst, &n, cards); if (!n) return printf("no graphics card\n"), 1; VkPhysicalDevice phys = cards[0]; bool found = false; for (uint32_t i = 0; i < n && !found; ++i) { VkPhysicalDeviceProperties p; GetPhysicalDeviceProperties(cards[i], &p); if (card ? strstr(p.deviceName, card) != nullptr : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) phys = cards[i], found = true; } if (card && !found) return printf("no graphics card called %s\n", card), 1; { VkPhysicalDeviceProperties p; GetPhysicalDeviceProperties(phys, &p); printf("on %s\n", p.deviceName); }
    n = 16; VkQueueFamilyProperties kinds[16]; GetPhysicalDeviceQueueFamilyProperties(phys, &n, kinds); uint32_t family = 0; while (family + 1 < n && !(kinds[family].queueFlags & VK_QUEUE_COMPUTE_BIT)) ++family; const float one = 1; VkDeviceQueueCreateInfo qi{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = family; qi.queueCount = 1; qi.pQueuePriorities = &one; VkDeviceCreateInfo di{ VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; VkDevice dev; if (CreateDevice(phys, &di, nullptr, &dev)) return printf("no device\n"), 1;
    VkQueue queue; GetDeviceQueue(dev, family, 0, &queue); VkCommandPoolCreateInfo ci{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; ci.queueFamilyIndex = family; VkCommandPool pool; CreateCommandPool(dev, &ci, nullptr, &pool); VkCommandBufferAllocateInfo ai{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = pool; ai.commandBufferCount = 1; VkCommandBuffer cmd; AllocateCommandBuffers(dev, &ai, &cmd); VkFenceCreateInfo fi{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; VkFence fence; CreateFence(dev, &fi, nullptr, &fence);

    // The same yard as ground that is only asked by rays, as the map of a game would be: "rays" as the last word
    static const struct Rays : ground::Surface { float Way(const float* a, const float* b) const override { const float d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }; return std::min(1.f, Look(a, d).t); } bool Down(float x, float y, float from, float reach, float& z, uint8_t& m) const override { const float a[3] = { x, y, from }, d[3] = { 0, 0, -1 }; const Hit q = Look(a, d); z = from - q.t; m = uint8_t(q.colour >> 24); return q.t < reach; } } rays; static const ground::Field kNone[] = { { "nowhere", { 900, 900, 908, 908 }, .013f, 0, 99, -99, 1e6f, false, {}, 0, 0, {}, {} } }; static const ground::Field kHere = { "here", { 0, 1, 22, 15 }, .013f, 0, 99, -99, 1e6f, false, {}, 0, 0, {}, {}, &rays, { 4, 9, .2f } }; const bool asked = argc > 6 && !strcmp(argv[6], "rays");
    // (2)
    ground::g_world = { kYard, std::size(kYard), kPools, std::size(kPools) }; if (asked) ground::g_world = { nullptr, 0, kNone, 1 }; g_log = [](const char* s) { puts(s); }; if (asked) { Pond* q = new Pond; q->Make(kNone[0]); g_ponds.push_back(q); g_pond = q; Renew(kHere); while (!g_coming->ready) std::this_thread::sleep_for(std::chrono::milliseconds(5)); g_ponds.push_back(g_coming); g_coming = nullptr; } if (!Open(inst, phys, dev, get, W, H)) return 1; drops::Engine& e = *g_engine;

    // (3) from where it is seen
    View view; const float from[3] = { 7.2f, 1.2f, 2.5f }, to[3] = { 10.6f, 9.5f, .5f }; const auto unit = [](float* v) { const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); for (int i = 0; i < 3; ++i) v[i] /= l; }; for (int i = 0; i < 3; ++i) view.origin[i] = from[i], view.forward[i] = to[i] - from[i]; unit(view.forward); view.right[0] = view.forward[1]; view.right[1] = -view.forward[0]; unit(view.right);
    view.up[0] = view.right[1] * view.forward[2] - view.right[2] * view.forward[1]; view.up[1] = view.right[2] * view.forward[0] - view.right[0] * view.forward[2]; view.up[2] = view.right[0] * view.forward[1] - view.right[1] * view.forward[0]; view.tanHalfFovX = .75f; view.tanHalfFovY = .75f * H / W; view.width = view.depthWidth = W; view.height = view.depthHeight = H;
    g_sun[0] = -.45f; g_sun[1] = -.42f; g_sun[2] = .79f;

    // The picture without any fluid (BGRA), and how far everything in it is, straight ahead, in metres (0: the sky). A game has both already
    drops::Engine::Buf up, down; if (!e.Make(up, W * H * 8ull, true) || !e.Make(down, W * H * 4ull, true)) return 1; auto* pic = static_cast<uint32_t*>(up.p); auto* far_ = reinterpret_cast<float*>(pic + size_t(W) * H);
    for (uint32_t y = 0; y < H; ++y) for (uint32_t x = 0; x < W; ++x) { float d[3], c[3]; const float a = ((x + .5f) / W * 2 - 1) * view.tanHalfFovX, b = (1 - (y + .5f) / H * 2) * view.tanHalfFovY; for (int i = 0; i < 3; ++i) d[i] = view.forward[i] + view.right[i] * a + view.up[i] * b; const Hit h = Look(from, d); if (h.t > 1e8f) { const float k = std::min(1.f, std::max(0.f, d[2] * 1.6f)); c[0] = .74f - .32f * k; c[1] = .83f - .23f * k; c[2] = .92f - .08f * k; } else {
            float P[3]; for (int i = 0; i < 3; ++i) P[i] = from[i] + d[i] * h.t + h.n[i] * 2e-3f; const float sun = std::max(0.f, h.n[0] * g_sun[0] + h.n[1] * g_sun[1] + h.n[2] * g_sun[2]), lit = sun > 0 && Look(P, g_sun).t > 1e8f ? sun : 0, light = .34f + .08f * h.n[2] + .74f * lit; const int u = h.n[0] != 0 ? 1 : 0, v = h.n[2] != 0 ? 1 : 2; const bool tile = h.colour >> 24 == 7; const float size = tile ? .5f : 1, s = P[u] / size + (!tile && int(std::floor(P[v] / .5f)) % 2 ? .5f : 0), t = P[v] / (tile ? .5f : .5f); const float es = std::fabs(s - std::round(s)) * size, et = std::fabs(t - std::round(t)) * .5f; const float line = std::min(es, et) < .006f ? .72f : 1; unsigned q = unsigned(int(std::floor(s)) * 73856093) ^ unsigned(int(std::floor(t)) * 19349663); q = (q ^ q >> 13) * 1274126177u; const float own = .95f + .08f * ((q >> 16 & 255) / 255.f); for (int i = 0; i < 3; ++i) c[i] = std::pow(std::pow((h.colour >> 8 * i & 255) / 255.f, 2.2f) * light * 1.25f, 1 / 2.2f) * line * own; }
        const auto byte = [](float v_) { return uint32_t(std::min(1.f, std::max(0.f, v_)) * 255 + .5f); }; pic[size_t(y) * W + x] = byte(c[2]) | byte(c[1]) << 8 | byte(c[0]) << 16; far_[size_t(y) * W + x] = h.t > 1e8f ? 0 : h.t; }

    Spring s; s.at[2] = 2.6f; if (!strcmp(how, "fall")) { s.kind = Fall; s.at[0] = 10; s.at[1] = 14.9f; s.at[2] = 4.5f; s.dir[1] = -1; s.dir[2] = -.1f; s.speed = 4.2f; s.wide = 2.2f; s.rate = 1; s.size = .0125f; } else if (!strcmp(how, "rain")) { s.kind = Rain; s.at[0] = 10; s.at[1] = 8; s.at[2] = 7; s.dir[2] = -1; s.speed = 5; s.wide = 6; s.rate = .004f; s.size = .0021f; } else { s.kind = Jet; s.at[0] = 7.4f; s.at[1] = 7.4f; s.at[2] = 2; s.dir[0] = .72f; s.dir[1] = .42f; s.dir[2] = .55f; s.speed = 5.2f; s.rate = .03f; s.wide = .035f; s.size = .0062f; } if (strcmp(how, "ball")) g_spring.push_back(s);
    const float dt = 1 / 60.f; int most = 0; double ms = 0; const int pictures = std::max(1, int(seconds * 60)); for (int k = 0; k < pictures; ++k) {
        if (!strcmp(how, "ball") && k % 90 == 20) g_ball.push_back({ { 10, 9, 3.4f }, .45f });
        const Work todo = Advance(view, dt); const bool last = k == pictures - 1;
        VkCommandBufferBeginInfo bi{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; ResetCommandBuffer(cmd, 0); BeginCommandBuffer(cmd, &bi);
        // (4) the picture to buf[19], the distances to buf[20] (and to buf[21], if there is one, where something is held before the eye)
        const VkBufferCopy a{ 0, 0, W * H * 4ull }, b{ W * H * 4ull, 0, W * H * 4ull }; CmdCopyBuffer(cmd, up.b, e.buf[19].b, 1, &a); CmdCopyBuffer(cmd, up.b, e.buf[20].b, 1, &b);
        if (g_fresh || g_clear) e.Fresh(cmd); g_fresh = g_clear = false; e.Steps(cmd, todo.steps, todo.fresh); e.Draw(cmd);
        // (5) the finished picture is in buf[shows]
        if (last) CmdCopyBuffer(cmd, e.buf[e.shows].b, down.b, 1, &a);
        EndCommandBuffer(cmd); VkSubmitInfo si{ VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &cmd; if (QueueSubmit(queue, 1, &si, fence)) return printf("the graphics card refused\n"), 2; Done(); if (WaitForFences(dev, 1, &fence, VK_TRUE, 5000000000ull)) return printf("the graphics card did not answer\n"), 2; ResetFences(dev, 1, &fence); e.Times(); double all = 0; for (double v : e.ms) all += v; ms += all; most = std::max(most, g_say.drops); }
    DeviceWaitIdle(dev); printf("ms in each pass of the last picture:"); for (double v : e.ms) printf(" %.2f", v); puts(""); FILE* f = fopen(out, "wb"); if (!f) return 3; fprintf(f, "P6 %u %u 255\n", W, H); const auto* px = static_cast<const uint32_t*>(down.p); size_t changed = 0; for (size_t i = 0; i < size_t(W) * H; ++i) { const unsigned char o[3] = { (unsigned char)(px[i] >> 16), (unsigned char)(px[i] >> 8), (unsigned char)px[i] }; fwrite(o, 1, 3, f); changed += ((px[i] ^ pic[i]) & 0xf0f0f0) != 0; } fclose(f);
    printf("%s: %d drops at most, %.2f m3 lie in the yard, %.0f MB, %.2f ms a picture, %zu points changed -> %s\n", fluid::kFluids[g_set.liquid].name, most, g_say.pool, g_say.mb, ms / pictures, changed, out); fflush(stdout);
    std::_Exit(most > 0 && changed > 1000 ? 0 : 4); // (the pools' threads are still waiting for work)
}
