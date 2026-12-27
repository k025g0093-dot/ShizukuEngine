#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <array>

using Microsoft::WRL::ComPtr;
class TextureManager;

//ブルームで使うテクスチャ5枚（HLSLの t0～t4）
class BloomBuffer
{
public:
	//テクスチャの並び（HLSLの t0～t4 と同じ順番）
	enum Index {
		kScene,          //t0 tex              シーンの色
		kNormal,         //t1 texNormal        法線
		kHighLum,        //t2 texHighLum       高輝度
		kHighLumShrink,  //t3 texShrinkHighLum 縮小ぼかし（幅が半分）
		kBloomResult,    //t4 texBloomResult   ブルーム結果
		kCount
	};

	bool Initialize(ID3D12Device* device,
		TextureManager* textureManager,
		UINT width, UINT height
	);
	
	//t0～t4 をまとめてセット
	void Bind(
		ID3D12GraphicsCommandList* cmdList,
		int rootParamIndex
	);

	void TransitionToSrv(ID3D12GraphicsCommandList* cmdList, Index index);
	void TransitionToRenderTarget(ID3D12GraphicsCommandList* cmdList, Index index);

	ID3D12Resource* GetTexture(Index index) const { return mResources[index].Get(); }

	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvGpuHandle() const { return mSrvGpuHandle; }//t0 の位置
	D3D12_CPU_DESCRIPTOR_HANDLE GetRtvCpuHandle(Index index);

	DXGI_FORMAT GetFormat(Index index) const { return mFormats[index]; }

	UINT GetWidth() const { return mWidth; }
	UINT GetHeight() const { return mHeight; }

private:

	//テクスチャ1枚とRTV・SRVを作る
	void CreateTexture(ID3D12Device* device, TextureManager* textureManager, Index index, UINT width, UINT height);


private:

	ComPtr<ID3D12DescriptorHeap> mRtvHeap;// RTV用ヒープ（5個）

	std::array<ComPtr<ID3D12Resource>, kCount> mResources;// テクスチャ本体（5枚）

	std::array<D3D12_CPU_DESCRIPTOR_HANDLE, kCount> mRtvHandles{};

	std::array<DXGI_FORMAT, kCount> mFormats{};// テクスチャごとの形式

	D3D12_GPU_DESCRIPTOR_HANDLE mSrvGpuHandle{};// t0 のSRV（ここから5個続く）

	//SRVヒープの1要素の大きさ
	UINT mDescriptorSize = 0;

	// t0 のSRVの番号
	UINT mSrvHeapSlot = 0;
	UINT mWidth = 0;
	UINT mHeight = 0;

};