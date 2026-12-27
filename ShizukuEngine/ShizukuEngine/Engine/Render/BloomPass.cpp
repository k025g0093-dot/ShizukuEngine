#include "BloomPass.h"
#include"RenderTexture.h"
#include <cstring>

//パスの初期化
bool BloomPass::Initialize(
	ID3D12Device* device,
	TextureManager* textureManager,
	RenderTexture* renderTexture
) {

	//シーンの大きさと深度はRenderTextureから借りる
	mRenderTexture = renderTexture;
	mWidth = static_cast<UINT>(mRenderTexture->GetWidth());
	mHeight = static_cast<UINT>(mRenderTexture->GetHeight());
	assert(mWidth > 0 && mHeight > 0);

	//ブルームバッファを作成する
	mBloomBuffer = std::make_unique<BloomBuffer>();
	if (!mBloomBuffer->Initialize(device, textureManager, mWidth, mHeight)) {
		return false;
	}

	//全画面の四角形
	CreateQuad(device);

	/*パイプの設定を行う*/
	mRootSignature = CreatePostEffectRootSignature(device, mHr);
	mBlurShrinkPipelineState = CreatePostEffectPipelineState(device, mRootSignature, mHr,
		PostEffectPipelineType::kBlurShrink, mBloomBuffer->GetFormat(BloomBuffer::kHighLumShrink));
	mBloomResultPipelineState = CreatePostEffectPipelineState(device, mRootSignature, mHr,
		PostEffectPipelineType::kBloomResult, mBloomBuffer->GetFormat(BloomBuffer::kBloomResult));
	mScreenPipelineState = CreatePostEffectPipelineState(device, mRootSignature, mHr,
		PostEffectPipelineType::kScreen, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
	// //最終の描き込み先（シーンの画像・バックバッファ）

	return true;
}

//開始
void BloomPass::Begin(ID3D12GraphicsCommandList* cmd) {

	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kScene);
	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kNormal);
	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kHighLum);

	//ビューポート・シザー・3枚＋深度をセット
	SetSceneTargets(cmd);

	//深度のクリア（今までと同じく深度とステンシルの両方）
	cmd->ClearDepthStencilView(mRenderTexture->GetDsvHandle(),
		D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0, nullptr);

	//色のクリア（シーンはウィンドウの元の色、法線と高輝度は黒）
	const float sceneColor[] = { 0.1f, 0.25f, 0.5f, 1.0f };
	const float black[] = { 0.0f, 0.0f, 0.0f, 1.0f };
	cmd->ClearRenderTargetView(mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kScene), sceneColor, 0, nullptr);
	cmd->ClearRenderTargetView(mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kNormal), black, 0, nullptr);
	cmd->ClearRenderTargetView(mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kHighLum), black, 0, nullptr);
}

//3枚と深度をセット
void BloomPass::SetSceneTargets(ID3D12GraphicsCommandList* cmd) {

	//並びが SV_TARGET0～2 に対応する
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles[] = {
		mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kScene),
		mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kNormal),
		mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kHighLum),
	};

	//DSVはRenderTextureのものを使用
	D3D12_CPU_DESCRIPTOR_HANDLE bloomDsv = mRenderTexture->GetDsvHandle();

	SetViewportAndScissor(cmd, 0.0f, 0.0f, static_cast<float>(mWidth), static_cast<float>(mHeight));
	cmd->OMSetRenderTargets(3, rtvHandles, false, &bloomDsv);
}

//修了
void BloomPass::End(ID3D12GraphicsCommandList* cmd) {

	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kScene);
	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kNormal);
	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kHighLum);

}

