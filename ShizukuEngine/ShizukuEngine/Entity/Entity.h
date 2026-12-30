#pragma once
#include <string>
#include <cstring>
#include<optional>
#include "Math/Vector.h"
#include"Collision/Sapaes.h"

//コンテンツブラウザから置いたオブジェクト1つ分（保存に必要な情報だけを持つ）
class Entity
{

public:

	Entity();
	~Entity();

	const std::string& GetDisplayName()const { return mDisplayName; }

	//表示名を設定する
	void SetDisplayName(const std::string& name) {
		mDisplayName = name;
		strncpy_s(mDisplayNameBuf, name.c_str(), sizeof(mDisplayNameBuf));
	}

	//モデルのパス（保存・読み込み用）
	void SetName(const std::string& newName) { mName = newName; }
	const std::string& GetName()const { return mName; }

	//位置・回転・大きさ
	TransformData transform = { {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };

	const TransformData GetPrevTransformData()const { return prevTransform; }

	const std::optional<OBB>GetOptionalOBB()const { return cachedOBB; }

	void SetOBB(const OBB& obb,const TransformData &transFormData) {
		cachedOBB = obb;
		prevTransform = transFormData;
	}

	const int GetModelIndex()const { return modelIndex; }

	void SetModelIndex(int index) {
		modelIndex = index;
		cachedOBB.reset();
	}
	const bool IsSelected()const { return isSelected; }
private:

	//ModelManagerが返したモデルの番号（保存はしない。読み込み時にパスから取り直す）
	int modelIndex = -1;
	std::optional<OBB> cachedOBB;

	TransformData prevTransform = transform;

	std::string mName;
	std::string mDisplayName;
	char mDisplayNameBuf[128]{};
	bool isSelected=false;
};
