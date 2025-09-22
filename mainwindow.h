#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QtConcurrent>
#include "image_vector.h"
#include "texturewidget.h"
#include "renderpackwidget.h"
#include "locallystationaryalgorithm.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

	void saveSession(const QString &filename);
	void loadSession(const QString &filename);

	void updateStatus(const QString &status);
	void insertTextureWidget(TextureWidget *textureWidget);
	void removeTextureWidget(TextureWidget *textureWidget);
	void saveAllVisibleTextures(const QString &folder);

public slots:

	void insertTextureWidgetList(const QList<TextureWidget *> &textureWidgetList);

private slots:
	void reset();
	void on_actionOuvrir_triggered();
	void on_actionSynth_se_localement_stationnaire_triggered();

	void on_actionSauvegarde_rapide_triggered();
	void on_actionSauvegarder_la_session_triggered();

	void on_actionChargement_rapide_triggered();
	void on_actionCharger_la_session_sous_triggered();

	void on_actionOuvrir_un_dossier_triggered();

	void on_actionSave_all_visible_triggered();

	void on_actionArbitrary_script_triggered();

private:
	void watcherLocallyStationaryAlgorithm();
    Ui::MainWindow *ui;
	LocallyStationaryAlgorithm *m_locallyStationaryAlgorithm;

	QFutureWatcher<void> m_locallyStationaryAlgorithmWatcher;
};
#endif // MAINWINDOW_H
