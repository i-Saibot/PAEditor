#include "viewport/posecontroller.h"

#include <cmath>


namespace
{

const IfpAnimation* animationAt(const std::shared_ptr<IfpLibrary>& lib, int index)
{
	return (lib && index >= 0 && index < lib->animations.size()) ? &lib->animations[index] : nullptr;
}

}

PoseController::PoseController()
{
	m_sampFrames.fill(-1);
}

void PoseController::setClump(std::shared_ptr<DffClump> clump)
{
	m_clump = std::move(clump);
	m_animBinding = {};
	m_baseBinding = {};

	for (int b = 1; b <= constants::MAX_BONE_COUNT; ++b)
	{
		m_sampFrames[size_t(b)] = samp_bones::findFrame(*m_clump, b);
	}
}

void PoseController::setAnimation(std::shared_ptr<IfpLibrary> lib, int index)
{
	m_animLib = std::move(lib);
	m_anim = animationAt(m_animLib, index);
	m_animBinding = {};
	m_time = 0.0f;
}

void PoseController::setBasePose(std::shared_ptr<IfpLibrary> lib, int index)
{
	m_baseLib = std::move(lib);
	m_baseAnim = animationAt(m_baseLib, index);
	m_baseBinding = {};
}

void PoseController::setTime(float t)
{
	m_time = qBound(0.0f, t, duration());
}

void PoseController::advance(float dt)
{
	const float dur = duration();
	m_time += dt * m_speed;
	m_time = dur > 0.0f ? std::fmod(m_time, dur) : 0.0f;
}

void PoseController::setSpeed(float speed)
{
	m_speed = speed;
}

void PoseController::setInPlace(bool on)
{
	m_inPlace = on;
}

bool PoseController::apply()
{
	if (!m_clump)
	{
		return false;
	}
	m_local = m_clump->bindLocals();

	if (m_baseAnim && m_baseAnim != m_anim)
	{
		applyBones(*m_baseAnim, m_baseBinding, 0.0f, false);
	}
	if (m_anim)
	{
		applyBones(*m_anim, m_animBinding, m_time, m_inPlace);
	}
	m_clump->computeWorld(m_local, m_world);
	return true;
}

const DffClump* PoseController::clump() const
{
	return m_clump.get();
}

const QVector<QMatrix4x4>& PoseController::world() const
{
	return m_world;
}

bool PoseController::hasAnimation() const
{
	return m_anim != nullptr;
}

float PoseController::time() const
{
	return m_time;
}

float PoseController::duration() const
{
	return m_anim ? m_anim->duration : 0.0f;
}

bool PoseController::hasBone(int sampBone) const
{
	return sampBone >= 1 && sampBone <= constants::MAX_BONE_COUNT && m_sampFrames[size_t(sampBone)] >= 0;
}

QMatrix4x4 PoseController::boneMatrix(int sampBone) const
{
	if (!hasBone(sampBone))
	{
		return {};
	}
	const int f = m_sampFrames[size_t(sampBone)];
	return f < m_world.size() ? m_world[f] : QMatrix4x4();
}

QMatrix4x4 PoseController::slotMatrix(const AttachSlot& slot) const
{
	return boneMatrix(slot.bone) * attachLocalMatrix(slot);
}

void PoseController::bind(const IfpAnimation& anim, Binding& binding)
{
	if (binding.anim == &anim && binding.clump == m_clump.get())
	{
		return;
	}
	binding.anim = &anim;
	binding.clump = m_clump.get();

	const int count = int(anim.bones.size());
	binding.frames.fill(-1, count);
	binding.root = -1;

	for (int i = 0; i < count; ++i)
	{
		const IfpBone& b = anim.bones[i];

		if (b.hasTrans && (b.boneId == 0 || binding.root < 0))
		{
			binding.root = i;
		}
		int f = m_clump->frameByHAnimId(b.boneId);

		if (f < 0)
		{
			f = m_clump->frameByName(b.name);
		}
		if (f < 0)
		{
			continue;
		}
		if (b.boneId == 301 || b.boneId == 302)
		{
			const int parent = m_clump->frames[f].parent;

			if (parent >= 0 && m_clump->frames[parent].hanimId != 3)
			{
				continue;
			}
		}
		binding.frames[i] = f;
	}
}

void PoseController::applyBones(const IfpAnimation& anim, Binding& binding, float time, bool inPlace)
{
	bind(anim, binding);
	const int count = int(anim.bones.size());

	for (int i = 0; i < count; ++i)
	{
		const int f = binding.frames[i];

		if (f < 0)
		{
			continue;
		}
		const IfpBone& b = anim.bones[i];
		const IfpKey k = b.sample(time);
		QVector3D t = b.hasTrans ? k.trans : m_local[f].column(3).toVector3D();

		if (inPlace && i == binding.root && !b.keys.isEmpty())
		{
			t.setX(b.keys.first().trans.x());
			t.setY(b.keys.first().trans.y());
		}
		QMatrix4x4 m;
		m.translate(t);
		m.rotate(k.rot);
		m_local[f] = m;
	}
}