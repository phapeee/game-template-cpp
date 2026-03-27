#include <SDL.h>
#include <SDL_opengl.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>

#include <imgui.h>
#include <backends/imgui_impl_opengl3.h>
#include <backends/imgui_impl_sdl2.h>

namespace
{
using Clock = std::chrono::steady_clock;

struct AppState
{
  bool running = true;
  bool show_metrics = true;
  bool show_demo_window = false;
  bool vsync_enabled = true;
  float time_scale = 1.0f;
  float orbit_time = 0.0f;
  ImVec4 clear_color = ImVec4(0.06f, 0.08f, 0.11f, 1.0f);
};

void ApplyEditorStyle()
{
  ImGuiStyle& style = ImGui::GetStyle();
  style.WindowRounding = 10.0f;
  style.ChildRounding = 10.0f;
  style.FrameRounding = 8.0f;
  style.GrabRounding = 8.0f;
  style.TabRounding = 8.0f;
  style.PopupRounding = 8.0f;
  style.WindowPadding = ImVec2(14.0f, 12.0f);
  style.FramePadding = ImVec2(10.0f, 6.0f);
  style.ItemSpacing = ImVec2(10.0f, 8.0f);
  style.Colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.10f, 0.14f, 0.97f);
  style.Colors[ImGuiCol_TitleBg] = ImVec4(0.11f, 0.15f, 0.22f, 1.0f);
  style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.18f, 0.28f, 0.42f, 1.0f);
  style.Colors[ImGuiCol_Header] = ImVec4(0.19f, 0.30f, 0.44f, 0.85f);
  style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.40f, 0.58f, 0.90f);
  style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.31f, 0.48f, 0.69f, 0.95f);
  style.Colors[ImGuiCol_Button] = ImVec4(0.19f, 0.32f, 0.49f, 0.80f);
  style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.26f, 0.42f, 0.62f, 0.90f);
  style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.49f, 0.71f, 1.0f);
  style.Colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.15f, 0.21f, 0.90f);
  style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.15f, 0.21f, 0.31f, 0.95f);
  style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.20f, 0.29f, 0.42f, 1.0f);
}

void DrawViewport(const AppState& state)
{
  ImGui::Begin("Viewport");

  const ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
  const ImVec2 canvas_size = ImGui::GetContentRegionAvail();

  if (canvas_size.x < 64.0f || canvas_size.y < 64.0f)
  {
    ImGui::TextUnformatted("Viewport is too small.");
    ImGui::End();
    return;
  }

  ImDrawList* draw_list = ImGui::GetWindowDrawList();
  const ImVec2 canvas_end(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y);

  draw_list->AddRectFilled(canvas_pos, canvas_end, IM_COL32(14, 18, 24, 255), 12.0f);
  draw_list->AddRect(canvas_pos, canvas_end, IM_COL32(70, 108, 156, 255), 12.0f, 0, 2.0f);

  const float grid_spacing = 36.0f;
  const float scroll = std::fmod(state.orbit_time * 35.0f, grid_spacing);
  for (float x = canvas_pos.x - scroll; x < canvas_end.x; x += grid_spacing)
  {
    draw_list->AddLine(ImVec2(x, canvas_pos.y), ImVec2(x, canvas_end.y), IM_COL32(38, 52, 71, 140));
  }
  for (float y = canvas_pos.y - scroll; y < canvas_end.y; y += grid_spacing)
  {
    draw_list->AddLine(ImVec2(canvas_pos.x, y), ImVec2(canvas_end.x, y), IM_COL32(38, 52, 71, 140));
  }

  const float orbit_x = canvas_pos.x + (canvas_size.x * (0.50f + 0.32f * std::sin(state.orbit_time)));
  const float orbit_y = canvas_pos.y + (canvas_size.y * (0.50f + 0.25f * std::cos(state.orbit_time * 1.3f)));
  draw_list->AddCircleFilled(ImVec2(orbit_x, orbit_y), 20.0f, IM_COL32(255, 178, 89, 255), 48);
  draw_list->AddCircle(ImVec2(orbit_x, orbit_y), 42.0f, IM_COL32(255, 220, 160, 110), 48, 2.0f);
  draw_list->AddText(ImVec2(canvas_pos.x + 16.0f, canvas_pos.y + 16.0f), IM_COL32(225, 231, 237, 255), "Game surface placeholder");
  draw_list->AddText(ImVec2(canvas_pos.x + 16.0f, canvas_pos.y + 38.0f), IM_COL32(160, 173, 189, 255), "Replace this panel with your renderer.");

  ImGui::Dummy(canvas_size);
  ImGui::End();
}
} // namespace

