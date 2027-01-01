// How long a step of each fluid takes on the processor: 128 by 128 metres, half of it under a few centimetres of it, all of it on the move
#include <chrono>
#include <cstdio>
#include "cwater/pond.hpp"
#include "cwater/fluid.hpp"
using namespace cwater;
int main()
{
    for (int f = 0; f < fluid::kFluidCount; ++f) {
        flow::Water w; w.Crew(3); w.rough = .013f; w.Make(512, 512, .25f, 0, 0); for (int y = 0; y < 512; ++y) for (int x = 0; x < 512; ++x) { const size_t i = w.At(x, y); w.ground[i] = .02f * std::sin(x * .11f) * std::cos(y * .09f) + x * .002f; w.depth[i] = y < 256 ? .05f + .03f * std::sin(x * .31f + y * .17f) : 0; }
        w.thick = fluid::Of(fluid::kFluids[f], 1e-3f, 998); const auto a = std::chrono::steady_clock::now(); int n = 0; double took = 0; for (; n < 120 && took < 4000; ++n) { w.Step(1 / 240.f); took = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); } const double one = took / n; double all = took; { const auto b = std::chrono::steady_clock::now(); if (!f) { for (int i = 0; i < 20; ++i) w.Slump(); printf("slump alone %.2f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - b).count() / 20); for (int i = 0; i < 20; ++i) w.Soak(1 / 60.f); printf("slump and soak %.2f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - b).count() / 20); } const auto b2 = std::chrono::steady_clock::now(); for (int i = 0; i < 20; ++i) w.Slump(), w.Foam(1 / 60.f); all = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - b2).count() / 20; }
        printf("%-13s %6.2f ms a step   %5.2f ms slump and foam   %d steps a picture   %s\n", fluid::kFluids[f].name, one, all, w.Steps(1 / 60.f), w.thick.Simple() ? "plain" : "not plain");
    }
    fflush(stdout); std::_Exit(0);
}
