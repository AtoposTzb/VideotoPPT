#include "mainwindow.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QDir>
#include <QProcess>
#include <QLabel>
#include <QTextStream>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *layout = new QVBoxLayout(central);

    QPushButton *videoBtn = new QPushButton("选择视频");
    QPushButton *ffmpegBtn = new QPushButton("选择 ffmpeg.exe");
    QPushButton *extractBtn = new QPushButton("提取帧");
    QPushButton *exportBtn = new QPushButton("导出 PPT");

    intervalSpin = new QSpinBox();
    intervalSpin->setMinimum(1);
    intervalSpin->setValue(2);

    videoLabel = new QLabel("视频: 未选择");
    ffmpegLabel = new QLabel("FFmpeg: 未选择");

    framesList = new QListWidget();
    framesList->setIconSize(QSize(120, 90));

    layout->addWidget(videoBtn);
    layout->addWidget(videoLabel);
    layout->addWidget(ffmpegBtn);
    layout->addWidget(ffmpegLabel);
    layout->addWidget(new QLabel("提取间隔(秒):"));
    layout->addWidget(intervalSpin);
    layout->addWidget(extractBtn);
    layout->addWidget(exportBtn);
    layout->addWidget(framesList);

    connect(videoBtn, &QPushButton::clicked, this, &MainWindow::selectVideo);
    connect(ffmpegBtn, &QPushButton::clicked, this, &MainWindow::selectFFmpeg);
    connect(extractBtn, &QPushButton::clicked, this, &MainWindow::extractFrames);
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::generatePPTX);
    connect(framesList, &QListWidget::itemDoubleClicked, this, &MainWindow::onPreviewFrame);
}

void MainWindow::selectVideo() {
    QString file = QFileDialog::getOpenFileName(this, "选择视频", QDir::homePath(),
                                                "视频文件 (*.mp4 *.avi *.mkv)");
    if (!file.isEmpty()) {
        videoPath = file;
        videoLabel->setText("视频: " + file);
    }
}

void MainWindow::selectFFmpeg() {
    QString file = QFileDialog::getOpenFileName(this, "选择 ffmpeg.exe", QDir::homePath(),
                                                "可执行文件 (*.exe)");
    if (!file.isEmpty()) {
        ffmpegPath = file;
        ffmpegLabel->setText("FFmpeg: " + file);
    }
}

void MainWindow::extractFrames() {
    if (videoPath.isEmpty() || ffmpegPath.isEmpty()) {
        QMessageBox::warning(this, "错误", "请先选择视频和 ffmpeg.exe");
        return;
    }

    framesList->clear();
    extractedFrames.clear();

    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        QMessageBox::warning(this, "错误", "无法创建临时目录");
        return;
    }
    tempDirPath = tempDir.path();

    QStringList args;
    args << "-i" << videoPath
         << "-vf" << QString("fps=1/%1").arg(intervalSpin->value())
         << QDir(tempDirPath).filePath("frame_%04d.png")
         << "-y";

    QProcess process;
    process.start(ffmpegPath, args);
    process.waitForFinished(-1);

    QDir dir(tempDirPath);
    QStringList files = dir.entryList(QStringList() << "frame_*.png", QDir::Files, QDir::Name);

    for (const QString &file : files) {
        QImage img(dir.filePath(file));
        if (!img.isNull()) {
            extractedFrames << img;
            QListWidgetItem *item = new QListWidgetItem(framesList);
            item->setIcon(QIcon(QPixmap::fromImage(img.scaled(120, 90, Qt::KeepAspectRatio))));
            framesList->addItem(item);
        }
    }

    if (extractedFrames.isEmpty()) {
        QMessageBox::warning(this, "错误", "未能提取任何帧，请检查视频或 ffmpeg");
    } else {
        QMessageBox::information(this, "成功", QString("提取了 %1 帧").arg(extractedFrames.size()));
    }
}

void MainWindow::generatePPTX() {
    if (extractedFrames.isEmpty()) {
        QMessageBox::warning(this, "错误", "没有帧可导出");
        return;
    }

    QString outputPath = QFileDialog::getSaveFileName(this, "保存PPT", QDir::homePath(), "PPTX文件 (*.pptx)");
    if (outputPath.isEmpty()) return;

    QTemporaryFile scriptFile;
    if (!scriptFile.open()) {
        QMessageBox::warning(this, "错误", "无法创建临时脚本文件");
        return;
    }

    QTextStream out(&scriptFile);
    out << "from pptx import Presentation\n"
        << "from pptx.util import Inches\n"
        << "prs = Presentation()\n";
    for (int i = 0; i < extractedFrames.size(); ++i) {
        QString path = QDir(tempDirPath).filePath(QString("frame_%1.png").arg(i+1, 4, 10, QLatin1Char('0')));
        out << "slide = prs.slides.add_slide(prs.slide_layouts[6])\n";
        out << "slide.shapes.add_picture(r'" << path << "', Inches(0), Inches(0), Inches(10), Inches(7.5))\n";
    }
    out << "prs.save(r'" << outputPath << "')\n";
    scriptFile.close();

    QProcess process;
    process.start("python", QStringList() << scriptFile.fileName());
    process.waitForFinished(-1);

    if (process.exitCode() == 0) {
        QMessageBox::information(this, "成功", "PPT生成成功! 保存于: " + outputPath);
    } else {
        QMessageBox::warning(this, "错误", "生成PPT失败，请确认安装了 python-pptx");
    }
}

void MainWindow::onPreviewFrame(QListWidgetItem *item) {
    int index = framesList->row(item);
    if (index < 0 || index >= extractedFrames.size()) return;

    QLabel *preview = new QLabel(this);
    preview->setWindowTitle("帧预览");
    preview->resize(800, 600);
    preview->setScaledContents(true);
    preview->setPixmap(QPixmap::fromImage(extractedFrames[index].scaled(preview->size(),
                                                                        Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    preview->show();
}
