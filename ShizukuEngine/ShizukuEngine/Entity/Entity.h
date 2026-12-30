#pragma once
#include <string>
#include <cstring>
#include "Math/Vector.h"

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

	const int GetModelIndex()const { return modelIndex; }

	void SetModelIndex(int index) {
		modelIndex = index;
	}
	const bool IsSelected()const { return isSelected; }
private:

	//ModelManagerが返したモデルの番号（保存はしない。読み込み時にパスから取り直す）
	int modelIndex = -1;

	std::string mName;
	std::string mDisplayName;
	char mDisplayNameBuf[128]{};
	bool isSelected=false;
};
