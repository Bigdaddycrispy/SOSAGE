# SOSAGE: Simplistic Open Source Advanced Game Engine

**Version 0.1**

The exe is located in build/bin/Release/ once you build it.

## Building

Windows with Visual Studio, or Linux/macOS with any C++17 compiler and CMake 3.20+:

```
cmake -S . -B build
cmake --build build --config Release
```

Run the editor:

build/bin/sosage_editor

Idk if this works on Linux or no.

## Dependencies

Dependencies (GLFW, GLM, Dear ImGui docking) are fetched automatically by CMake so you kinda need Wi-Fi.

Requires an OpenGL 4.5 GPU which is really old so most people are good.

## Editor Controls

- **Right mouse button + W A S D Q E:** Fly around the viewport.
    
- **Shift:** Boost.
    
- **Mouse wheel:** Changes movement speed.
    
- **Left click:** Select.
    
- **Delete:** Removes the selection in the hierarchy.
    
- **Play:** Plays the scene. Obviously nothing you do in play changes the actual scene.
    

## Project Layout

src/scene - Entities and components, scene cloning for play mode.

src/script - Behaviour base class, script registry, language list.

src/render - Primitive mesh generation, OpenGL renderer.

src/editor - ImGui editor with hierarchy, inspector, viewport, console.

src/game - Sample C++ behaviours (Spinner, Bobber, WasdMover).

tests - Headless core tests (ctest).## Writing a C++ Script

```
class MyScript : public sosage::Behaviour {
public:
    float speed = 2.0f;

    void OnUpdate(float dt) override {
        entity->transform.position.x += speed * dt;
    }

    void Properties(std::vector<sosage::Property>& out) override {
        out.push_back({"speed", &speed});
    }
};

SOSAGE_BEHAVIOUR(MyScript)
```

## Screenshots!

<img width="1098" height="544" alt="Screenshot (1213)" src="https://github.com/user-attachments/assets/bcf8e7b6-ef16-4bdf-83ef-1c76aa58c5b8" />

Shadows are indev, so you won't have them when you download. It'll also look far better on v0.2!

<img width="307" height="1008" alt="image" src="https://github.com/user-attachments/assets/c1b32d3c-e7c9-4ffd-a370-e76e5ccfac29" />

Inspector

<img width="251" height="997" alt="Screenshot (1216)" src="https://github.com/user-attachments/assets/2da8b99a-8da2-493b-ab11-4e10474f41c6" />

Heirarchy

Scripts are compiled into the editor for now. Eventually I'll have an actual coding language and project browser and stuff. Yknow, like a game engine.

Speaking of eventually:

# ROADMAP!!

## V0.2

V0.2 will have an actual project browser with support for adding and saving C++ scripts, custom meshes, etc. It will also have path tracing.

You may be wondering: Path tracing? Isn't that the super expensive effect reserved for the beefiest of GPUs and the zaniest of hardwares?

Yes! But I think that generally speaking, effects like this are fully runnable on older hardware, but are reserved for newer hardware because NVIDIA is greedy. Teardown is actually a good example of this.

Anyways, I have a GTX 1660 Super and an Intel i5 4570. If I can make it run higher than 60FPS on this, you'll be just fine.

## V0.3

Physics. Box3D, and hopefully support for rigged meshes if I didn't get that done by 0.2.

Any bugs in 0.2 will obviously be fixed because that's a lot of stuff.

## V0.4

IK solvers and beginning work on player movement.

## V0.5

Finishing player movement controllers and SOSCRIPT.

SOSCRIPT is a custom language for people who don't want to learn suffering++.

## V0.6

SOSCRIPT Link.

It's a visual scripting language, kinda like UE5's Blueprints, that compiles down to SOSCRIPT.

---

That's all for now.





##LICENSE:
CODE YOUR OWN CRAP PUBLIC LICENSE (CYOCPL)
Version 1.0, 2026

Copyright (c) 2026 Backdrop Games. All rights reserved.
Permission is hereby granted, free of charge, to any person obtaining a copy of this game engine software and associated documentation files (the "Software"), to use, study, and modify the Software, subject to the following conditions:
1. Attribution: Any distribution of the Software, platform port, or project built with the Software must include this copyright notice, this permission notice, and clear, visible credit to Backdrop Games and the original source repository (https://github.com/Bigdaddycrispy/SOSAGE).
2. Prohibition on AI-Assisted Modifications: You may not use artificial intelligence, machine learning models, large language models, or automated code-generation tools (including, but not limited to, Copilot, ChatGPT, or Claude) to generate, write, or modify any code, assets, or documentation submitted to or derived from the Software. All modifications must be authored by humans.
3. Restriction on Standalone Forks and Distribution: You may modify the Software for your own internal or personal use, or to develop and distribute end-user applications (such as video games, including commercial releases) powered by the Software. However, you may not publish, distribute, or host modified versions of the Software as a standalone game engine, editor, tool, or competing distribution.
4. Platform Port Exception: Notwithstanding Section 3, you are permitted to distribute a modified version of the Software if the modifications are strictly limited to porting the Software to run on a new hardware architecture or operating system platform not officially supported by Backdrop Games (for example, porting the engine to a iOS as that is not a supported platform), provided that all other conditions of this license are met.
5. No Warranty: THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
