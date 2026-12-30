#pragma once

#include <QHash>
#include <QImage>
#include <QString>


class QOffscreenSurface;
class QOpenGLContext;
class QOpenGLFramebufferObject;
class QOpenGLShaderProgram;
class QOpenGLTexture;
struct PreviewScene;

class PreviewGlRenderer
{
public:
	explicit PreviewGlRenderer(QOffscreenSurface* surface);

	QImage render(const PreviewScene& scene);
	void release();

private:
	using Textures = QHash<QString, QOpenGLTexture*>;

	bool ensureContext();
	Textures uploadTextures(const PreviewScene& scene) const;
	void draw(const PreviewScene& scene, const Textures& textures);

	QOffscreenSurface* m_surface = nullptr;
	QOpenGLContext* m_context = nullptr;
	QOpenGLFramebufferObject* m_fbo = nullptr;
	QOpenGLShaderProgram* m_program = nullptr;
	bool m_contextFailed = false;
};