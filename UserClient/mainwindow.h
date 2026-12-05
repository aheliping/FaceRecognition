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

    void openCamera(int index);

    void openCamera2(int index);

    void openCamera3(int index);

private:
    Ui::MainWindow *ui;
    QSqlDatabase database;                                  //数据库对象
    QTcpSocket *mSocket;                                    //QTcpSocket套接字
    QCamera *ca;                                            //摄像头对象
    QList<QCameraDevice> camera_list;                       //摄像头列表
    QVideoWidget *camera_widget;                            //窗口对象
    QMediaCaptureSession *session;                          //媒体捕捉
    QImageCapture *cap;                                     //截屏对象
    FaceEngine *engine;                                     //人脸引擎
    int m_TimerId = 0;                                      //定时器ID
    int64_t face_id;                                        //记录人脸id
    QTextToSpeech *sp;                                      //文字转语音对象
    QTimer *timer;                                          //定时器
    QByteArray m_recvBuf;                                   //接收缓冲
    SeetaImageData seetaData;                               //seetaData图像
    QString imagePath;                                      //图片路径
    enum CaptureMode { RegisterMode, ClockInMode, RecogMode };  //枚举是注册/识别/考勤查看
    CaptureMode mode = RegisterMode;                        //截屏模式
    QStandardItemModel *model;                              //表格模型
    //QVideoWidget *view_widget;
    int currentcameraindex = -1;
};
#endif // MAINWINDOW_H
