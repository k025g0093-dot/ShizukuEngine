#include "ShizukuEngine/ShizukuEngine.h"
#include "Game/SceneManger.h"
#include <Windows.h>
#include <memory>
const int32_t kClineWidth = 1280;const int32_t kClineHeight = 720;
ShizukuEngine* engine = nullptr;
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	engine = new ShizukuEngine(kClineWidth, kClineHeight, L"ShizukuEngine");
	SceneManger* sceneManger = new SceneManger();
	sceneManger->Initialize(engine);
	MSG msg{};
	while (msg.message != WM_QUIT) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {
			engine->Update();
			sceneManger->ChangeScene();
			sceneManger->UpdateScene();
			engine->PreDraw();
			sceneManger->DrawScene();
			engine->PostDraw();
			if (engine->GetInput().GetKeyDown(VK_ESCAPE)) {
				break;
			}
		}
	}delete engine; return 0;
}