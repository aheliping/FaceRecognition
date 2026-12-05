#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"

#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QMediaDevices>
#include <QSqlQuery>
#include <QSqlError>
#include <QFile>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    QFile file(":/styles/style.qss");
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(file.readAll());
        qApp->setStyleSheet(styleSheet);
        file.close();
    }

    ui->stackedWidget->setCurrentIndex(0);
    ui->groupBox->setVisible(false);
    ui->groupBox_2->setVisible(false);
    ui->groupBox_3->setVisible(false);

    //为状态栏添加当前时间，使用定时器
    QLabel *label = new QLabel(this);
    label->setText(QString("%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")));
    ui->statusbar->addWidget(label);
    timer = new QTimer(this);
    timer->setInterval(1000);
    QObject::connect(timer,&QTimer::timeout,this,[label](){
        label->setText(QString("%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")));
    });
    timer->start();
    timer2 = new QTimer(this);
    timer2->setSingleShot(true);   // 只触发一次
    QObject::connect(timer2,&QTimer::timeout,this,[this](){
        ui->groupBox_3->setVisible(false);
    });

    timer3 = new QTimer(this);
    timer3->setSingleShot(true);
    QObject::connect(timer3,&QTimer::timeout,this,[this]()
    {
        ui->groupBox->setVisible(false);
    });
    //为个人考勤表设置模型
    model = new QStandardItemModel(0,7,this);   //设置0行7列
    model->setHorizontalHeaderLabels({"姓名","工号","日期","上班时间","下班时间","上班状态","下班状态"});
    ui->tableView_info->setModel(model);
    ui->tableView_info->verticalHeader()->setVisible(false);    //隐藏左侧行数

    sp = new QTextToSpeech(this);
    //初始化人脸识别引擎
    static ModelSetting FD_model("C:/hlp_code/8.QT-pro/FaceRecognition/models/SeetaFace/bin/model/fd_2_00.dat",SEETA_DEVICE_AUTO);
    static ModelSetting PD_model("C:/hlp_code/8.QT-pro/FaceRecognition/models/SeetaFace/bin/model/pd_2_00_pts5.dat",SEETA_DEVICE_AUTO);
    static ModelSetting FR_model("C:/hlp_code/8.QT-pro/FaceRecognition/models/SeetaFace/bin/model/fr_2_10.dat",SEETA_DEVICE_AUTO);
    engine = new FaceEngine(FD_model, PD_model, FR_model);
    if(!engine->Load("C:/hlp_code/8.QT-pro/FaceRecognition/database/faces.db"))
    {
        qDebug() << "人脸库加载失败";
    }

    camera_list = QMediaDevices::videoInputs();//获取所有的摄像头信息

    cap = new QImageCapture(this);  //创建截屏对象
    session = new QMediaCaptureSession(this);   //会话捕捉对象
    session->setImageCapture(cap);

    //截屏信号
    QObject::connect(cap,&QImageCapture::imageCaptured,this,[this](int id, const QImage &preview){
        //使用QImage构造Mat对象
        cv::Mat srcData(preview.height(), preview.width(),
                        CV_8UC4,const_cast<uchar *>(preview.constBits()),
                        static_cast<size_t>(preview.bytesPerLine()));

        //将四通道图像转为三通道
        cv::cvtColor(srcData, srcData, cv::COLOR_BGRA2BGR);

        //seetaface的识别处理的数据处理：图像原始数据(Mat)，像素宽度、高度和位数，位数必须是3
        seetaData.data = srcData.data;
        seetaData.width = srcData.cols;
        seetaData.height = srcData.rows;
        seetaData.channels = srcData.channels();

        if(mode == RegisterMode)    //注册人脸
        {
            face_id = engine->Register(seetaData);
            if(face_id < 0)
            {
                sp->say("未检测到人脸，请正对摄像头重新采集");
                QMessageBox::warning(this,"提示","未检测到人脸，请正对摄像头重新采集",QMessageBox::Ok);
                return ;
            }
            sp->say("人脸采集成功，请填写信息");
            QPixmap map = map.fromImage(preview);
            map = map.scaled(ui->label_pic->size());
            ui->label_pic->setPixmap(map);
            imagePath = QString("C:/faces/%1.jpg").arg(face_id);
            preview.save(imagePath, "JPG");
            ui->groupBox_2->setVisible(true);
        }
        else if(mode == ClockInMode)    //考勤打卡
        {
            int64_t index = -1;
            float similarity = 0.0f;
            QString start_status,end_status;    //上班打卡状态，下班打卡状态
            QDateTime now = QDateTime::currentDateTime();   //当前时间
            QString today = QDate::currentDate().toString("yyyy-MM-dd");    //当前日期

            size_t ret = engine->QueryTop(seetaData,1,&index,&similarity);
            if (ret == 0 || ret == static_cast<size_t>(-1))
            {
                sp->say("未检测到人脸，请重试");
                return;
            }

            if (similarity < 0.7f)  // 相似度过低则识别失败
            {
                qDebug() << "相似度过低，识别失败";
                sp->say("打卡失败");
                return;
            }

            //识别到人脸，在数据库中找人脸信息
            QString str = QString("SELECT username,userid,department,image FROM STAFF_INFO WHERE face_id = %1").arg(index);
            QSqlQuery query_staff,query_time;
            //执行失败
            if(!query_staff.exec(str))
            {
                qDebug() << "sql执行失败";
                qDebug() << "错误sql语句" << str;
                qDebug()<< "错误信息" << query_staff.lastError().text();
                return;
            }
            if(!query_staff.next()) //未找到记录则直接退出
            {
                QMessageBox::warning(this,"提示","未查询到信息",QMessageBox::Ok);
                return ;
            }

            //找到了记录，提取记录
            QString name = query_staff.value(0).toString();             //员工姓名
            QString id = query_staff.value(1).toString();               //员工id
            QString department = query_staff.value(2).toString();       //员工部门
            QString imgpath = query_staff.value(3).toString();          //照片路径
            ui->groupBox_3->setVisible(true);
            timer2->start(5000);

            //查询考勤时间
            QString sql_time = QString("SELECT work_start,work_end,interval FROM TIME_SET WHERE id = 1");
            if(!query_time.exec(sql_time))
            {
                qDebug() << "sql执行失败";
                qDebug() << "错误sql语句" << sql_time;
                qDebug()<< "错误信息" << query_time.lastError().text();
                return;
            }
            if (!query_time.next())    //获取数据库中的上班时间、下班时间和打卡间隔
            {
                QMessageBox::warning(this, "提示", "没有找到考勤时间设置", QMessageBox::Ok);
                return;
            }

            //找到了考勤时间
            QTime worktime = query_time.value(0).toTime();  //上班时间
            QTime endtime = query_time.value(1).toTime();   //下班时间
            int interval = query_time.value(2).toInt();     //打卡间隔

            //查找该人脸对应的员工工号和今天日期的考勤记录
            QString str_se = QString("SELECT start_time, end_time, start_status, end_status "
                                       "FROM TIME_SHEET WHERE userid = '%1' AND work_date = '%2'")
                                   .arg(id).arg(today);
            QSqlQuery query_se;

            //执行失败
            if (!query_se.exec(str_se))
            {
                qDebug() << "sql执行失败";
                qDebug() << "错误sql语句" << str_se;
                qDebug()<< "错误信息" << query_se.lastError().text();
                return;
            }

            QTime nowTime = now.time();
            QString statusText;

            //当天没有记录
            if (!query_se.next())
            {
                //在时间范围内，则记为正常上班/迟到
                if(nowTime <= worktime || (nowTime > worktime && nowTime <= worktime.addSecs(30*60)))
                {
                    if (nowTime <= worktime)    //当前时间小于工作时间，记为正常
                    {
                        start_status = "正常";
                    }
                    else if(nowTime > worktime && nowTime <= worktime.addSecs(30*60))  //当前时间大于工作时间且在30分钟内记为迟到
                    {
                        start_status = "迟到";
                    }
                    //插入员工姓名，工号，部门，日期，上班时间，上班状态和相似度
                    QString str_in = QString("INSERT INTO TIME_SHEET(username,userid,department,work_date,start_time,start_status,similar) "
                                             "VALUES('%1','%2','%3','%4','%5','%6','%7')")
                                         .arg(name).arg(id).arg(department).arg(today).arg(nowTime.toString("HH:mm:ss")).arg(start_status).arg(similarity);
                    QSqlQuery query_in;

                    if (!query_in.exec(str_in))
                    {
                        qDebug() << "sql执行失败";
                        qDebug() << "错误sql语句" << str_in;
                        qDebug()<< "错误信息" << query_in.lastError().text();
                        return;
                    }

                    ui->label_status->setText(start_status);
                    sp->say("打卡成功");
                }
                else
                {
                    if (nowTime >= endtime)
                    {
                        end_status = "正常";
                    }
                    else
                    {
                        end_status = "早退";
                    }
                    //插入员工姓名，工号，部门，日期，上班状态
                    QString str_in = QString("INSERT INTO TIME_SHEET(username,userid,department,work_date,end_time,start_status,end_status,similar) "
                                             "VALUES('%1','%2','%3','%4','%5','%6','%7','%8')")
                                         .arg(name).arg(id).arg(department).arg(today).arg(nowTime.toString("HH:mm:ss"))
                                         .arg("未打卡").arg(end_status).arg(similarity);
                    QSqlQuery query_in;

                    if (!query_in.exec(str_in))
                    {
                        qDebug() << "sql执行失败";
                        qDebug() << "错误sql语句" << str_in;
                        qDebug()<< "错误信息" << query_in.lastError().text();
                        return;
                    }
                    ui->label_status->setText(end_status);
                    sp->say("下班打卡成功");
                }
            }
            else    // 今天已经有记录
            {
                //获取上班时间，下班时间和考勤结束状态
                QString startTime = query_se.value(0).toString();       //上班卡
                QString endTime   = query_se.value(1).toString();       //下班卡
                QString storedStartStatus = query_se.value(2).toString();
                QString storedEndStatus = query_se.value(3).toString(); //下班状态

                if (!endTime.isEmpty()) //已打了下班卡
                {
                    statusText = storedEndStatus.isEmpty() ? "已完成" : storedEndStatus;
                    sp->say("今日打卡已完成");
                }
                else    //没打下班卡
                {
                    if(!startTime.isEmpty())    //打了上班卡
                    {
                        //获取打卡时间
                        QDateTime lastPunch(QDate::fromString(today, "yyyy-MM-dd"),QTime::fromString(startTime, "HH:mm:ss"));
                        qint64 diffSeconds = lastPunch.secsTo(now);
                        //间隔时间内不允许重复打卡
                        if (diffSeconds >= 0 && diffSeconds < interval)
                        {
                            QString t = QString("请不要重复打卡，%1s后再试").arg(interval);
                            QMessageBox::warning(this, "提示", t, QMessageBox::Ok);
                            sp->say(t);
                            return;
                        }
                        if (nowTime >= endtime)
                        {
                            end_status = "正常";
                        }
                        else
                        {
                            end_status = "早退";
                        }

                        QString str_up = QString("UPDATE TIME_SHEET SET end_time = '%1', end_status = '%2', similar = '%3'"
                                                 "WHERE userid = '%4' AND work_date = '%5'")
                                             .arg(nowTime.toString("HH:mm:ss"))
                                             .arg(end_status).arg(similarity).arg(id).arg(today);
                        QSqlQuery query_up;

                        if (!query_up.exec(str_up))
                        {
                            qDebug() << "sql执行失败";
                            qDebug() << "错误sql语句" << str_up;
                            qDebug()<< "错误信息" << query_up.lastError().text();
                            return;
                        }
                        ui->label_status->setText(end_status);
                        sp->say("下班啦，辛苦了");
                    }
                }
            }
            QPixmap pix(imgpath);
            pix = pix.scaled(ui->label_pix->size());
            ui->label_pix->setPixmap(pix);
            ui->label_name->setText(name);
            ui->label_SN->setText(id);
            ui->label_department->setText(department);
            ui->label_similar->setText(QString::number(similarity * 100, 'f', 2) + "%");
            ui->progressBar_similar->setValue(static_cast<int>(similarity * 100));
            ui->label_time->setText(QDateTime::currentDateTime().toString("HH:mm:ss"));
            ui->groupBox_3->setVisible(true);
        }
        else    //识别人脸查看打卡记录
        {
            int64_t index = -1;
            float similarity = 0.0f;
            size_t ret = engine->QueryTop(seetaData,1,&index,&similarity);
            if (ret == 0 || ret == static_cast<size_t>(-1))
            {
                QMessageBox::warning(this, "提示", "未识别到已注册人员",QMessageBox::Ok);
                return;
            }
            if (similarity < 0.7f)  // 相似度过低则识别失败
            {
                sp->say("识别失败");
                return;
            }
            //识别到人脸，在数据库中找人脸信息
            ui->groupBox->setVisible(true);
            timer3->start(100000);
            QString str = QString("SELECT userid FROM STAFF_INFO WHERE face_id = %1").arg(index);
            QSqlQuery query_id;
            if(!query_id.exec(str))
            {
                qDebug() << "sql执行失败";
                qDebug() << "错误sql语句" << str;
                qDebug()<< "错误信息" << query_id.lastError().text();
                return;
            }
            if(!query_id.next())
            {
                QMessageBox::warning(this,"提示","未查询到信息",QMessageBox::Ok);
                return ;

            }
            QString id = query_id.value(0).toString();   //员工id

            //在考勤表中查询本人的打卡记录
            QString str2 = QString("SELECT username,userid,work_date,start_time,end_time,start_status,end_status FROM TIME_SHEET WHERE userid = '%1'").arg(id);
            QSqlQuery query_str2;
            if(!query_str2.exec(str2))
            {
                qDebug() << "sql执行失败";
                qDebug() << "错误sql语句" << str2;
                qDebug()<< "错误信息" << query_str2.lastError().text();
                return ;
            }
            int row = 0;
            model->removeRows(0, model->rowCount());
            if(!query_str2.next())
            {
                sp->say("未查询到您的考勤信息");
                return ;
            }
            sp->say("您的考勤信息如下");
            do
            {
                model->setItem(row,0,new QStandardItem(query_str2.value(0).toString()));
                model->setItem(row,1,new QStandardItem(query_str2.value(1).toString()));
                model->setItem(row,2,new QStandardItem(query_str2.value(2).toString()));
                model->setItem(row,3,new QStandardItem(query_str2.value(3).toString()));
                model->setItem(row,4,new QStandardItem(query_str2.value(4).toString()));
                model->setItem(row,5,new QStandardItem(query_str2.value(5).toString()));
                model->setItem(row,6,new QStandardItem(query_str2.value(6).toString()));
                row++;
            }while(query_str2.next());
        }
    });

    //当部门变化时，更新职位
    QObject::connect(ui->comboBox_department,&QComboBox::currentIndexChanged,this,[&](){
        switch(ui->comboBox_department->currentIndex())
        {
        case 1:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"人事经理","招聘专员","人事助理"});
            break;
        case 2:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"测试主管","软件测试工程师","测试助理","硬件测试工程师"});
            break;
        case 3:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"采购主管","采购专员","供应商管理专员"});
            break;
        case 4:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"研发经理","C/C++开发工程师","嵌入式开发工程师","Linux开发工程师"});
            break;
        case 5:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"计划主管","生产计划员","PMC专员"});
            break;
        default:
            ui->comboBox_position->clear();
            break;
        }
    });

    //数据库驱动
    database = QSqlDatabase::addDatabase("QSQLITE");
    //设置数据库路径名
    database.setDatabaseName("C:/hlp_code/8.QT-pro/FaceRecognition/database/admin.dat");
    if(!database.open())
    {
        qDebug() << "数据库打开失败";
        qDebug() << database.lastError().text();
        return ;
    }

}

