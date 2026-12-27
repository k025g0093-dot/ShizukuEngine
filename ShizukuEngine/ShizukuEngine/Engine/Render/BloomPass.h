#pragma once
#include "BloomBuffer.h"
#include "DirectX/VertexResource.h"
#include "DirectX/PSO.h"
#include "Allinclude/allVector.h"
#include <memory>

using Microsoft::WRL::ComPtr;
class TextureManager;
class RenderTexture;

class BloomPass
{

public:
	//パスの初期化
	bool Initialize(
		ID3D12Device* device,
		TextureManager* textureManager,
		RenderTexture* renderTexture
	);

	//開始（3枚を描き込める状態にしてセットし、クリアする）
	void Begin(ID3D12GraphicsCommandList* cmd);

	//3枚と深度をセットし直す（影のパスの後にも呼ぶ）
	void SetSceneTargets(ID3D12GraphicsCommandList* cmd);

	//修了（3枚を読める状態に戻す）
	void End(ID3D12GraphicsCommandList* cmd);

	//縮小ぼかし → ブルーム結果
	void DrawBloom(ID3D12GraphicsCommandList* cmd);

	//シーンの色＋ブルーム結果を描く（最終の描き込み先は呼ぶ側でセットしておく）
	void DrawScreen(ID3D12GraphicsCommandList* cmd);

private:

	//全画面の四角形を作る
	void CreateQuad(ID3D12Device* device);

	//ルートシグネチャ・t0～t4・頂点バッファをセット
	void SetCommon(ID3D12GraphicsCommandList* cmd);

	//PSOをセットして四角形を1回描く
	void DrawQuad(ID3D12GraphicsCommandList* cmd, ID3D12PipelineState* pipelineState);

	//ビューポートとシザーを設定
	void SetViewportAndScissor(ID3D12GraphicsCommandList* cmd, float x, float y, float width, float height);

private:

	struct BloomVertex
	{
		Vector3 position;
		Vector2 uv;
	};

	static constexpr int kBloomIteration = 8;//PostEffect.hlsli の kBloomIteration と同じ値にする

	//ポストエフェクト用のパイプ設定（縮小ぼかし・ブルーム結果・最終合成）
	ComPtr<ID3D12PipelineState> mBlurShrinkPipelineState;
	ComPtr<ID3D12PipelineState> mBloomResultPipelineState;
	ComPtr<ID3D12PipelineState> mScreenPipelineState;

	//ポストエフェクト用のルートシグネチャ（t0～t4のテーブルだけ）
	ComPtr<ID3D12RootSignature> mRootSignature;

	//全画面の四角形
	D3D12_VERTEX_BUFFER_VIEW mVertexBufferView{};
	ComPtr<ID3D12Resource> mPVertexResource;

	std::unique_ptr<BloomBuffer> mBloomBuffer;
	RenderTexture* mRenderTexture = nullptr;

	HRESULT mHr = S_OK;
	UINT mWidth = 0;
	UINT mHeight = 0;
};