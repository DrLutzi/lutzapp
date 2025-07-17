#ifndef TEXTUREMODEL_H
#define TEXTUREMODEL_H

#include <QImage>

class TextureModel
{
public:
	enum TextureType
	{
		Image = 0,
		IDMap = 1
	};

	TextureModel(const QImage &image, const QString &name, const QString &path, TextureType textureType, bool isEnabled);

	const QImage &image() const;
	const QString &name() const;
	const QString &path() const;
	TextureType textureType() const;
	bool isEnabled() const;

	void setImage(const QImage &image);
	void setName(const QString &name);
	void setPath(const QString &path);
	void setTextureType(TextureType textureType);
	void setEnabled(bool enabled);

private:

	QImage m_image;
	QString m_name;
	QString m_path;
	TextureType m_textureType;
	bool m_enabled;
};

#endif // TEXTUREMODEL_H