MainWindow::~MainWindow()
{
    database.close();
    delete ui;
}

//action:注册信息
void MainWindow::on_action_registerinfo_triggered()
{
    ui->stackedWidget->setCurrentIndex(1);
}

//打开摄像头
void MainWindow::on_pushButton_opencamera_clicked()
{
    if(camera_list.isEmpty())
    {
        QMessageBox::warning(this,"提示","未检测到摄像头",QMessageBox::Ok);
        return ;
    }
    if(camera_list.size() > 1)
    {
        openCamera(1);
    }
    else
    {
        openCamera(0);
    }
}

//打开摄像头
void MainWindow::openCamera(int index)
{
    if(index >= camera_list.size())
    {
        qDebug()<<"摄像头0和1都打开失败";
        return ;
    }
    ca = new QCamera(camera_list[index],this);
    camera_widget = new QVideoWidget(ui->widget_emcapture);//窗口对象
    camera_widget->resize(ui->widget_emcapture->size());    //设置窗口大小
    session->setCamera(ca);
    session->setVideoOutput(camera_widget);
    QObject::connect(ca,&QCamera::errorOccurred,this,[this,index](QCamera::Error error,const QString &errorString){
        qDebug() << "摄像头打开失败";
        qDebug() << "错误类型" << error;
        qDebug() << "错误信息" << errorString;
        ca->stop();
        session->setCamera(nullptr);

        ca->deleteLater();
        ca = nullptr;

        camera_widget->hide();

        if (index == 1) {
            qDebug() << "尝试打开摄像头0";
            openCamera(0);
        } else {
            qDebug() << "摄像头0也打开失败";
        }
    });
    QObject::connect(ca, &QCamera::activeChanged, this,[this, index](bool active){
        if (active)
        {
            currentcameraindex = index;

            qDebug() << "摄像头" << index << "打开成功";

            camera_widget->show();

            ui->pushButton_opencamera->setEnabled(false);
            ui->pushButton_closecamera->setEnabled(true);
            ui->pushButton_capture->setEnabled(true);
        }
    });
    ca->start();
}

