#include "BloomPass.h"
#include"RenderTexture.h"

//パスの初期化
bool BloomPass::Initialize(
	ID3D12Device* device,
	TextureManager* textureManager,
	RenderTexture* renderTexture
){
}

//開始
void BloomPass::Begin(ID3D12GraphicsCommandList* cmd) {

}

//修了
void BloomPass::End(ID3D12GraphicsCommandList* cmd) {
	mShadowMapBuffer->TransitionToSrv(cmd);

}


