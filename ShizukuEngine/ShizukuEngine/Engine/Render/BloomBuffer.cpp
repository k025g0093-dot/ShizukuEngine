#include "BloomBuffer.h"
#include "TextureManager/TextureManager.h"


bool BloomBuffer::Initialize(
	ID3D12Device* device,
	TextureManager* textureManager,
	UINT width, UINT height
) {
	HRESULT hr;

	// DSVヒープ（これは別でもOK）
	D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc{};
	dsvHeapDesc.NumDescriptors = 5;
	dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	hr = device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&mRtvHeap));
	_ASSERT_EXPR(SUCCEEDED(hr), L"CreateDescriptorHeap(DSV) failed");
	if (FAILED(hr)) return false;

	if (device) {
		mDescriptorSize = device->GetDescriptorHandleIncrementSize(
			D3D12_DESCRIPTOR_HEAP_TYPE_RTV
		);
	}

	mHeight = height;

	for (int i = 0; i < kCount; i++) {
		if (Index(i) == Index::kHighLumShrink) {
			mWidth = width / 2.0f;
		}
		else {
			mWidth = width;
		}

		//Normalだけ設定をUNORMにする
		mFormats[kScene] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		mFormats[kNormal] = DXGI_FORMAT_R8G8B8A8_UNORM;
		mFormats[kHighLum] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		mFormats[kHighLumShrink] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		mFormats[kBloomResult] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

		CreateTexture(device, textureManager, Index(i), mWidth, mHeight);
	}
	return true;
}

//コマンドリストのディスクリプトテーブルの設定を行う
void BloomBuffer::Bind(
	ID3D12GraphicsCommandList* cmdList,
	int rootParamIndex
) {
	cmdList->SetGraphicsRootDescriptorTable(rootParamIndex, mSrvGpuHandle);
}


void BloomBuffer::TransitionToSrv(ID3D12GraphicsCommandList* cmdList, Index index) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = mResources[index].Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	cmdList->ResourceBarrier(1, &barrier);
}

void BloomBuffer::TransitionToRenderTarget(ID3D12GraphicsCommandList* cmdList, Index index) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = mResources[index].Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	cmdList->ResourceBarrier(1, &barrier);
}

D3D12_CPU_DESCRIPTOR_HANDLE BloomBuffer::GetRtvCpuHandle(Index index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handle = {};
	if (mRtvHeap && index >= 0 && index < kCount) {
		handle = mRtvHeap->GetCPUDescriptorHandleForHeapStart();
		handle.ptr += static_cast<UINT64>(index) * mDescriptorSize;
	}
	return handle;
}

void BloomBuffer::CreateTexture(
	ID3D12Device* device,
	TextureManager* textureManager,
	Index index, UINT width, UINT height
) {
	HRESULT hr;


	D3D12_RESOURCE_DESC resDesc{};
	resDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resDesc.Width = width;
	resDesc.Height = height;
	resDesc.MipLevels = 1;
	resDesc.DepthOrArraySize = 1;
	resDesc.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
	resDesc.SampleDesc.Count = 1;
	resDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

	D3D12_CLEAR_VALUE clearValue{};
	clearValue.Format = mFormats[index];
	clearValue.Color[0] = 1;
	clearValue.Color[1] = 1;
	clearValue.Color[2] = 1;
	clearValue.Color[3] = 1;


	// テクスチャ作成
	D3D12_HEAP_PROPERTIES heapProps{};
	heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

	hr = device->CreateCommittedResource(
		&heapProps,
		D3D12_HEAP_FLAG_NONE,
		&resDesc,
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
		&clearValue,
		IID_PPV_ARGS(&mResources[index]));
	_ASSERT_EXPR(SUCCEEDED(hr), L"CreateCommittedResource failed");
	if (FAILED(hr)) {
		__debugbreak();
		return;
	}

	// DSV作成
	D3D12_RENDER_TARGET_VIEW_DESC dsvDesc{};
	dsvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	dsvDesc.Format = mFormats[index];
	device->CreateRenderTargetView(mResources[index].Get(), &dsvDesc,
		GetRtvCpuHandle(index));

	// SRVの作成
	_ASSERT_EXPR(textureManager != nullptr, L"srvHeap is null");
	int slot = textureManager->AllocateSrv();
	if (slot < 0) { return; }
	D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = textureManager->GetCPUHandle(slot);

	if (index == Index::kScene) {
		mSrvGpuHandle = textureManager->GetGPUHandle(slot);
		mSrvHeapSlot = slot;
	}
	_ASSERT_EXPR(mSrvGpuHandle.ptr != 0, L"mSrvGpuHandle is 0 after setup");

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = mFormats[index];
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = 1;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	device->CreateShaderResourceView(mResources[index].Get(), &srvDesc, cpuHandle);
}



