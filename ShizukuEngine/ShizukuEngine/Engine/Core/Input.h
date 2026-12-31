#pragma once
#include <windows.h>
#include <cmath> 
#include <cstring>

// ゲームパッド出力ができるように追加
#include <XInput.h>
#pragma comment(lib, "xinput.lib")

//パッドのEnum
enum class PadButton :WORD {

	A = XINPUT_GAMEPAD_A,
	B = XINPUT_GAMEPAD_B,
	X = XINPUT_GAMEPAD_X,
	Y = XINPUT_GAMEPAD_Y,

	DpadUp = XINPUT_GAMEPAD_DPAD_UP,
	DpadDown = XINPUT_GAMEPAD_DPAD_DOWN,
	DpadLeft = XINPUT_GAMEPAD_DPAD_LEFT,
	DpadRight = XINPUT_GAMEPAD_DPAD_RIGHT,

	Start = XINPUT_GAMEPAD_START,
	Back = XINPUT_GAMEPAD_BACK,

	LB = XINPUT_GAMEPAD_LEFT_SHOULDER,
	RB = XINPUT_GAMEPAD_RIGHT_SHOULDER
};

//RT,LTのトリガー判定用
enum class PadTrigger {
	LT,
	RT,
};

class Input {
public:
	void Update() {
		// --- キーボード ---
		memcpy(mKeysPrev, mKeysCurr, 256);
		GetKeyboardState(mKeysCurr);

		if (mIsCursorLocked && IsWindowActive()) {
			GetCursorPos(&mPoint);

			mMouseDeltaX = mPoint.x - mMouseX;
			mMouseDeltaY = mPoint.y - mMouseY;

			RecenterCursor();
		}
		else {
			mMouseDeltaX = 0;
			mMouseDeltaY = 0;
		}

		// --- ゲームパッド (追加) ---
		mPadPrev = mPadCurr; // 前フレームの状態を保存

		XINPUT_STATE state;
		ZeroMemory(&state, sizeof(XINPUT_STATE));

		// 0番目のコントローラー（1P）の状態を取得
		if (XInputGetState(0, &state) == ERROR_SUCCESS) {
			mIsPadConnected = true;
			mPadCurr = state.Gamepad;
		}
		else {
			mIsPadConnected = false;
			ZeroMemory(&mPadCurr, sizeof(XINPUT_GAMEPAD));
		}
	}

	// --- キーボード関数 ---

	//キーの取得
	bool GetKey(int vKey)const { return (mKeysCurr[vKey] & 0x80) != 0; }
	//キーが押されたかを確認する関数
	bool GetKeyDown(int vKey)const { return ((mKeysCurr[vKey] & 0x80) != 0) && ((mKeysPrev[vKey] & 0x80) == 0); }
	//キーが離されたかを確認する関数
	bool GetKeyUp(int vKey) const { return ((mKeysCurr[vKey] & 0x80) == 0) && ((mKeysPrev[vKey] & 0x80) != 0); }

	// --- マウス関数 ---

	//マウスのX座標を取得する関数
	int GetMouseDeltaX()const { return mMouseDeltaX; }
	//マウスのY座標を取得する関数
	int GetMouseDeltaY() const { return mMouseDeltaY; }
	//マウスのボタンが押されているかを確認する関数（0:左ボタン、1:右ボタン、2:中ボタン）
	bool GetMouseButton(int button) const {
		int vKey = (button == 0) ? VK_LBUTTON : (button == 1) ? VK_RBUTTON : VK_MBUTTON;
		return (mKeysCurr[vKey] & 0x80) != 0;
	}

	void SetWindow(HWND hwnd) {
		mhwnd = hwnd;
	}

	void RecenterCursor() {
		RECT rect;
		GetClientRect(mhwnd, &rect);
		mPoint.x = rect.right / 2;
		mPoint.y = rect.bottom / 2;
		ClientToScreen(mhwnd, &mPoint);
		SetCursorPos((int)mPoint.x, (int)mPoint.y);
		mMouseX = mPoint.x;
		mMouseY = mPoint.y;
	}