//关闭摄像头
void MainWindow::on_pushButton_closecamera_clicked()
{
    ca->stop();
    camera_widget->hide();
    ui->pushButton_opencamera->setEnabled(true);
    ui->pushButton_closecamera->setEnabled(false);
    ui->pushButton_capture->setEnabled(false);
    delete ca;
    delete camera_widget;
}

//采集人脸
void MainWindow::on_pushButton_capture_clicked()
{
    mode = RegisterMode;
    cap->capture();

    ui->label_capture->setText("√ 人脸信息已采集，请填写员工信息");
    ui->pushButton_capture->setEnabled(true);
}

//注册员工
void MainWindow::on_pushButton_register_clicked()
{
    QString sexy;
    if(ui->radioButton_man->isChecked())
    {
        sexy = "男";
    }
    if(ui->radioButton_woman->isChecked())
    {
        sexy = "女";
    }

    QString str = QString("INSERT INTO STAFF_INFO VALUES(%1,'%2','%3','%4','%5','%6','%7','%8','%9')")
                      .arg(face_id).arg(ui->lineEdit_SN->text())
                      .arg(ui->lineEdit_name->text()).arg(sexy)
                      .arg(ui->comboBox_department->currentText())
                      .arg(ui->comboBox_position->currentText())
                      .arg(ui->lineEdit_phone->text())
                      .arg("在职").arg(imagePath);

    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<< "错误信息" << query.lastError().text();
        return ;
    }
    /*注册成功*/
    QString te = QString("注册成功,姓名：%1，工号：%2").arg(ui->lineEdit_name->text()).arg(ui->lineEdit_SN->text());
    ui->label_success->setText(te); //更新界面
    engine->Save("C:/hlp_code/8.QT-pro/FaceRecognition/database/faces.db");  //保存到人脸库
    sp->say(te);

    ui->pushButton_opencamera->setEnabled(false);
    ui->pushButton_capture->setEnabled(true);
    ui->pushButton_closecamera->setEnabled(true);
    ui->groupBox_2->setVisible(false);
    ui->label_success->clear();
    ui->label_capture->clear();
    on_pushButton_clearform_clicked();
}

