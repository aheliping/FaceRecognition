#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlDatabase>
#include <QTcpSocket>
#include <QCamera>
#include <QVideoWidget>
#include <QMediaCaptureSession>
#include <QImageCapture>
#include <QTimer>
#include <QTextToSpeech>
#include <QStandardItemModel>

#include "FaceEngine.h"
#include "opencv.hpp"

using namespace seeta;
using namespace cv;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void timerEvent(QTimerEvent *event) override;

private slots:
    void on_action_registerinfo_triggered();

    void on_action_cclockin_triggered();

    void on_action_connectto_triggered();

    void on_action_view_triggered();

    void on_action_contact_triggered();

    void on_pushButton_feedback_clicked();

    void on_pushButton_opencamera_clicked();

    void on_pushButton_closecamera_clicked();

    void on_pushButton_capture_clicked();

    void on_pushButton_register_clicked();

    void on_pushButton_clearform_clicked();

    void on_pushButton_clockin_clicked();

    void on_pushButton_startclock_clicked();

    void on_pushButton_stopclock_clicked();

    void on_pushButton_recognition_clicked();

private:
    Ui::MainWindow *ui;
    QSqlDatabase database;
    QTcpSocket *mSocket;
    QHostAddress serip;
    quint16 serport;
    QCamera *ca;
    QList<QCameraDevice> camera_list;   //摄像头列表
    QVideoWidget *camera_widget;
    QMediaCaptureSession *session;  //媒体捕捉
    QImageCapture *cap;
    FaceEngine *engine;
    int m_TimerId = 0;
    int64_t face_id;    //记录人脸id
    QTextToSpeech *sp;
    QTimer *timer;
    QByteArray m_recvBuf;   //接收缓冲
    SeetaImageData seetaData;
    QString imagePath;
    enum CaptureMode { RegisterMode, ClockInMode, RecogMode };
    CaptureMode mode = RegisterMode;
    QStandardItemModel *model;  //表格模型
    QVideoWidget *view_widget;
};
#endif // MAINWINDOW_H
