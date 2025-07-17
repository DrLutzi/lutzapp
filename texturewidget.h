#ifndef TEXTUREWIDGET_H
#define TEXTUREWIDGET_H

#include "texturemodel.h"

#include <QFrame>

namespace Ui {
class TextureWidget;
}

class TextureWidget : public QFrame
{
	Q_OBJECT

public:

	explicit TextureWidget(const QImage &image, const QString &name, const QString &path, TextureModel::TextureType type = TextureModel::Image, bool enabled = true, QWidget *parent = nullptr);
	~TextureWidget();

	const TextureModel &textureModel() const;

signals:
	void statusUpdate(const QString &status);
	void killMe(TextureWidget *widget);

private slots:
	void on_checkBox_toggled(bool checked);
	void on_comboBox_currentIndexChanged(int index);
	void on_pushButton_save_released();

	void on_pushButton_delete_released();

	void on_pushButton_edit_released();

private:
	Ui::TextureWidget *ui;
	TextureModel m_textureModel;
};

#endif // TEXTUREWIDGET_H