//清空表单
void MainWindow::on_pushButton_clearform_clicked()
{
    ui->label_pic->clear();
    ui->lineEdit_name->clear();
    ui->lineEdit_SN->clear();

    ui->radioButton_man->setAutoExclusive(false);
    ui->radioButton_woman->setAutoExclusive(false);

    ui->radioButton_man->setChecked(false);
    ui->radioButton_woman->setChecked(false);

    ui->radioButton_man->setAutoExclusive(true);
    ui->radioButton_woman->setAutoExclusive(true);

    ui->comboBox_department->setCurrentIndex(0);
    ui->comboBox_position->clear();
    ui->lineEdit_phone->clear();
    ui->pushButton_capture->setEnabled(true);
}

//考勤打卡
void MainWindow::on_action_cclockin_triggered()
{
    ui->stackedWidget->setCurrentIndex(2);

    ui->label_date->setText(QString("       日期：%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd")));

    QString str = QString("SELECT * FROM TIME_SET WHERE id = 1");
    QSqlQuery query;
    if(query.exec(str))
    {
        if(query.next())
        {
            ui->label_start_time->setText(QString("上班时间："+query.value(1).toString()));
            ui->label_endtime->setText(QString("下班时间："+query.value(2).toString()));
            ui->label_intervaltime->setText(QString("打卡间隔："+query.value(3).toString()+"s"));
        }
    }
    else
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<< "错误信息" << query.lastError().text();
    }
}

