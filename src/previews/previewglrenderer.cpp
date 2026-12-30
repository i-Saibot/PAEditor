#include "previews/previewglrenderer.h"
#include "previews/previewscene.h"
#include "previews/previews.h"

#include <QOffscreenSurface>
#include <QOpenGLBuffer>
#include <QOpenGLContext>
#include <QOpenGLExtraFunctions>
#include <QOpenGLFramebufferObject>
#include <QOpenGLPixelTransferOptions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QPainter>
#include <QRadialGradient>

#include <cstddef>


namespace
{

constexpr int SIZE = 128;

void paintGlows(QImage& image, const PreviewScene& scene)
{
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);

	for (const PreviewGlow& glow : scene.glows)
	{
		const QVector3D ndc = scene.mvp.map(glow.position);
		const QPointF center((ndc.x() * 0.5f + 0.5f) * SIZE, (0.5f - ndc.y() * 0.5f) * SIZE);
		const qreal radius = glow.light.coronaSize * 0.5 / (2.0 * scene.halfExtent) * SIZE;

		QColor c = glow.light.color;
		c.setAlpha(255);

		QColor mid = c;
		mid.setAlpha(90);

		QColor edge = c;
		edge.setAlpha(0);

		QRadialGradient gradient(center, radius);
		gradient.setColorAt(0.0, QColor(255, 255, 255, 255));
		gradient.setColorAt(0.12, c);
		gradient.setColorAt(0.35, mid);
		gradient.setColorAt(1.0, edge);
		painter.setBrush(gradient);
		painter.drawEllipse(center, radius, radius);
	}
}

}

PreviewGlRenderer::PreviewGlRenderer(QOffscreenSurface* surface) : m_surface(surface)
{

}

bool PreviewGlRenderer::ensureContext()
{
	if (m_contextFailed)
	{
		return false;
	}
	if (m_context)
	{
		return m_context->makeCurrent(m_surface);
	}
	m_context = new QOpenGLContext;
	m_context->setFormat(m_surface->format());

	if (!m_surface->isValid() || !m_context->create() || !m_context->makeCurrent(m_surface))
	{
		m_contextFailed = true;
		return false;
	}
	m_program = new QOpenGLShaderProgram;
	m_program->addShaderFromSourceFile(QOpenGLShader::Vertex, QStringLiteral(":/shaders/preview.vert"));
	m_program->addShaderFromSourceFile(QOpenGLShader::Fragment, QStringLiteral(":/shaders/preview.frag"));

	if (!m_program->link())
	{
		m_contextFailed = true;
		return false;
	}
	QOpenGLFramebufferObjectFormat fboFormat;
	fboFormat.setAttachment(QOpenGLFramebufferObject::Depth);
	fboFormat.setSamples(4);

	m_fbo = new QOpenGLFramebufferObject(SIZE, SIZE, fboFormat);

	if (!m_fbo->isValid())
	{
		m_contextFailed = true;
		return false;
	}
	return true;
}

void PreviewGlRenderer::release()
{
	if (m_context && m_context->makeCurrent(m_surface))
	{
		delete m_fbo;
		delete m_program;
		m_context->doneCurrent();
	}
	m_fbo = nullptr;
	m_program = nullptr;
	delete m_context;
	m_context = nullptr;
}

PreviewGlRenderer::Textures PreviewGlRenderer::uploadTextures(const PreviewScene& scene) const
{
	Textures textures;

	for (auto it = scene.images.cbegin(); it != scene.images.cend(); ++it)
	{
		if (it->isNull())
		{
			continue;
		}
		auto* tex = new QOpenGLTexture(QOpenGLTexture::Target2D);
		tex->setSize(it->width(), it->height());
		tex->setFormat(QOpenGLTexture::RGBA8_UNorm);
		tex->setMipLevels(tex->maximumMipLevels());
		tex->allocateStorage(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8);

		QOpenGLPixelTransferOptions opts;
		opts.setAlignment(4);
		tex->setData(0, QOpenGLTexture::RGBA, QOpenGLTexture::UInt8, it->constBits(), &opts);
		tex->generateMipMaps();
		tex->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);
		tex->setWrapMode(QOpenGLTexture::Repeat);
		textures.insert(it.key(), tex);
	}
	return textures;
}

void PreviewGlRenderer::draw(const PreviewScene& scene, const Textures& textures)
{
	QOpenGLExtraFunctions* gl = m_context->extraFunctions();

	m_fbo->bind();
	gl->glViewport(0, 0, SIZE, SIZE);
	gl->glClearColor(0, 0, 0, 0);
	gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gl->glEnable(GL_DEPTH_TEST);

	if (scene.cullBackFaces)
	{
		gl->glEnable(GL_CULL_FACE);
		gl->glCullFace(GL_BACK);
		gl->glFrontFace(GL_CCW);
	}
	else
	{
		gl->glDisable(GL_CULL_FACE);
	}
	m_program->bind();
	m_program->setUniformValue("uMvp", scene.mvp);
	m_program->setUniformValue("uTex", 0);

	auto drawBatches = [&](const QVector<PreviewBatch>& list, bool opaquePass)
		{
			m_program->setUniformValue("uOpaque", opaquePass);

			for (const PreviewBatch& b : list)
			{
				QOpenGLTexture* tex = textures.value(b.texture);
				m_program->setUniformValue("uColor", b.color);
				m_program->setUniformValue("uHasTex", tex != nullptr);

				if (tex)
				{
					tex->bind(0);
				}
				gl->glDrawElements(GL_TRIANGLES, b.count, GL_UNSIGNED_INT,
					reinterpret_cast<void*>(qintptr(b.first) * sizeof(quint32)));

				if (tex)
				{
					tex->release(0);
				}
			}
		};
	gl->glDisable(GL_BLEND);
	drawBatches(scene.opaque, true);

	gl->glEnable(GL_BLEND);
	gl->glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	gl->glDepthMask(GL_FALSE);
	drawBatches(scene.translucent, false);
	gl->glDepthMask(GL_TRUE);
	gl->glDisable(GL_BLEND);

	m_program->release();
	m_fbo->release();
}

QImage PreviewGlRenderer::render(const PreviewScene& scene)
{
	if (!ensureContext())
	{
		return {};
	}
	QOpenGLExtraFunctions* gl = m_context->extraFunctions();
	const Textures textures = uploadTextures(scene);

	QOpenGLVertexArrayObject vao;
	vao.create();
	vao.bind();

	QOpenGLBuffer vbo(QOpenGLBuffer::VertexBuffer);
	vbo.create();
	vbo.bind();
	vbo.allocate(scene.vertices.constData(), int(scene.vertices.size() * sizeof(PreviewVertex)));

	QOpenGLBuffer ibo(QOpenGLBuffer::IndexBuffer);
	ibo.create();
	ibo.bind();
	ibo.allocate(scene.indices.constData(), int(scene.indices.size() * sizeof(quint32)));

	const auto attribute = [gl](int index, int size, size_t offset)
		{
			gl->glEnableVertexAttribArray(index);
			gl->glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, sizeof(PreviewVertex),
				reinterpret_cast<void*>(offset));
		};
	attribute(0, 3, offsetof(PreviewVertex, pos));
	attribute(1, 3, offsetof(PreviewVertex, nrm));
	attribute(2, 2, offsetof(PreviewVertex, uv));

	draw(scene, textures);
	QImage result = m_fbo->toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);

	vao.destroy();
	vbo.destroy();
	ibo.destroy();
	qDeleteAll(textures);

	if (!scene.glows.isEmpty())
	{
		paintGlows(result, scene);
	}
	return result;
}