	void SetIsCursorLocked(bool locked) {
		//同じ値なら何もしない（カーソルの表示は回数で管理されているため、毎回呼ばない）
		if (mIsCursorLocked == locked) { return; }
		mIsCursorLocked = locked;

		if (mIsCursorLocked) {
			HideCursor();
			//固定した瞬間に、前の位置との差が大きな移動量にならないよう、先に中央へ置く
			RecenterCursor();
		}
		else {
			ShowCursorAgain();
		}
	}

	//ゲームのウィンドウが一番手前にあるか
	bool IsWindowActive() const {
		return mhwnd != nullptr && GetForegroundWindow() == mhwnd;
	}

	void HideCursor() {
		while (ShowCursor(FALSE) >= 0) {}
	}

	void ShowCursorAgain() {
		while (ShowCursor(TRUE) < 0) {}
	}


	// --- ゲームパッド関数 (追加) ---

	// パッドが接続されているか確認
	bool IsPadConnected() const { return mIsPadConnected; }

	// ボタンを「押し続けているか」 (例: PadButton::A)
	bool GetPadButton(PadButton button)const {
		return (mPadCurr.wButtons & static_cast<WORD>(button)) != 0;
	}

	// ボタンを「押した瞬間か」
	bool GetPadButtonDown(PadButton button) const {
		return ((mPadCurr.wButtons & static_cast<WORD>(button)) != 0) && ((mPadPrev.wButtons & static_cast<WORD>(button)) == 0);
	}

	// ボタンを「離した瞬間か」
	bool GetPadButtonUp(PadButton button)const {
		return ((mPadCurr.wButtons & static_cast<WORD>(button)) == 0) && ((mPadPrev.wButtons & static_cast<WORD>(button)) != 0);
	}

	float GetPadTriggerButton(PadTrigger trigger) const {
		if (trigger == PadTrigger::LT) {
			if (mPadCurr.bLeftTrigger < XINPUT_GAMEPAD_TRIGGER_THRESHOLD) return 0.0f;
			return mPadCurr.bLeftTrigger / 255.0f;
		}
		else {
			if (mPadCurr.bRightTrigger < XINPUT_GAMEPAD_TRIGGER_THRESHOLD) return 0.0f;
			return mPadCurr.bRightTrigger / 255.0f;
		}
	}

	// 左スティックの入力を取る（戻り値は -1.0f ～ 1.0f。遊びも自動計算）
	float GetLeftStickX()const {
		if (std::abs(mPadCurr.sThumbLX) < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) return 0.0f;
		return mPadCurr.sThumbLX / 32767.0f;
	}
	float GetLeftStickY() const {
		if (std::abs(mPadCurr.sThumbLY) < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) return 0.0f;
		return mPadCurr.sThumbLY / 32767.0f;
	}

	float GetLeftStick() const {
		if (std::abs(mPadCurr.sThumbLX) < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) return 0.0f;
		return mPadCurr.sThumbLX / 32767.0f;
	}

	// 右スティックの入力を取る（戻り値は -1.0f ～ 1.0f。遊びも自動計算）
	float GetRightStickX() const {
		if (std::abs(mPadCurr.sThumbRX) < XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) return 0.0f;
		return mPadCurr.sThumbRX / 32767.0f;
	}
	float GetRightStickY() const {
		if (std::abs(mPadCurr.sThumbRY) < XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) return 0.0f;
		return mPadCurr.sThumbRY / 32767.0f;
	}

	float GetRightStick() const {
		if (std::abs(mPadCurr.sThumbRX) < XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) return 0.0f;
		return mPadCurr.sThumbRX / 32767.0f;
	}

private:
	// キーボード管理
	BYTE mKeysCurr[256] = { 0 };
	BYTE mKeysPrev[256] = { 0 };

	// マウス管理
	int mMouseX = 0;
	int mMouseY = 0;
	int mMouseDeltaX = 0;
	int mMouseDeltaY = 0;


	bool mIsCursorLocked = false;

	HWND mhwnd = nullptr;
	POINT mPoint;

	// ゲームパッド管理 (追加)
	bool mIsPadConnected = false;
	XINPUT_GAMEPAD mPadCurr = { 0 };
	XINPUT_GAMEPAD mPadPrev = { 0 };


};