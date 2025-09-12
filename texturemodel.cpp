#include "texturemodel.h"


TextureModel::TextureModel(const QImage &image, const QString &name, const QString &path, TextureType textureType, bool isEnabled) :
	m_image(image),
	m_name(name),
	m_path(path),
	m_textureType(textureType),
	m_enabled(isEnabled)
{
	if(m_name.isEmpty() && !m_path.isEmpty())
	{
		m_name = m_path.split("/").last();
	}
}

const QImage &TextureModel::image() const
{
	return m_image;
}

const QString &TextureModel::name() const
{
	return m_name;
}

const QString &TextureModel::path() const
{
	return m_path;
}

TextureModel::TextureType TextureModel::textureType() const
{
	return m_textureType;
}

bool TextureModel::isEnabled() const
{
	return m_enabled;
}

void TextureModel::setImage(const QImage &image)
{
	m_image = image;
}

void TextureModel::setPath(const QString &path)
{
	m_path = path;
}

void TextureModel::setTextureType(TextureType textureType)
{
	m_textureType = textureType;
}

void TextureModel::setEnabled(bool enabled)
{
	m_enabled = enabled;
}