int main(int, char**)
{
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0)
  {
    std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

  SDL_Window* window = SDL_CreateWindow(
    "Turing Game Template",
    SDL_WINDOWPOS_CENTERED,
    SDL_WINDOWPOS_CENTERED,
    1600,
    900,
    SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
  );

  if (window == nullptr)
  {
    std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }

  SDL_GLContext gl_context = SDL_GL_CreateContext(window);
  if (gl_context == nullptr)
  {
    std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }

  SDL_GL_MakeCurrent(window, gl_context);
  SDL_GL_SetSwapInterval(1);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

  ApplyEditorStyle();

  ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
  ImGui_ImplOpenGL3_Init("#version 330");

  AppState state;
  std::array<float, 180> frame_ms{};
  std::size_t frame_index = 0;
  auto last_frame = Clock::now();

  while (state.running)
  {
    SDL_Event event;
    while (SDL_PollEvent(&event) != 0)
    {
      ImGui_ImplSDL2_ProcessEvent(&event);

      if (event.type == SDL_QUIT)
      {
        state.running = false;
      }

      if (event.type == SDL_WINDOWEVENT &&
          event.window.event == SDL_WINDOWEVENT_CLOSE &&
          event.window.windowID == SDL_GetWindowID(window))
      {
        state.running = false;
      }
    }

    const auto now = Clock::now();
    float delta_seconds = std::chrono::duration<float>(now - last_frame).count();
    last_frame = now;
    delta_seconds = std::clamp(delta_seconds, 0.0f, 0.1f);
    state.orbit_time += delta_seconds * state.time_scale;
    frame_ms[frame_index % frame_ms.size()] = delta_seconds * 1000.0f;
    ++frame_index;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    if (ImGui::BeginMainMenuBar())
    {
      if (ImGui::BeginMenu("File"))
      {
        if (ImGui::MenuItem("Exit"))
        {
          state.running = false;
        }
        ImGui::EndMenu();
      }

      if (ImGui::BeginMenu("View"))
      {
        ImGui::MenuItem("Metrics", nullptr, &state.show_metrics);
        ImGui::MenuItem("ImGui Demo", nullptr, &state.show_demo_window);
        ImGui::EndMenu();
      }
      ImGui::EndMainMenuBar();
    }

    ImGui::SetNextWindowSize(ImVec2(360.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Runtime");
    ImGui::TextUnformatted("Low-friction starting point for gameplay iteration.");
    ImGui::Separator();

    bool vsync_changed = ImGui::Checkbox("VSync", &state.vsync_enabled);
    ImGui::SliderFloat("Time Scale", &state.time_scale, 0.0f, 2.5f, "%.2f");
    ImGui::ColorEdit3("Clear Color", &state.clear_color.x);

    if (ImGui::Button("Reset Animation"))
    {
      state.orbit_time = 0.0f;
    }

    ImGui::Spacing();
    ImGui::TextUnformatted("Controls");
    ImGui::BulletText("Close the window or use File > Exit.");
    ImGui::BulletText("Use this window for tuning and debug widgets.");
    ImGui::BulletText("Use the viewport panel as the future game surface.");
    ImGui::End();

    if (vsync_changed)
    {
      SDL_GL_SetSwapInterval(state.vsync_enabled ? 1 : 0);
    }

    DrawViewport(state);

    if (state.show_metrics)
    {
      ImGui::SetNextWindowSize(ImVec2(360.0f, 0.0f), ImGuiCond_FirstUseEver);
      ImGui::Begin("Metrics", &state.show_metrics);

      int window_w = 0;
      int window_h = 0;
      int drawable_w = 0;
      int drawable_h = 0;
      SDL_GetWindowSize(window, &window_w, &window_h);
      SDL_GL_GetDrawableSize(window, &drawable_w, &drawable_h);

      const float frame_time_ms = delta_seconds * 1000.0f;
      const float fps = delta_seconds > 0.0f ? (1.0f / delta_seconds) : 0.0f;

      ImGui::Text("Frame: %.2f ms", frame_time_ms);
      ImGui::Text("FPS: %.1f", fps);
      ImGui::Text("Window: %d x %d", window_w, window_h);
      ImGui::Text("Drawable: %d x %d", drawable_w, drawable_h);
      ImGui::Text("Renderer: %s", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
      ImGui::Text("OpenGL: %s", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
      ImGui::PlotLines("Frame History (ms)", frame_ms.data(), static_cast<int>(frame_ms.size()), 0, nullptr, 0.0f, 40.0f, ImVec2(0.0f, 90.0f));
      ImGui::End();
    }

    if (state.show_demo_window)
    {
      ImGui::ShowDemoWindow(&state.show_demo_window);
    }

    ImGui::Render();

    int framebuffer_w = 0;
    int framebuffer_h = 0;
    SDL_GL_GetDrawableSize(window, &framebuffer_w, &framebuffer_h);
    glViewport(0, 0, framebuffer_w, framebuffer_h);
    glClearColor(state.clear_color.x, state.clear_color.y, state.clear_color.z, state.clear_color.w);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);
  }

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL2_Shutdown();
  ImGui::DestroyContext();
  SDL_GL_DeleteContext(gl_context);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return 0;
}
