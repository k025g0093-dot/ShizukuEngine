#pragma once
#include "BloomBuffer.h"
#include "DirectX/VertexResource.h"
#include "DirectX/PSO.h"
#include "Allinclude/allVector.h"
#include "Light/LightManager.h"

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

	//開始
	void Begin(ID3D12GraphicsCommandList* cmd);

	//修了
	void End(ID3D12GraphicsCommandList* cmd);
	 
	void DrawBloom(ID3D12GraphicsCommandList* cmd);


private:

	struct BloomVertex
	{
		Vector3 position;
		Vector2 uv;
	};

	//ポストエフェクト用のパイプ設定（縮小ぼかし・ブルーム結果・最終合成）
	ComPtr<ID3D12PipelineState> mBlurShrinkPipelineState;
	ComPtr<ID3D12PipelineState> mBloomResultPipelineState;
	ComPtr<ID3D12PipelineState> mScreenPipelineState;

	D3D12_VERTEX_BUFFER_VIEW mVertexBufferView{};
	ComPtr<ID3D12Resource> mPVertexResource;

	BloomVertex vertexDatal;

	std::unique_ptr<BloomBuffer>mBloomBuffer;
	RenderTexture*mRenderTexture;

	//ポストエフェクト用のルートシグネチャ（t0～t4のテーブルだけ）
	ComPtr<ID3D12RootSignature> mRootSignature;

	HRESULT mHr = S_OK;
	UINT mWidth = 0;
	UINT mHeight = 0;
};

