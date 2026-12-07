#include "Engine.h"

//#define RTT
#define POST_PROCESS

using namespace gl;

int main()
{
    SetWorkingDirectory("Assets");
    if (!Engine::Get().Initialize()) return 0;

    auto& renderer = Engine::Get().GetRenderer();

    auto colorTexture = std::make_shared<Texture>();
    colorTexture->Create(
        renderer.GetWidth(),
        renderer.GetHeight(),
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        renderer
        );
    Resources().AddResource("render_texture", colorTexture);

    auto depthTexture = std::make_shared<Texture>();
    depthTexture->Create(
        renderer.GetWidth(),
        renderer.GetHeight(),
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        renderer
    );

    Scene scene;
    scene.Load("scenes/scene-skybox.json");

    //auto candle0 = Factory::Instance().Create<Actor>("CandlePrototype");
    //candle0->SetPosition({ -2.54, 4.1, -5.1 });
    //auto candle1 = Factory::Instance().Create<Actor>("CandlePrototype");
    //candle1->SetPosition({ 2.52, 4.1, -5.1 });
    //auto candle2 = Factory::Instance().Create<Actor>("CandlePrototype");
    //candle2->SetPosition({ 3.95, 2.1, -2.53 });
    //auto candle3 = Factory::Instance().Create<Actor>("CandlePrototype");
    //candle3->SetPosition({ -3.82, 2.1, -2.53 });

    //scene.AddActor(std::move(candle0));
    //scene.AddActor(std::move(candle1));
    //scene.AddActor(std::move(candle2));
    //scene.AddActor(std::move(candle3));

    bool quit = false;
    while (!quit) {

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            Engine::Get().GetEditor().ProcessEvent(event);

            if (event.type == SDL_EVENT_QUIT) {
                quit = true;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE) {
                quit = true;
            }
        }

        // ENGINE
        Engine::Get().Update();
        float dt = Engine::Get().GetTime().GetDeltaTime();
        float time = Engine::Get().GetTime().GetTime();

        // SCENE
        scene.Update(dt);

        // EDITOR
        Engine::Get().GetEditor().BeginFrame();
        Engine::Get().GetEditor().Update(scene);

        // RENDER
#ifdef RTT
        if (renderer.BeginFrame())
        {
            // render to texture
            scene.GetActorByName("CameraA")->SetActive(false);
            scene.GetActorByName("CameraB")->SetActive(true);
            scene.GetActorByName("Cube")->SetActive(false);

            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(renderer);
            renderer.EndRenderPass();

            // render to screen
            scene.GetActorByName("CameraA")->SetActive(true);
            scene.GetActorByName("CameraB")->SetActive(false);
            scene.GetActorByName("Cube")->SetActive(true);

            renderer.BeginRenderPass();
            scene.Draw(renderer);
            renderer.EndRenderPass();

            Engine::Get().GetEditor().Draw(renderer);
            renderer.EndFrame();
        }
#elif defined(POST_PROCESS)
        if (renderer.BeginFrame())
        {
            // render to texture
            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(renderer);
            renderer.EndRenderPass();

            // render to screen
            renderer.BeginRenderPass();
            scene.GetActorByName("PostProcess")->Draw(renderer);
            renderer.EndRenderPass();

            Engine::Get().GetEditor().Draw(renderer);
            renderer.EndFrame();
        }
#else
        if (renderer.BeginFrame())
        {
            renderer.BeginRenderPass();

            scene.Draw(renderer);

            renderer.EndRenderPass();
            Engine::Get().GetEditor().Draw(renderer);

            renderer.EndFrame();
        }
#endif
    }

    Engine::Get().Shutdown();

    return 0;
}