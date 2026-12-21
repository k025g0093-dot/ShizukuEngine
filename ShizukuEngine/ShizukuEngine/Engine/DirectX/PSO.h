#pragma once
#include "Allinclude/AllD3D12Include.h"
#include "DXC.h"
#include "Core/LogSistem.h"

using Microsoft::WRL::ComPtr;

enum class PipelineType {
    k3D,
    k2D,
    kSkinned3D,
    kParticle,
    kOutline3D,
    kOutlineSkinned3D,
    kOutlineParticle,
};

enum class PostEffectPipelineType {
    kBlurShrink,
    kBloomResult,
    kScreen,
};

enum BlendMode {

    //ブレンドなし
    kBlendModeNone,
    //通常αブレンド。デフォルト
    kBlendModeNormal,
    //加算
    kBlendModeAdd,
    //減算
    kBlendModeSubtract,
    //乗算
    kBlendModeMultiply,
    //スクリーン
    kBlendModeScreen,
    //利用しない
    kCountOfBlendMode,
};

//-----------------------------------------------------
//通常のパイプラインとルートシグネチャの作成関数
//-----------------------------------------------------

//パイプラインステートの作成関数
ComPtr<ID3D12PipelineState> CreatePipelineStateDesc(
    ID3D12Device* device,
    ComPtr<ID3D12RootSignature>& rootSignature,
    HRESULT& hr,
    PipelineType type,
    BlendMode blendMode,
    bool solidMode
);

//ルートシグネチャの作成関数
ComPtr<ID3D12RootSignature> CreateRootSignature(
    ID3D12Device* device,
    HRESULT& hr);


//-----------------------------------------------------
//陰用のパイプラインの作成関数
//-----------------------------------------------------

//陰用のパイプラインステート作成関数
ComPtr<ID3D12PipelineState> CreateShadowPipelineState(
    ID3D12Device* device,
    ComPtr<ID3D12RootSignature>& rootSignature,
    HRESULT& hr, PipelineType type,
    bool solidMode
);

//アウトライン用のパイプラインステート作成関数
ComPtr<ID3D12PipelineState> CreateOutlinePipelineState(
    ID3D12Device* device,
    ComPtr<ID3D12RootSignature>& rootSignature,
    HRESULT& hr, PipelineType type
);

//専用のパイプとルートシグネチャの設定
ComPtr<ID3D12RootSignature> CreateLineRootSignature(
    ID3D12Device* device,
    HRESULT& hr
);

ComPtr<ID3D12PipelineState> CreateLinePipelineState(
    ID3D12Device* device,
    ComPtr<ID3D12RootSignature>& rootSignature,
    HRESULT& hr
);

//ポストエフェクト用のパイプとルートシグネチャの設定

ComPtr<ID3D12RootSignature> CreatePostEffectRootSignature(
    ID3D12Device* device,
    HRESULT& hr
);

ComPtr<ID3D12PipelineState> CreatePostEffectPipelineState(
    ID3D12Device* device,
    ComPtr<ID3D12RootSignature>& rootSignature,
    HRESULT& hr,
    PostEffectPipelineType tyoe,
    DXGI_FORMAT format
);


D3D12_BLEND_DESC CreateBlendState(BlendMode blendMode);
D3D12_RASTERIZER_DESC CreateRasterizerState(PipelineType type,bool solidMode);
D3D12_DEPTH_STENCIL_DESC CreateDepthStencilState(PipelineType type);