//开始考勤
void MainWindow::on_pushButton_startclock_clicked()
{
    if(camera_list.isEmpty())
    {
        QMessageBox::warning(this,"提示","未检测到摄像头",QMessageBox::Ok);
        return ;
    }
    if(camera_list.size() > 1)
    {
        openCamera2(1);
    }
    else
    {
        openCamera2(0);
    }
}

//打开摄像头
void MainWindow::openCamera2(int index)
{
    if(index >= camera_list.size())
    {
        qDebug()<<"摄像头0和1都打开失败";
        return ;
    }
    ca = new QCamera(camera_list[index],this);
    camera_widget = new QVideoWidget(ui->widget_capture_2);//窗口对象
    camera_widget->resize(ui->widget_capture_2->size());    //设置窗口大小
    session->setCamera(ca);
    session->setVideoOutput(camera_widget);
    QObject::connect(ca,&QCamera::errorOccurred,this,[this,index](QCamera::Error error,const QString &errorString){
        qDebug() << "摄像头打开失败";
        qDebug() << "错误类型" << error;
        qDebug() << "错误信息" << errorString;
        ca->stop();
        session->setCamera(nullptr);

        ca->deleteLater();
        ca = nullptr;

        camera_widget->hide();

        if (index == 1)
        {
            qDebug() << "尝试打开摄像头0";
            openCamera(0);
        } else
        {
            qDebug() << "摄像头0打开失败";
        }
    });
    QObject::connect(ca, &QCamera::activeChanged, this,[this, index](bool active){
        if (active)
        {
            currentcameraindex = index;
            qDebug() << "摄像头" << index << "打开成功";
            camera_widget->show();
            ui->pushButton_startclock->setEnabled(false);
            ui->pushButton_stopclock->setEnabled(true);
            ui->pushButton_clockin->setEnabled(true);
        }
    });

    ca->start();
}

