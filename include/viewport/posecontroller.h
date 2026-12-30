#pragma once

#include "attach/attachments.h"
#include "dffclump.h"
#include "ifpanim.h"

#include <QMatrix4x4>
#include <QVector>

#include <array>
#include <memory>


class PoseController
{
public:
	PoseController();

	void setClump(std::shared_ptr<DffClump> clump);
	void setAnimation(std::shared_ptr<IfpLibrary> lib, int index);
	void setBasePose(std::shared_ptr<IfpLibrary> lib, int index);
	void setTime(float t);
	void advance(float dt);
	void setSpeed(float speed);
	void setInPlace(bool on);
	bool apply();

	const DffClump* clump() const;
	const QVector<QMatrix4x4>& world() const;
	bool hasAnimation() const;
	float time() const;
	float duration() const;
	bool hasBone(int sampBone) const;
	QMatrix4x4 boneMatrix(int sampBone) const;
	QMatrix4x4 slotMatrix(const AttachSlot& slot) const;

private:
	struct Binding
	{
		const IfpAnimation* anim = nullptr;
		const DffClump* clump = nullptr;
		QVector<int> frames;
		int root = -1;
	};
	void bind(const IfpAnimation& anim, Binding& binding);
	void applyBones(const IfpAnimation& anim, Binding& binding, float time, bool inPlace);

	std::shared_ptr<DffClump> m_clump;
	QVector<QMatrix4x4> m_local;
	QVector<QMatrix4x4> m_world;
	std::array<int, constants::MAX_BONE_COUNT + 1> m_sampFrames{};
	std::shared_ptr<IfpLibrary> m_animLib;
	std::shared_ptr<IfpLibrary> m_baseLib;
	const IfpAnimation* m_anim = nullptr;
	const IfpAnimation* m_baseAnim = nullptr;
	Binding m_animBinding;
	Binding m_baseBinding;
	float m_time = 0.0f;
	float m_speed = 1.0f;
	bool m_inPlace = true;
};