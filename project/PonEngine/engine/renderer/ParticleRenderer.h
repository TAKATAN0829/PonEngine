#pragma once
#include <memory>
#include "Mesh.h"
#include "ParticlePipeline.h"

class SrvManager;

class ParticleRenderer {
public:
	using Pass = ParticlePipeline::Pass;

	//===========================================//
	// 初期化・終了処理
	//===========================================//

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler);
	void Finalize();

	//===========================================//
	// 描画設定
	//===========================================//

	void PreDraw(BlendMode blendMode);
	void PrepareGPU();
	void BeginGPUCompute(Pass pass);
	void PreDrawGPU();


	//===========================================//
	// Getter
	//===========================================//

	DirectXCommon* GetDxCommon() const { return dxCommon_; }
	SrvManager* GetSrvManager() const { return srvManager_; }

	//===========================================//
	// 描画処理
	//===========================================//

	void Draw(uint32_t instanceCount);

private:
	//===========================================//
	// 共通機能の参照
	//===========================================//

	DirectXCommon* dxCommon_;
	SrvManager* srvManager_;

	//===========================================//
	// パイプラインとメッシュ
	//===========================================//

	ParticlePipeline pipeline_;
	std::unique_ptr<Mesh> mesh_;
};