//停止考勤
void MainWindow::on_pushButton_stopclock_clicked()
{
    ca->stop();
    camera_widget->hide();

    delete ca;
    delete camera_widget;
    ca = nullptr;
    camera_widget = nullptr;
    ui->pushButton_startclock->setEnabled(true);
    ui->pushButton_stopclock->setEnabled(false);
    ui->pushButton_clockin->setEnabled(false);
}

//识别打卡
void MainWindow::on_pushButton_clockin_clicked()
{
    mode = ClockInMode;
    cap->capture();
}

//action:连接服务器
void MainWindow::on_action_connectto_triggered()
{
    if(ui->action_connectto->text() == "连接服务器")
    {
        mSocket = new QTcpSocket(this);
        //触发连接成功信号
        QObject::connect(mSocket,&QTcpSocket::connected,this,[this](){
            QMessageBox::information(this,"提示","成功连接服务器",QMessageBox::Ok);
            ui->action_connectto->setText("取消连接");
            return ;
        });

        //若服务器端口，则触发该信号
        connect(mSocket, &QTcpSocket::disconnected, this, [this]() {
            QMessageBox::warning(this,"提示","连接已断开",QMessageBox::Ok);
            ui->action_connectto->setText("连接服务器");
            return ;
        });

        // 建立连接，获取由对话框发送来的ip和端口数据
        connection *conn = new connection(this);
        QObject::connect(conn, &connection::comfirm, this, [this](const QHostAddress &ip, quint16 port) {
            QHostAddress serip = ip;
            quint16 serport = port;
            mSocket->connectToHost(serip, serport); //如果连接成功就会触发connected信号
        });
        //运行弹窗
        conn->exec();

        conn->deleteLater();
    }
    else    //服务器已连接的状态下断开连接服务器
    {
        if(mSocket)
        {
            mSocket->disconnectFromHost();
            ui->action_connectto->setText("连接服务器");
        }
    }
}

