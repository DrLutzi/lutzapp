#include "renderpackwidget.h"
#include "ui_renderpackwidget.h"
#include <QFileDialog>
#include <QMessageBox>
#include "dds_exporter.h"

RenderPackWidget::RenderPackWidget(const TexSyn::FirstOrderTransferSynthesis &fots, QWidget *parent) :
	QFrame(parent),
	ui(new Ui::RenderPackWidget),
	m_renderPackModel(fots)
{
	ui->setupUi(this);
	ui->label_name->setText("default");
	ui->label_path->setText("");
	ui->label_texture->setPixmap(QPixmap::fromImage(m_renderPackModel.exemplar()));
}

RenderPackWidget::~RenderPackWidget()
{
	delete ui;
}

void RenderPackWidget::on_pushButton_save_released()
{
	//Ask for a directory
	QString directory = QFileDialog::getExistingDirectory(this, "Save Render Pack", "", QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
	if (directory.isEmpty())
	{
		return;
	}
	//Create a directory called with the name
	QString name = ui->label_name->text();
	QString path = directory + "/" + name;
	if (!QDir().mkpath(path))
	{
		QMessageBox::warning(this, "Error", "Could not create directory: " + path);
		return;
	}
	//Save the exemplar image
	QString exemplarPath = path + "/exemplar.png";
	if (!m_renderPackModel.exemplar().save(exemplarPath))
	{
		QMessageBox::warning(this, "Error", "Could not save exemplar image: " + exemplarPath);
		return;
	}
	//Save the stats LUT
	QString statsLUTPath = path + "/statsLUT.png";
	if (!m_renderPackModel.statsLUT().save(statsLUTPath))
	{
		QMessageBox::warning(this, "Error", "Could not save stats LUT: " + statsLUTPath);
		return;
	}
	//Save the contribution mipmap
	QString contributionMipmapPath = path + "/contributionMipmap.dds";
	TexSyn::save_dds(contributionMipmapPath.toStdString(), m_renderPackModel.contributionMipmap());
}

