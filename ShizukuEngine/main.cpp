#include "ShizukuEngine/ShizukuEngine.h"
#include"Game/SceneManger.h"
#include <imgui.h>

const int32_t kClineWidth = 1280;
const int32_t kClineHeight = 720;

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	std::unique_ptr<ShizukuEngine>engine = std::make_unique<ShizukuEngine>();
	engine->Initialize(kClineWidth, kClineHeight, L"ShizukuEngine");

	std::unique_ptr<SceneManger>sceneManger = std::make_unique<SceneManger>();
	sceneManger->Initialize(engine.get());

	MSG msg{};
	while (msg.message != WM_QUIT) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {

			engine->Update();
			sceneManger->UpdateScene();
			engine->PreDraw();
			sceneManger->DrawModel();
			engine->PostDraw();

			if (sceneManger->IsGameEnd()) {
				break;
			}
		}
	}
	return 0;
}