//action查看考勤
void MainWindow::on_action_view_triggered()
{
    ui->stackedWidget->setCurrentIndex(3);
    if(camera_list.isEmpty())
    {
        QMessageBox::warning(this,"提示","未检测到摄像头",QMessageBox::Ok);
        return ;
    }
    if(camera_list.size() > 1)
    {
        openCamera3(1);
    }
    else
    {
        openCamera3(0);
    }
}

//打开摄像头
void MainWindow::openCamera3(int index)     //1或0
{
    if(index >= camera_list.size())
    {
        qDebug()<<"未找到摄像头";
        return ;
    }
    ca = new QCamera(camera_list[index],this);  //camera_list[1]
    camera_widget = new QVideoWidget(ui->widget_capture_3);//窗口对象
    camera_widget->resize(ui->widget_capture_3->size());    //设置窗口大小
    session->setCamera(ca);
    session->setVideoOutput(camera_widget);
    QObject::connect(ca,&QCamera::errorOccurred,this,[this,index](QCamera::Error error,const QString &errorString){
        qDebug() << "摄像头打开失败";
        qDebug() << "错误类型" << error;
        qDebug() << "错误信息" << errorString;
        ca->stop();
        session->setCamera(nullptr);

        ca->deleteLater();
        ca = nullptr;

        camera_widget->hide();

        if (index == 1)
        {
            qDebug() << "尝试打开摄像头0";
            openCamera(0);
        } else
        {
            qDebug() << "尝试打开摄像头0失败";
        }
    });
    QObject::connect(ca, &QCamera::activeChanged, this,[this, index](bool active){
        if (active)
        {
            currentcameraindex = index;
            qDebug() << "摄像头" << index << "打开成功";
            camera_widget->show();
        }
    });
    ca->start();
}

//识别人脸查看个人考勤
void MainWindow::on_pushButton_recognition_clicked()
{
    mode = RecogMode;
    cap->capture();
}

//action：联系管理员
void MainWindow::on_action_contact_triggered()
{
    ui->stackedWidget->setCurrentIndex(4);
}

