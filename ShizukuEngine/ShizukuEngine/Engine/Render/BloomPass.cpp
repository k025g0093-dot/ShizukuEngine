#include "BloomPass.h"
#include"RenderTexture.h"

//パスの初期化
bool BloomPass::Initialize(
	ID3D12Device* device,
	TextureManager* textureManager,
	RenderTexture* renderTexture
) {

	const UINT bufferSize = sizeof(BloomVertex) * 4;
	mPVertexResource = CreateBufferResource(device, bufferSize);
	mPVertexResource->Map(0, nullptr, reinterpret_cast<void**>(&vertexDatal));

	mVertexBufferView.BufferLocation = mPVertexResource->GetGPUVirtualAddress();
	mVertexBufferView.StrideInBytes = sizeof(BloomVertex);
	mVertexBufferView.SizeInBytes = bufferSize;
	
	mRenderTexture=renderTexture;

	mWidth = mRenderTexture->GetWidth();
	mHeight = mRenderTexture->GetHeight();

	//ブルームバッファを作成する
	mBloomBuffer = std::make_unique<BloomBuffer>();
	mBloomBuffer->Initialize(device, textureManager, mWidth, mHeight);

	/*パイプの設定を行う*/

	return true;
}

//開始
void BloomPass::Begin(ID3D12GraphicsCommandList* cmd) {

	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kScene);
	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kNormal);
	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kHighLum);

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles[] = {

		mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kScene),
		mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kNormal),
		mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kHighLum),

	};


	//VPの設定を行う：RenderTextureの幅高さを使う
	D3D12_VIEWPORT bloomVP{};
	bloomVP.Width = mWidth;
	bloomVP.Height = mHeight;
	bloomVP.MaxDepth = 1.0f;
	cmd->RSSetViewports(1, &bloomVP);

	//レクとを作成：RenderTextureの幅高さを使う
	D3D12_RECT bloomRect{};
	bloomRect.right = mWidth;
	bloomRect.bottom = mHeight;
	cmd->RSSetScissorRects(1, &bloomRect);

	//DSVはRenderTextureのものを使用
	auto bloomDsv = mRenderTexture->GetDsvHandle();
	cmd->OMSetRenderTargets(3, &rtvHandles[BloomBuffer::kScene], false, &bloomDsv);
	cmd->ClearDepthStencilView(bloomDsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	
	float clearColor[] = { 0.1f,0.25f,0.5f,1.0f };//ウィンドウの元の色
	cmd->ClearRenderTargetView(rtvHandles[BloomBuffer::kScene], clearColor, 0, nullptr);
	cmd->ClearRenderTargetView(rtvHandles[BloomBuffer::kNormal], clearColor, 0, nullptr);
	cmd->ClearRenderTargetView(rtvHandles[BloomBuffer::kHighLum], clearColor, 0, nullptr);

}

//修了
void BloomPass::End(ID3D12GraphicsCommandList* cmd) {

	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kScene);
	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kNormal);
	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kHighLum);

}

void BloomPass::DrawBloom(ID3D12GraphicsCommandList* cmd) {

	cmd->SetGraphicsRootSignature(mRootSignature.Get());

	mBloomBuffer->Bind(cmd, 0);

	//VPの設定を行う：RenderTextureの幅高さを使う
	D3D12_VIEWPORT bloomVP{};
	bloomVP.Width = mWidth;
	bloomVP.Height = mHeight;
	bloomVP.MaxDepth = 1.0f;
	cmd->RSSetViewports(1, &bloomVP);

	//レクとを作成：RenderTextureの幅高さを使う
	D3D12_RECT bloomRect{};
	bloomRect.right = mWidth;
	bloomRect.bottom = mHeight;
	cmd->RSSetScissorRects(1, &bloomRect);

	cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	cmd->IASetVertexBuffers(0, 1, &mVertexBufferView);


}



