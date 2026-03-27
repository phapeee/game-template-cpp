# Turing Game Template

Minimal C++ game starter focused on low-overhead iteration:

- `SDL2` for the window, input, and main loop
- `OpenGL 3.3` for rendering bootstrap
- `Dear ImGui` for debug tooling and editor-style UI
- `Docker` for an isolated Linux development environment

## Project Layout

- `src/main.cpp`: GUI template and game loop scaffold
- `CMakeLists.txt`: build definition
- `Dockerfile`: isolated development image
- `compose.yaml`: container run configuration for GUI apps

## Build In Docker

The container expects a Linux host with X11 or XWayland available.

1. Allow the local container to talk to your X server:

   ```bash
   xhost +local:
   ```

2. Build the development image:

   ```bash
   docker compose build
   ```

3. Configure the project with your host UID and GID so generated files stay owned by you:

   ```bash
   USER_ID=$(id -u) GROUP_ID=$(id -g) docker compose run --rm dev cmake -S . -B build -G Ninja
   ```

4. Build the executable:

   ```bash
   USER_ID=$(id -u) GROUP_ID=$(id -g) docker compose run --rm dev cmake --build build
   ```

5. Run the template:

   ```bash
   USER_ID=$(id -u) GROUP_ID=$(id -g) docker compose run --rm dev ./build/bin/turing_game
   ```

6. When you are done, restore X access controls if you changed them:

   ```bash
   xhost -local:
   ```

## Notes

- The app opens a native window with a viewport placeholder, runtime controls, and frame metrics.
- `Dear ImGui` is fetched at configure time through `FetchContent`, so the first configure step needs network access.
- This default compose setup does not require `/dev/dri`, so it can still run with software OpenGL on hosts that do not expose GPU devices into Docker.
- If your Linux host exposes `/dev/dri` and you want hardware acceleration in the container, add that device mapping back into `compose.yaml`.