void BloomPass::DrawBloom(ID3D12GraphicsCommandList* cmd) {

	SetCommon(cmd);

	//縮小ぼかしを行う
	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kHighLumShrink);

	D3D12_CPU_DESCRIPTOR_HANDLE shrinkRtv = mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kHighLumShrink);
	cmd->OMSetRenderTargets(1, &shrinkRtv, false, nullptr);

	//黒色
	const float black[]= { 0.0f, 0.0f, 0.0f, 1.0f };
	cmd->ClearRenderTargetView(shrinkRtv, black, 0, nullptr);

	cmd->SetPipelineState(mBlurShrinkPipelineState.Get());

	float width = mWidth / 2.0f;//1段目はシーンの半分
	float height = mHeight / 2.0f;
	float y = 0.0f;//描く位置（前の段の下）
	for (int i = 0; i < kBloomIteration; i++) {
		SetViewportAndScissor(cmd, 0.0f, y, width, height);
		cmd->DrawInstanced(4, 1, 0, 0);

		y += height;//次は今の段の下
		width *= 0.5f;//次は半分の大きさ
		height *= 0.5f;
	}

	//ブルームの結果を各段を足して一枚にまとめる
	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kHighLumShrink);
	mBloomBuffer->TransitionToRenderTarget(cmd, BloomBuffer::kBloomResult);

	D3D12_CPU_DESCRIPTOR_HANDLE resultRtv = mBloomBuffer->GetRtvCpuHandle(BloomBuffer::kBloomResult);
	cmd->OMSetRenderTargets(1, &resultRtv, false, nullptr);

	SetViewportAndScissor(cmd,0.0f,0.0f, static_cast<float>(mWidth), static_cast<float>(mHeight));
	DrawQuad(cmd, mBloomResultPipelineState.Get());

	mBloomBuffer->TransitionToSrv(cmd, BloomBuffer::kBloomResult);
}

//シーンの色とブルームの結果を足す
void BloomPass::DrawScreen(ID3D12GraphicsCommandList* cmd) {
	SetCommon(cmd);
	SetViewportAndScissor(cmd, 0.0f, 0.0f, static_cast<float>(mWidth), static_cast<float>(mHeight));
	DrawQuad(cmd, mScreenPipelineState.Get());
}

//全画面の四角形
void BloomPass::CreateQuad(ID3D12Device* device) {

	//三角形ストリップで4頂点（座標は-1～1、UVは左上が0）
	const BloomVertex vertices[4] = {
		{ { -1.0f, -1.0f, 0.0f },{ 0.0f, 1.0f } },//左下
		{ { -1.0f,  1.0f, 0.0f },{ 0.0f, 0.0f } },//左上
		{ { 1.0f, -1.0f, 0.0f },{ 1.0f, 1.0f } },//右下
		{ { 1.0f,  1.0f, 0.0f },{ 1.0f, 0.0f } },//右上
	};
	
	const UINT bufferSize = sizeof(vertices);
	mPVertexResource = CreateBufferResource(device, bufferSize);

	BloomVertex* mappedData = nullptr;
	mPVertexResource->Map(0, nullptr, reinterpret_cast<void**>(&mappedData));
	std::memcpy(mappedData, vertices, bufferSize);
	mPVertexResource->Unmap(0, nullptr);

	mVertexBufferView.BufferLocation = mPVertexResource->GetGPUVirtualAddress();
	mVertexBufferView.StrideInBytes = sizeof(BloomVertex);
	mVertexBufferView.SizeInBytes = bufferSize;
}

void BloomPass::SetCommon(ID3D12GraphicsCommandList* cmd) {
	cmd->SetGraphicsRootSignature(mRootSignature.Get());
	mBloomBuffer->Bind(cmd, 0);
	cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	cmd->IASetVertexBuffers(0, 1, &mVertexBufferView);
}

void BloomPass::DrawQuad(
	ID3D12GraphicsCommandList* cmd,
	ID3D12PipelineState* pipelineState
) {

	cmd->SetPipelineState(pipelineState);
	cmd->DrawInstanced(4, 1, 0, 0);

}

//ビューポートとシザーの設定
void BloomPass::SetViewportAndScissor(
	ID3D12GraphicsCommandList* cmd,
	float x, float y, float width, float height
) {
	D3D12_VIEWPORT viewport{};
	viewport.TopLeftX = x;
	viewport.TopLeftY = y;
	viewport.Width = width;
	viewport.Height = height;
	viewport.MaxDepth = 1.0f;
	cmd->RSSetViewports(1, &viewport);

	D3D12_RECT rect{};
	rect.left = static_cast<LONG>(x);
	rect.top = static_cast<LONG>(y);
	rect.right = static_cast<LONG>(x + width);
	rect.bottom = static_cast<LONG>(y + height);
	cmd->RSSetScissorRects(1, &rect);
}