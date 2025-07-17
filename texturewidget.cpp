#include "texturewidget.h"
#include "ui_texturewidget.h"
#include <QFileDialog>
#include <QProcess>

TextureWidget::TextureWidget(const QImage &image, const QString &name, const QString &path, TextureModel::TextureType type, bool enabled, QWidget *parent) :
	QFrame(parent),
	ui(new Ui::TextureWidget),
	m_textureModel(image, name, path, type, enabled)
{
	ui->setupUi(this);	
	ui->label_size->setText(QString("%1x%2").arg(image.width()).arg(image.height()));
	ui->comboBox->setCurrentIndex(static_cast<int>(type));
	QString actualName;
	if(name.isEmpty())
	{
		actualName = path.split("/").last();
	}
	else
	{
		actualName = name;
	}
	ui->label_name->setText(actualName);
	ui->label_path->setText(path);
	QPixmap pixmap = QPixmap::fromImage(image);
	pixmap = pixmap.scaled(ui->label_texture->geometry().width(), ui->label_texture->geometry().height(), Qt::IgnoreAspectRatio);
	ui->label_texture->setPixmap(pixmap);
	ui->checkBox->setChecked(enabled);
}

TextureWidget::~TextureWidget()
{
	delete ui;
}

const TextureModel &TextureWidget::textureModel() const
{
	return m_textureModel;
}

void TextureWidget::on_checkBox_toggled(bool checked)
{
	m_textureModel.setEnabled(checked);
}


void TextureWidget::on_comboBox_currentIndexChanged(int index)
{
	m_textureModel.setTextureType(static_cast<TextureModel::TextureType>(index));
}


void TextureWidget::on_pushButton_save_released()
{
	QString filename = QFileDialog::getSaveFileName(this, "Save Image", "", "Image Files (*.png *.jpg *.bmp)");
	if(!filename.isEmpty())
	{
		//check that the extension is valid
		if(!filename.endsWith(".png") && !filename.endsWith(".jpg") && !filename.endsWith(".bmp"))
		{
			filename += ".png";
		}
		m_textureModel.image().save(filename);
		if(m_textureModel.path().isEmpty())
		{
			m_textureModel.setPath(filename);
			QString name = filename.split("/").last();
			ui->label_name->setText(name);
			ui->label_path->setText(filename);
		}
		emit statusUpdate(QString("Image saved: %1").arg(filename));
	}
}

void TextureWidget::on_pushButton_delete_released()
{
	emit killMe(this);
}

void TextureWidget::on_pushButton_edit_released()
{
	if(m_textureModel.path().isEmpty())
	{
		on_pushButton_save_released();
	}
	if(m_textureModel.path().isEmpty())
	{
		return;
	}
	QString program = "gimp";
    QStringList arguments;
    arguments << m_textureModel.path() << "--as-new" << "--verbose";

    QProcess::startDetached(program, arguments);
}

