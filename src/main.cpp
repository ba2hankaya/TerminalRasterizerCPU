#include "mat3.hpp"
#include "mat4.hpp"
#include "object.hpp"
#include "operations.hpp"
#include "quaternion.hpp"
#include "scene_graph.hpp"
#include "camera.hpp"
#include <cmath>
#include <csignal>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include "rasterizer.hpp"
#include "triangle.hpp"
#include "frame_text.hpp"
#include "pipeline.hpp"
#include "terminal.hpp"
#include <chrono>
#include <thread>
#include <utility>
#include <sys/ioctl.h>

std::pair<int, int> getTerminalSize();

static volatile std::sig_atomic_t running = 1;
static void onSignal(int) { running = 0; }

int main()
{
    using namespace std::chrono;

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    int fps = 60;
    const microseconds frame_duration(1000000 / fps); 
    auto next_frame = steady_clock::now();

    std::pair<int, int> ttySize;
    try {
        ttySize = getTerminalSize();
    } catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }

    int target_lines = ttySize.first;
    int target_cols = ttySize.second;

    double timeScale = 1.0; 
    double animationTime = 0.0; // scaled seconds, advanced every frame by deltaTime * timeScale
    auto previousFrameStart = steady_clock::now();

    Terminal terminal;

    Rasterizer rasterizer(target_cols,target_lines);

    float ratio_of_terminal_pixel = 1.0;

    SceneGraph scene;
    Camera camera(90, target_cols/float(target_lines) * ratio_of_terminal_pixel, 1, 100);
    scene.addObject(&camera, -1);

    Object o;
    o.setLocalMatrix(translation(Vector3(0, 0, 1.3)));

    Object box; 
    box.createBox(1,1,1);

    scene.addObject(&o, -1);
    scene.addObject( &box, 1);

    FrameStats stats;
    std::vector<std::string> overlayLines;
    int statFrames = 0;
    double statFrameMs = 0, statTransformMs = 0, statRasterMs = 0, statPresentMs = 0;
    auto statWindowStart = steady_clock::now();

    while (running) {
        auto frameStart = steady_clock::now();
        // Animate from the time between frames so the speed doesn't depend on the frame rate.
        double deltaTime = duration<double>(frameStart - previousFrameStart).count();
        previousFrameStart = frameStart;
        animationTime += deltaTime * timeScale;
        box.setLocalMatrix(multiply(rotation(EulerAngles( M_PI/2 * sin(animationTime/4.0), M_PI/4 * sin(animationTime/2.0) , M_PI/4 * sin(animationTime/2.0))),translation(Vector3(0,0,0))));
        next_frame += frame_duration;
        frame(scene, camera, rasterizer, stats);
        auto presentStart = steady_clock::now();
        terminal.Present(BuildFrameText(rasterizer, overlayLines));
        auto workEnd = steady_clock::now();

        // Average over 0.25 s windows so the numbers stay readable.
        statFrameMs += duration<double, std::milli>(workEnd - frameStart).count();
        statTransformMs += stats.transformMs;
        statRasterMs += rasterizer.GetRasterMs();
        statPresentMs += duration<double, std::milli>(workEnd - presentStart).count();
        ++statFrames;
        double windowSeconds = duration<double>(workEnd - statWindowStart).count();
        if (windowSeconds >= 0.25)
        {
            char line[32];
            std::vector<std::string> lines;
            snprintf(line, sizeof(line), "fps    %6.1f", statFrames / windowSeconds);
            lines.push_back(line);
            snprintf(line, sizeof(line), "frame  %6.2f ms", statFrameMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "xform  %6.2f ms", statTransformMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "raster %6.2f ms", statRasterMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "output %6.2f ms", statPresentMs / statFrames);
            lines.push_back(line);
            snprintf(line, sizeof(line), "tris   %6d", stats.triangles);
            lines.push_back(line);
            snprintf(line, sizeof(line), "res    %3dx%-3d", target_cols, target_lines);
            lines.push_back(line);
            overlayLines = lines;
            statFrames = 0;
            statFrameMs = statTransformMs = statRasterMs = statPresentMs = 0;
            statWindowStart = workEnd;
        }
        // If the frame ran late, drop the missed slots instead of running frames back to back until the schedule catches up.
        auto now = steady_clock::now();
        if (now > next_frame)
        {
            next_frame = now;
        }
        std::this_thread::sleep_until(next_frame);
    }

    return 0; 
}

std::pair<int, int> getTerminalSize() {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
        throw std::runtime_error("could not read the terminal size (is stdout redirected or piped?)");
    }
    if (w.ws_row == 0 || w.ws_col == 0) {
        throw std::runtime_error("terminal size read as 0 (rows=" + std::to_string(w.ws_row) + ", cols=" + std::to_string(w.ws_col) + ")");
    }
    return {w.ws_row, w.ws_col};
}
