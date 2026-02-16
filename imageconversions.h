#ifndef IMAGECONVERSIONS_H
#define IMAGECONVERSIONS_H

#include <QImage>
#include <QColor>
#include "image_vector.h"

class ImageConversions {
public:

	template<typename T>
	static QImage convertToQImage(const TexSyn::ImageVector<T>& imageVector);

	template<typename T>
	static TexSyn::ImageVector<T> convertFromQImage(const QImage &qImage);
};

template<typename T>
QImage ImageConversions::convertToQImage(const TexSyn::ImageVector<T>& imageVector)
{
	if (!imageVector.isInitialized())
	{
		return QImage();
	}

	int width = imageVector.width();
	int height = imageVector.height();
	int nbDimensions = imageVector.nbDimensions();

	QImage qImage(width, height, QImage::Format_RGB32);

	for (int y = 0; y < height; ++y)
	{
		for (int x = 0; x < width; ++x)
		{
			QColor color;
			if (nbDimensions == 1)
			{
				// Grayscale image
				if constexpr (std::is_floating_point<T>::value)
				{
					float gray = static_cast<float>(imageVector.pixel(x, y, 0));
					color.setRgbF(gray, gray, gray);
				}
				else
				{
					int gray = static_cast<int>(imageVector.pixel(x, y, 0));
					color.setRgb(gray, gray, gray);
				}
			}
			else if (nbDimensions >= 3)
			{
				if constexpr (std::is_floating_point<T>::value)
				{
					float r = static_cast<float>(imageVector.pixel(x, y, 0));
					float g = static_cast<float>(imageVector.pixel(x, y, 1));
					float b = static_cast<float>(imageVector.pixel(x, y, 2));
					color.setRgbF(r, g, b);
				}
				else
				{
					int r = static_cast<int>(imageVector.pixel(x, y, 0));
					int g = static_cast<int>(imageVector.pixel(x, y, 1));
					int b = static_cast<int>(imageVector.pixel(x, y, 2));
					color.setRgb(r, g, b);
				}

			}
			qImage.setPixelColor(x, y, color);
		}
	}
	return qImage;
}

template<typename T>
TexSyn::ImageVector<T> ImageConversions::convertFromQImage(const QImage& qImage)
{
	int width = qImage.width();
	int height = qImage.height();
	int nbDimensions = (qImage.format() == QImage::Format_Grayscale8) ? 1 : 3;

	TexSyn::ImageVector<T> imageVector;
	imageVector.init(width, height, nbDimensions);

	for (int y = 0; y < height; ++y)
	{
		for (int x = 0; x < width; ++x)
		{
			if (nbDimensions == 1)
			{
				if constexpr (std::is_floating_point<T>::value)
				{
					float gray = qImage.pixelColor(x, y).redF();
					imageVector.setPixel(x, y, 0, static_cast<T>(gray));
				}
				else
				{
					int gray = qGray(qImage.pixel(x, y));
					imageVector.setPixel(x, y, 0, static_cast<T>(gray));
				}
			}
			else if (nbDimensions == 3)
			{
				if constexpr (std::is_floating_point<T>::value)
				{
					QColor color = qImage.pixelColor(x, y);
					imageVector.setPixel(x, y, 0, static_cast<T>(color.redF()));
					imageVector.setPixel(x, y, 1, static_cast<T>(color.greenF()));
					imageVector.setPixel(x, y, 2, static_cast<T>(color.blueF()));
				}
				else
				{
					QColor color = qImage.pixelColor(x, y);
					imageVector.setPixel(x, y, 0, static_cast<T>(color.red()));
					imageVector.setPixel(x, y, 1, static_cast<T>(color.green()));
					imageVector.setPixel(x, y, 2, static_cast<T>(color.blue()));
				}
			}
		}
	}

	return imageVector;
}

#endif // IMAGECONVERSIONS_H
