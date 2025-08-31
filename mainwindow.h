#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QSpinBox>
#include <QLabel>
#include <QImage>
#include <QProcess>

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void selectVideo();
    void selectFFmpeg();
    void extractFrames();
    void generatePPTX();
    void onPreviewFrame(QListWidgetItem *item);

private:
    QString videoPath;
    QString ffmpegPath;
    QString tempDirPath;

    QListWidget *framesList;
    QSpinBox *intervalSpin;
    QLabel *videoLabel;
    QLabel *ffmpegLabel;

    QList<QImage> extractedFrames;
};

#endif // MAINWINDOW_H