//反馈按钮的槽函数
void MainWindow::on_pushButton_feedback_clicked()
{
    if(!mSocket || mSocket->state() != QAbstractSocket::ConnectedState)
    {
        QMessageBox::warning(this,"提示","未连接服务器",QMessageBox::Ok);
        return ;
    }
    QString id = ui->lineEdit_userid->text();       //工号
    QString name = ui->lineEdit_fname->text();      //姓名
    QString department = ui->comboBox_depart->currentText();    //部门
    QString protype = ui->comboBox_type->currentText();         //问题类型
    QString problem = ui->textEdit->toPlainText();              //问题描述

    if(id.isEmpty())
    {
        QMessageBox::warning(this, "提示", "工号不能为空", QMessageBox::Ok);
        return;
    }
    if(name.isEmpty())
    {
        QMessageBox::warning(this, "提示", "姓名不能为空", QMessageBox::Ok);
        return;
    }
    if(department.isEmpty())
    {
        QMessageBox::warning(this, "提示", "部门不能为空", QMessageBox::Ok);
        return;
    }
    if(protype.isEmpty())
    {
        QMessageBox::warning(this, "提示", "问题类型未选择", QMessageBox::Ok);
        return;
    }
    if(problem.isEmpty())
    {
        QMessageBox::warning(this, "提示", "问题描述不能为空", QMessageBox::Ok);
        return;
    }

    QString str_se = QString("SELECT username,department FROM STAFF_INFO WHERE userid = '%1'")
                        .arg(id);
    QSqlQuery query_s;
    if(!query_s.exec(str_se))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str_se;
        qDebug()<< "错误信息" << query_s.lastError().text();
        return ;
    }
    if(!query_s.next())
    {
        QMessageBox::warning(this,"提示","未查询到对应的工号人员",QMessageBox::Ok);
        return ;
    }
    ui->lineEdit_fname->setText(query_s.value(0).toString());
    ui->comboBox_depart->setCurrentText(query_s.value(1).toString());

    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    QString sql = QString("INSERT INTO QUESTION_SHEET(commit_time,userid,name,department,question_type,ques_dec)"
                          " VALUES('%1','%2','%3','%4','%5','%6')")
                            .arg(time)
                            .arg(id)
                            .arg(ui->lineEdit_fname->text())
                            .arg(ui->comboBox_depart->currentText())
                            .arg(protype)
                            .arg(problem);
    QSqlQuery query;
    if(!query.exec(sql))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << sql;
        qDebug()<< "错误信息" << query.lastError().text();
        return ;
    }

    QString sql_id = QString("SELECT id FROM QUESTION_SHEET");
    QSqlQuery query_id;
    if(!query_id.exec(sql_id))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << sql_id;
        qDebug()<< "错误信息" << query_id.lastError().text();
        return ;
    }
    int proid = query.lastInsertId().toInt();
    //构造json对象
    QJsonObject obj;
    obj.insert("proid",proid);
    obj.insert("time",time);
    obj.insert("id",id);
    obj.insert("name",ui->lineEdit_fname->text());
    obj.insert("department",ui->comboBox_depart->currentText());
    obj.insert("protype",protype);
    obj.insert("problem",problem);
    obj.insert("status","未处理");

    //把json数据标准化存储
    QJsonDocument doc(obj);
    QByteArray data = doc.toJson(QJsonDocument::Compact) + "\n";

    //发送数据
    if(!mSocket || mSocket->state() != QAbstractSocket::ConnectedState)
    {
        QMessageBox::warning(this,"提示","服务器未连接",QMessageBox::Ok);
        return ;
    }
    mSocket->write(data);
    QMessageBox::information(this,"提示","提交成功",QMessageBox::Ok);
    ui->lineEdit_userid->clear();
    ui->lineEdit_fname->clear();
    ui->comboBox_depart->setCurrentText(0);
    ui->comboBox_type->setCurrentIndex(0);
    ui->textEdit->clear();
}